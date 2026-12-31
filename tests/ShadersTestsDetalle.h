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
// Preambulo compartido por las unidades de ShadersTests.cpp: el backend falso
// y la macro CHECK.
#ifndef SHADERSTESTSDETALLE_H
#define SHADERSTESTSDETALLE_H

#include <cstddef>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "../FunshiEngineGL/src/Rendering/Backend/IRenderBackend.h"
#include "../FunshiEngineGL/src/Rendering/Shaders/GestorShaders.h"
#include "../FunshiEngineGL/src/Rendering/Shaders/PreprocesadorShaders.h"
#include "../FunshiEngineGL/src/Rendering/Shaders/ShaderException.h"

using Rendering::Backend::BlendMode;
using Rendering::Backend::DepthFunc;
using Rendering::Backend::Handle;
using Rendering::Backend::IRenderBackend;
using Rendering::Backend::Image2D;
using Rendering::Backend::MeshData;
using Rendering::Backend::kInvalidHandle;

// Contadores de las pruebas (definidos en ShadersTests.cpp).
extern int total;
extern int fallos;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        ++total;                                                               \
        if (!(cond)) {                                                         \
            ++fallos;                                                          \
            std::cout << "  [FALLO] " << msg << std::endl;                     \
        }                                                                      \
    } while (0)

// Backend falso: cuenta los programas que se crean y guarda los fuentes que
// le llegan (para comprobar que el include ya viene resuelto).
class BackendFalso : public IRenderBackend {
public:
    int programasCreados = 0;
    int programasDestruidos = 0;
    // Location que devuelve para cualquier uniform (-1: ninguno existe) y
    // cuantas veces se subio un uniform de verdad.
    int locationFalsa = -1;
    int uniformsSubidos = 0;
    // Consultas de location que llegaron al backend y nombres que el
    // programa no tiene (devuelven -1 aunque haya locationFalsa).
    int consultasLocation = 0;
    std::vector<std::string> desconocidos;
    std::map<std::string, int> locations;
    std::string ultimoVertex;
    std::string ultimoFragment;

    bool init() override { return true; }
    bool available() const override { return true; }

    Handle createMesh(const MeshData&) override { return 1; }
    void destroyMesh(Handle) override {}
    void drawMesh(Handle, unsigned int, unsigned int) override {}

    Handle createLineBatch(const float*, std::size_t) override { return 2; }
    void destroyLineBatch(Handle) override {}
    void updateLineBatch(Handle, const float*, std::size_t) override {}
    void drawLineBatch(Handle, unsigned int) override {}

    Handle createParticulasBatch(const float*, std::size_t) override { return 5; }
    void destroyParticulasBatch(Handle) override {}
    void updateParticulasBatch(Handle, const float*, std::size_t) override {}
    void drawParticulasBatch(Handle, unsigned int) override {}

    Handle createTexture2D(const Image2D&) override { return 3; }
    void destroyTexture2D(Handle) override {}
    void bindTexture2D(Handle, int) override {}
    void updateTexture2D(Handle, const Image2D&) override {}
    void updateTexture2DRegion(Handle, int, int, const Image2D&) override {}

    Handle createTextureCube(const IRenderBackend::ImageCube&) override {
        return 4;
    }
    void destroyTextureCube(Handle) override {}
    void bindTextureCube(Handle, int) override {}

    Handle createProgram(const char* vertexSource,
                         const char* fragmentSource) override {
        ++programasCreados;
        ultimoVertex = vertexSource ? vertexSource : "";
        ultimoFragment = fragmentSource ? fragmentSource : "";
        return static_cast<Handle>(100 + programasCreados);
    }
    void destroyProgram(Handle) override { ++programasDestruidos; }
    void useProgram(Handle) override {}
    // Con locationFalsa >= 0, cada nombre recibe su propia location a partir
    // de ese numero (como en GL, donde cada uniform tiene la suya).
    int uniformLocation(Handle, const char* nombre) override {
        ++consultasLocation;
        if (locationFalsa < 0 || !nombre) return -1;
        for (const std::string& d : desconocidos)
            if (d == nombre) return -1;
        auto it = locations.find(nombre);
        if (it == locations.end())
            it = locations.emplace(nombre, locationFalsa + static_cast<int>(locations.size())).first;
        return it->second;
    }
    void setUniformMat4(int, const glm::mat4&) override { ++uniformsSubidos; }
    void setUniformMat3(int, const glm::mat3&) override { ++uniformsSubidos; }
    void setUniformVec3(int, const glm::vec3&) override { ++uniformsSubidos; }
    void setUniformVec4(int, const float*) override { ++uniformsSubidos; }
    void setUniformFloat(int, float) override { ++uniformsSubidos; }
    void setUniformInt(int, int) override { ++uniformsSubidos; }

    Handle createRenderTarget(int, int) override { return 5; }
    void destroyRenderTarget(Handle) override {}
    void bindRenderTarget(Handle) override {}
    void bindDefaultFramebuffer() override {}
    Handle renderTargetColorTexture(Handle) const override { return 6; }
    void* imguiTextureId(Handle) const override { return nullptr; }

    Handle createDepthTarget(int) override { return 7; }
    Handle createDepthTargetCubo(int) override { return 8; }
    void bindDepthTargetCuboFace(Handle, int) override {}
    void destroyDepthTarget(Handle) override {}
    void bindDepthTarget(Handle) override {}
    Handle depthTargetTexture(Handle) const override { return 8; }

    void setViewport(int, int, int, int) override {}
    void clearScreen(const float[3]) override {}
    void applyBaseState() override {}
    void setClearColor(const float[3]) override {}
    const char* diagnosticoGPU() const override { return "backend falso"; }
    void setBlendEnabled(bool) override {}
    void setBlendMode(BlendMode) override {}
    void setDepthTestEnabled(bool) override {}
    void setDepthMask(bool) override {}
    void setDepthFunc(DepthFunc) override {}
    void drawFullscreenTriangle() override {}
};

// Efectos de pantalla (ShadersTestsEfectos.cpp).
void testShadersDeEfectos();
void testEstadoEfectos();
// Efectos de componente (ShadersTestsEfectos2.cpp).
void testZonasEfectos();
void testCadenaEfectosComponente();
void testReflexionUniforms();
void testPlantillaEfecto();

#endif  // SHADERSTESTSDETALLE_H
