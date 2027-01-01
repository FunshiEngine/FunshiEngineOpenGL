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
#include "Material.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>

#include "Configuracion/EditorConfig.h"

namespace {
// Longitud maxima de path de textura en disco. El deserializador descarta
// paths por encima (cota estilo Modelos3D) para no leer buffers gigantes de
// un archivo corrupto, omitiendo la misma cantidad de bytes para que los
// siguientes componentes sigan alineados.
const std::size_t kMaxTexturePathLength = 4096;
// Marcadores binarios al inicio del payload Material. Las escenas viejas no
// tienen ninguno (el formato legacy es solo los 5 campos float sin paths).
// v1 (FMtA) = rama de texturas original: 1 path (difusa). v2 (FMtB) = esta
// rama: los 4 slots en orden difusa/especular/normal/emision. Al leer, la
// ausencia de magic o un v1 mas antiguo se rebobina y se lee el formato
// respectivo; los slots sin datos quedan vacios para no romper escenas
// guardadas con versiones anteriores.
// v4 (FMtD) = v3 + un byte de banderas (bit 0: doble cara). Solo se escribe
// si hay alguna bandera: un material sin doble cara sigue saliendo en v3,
// identico byte a byte, y lo leen tambien los motores anteriores.
// v5 (FMtE) = v4 + modoTransparencia (uint8), umbralRecorteAlfa (float) y
// rutas opcionales de shader fragment y vertex. Solo se escribe si algun campo
// de v5 sale de su valor por defecto (mantiene compatibilidad byte a byte con
// escenas anteriores cuando no se usan).
const char kMaterialMagicV1[4] = {'F', 'M', 't', 'A'};
const char kMaterialMagicV2[4] = {'F', 'M', 't', 'B'};
const char kMaterialMagicV3[4] = {'F', 'M', 't', 'C'};
const char kMaterialMagicV4[4] = {'F', 'M', 't', 'D'};
const char kMaterialMagicV5[4] = {'F', 'M', 't', 'E'};

void escribirPath(std::ostream* file, const std::string& path) {
    const std::uint32_t len = static_cast<std::uint32_t>(path.size());
    file->write(reinterpret_cast<const char*>(&len), sizeof(len));
    file->write(path.data(), static_cast<std::streamsize>(len));
}
} // namespace

namespace {
// Contador global de revisiones: cada material y cada cambio toman un valor
// distinto (los materiales se pueden crear en hilos de carga).
std::atomic<std::uint64_t> siguienteRevision{1};
}  // namespace

void Material::tocar() noexcept {
    revision_ = siguienteRevision.fetch_add(1, std::memory_order_relaxed);
}

Material::Material() {
    tocar();
    ambient[0] = 0.25f; ambient[1] = 0.25f; ambient[2] = 0.25f; ambient[3] = 1.f;
    diffuse[0] = 1.f; diffuse[1] = 1.f; diffuse[2] = 1.f; diffuse[3] = 1.f;
    specular[0] = 0.5f; specular[1] = 0.5f; specular[2] = 0.5f; specular[3] = 1.f;
    emission[0] = 0.f; emission[1] = 0.f; emission[2] = 0.f; emission[3] = 1.f;
    shininess = 32.f;
    uvScale[0] = 1.f; uvScale[1] = 1.f;
    uvOffset[0] = 0.f; uvOffset[1] = 0.f;
}

void Material::leerPathTextura(std::istream* file, std::string& out) {
    out.clear();
    std::uint32_t len = 0;
    file->read(reinterpret_cast<char*>(&len), sizeof(len));
    if (file->gcount() != static_cast<std::streamsize>(sizeof(len))) return;
    const std::size_t pathLen = len;
    if (pathLen > kMaxTexturePathLength) {
        // Path demasiado largo: descartar los bytes para no desalinear a los
        // componentes siguientes y dejar el slot vacio.
        file->seekg(static_cast<std::streamoff>(pathLen), std::ios::cur);
        return;
    }
    if (pathLen == 0) return;
    out.assign(pathLen, '\0');
    file->read(&out[0], static_cast<std::streamsize>(pathLen));
    // Escenas nuevas guardan la ruta relativa a la raiz de assets del
    // proyecto; las legacy guardaban la absoluta, que se deja intacta.
    out = EditorConfig::absolutizarRuta(out);
}

void Material::serializeComponent(std::ostream* file) {
    if (!flujoSalidaValido(file)) return;
    const bool necesitaV5 =
        (modoTransparencia_ != ModoTransparencia::Opaco) ||
        (std::fabs(umbralRecorteAlfa_ - 0.5f) > 1e-4f) ||
        !shaderFragmentPath_.empty() || !shaderVertexPath_.empty();
    const char* magic =
        necesitaV5 ? kMaterialMagicV5 : (dobleCara_ ? kMaterialMagicV4 : kMaterialMagicV3);
    file->write(magic, sizeof(kMaterialMagicV3));
    file->write(reinterpret_cast<const char*>(ambient), sizeof(ambient));
    file->write(reinterpret_cast<const char*>(diffuse), sizeof(diffuse));
    file->write(reinterpret_cast<const char*>(specular), sizeof(specular));
    file->write(reinterpret_cast<const char*>(emission), sizeof(emission));
    file->write(reinterpret_cast<const char*>(&shininess), sizeof(float));
    escribirPath(file, EditorConfig::relativizarRuta(diffuseMapPath_));
    escribirPath(file, EditorConfig::relativizarRuta(specularMapPath_));
    escribirPath(file, EditorConfig::relativizarRuta(normalMapPath_));
    escribirPath(file, EditorConfig::relativizarRuta(emissionMapPath_));
    file->write(reinterpret_cast<const char*>(uvScale), sizeof(uvScale));
    file->write(reinterpret_cast<const char*>(uvOffset), sizeof(uvOffset));
    if (dobleCara_ || necesitaV5) {
        const std::uint8_t banderas = dobleCara_ ? 1u : 0u;
        file->write(reinterpret_cast<const char*>(&banderas), sizeof(banderas));
    }
    if (necesitaV5) {
        const std::uint8_t modo = static_cast<std::uint8_t>(modoTransparencia_);
        file->write(reinterpret_cast<const char*>(&modo), sizeof(modo));
        file->write(reinterpret_cast<const char*>(&umbralRecorteAlfa_),
                    sizeof(umbralRecorteAlfa_));
        escribirPath(file, EditorConfig::relativizarRuta(shaderFragmentPath_));
        escribirPath(file, EditorConfig::relativizarRuta(shaderVertexPath_));
    }
}

void Material::deserializeComponent(std::istream* file) {
    if (!flujoEntradaValido(file)) {
        std::cerr << "Error: archivo invalido o no abierto para lectura (Material).\n";
        return;
    }
    char magic[4];
    file->read(magic, sizeof(magic));
    const bool esV5 =
        file->gcount() == static_cast<std::streamsize>(sizeof(magic)) &&
        std::memcmp(magic, kMaterialMagicV5, sizeof(kMaterialMagicV5)) == 0;
    const bool esV4 =
        esV5 || (file->gcount() == static_cast<std::streamsize>(sizeof(magic)) &&
                 std::memcmp(magic, kMaterialMagicV4, sizeof(kMaterialMagicV4)) == 0);
    const bool esV3 =
        esV4 || (file->gcount() == static_cast<std::streamsize>(sizeof(magic)) &&
                 std::memcmp(magic, kMaterialMagicV3, sizeof(kMaterialMagicV3)) == 0);
    const bool esV2 =
        !esV3 && file->gcount() == static_cast<std::streamsize>(sizeof(magic)) &&
        std::memcmp(magic, kMaterialMagicV2, sizeof(kMaterialMagicV2)) == 0;
    const bool esV1 =
        !esV3 && !esV2 && file->gcount() == static_cast<std::streamsize>(sizeof(magic)) &&
        std::memcmp(magic, kMaterialMagicV1, sizeof(kMaterialMagicV1)) == 0;
    if (!esV3 && !esV2 && !esV1) {
        // Formato legacy (escenas viejas, sin texturas): rebobinar los 4
        // bytes leidos y leer los 5 campos como siempre.
        file->seekg(-static_cast<std::streamoff>(sizeof(magic)),
                    std::ios::cur);
    }

    file->read(reinterpret_cast<char*>(ambient), sizeof(ambient));
    file->read(reinterpret_cast<char*>(diffuse), sizeof(diffuse));
    file->read(reinterpret_cast<char*>(specular), sizeof(specular));
    file->read(reinterpret_cast<char*>(emission), sizeof(emission));
    file->read(reinterpret_cast<char*>(&shininess), sizeof(float));

    diffuseMapPath_.clear();
    specularMapPath_.clear();
    normalMapPath_.clear();
    emissionMapPath_.clear();
    uvScale[0] = 1.f; uvScale[1] = 1.f;
    uvOffset[0] = 0.f; uvOffset[1] = 0.f;
    dobleCara_ = false;
    modoTransparencia_ = ModoTransparencia::Opaco;
    umbralRecorteAlfa_ = 0.5f;
    shaderFragmentPath_.clear();
    shaderVertexPath_.clear();

    if (esV3 || esV2) {
        leerPathTextura(file, diffuseMapPath_);
        leerPathTextura(file, specularMapPath_);
        leerPathTextura(file, normalMapPath_);
        leerPathTextura(file, emissionMapPath_);
        if (esV3) {
            file->read(reinterpret_cast<char*>(uvScale), sizeof(uvScale));
            file->read(reinterpret_cast<char*>(uvOffset), sizeof(uvOffset));
            if (uvScale[0] == 0.f) uvScale[0] = 1.f;
            if (uvScale[1] == 0.f) uvScale[1] = 1.f;
        }
        if (esV4) {
            std::uint8_t banderas = 0;
            file->read(reinterpret_cast<char*>(&banderas), sizeof(banderas));
            dobleCara_ = (banderas & 1u) != 0;
        }
        if (esV5) {
            std::uint8_t modo = 0u;
            float umbral = 0.5f;
            file->read(reinterpret_cast<char*>(&modo), sizeof(modo));
            file->read(reinterpret_cast<char*>(&umbral), sizeof(umbral));
            if (*file) {
                setModoTransparencia(modo);
                setUmbralRecorteAlfa(umbral);
            }
            leerPathTextura(file, shaderFragmentPath_);
            leerPathTextura(file, shaderVertexPath_);
        }
    } else if (esV1) {
        // v1: solo difusa al final del payload; el resto de slots vacio.
        leerPathTextura(file, diffuseMapPath_);
    }
    tocar();
}

void Material::setAmbient(float r, float g, float b) {
    ambient[0] = r; ambient[1] = g; ambient[2] = b; ambient[3] = 1.f;
    tocar();
}
void Material::setDiffuse(float r, float g, float b) {
    diffuse[0] = r; diffuse[1] = g; diffuse[2] = b;
    tocar();
}
void Material::setDiffuseRgba(float r, float g, float b, float a) {
    diffuse[0] = r; diffuse[1] = g; diffuse[2] = b;
    setOpacidad(a);
}
void Material::setOpacidad(float a) {
    diffuse[3] = std::isfinite(a) ? std::clamp(a, 0.0f, 1.0f) : 1.0f;
    tocar();
}
void Material::setUmbralRecorteAlfa(float umbral) noexcept {
    umbralRecorteAlfa_ = std::isfinite(umbral) ? std::clamp(umbral, 0.01f, 0.99f) : 0.5f;
    tocar();
}
void Material::setSpecular(float r, float g, float b) {
    specular[0] = r; specular[1] = g; specular[2] = b; specular[3] = 1.f;
    tocar();
}
void Material::setEmission(float r, float g, float b) {
    emission[0] = r; emission[1] = g; emission[2] = b; emission[3] = 1.f;
    tocar();
}
void Material::setShininess(float value) {
    shininess = value;
    tocar();
}
void Material::setUvScale(float u, float v) {
    uvScale[0] = (u != 0.f) ? u : 1.f;
    uvScale[1] = (v != 0.f) ? v : 1.f;
    tocar();
}
void Material::setUvOffset(float u, float v) {
    uvOffset[0] = u;
    uvOffset[1] = v;
    tocar();
}