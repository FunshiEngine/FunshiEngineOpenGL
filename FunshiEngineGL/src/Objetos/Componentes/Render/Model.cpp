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

#include <algorithm>
#include <cmath>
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
    meshDinamica_.reset();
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
constexpr std::uint32_t kModelVersion = 4u;
constexpr std::uint32_t kModelMaxRuta = 4096u;
} // namespace

void Model::serializeComponent(std::ostream* fileNamePathContentObject) {
    if (!flujoSalidaValido(fileNamePathContentObject))
        return;
    const std::string almacenar = EditorConfig::relativizarRuta(filePath);
    const std::uint32_t len = static_cast<std::uint32_t>(almacenar.size());
    const bool conImpostor = (modoImpostor_ != ModoImpostor::Automatico);
    const bool conPrioridad = (prioridadRender_ != 0) || conImpostor;
    const bool conCapa = (capaDibujo_ != 0u) || conPrioridad;
    const std::uint32_t version =
        conImpostor ? kModelVersion : (conPrioridad ? 3u : (conCapa ? 2u : 1u));
    const std::uint8_t capaByte = capaDibujo_;
    const std::int8_t prioByte = prioridadRender_;
    const std::uint8_t impostorByte = static_cast<std::uint8_t>(modoImpostor_);
    const std::uint32_t payloadLen =
        static_cast<std::uint32_t>(sizeof(len)) + len +
        (conCapa ? static_cast<std::uint32_t>(sizeof(capaByte)) : 0u) +
        (conPrioridad ? static_cast<std::uint32_t>(sizeof(prioByte)) : 0u) +
        (conImpostor ? static_cast<std::uint32_t>(sizeof(impostorByte)) : 0u);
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
    if (conImpostor) {
        fileNamePathContentObject->write(reinterpret_cast<const char*>(&impostorByte),
                                         sizeof(impostorByte));
    }
}

void Model::deserializeComponent(std::istream* fileNamePathContentObject) {
    if (!flujoEntradaValido(fileNamePathContentObject))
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
        modoImpostor_ = ModoImpostor::Automatico;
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
        if (version >= 4u &&
            sizeof(len) + len + sizeof(std::uint8_t) + sizeof(std::int8_t) +
                    sizeof(std::uint8_t) <=
                payloadLen) {
            std::uint8_t impostorByte = 0u;
            fileNamePathContentObject->read(reinterpret_cast<char*>(&impostorByte),
                                            sizeof(impostorByte));
            if (*fileNamePathContentObject) setModoImpostor(impostorByte);
        }
        if (posDatos != std::streampos(-1)) {
            fileNamePathContentObject->seekg(
                posDatos + static_cast<std::streamoff>(payloadLen));
        }
        return;
    }

    capaDibujo_ = 0u;
    prioridadRender_ = 0;
    modoImpostor_ = ModoImpostor::Automatico;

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

bool Model::habilitarMallaDinamica() {
    if (meshDinamica_) return true;
    if (!mesh_) return false;
    auto copia = std::make_shared<Mesh>(*mesh_);
    copia->idInstancia = Mesh::generarIdInstancia();
    copia->revisionGeometria = 1u;
    meshDinamica_ = std::move(copia);
    return true;
}

void Model::asignarMallaDinamica(std::shared_ptr<Mesh> malla) {
    if (!malla) {
        meshDinamica_.reset();
        return;
    }
    if (malla->revisionGeometria == 0u) malla->revisionGeometria = 1u;
    meshDinamica_ = std::move(malla);
}

std::size_t Model::cantidadVertices() const noexcept {
    const Mesh* m = getMesh();
    return m ? m->vertices.size() : 0u;
}

std::size_t Model::leerVertices(float* salidaXyz, std::size_t maxVertices,
                                std::size_t* cantidadTotal) const {
    const Mesh* m = getMesh();
    if (!m) {
        if (cantidadTotal) *cantidadTotal = 0u;
        return 0u;
    }
    const std::size_t total = m->vertices.size();
    if (cantidadTotal) *cantidadTotal = total;
    if (!salidaXyz || maxVertices == 0u) return 0u;
    const std::size_t n = std::min(total, maxVertices);
    for (std::size_t i = 0; i < n; ++i) {
        salidaXyz[3u * i + 0u] = m->vertices[i].x;
        salidaXyz[3u * i + 1u] = m->vertices[i].y;
        salidaXyz[3u * i + 2u] = m->vertices[i].z;
    }
    return n;
}

bool Model::actualizarVerticesDinamicos(const float* xyz,
                                        std::size_t cantidadVertices,
                                        bool recalcularNormales) {
    if (!xyz || cantidadVertices == 0u) return false;
    if (!meshDinamica_ && !habilitarMallaDinamica()) return false;
    if (meshDinamica_->vertices.size() != cantidadVertices) return false;
    for (std::size_t i = 0; i < cantidadVertices * 3u; ++i) {
        if (!std::isfinite(xyz[i])) return false;
    }
    for (std::size_t i = 0; i < cantidadVertices; ++i) {
        meshDinamica_->vertices[i].x = xyz[3u * i + 0u];
        meshDinamica_->vertices[i].y = xyz[3u * i + 1u];
        meshDinamica_->vertices[i].z = xyz[3u * i + 2u];
    }
    if (recalcularNormales) {
        meshDinamica_->computeNormals(false);
        if (meshDinamica_->hasUvs() && meshDinamica_->hasNormals()) {
            meshDinamica_->computeTangents();
        }
    }
    ++meshDinamica_->revisionGeometria;
    if (meshDinamica_->revisionGeometria == 0u) meshDinamica_->revisionGeometria = 1u;
    return true;
}

const std::vector<vec3>& Model::getVertices() const {
    // Referencia estable compartida para la colision cuando no hay malla
    // cargada: nunca se devuelve nullptr a los consumidores (MallaCollider).
    static const std::vector<vec3> verticesVacios;
    const Mesh* m = getMesh();
    return m ? m->vertices : verticesVacios;
}

bool Model::getBoundingBox(vec3& outMin, vec3& outMax) const {
    const Mesh* m = getMesh();
    return m && m->computeBounds(outMin, outMax);
}
