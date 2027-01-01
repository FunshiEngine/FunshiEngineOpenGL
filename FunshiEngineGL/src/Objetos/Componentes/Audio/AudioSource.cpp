/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.

    SPDX-License-Identifier: Apache-2.0
*/
#include "AudioSource.h"

#include "../../../Audio/AudioEngine.h"
#include "../../../Configuracion/EditorConfig.h"
#include "../../GameObject.h"
#include "Herramientas/LimitesSerializacion.h"

#include <cstdint>
#include <iostream>

namespace {
constexpr std::uint32_t kAudioMagic = 0x31445541u; // "AUD1"
constexpr std::uint32_t kAudioVersion = 1u;
constexpr std::uint32_t kTagMagicTrailer = 0x31474154u; // "TAG1"

// Detecta si en una escena v1 legacy los bytes siguientes pertenecen al
// trailer de tag o al nombre del siguiente componente, evitando consumir su
// primer byte como campo `espacial`.
bool siguenBytesDeOtroBloqueLegacy(std::istream& file) {
    const std::streampos pos = file.tellg();
    if (pos == std::streampos(-1)) return false;

    std::uint32_t prefijo = 0u;
    file.read(reinterpret_cast<char*>(&prefijo), sizeof(prefijo));
    if (file && prefijo == kTagMagicTrailer) {
        file.seekg(pos);
        return true;
    }

    file.clear();
    file.seekg(pos);
    std::size_t posibleLen = 0;
    file.read(reinterpret_cast<char*>(&posibleLen), sizeof(posibleLen));
    if (file && posibleLen >= 3 && posibleLen <= 64) {
        char primero = 0;
        file.read(&primero, 1);
        if (file && primero >= 'A' && primero <= 'Z') {
            file.seekg(pos);
            return true;
        }
    }

    file.clear();
    file.seekg(pos);
    return false;
}
} // namespace

void AudioSource::serializeComponent(std::ostream* file) {
    if (!flujoSalidaValido(file)) return;
    const std::string rutaGuardada = EditorConfig::relativizarRuta(rutaClip);
    const std::uint32_t len = static_cast<std::uint32_t>(rutaGuardada.size());
    const std::uint32_t payloadLen =
        static_cast<std::uint32_t>(sizeof(len) + len + sizeof(float) + 3u);

    file->write(reinterpret_cast<const char*>(&kAudioMagic),
                sizeof(kAudioMagic));
    file->write(reinterpret_cast<const char*>(&kAudioVersion),
                sizeof(kAudioVersion));
    file->write(reinterpret_cast<const char*>(&payloadLen), sizeof(payloadLen));

    file->write(reinterpret_cast<const char*>(&len), sizeof(len));
    if (len > 0u) {
        file->write(rutaGuardada.data(), static_cast<std::streamsize>(len));
    }
    file->write(reinterpret_cast<const char*>(&volume), sizeof(float));
    const std::uint8_t bLoop = loop ? 1u : 0u;
    const std::uint8_t bAuto = reproduccionAutomatica ? 1u : 0u;
    const std::uint8_t bEsp = espacial ? 1u : 0u;
    file->write(reinterpret_cast<const char*>(&bLoop), sizeof(bLoop));
    file->write(reinterpret_cast<const char*>(&bAuto), sizeof(bAuto));
    file->write(reinterpret_cast<const char*>(&bEsp), sizeof(bEsp));
}

void AudioSource::deserializeComponent(std::istream* file) {
    if (!flujoEntradaValido(file)) return;
    const std::streampos inicio = file->tellg();
    std::uint32_t magic = 0u;
    file->read(reinterpret_cast<char*>(&magic), sizeof(magic));
    if (*file && magic == kAudioMagic) {
        std::uint32_t version = 0u;
        std::uint32_t payloadLen = 0u;
        file->read(reinterpret_cast<char*>(&version), sizeof(version));
        file->read(reinterpret_cast<char*>(&payloadLen), sizeof(payloadLen));
        if (!*file || version < 1u || payloadLen < sizeof(std::uint32_t)) {
            file->setstate(std::ios::failbit);
            return;
        }
        const std::streampos posDatos = file->tellg();
        std::uint32_t len = 0u;
        file->read(reinterpret_cast<char*>(&len), sizeof(len));
        if (!*file || len > LimitesSerializacion::kRuta) {
            file->setstate(std::ios::failbit);
            return;
        }
        if (len > 0u) {
            rutaClip.resize(len);
            file->read(rutaClip.data(), static_cast<std::streamsize>(len));
        } else {
            rutaClip.clear();
        }
        rutaClip = EditorConfig::absolutizarRuta(rutaClip);
        file->read(reinterpret_cast<char*>(&volume), sizeof(float));
        std::uint8_t bLoop = 0u;
        std::uint8_t bAuto = 0u;
        std::uint8_t bEsp = 0u;
        file->read(reinterpret_cast<char*>(&bLoop), sizeof(bLoop));
        file->read(reinterpret_cast<char*>(&bAuto), sizeof(bAuto));
        file->read(reinterpret_cast<char*>(&bEsp), sizeof(bEsp));
        loop = bLoop != 0u;
        reproduccionAutomatica = bAuto != 0u;
        espacial = bEsp != 0u;
        if (posDatos != std::streampos(-1)) {
            file->seekg(posDatos + static_cast<std::streamoff>(payloadLen));
        }
        return;
    }

    file->clear();
    file->seekg(inicio);
    std::size_t len = 0;
    if (!LimitesSerializacion::leerLongitud(*file, len,
                                            LimitesSerializacion::kRuta, 1,
                                            0)) {
        std::cerr << "Ruta de clip de audio invalida en el binario (len "
                  << len << "); se corta la lectura del componente\n";
        file->setstate(std::ios::failbit);
        return;
    }
    if (len > 0) {
        rutaClip.resize(len);
        file->read(rutaClip.data(), static_cast<std::streamsize>(len));
    } else {
        rutaClip.clear();
    }
    rutaClip = EditorConfig::absolutizarRuta(rutaClip);
    file->read(reinterpret_cast<char*>(&volume), sizeof(float));
    file->read(reinterpret_cast<char*>(&loop), sizeof(bool));
    file->read(reinterpret_cast<char*>(&reproduccionAutomatica), sizeof(bool));
    if (file->peek() == std::char_traits<char>::eof() ||
        siguenBytesDeOtroBloqueLegacy(*file)) {
        file->clear();
        espacial = false;
        return;
    }
    bool e = false;
    file->read(reinterpret_cast<char*>(&e), sizeof(bool));
    if (file->fail()) {
        espacial = false;
        file->clear();
    } else {
        espacial = e;
    }
}

void AudioSource::reproducir() {
    if (!motor) {
        std::cerr << "[Audio] AudioSource::reproducir: motor no inyectado; "
                     "no se encola comando para ruta '" << rutaClip << "'\n";
        return;
    }
    detener(); // no apilar probabilidades: un clip, una reproduccion
    // El sonido espacial se reposiciona en la siguiente actualizacion de
    // frame (onUpdate) sobre la posicion real del objeto.
    const int handle = motor->reproducir(rutaClip, volume, loop, nullptr);
    handleActual = handle;
    sonando = (handle >= 0);
    handlePosicionEnviada = -1;
}

void AudioSource::detener() {
    if (motor && handleActual >= 0) motor->detener(handleActual);
    handleActual = -1;
    sonando = false;
    handlePosicionEnviada = -1;
}

void AudioSource::onUpdate(GameObject& owner, float deltaTime) {
    (void)deltaTime;
    if (!motor || !sonando || !espacial || handleActual < 0) return;
    if (Transform* t = owner.getGlobalTransform()) {
        const float* p = t->getTranslatef();
        // Si el objeto no se movio, el sonido sigue en la posicion enviada.
        if (handlePosicionEnviada == handleActual && motorPosicionEnviada == motor &&
            posicionEnviada[0] == p[0] && posicionEnviada[1] == p[1] &&
            posicionEnviada[2] == p[2])
            return;
        motor->setPosicionSonido(handleActual, p[0], p[1], p[2]);
        handlePosicionEnviada = handleActual;
        motorPosicionEnviada = motor;
        posicionEnviada[0] = p[0];
        posicionEnviada[1] = p[1];
        posicionEnviada[2] = p[2];
    }
}