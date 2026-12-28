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
#include "Model.h"

#include <cstdint>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <vector>

#include "Configuracion/EditorConfig.h"
#include "../../../Assets/AssetException.h"
#include "../../../Assets/Mallas/AssetManager.h"
#include "../../../Assets/Mallas/AssimpMeshLoader.h"
#include "../../../Assets/Mallas/Mesh.h"
#include "../../../Diagnosticos/RegistroDiagnosticos.h"
#include "../../../ExcepcionesCPP/RuntimeException.h"
#include "../../GameObject.h"
#include "../../../Matematicas/StructVec3.h"

void Model::setPath(string path) {
#if defined(_WIN32)
    strncpy_s(this->filePath, sizeof(this->filePath), path.c_str(), _TRUNCATE);
#elif defined(__linux__)
    strncpy(this->filePath, path.c_str(), sizeof(this->filePath) - 1);
    this->filePath[sizeof(this->filePath) - 1] = '\0';
#endif
    // Cargar la milla inmediatamente al asignar el path, igual que
    // Modelos3D::setObject() hacia antes.
    cargarMalla();
}

void Model::cargarMalla() {
    mesh_.reset();
    if (std::string(filePath).empty()) return;

    try {
        // Con el AssetManager inyectado la malla se comparte: pedir el mismo
        // path en N objetos devuelve el mismo asset (1 parseo de Assimp).
        // Sin manager se usa el loader local como respaldo. Los fallos no
        // matan el editor: queda sin malla y se informa por consola.
        mesh_ = assets_ ? assets_->getMesh(std::string(filePath))
                        : AssimpMeshLoader().load(std::string(filePath));
    } catch (const RuntimeException& e) {
        if (diagnosticos_) {
            registrarExcepcionDiagnostica(
                *diagnosticos_, "Objetos/Model", e,
                NivelDiagnostico::Error, "malla:" + std::string(filePath));
        } else {
            registrarExcepcionDiagnostica(
                "Objetos/Model", e, NivelDiagnostico::Error,
                "malla:" + std::string(filePath));
        }
        std::cerr << "Model: no se pudo cargar malla '" << filePath
                  << "': " << e.what() << '\n';
        mesh_.reset();
    } catch (const std::exception& e) {
        registrarExcepcionDiagnostica("Objetos/Model", e,
                                      NivelDiagnostico::Error,
                                      "malla:" + std::string(filePath));
        std::cerr << "Model: error inesperado al cargar '" << filePath
                  << "': " << e.what() << '\n';
        mesh_.reset();
    }
}

void Model::onLoaded(GameObject& /*owner*/) {
    // Post-carga: intenta cargar la malla del path (si hay uno).
    cargarMalla();
}

namespace {
constexpr std::uint32_t kModelMagic = 0x314C444Du; // "MDL1"
constexpr std::uint32_t kModelVersion = 3u;
constexpr std::uint32_t kModelMaxRuta = 4096u;
} // namespace

void Model::serializeComponent(std::ofstream* fileNamePathContentObject) {
    if (!fileNamePathContentObject || !fileNamePathContentObject->is_open())
        return;
    const std::string almacenar = EditorConfig::relativizarRuta(filePath);
    const std::uint32_t len = static_cast<std::uint32_t>(almacenar.size());
    const bool conPrioridad = (prioridadRender_ != 0);
    const bool conCapa = (capaDibujo_ != 0u) || conPrioridad;
    const std::uint32_t version = conPrioridad ? kModelVersion : (conCapa ? 2u : 1u);
    const std::uint8_t capaByte = capaDibujo_;
    const std::int8_t prioByte = prioridadRender_;
    const std::uint32_t payloadLen =
        static_cast<std::uint32_t>(sizeof(len)) + len +
        (conCapa ? static_cast<std::uint32_t>(sizeof(capaByte)) : 0u) +
        (conPrioridad ? static_cast<std::uint32_t>(sizeof(prioByte)) : 0u);
    fileNamePathContentObject->write(
        reinterpret_cast<const char*>(&kModelMagic), sizeof(kModelMagic));
    fileNamePathContentObject->write(
        reinterpret_cast<const char*>(&version), sizeof(version));
    fileNamePathContentObject->write(
        reinterpret_cast<const char*>(&payloadLen), sizeof(payloadLen));
    fileNamePathContentObject->write(reinterpret_cast<const char*>(&len),
                                     sizeof(len));
    if (len > 0u) {
        fileNamePathContentObject->write(almacenar.c_str(),
                                         static_cast<std::streamsize>(len));
    }
    if (conCapa) {
        fileNamePathContentObject->write(reinterpret_cast<const char*>(&capaByte),
                                         sizeof(capaByte));
    }
    if (conPrioridad) {
        fileNamePathContentObject->write(reinterpret_cast<const char*>(&prioByte),
                                         sizeof(prioByte));
    }
}

void Model::deserializeComponent(std::ifstream* fileNamePathContentObject) {
    if (!fileNamePathContentObject || !fileNamePathContentObject->is_open())
        return;

    const std::streampos inicio = fileNamePathContentObject->tellg();
    std::uint32_t magic = 0u;
    fileNamePathContentObject->read(reinterpret_cast<char*>(&magic),
                                    sizeof(magic));
    if (*fileNamePathContentObject && magic == kModelMagic) {
        std::uint32_t version = 0u;
        std::uint32_t payloadLen = 0u;
        fileNamePathContentObject->read(reinterpret_cast<char*>(&version),
                                        sizeof(version));
        fileNamePathContentObject->read(reinterpret_cast<char*>(&payloadLen),
                                        sizeof(payloadLen));
        if (!*fileNamePathContentObject || version < 1u ||
            payloadLen < sizeof(std::uint32_t)) {
            fileNamePathContentObject->setstate(std::ios::failbit);
            return;
        }
        const std::streampos posDatos = fileNamePathContentObject->tellg();
        std::uint32_t len = 0u;
        fileNamePathContentObject->read(reinterpret_cast<char*>(&len),
                                        sizeof(len));
        if (!*fileNamePathContentObject || len > kModelMaxRuta ||
            sizeof(len) + len > payloadLen) {
            fileNamePathContentObject->setstate(std::ios::failbit);
            return;
        }
        if (len > 0u) {
            std::string ruta(len, '\0');
            fileNamePathContentObject->read(ruta.data(),
                                            static_cast<std::streamsize>(len));
            const std::string abs = EditorConfig::absolutizarRuta(ruta);
            strncpy(filePath, abs.c_str(), sizeof(filePath) - 1);
            filePath[sizeof(filePath) - 1] = '\0';
        } else {
            filePath[0] = '\0';
        }
        capaDibujo_ = 0u;
        prioridadRender_ = 0;
        if (version >= 2u && sizeof(len) + len + sizeof(std::uint8_t) <= payloadLen) {
            std::uint8_t capaByte = 0u;
            fileNamePathContentObject->read(reinterpret_cast<char*>(&capaByte),
                                            sizeof(capaByte));
            if (*fileNamePathContentObject) setCapaDibujo(capaByte);
        }
        if (version >= 3u &&
            sizeof(len) + len + sizeof(std::uint8_t) + sizeof(std::int8_t) <= payloadLen) {
            std::int8_t prioByte = 0;
            fileNamePathContentObject->read(reinterpret_cast<char*>(&prioByte),
                                            sizeof(prioByte));
            if (*fileNamePathContentObject) setPrioridadRender(static_cast<int>(prioByte));
        }
        if (posDatos != std::streampos(-1)) {
            fileNamePathContentObject->seekg(
                posDatos + static_cast<std::streamoff>(payloadLen));
        }
        return;
    }

    capaDibujo_ = 0u;
    prioridadRender_ = 0;

    fileNamePathContentObject->clear();
    fileNamePathContentObject->seekg(inicio);
    size_t len = 0;
    fileNamePathContentObject->read(reinterpret_cast<char*>(&len),
                                    sizeof(size_t));

    if (len > 0) {
        const size_t toRead = std::min(len, sizeof(filePath) - 1);
        fileNamePathContentObject->read(
            filePath, static_cast<std::streamsize>(toRead));
        filePath[toRead] = '\0';
        if (len > toRead) {
            fileNamePathContentObject->seekg(
                static_cast<std::streamoff>(len - toRead), std::ios::cur);
        }

        const std::string abs =
            EditorConfig::absolutizarRuta(std::string(filePath));
        strncpy(filePath, abs.c_str(), sizeof(filePath) - 1);
        filePath[sizeof(filePath) - 1] = '\0';
    } else {
        filePath[0] = '\0';
    }
}

const std::vector<vec3>& Model::getVertices() const {
    // Referencia estable compartida para la colision cuando no hay malla
    // cargada: nunca se devuelve nullptr a los consumidores (MallaCollider).
    static const std::vector<vec3> verticesVacios;
    return mesh_ ? mesh_->vertices : verticesVacios;
}

bool Model::getBoundingBox(vec3& outMin, vec3& outMax) const {
    return mesh_ && mesh_->computeBounds(outMin, outMax);
}
