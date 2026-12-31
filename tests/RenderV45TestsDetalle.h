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
// Preambulo compartido por las unidades de las pruebas de render-v45-tests:
// el backend falso, la cuenta de comprobaciones y las mallas de prueba.
#ifndef RENDERV45TESTSDETALLE_H
#define RENDERV45TESTSDETALLE_H

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "TempPruebas.h"
#include "../FunshiEngineGL/src/Assets/Mallas/AssetManager.h"
#include "../FunshiEngineGL/src/Assets/Mallas/Mesh.h"
#include "../FunshiEngineGL/src/Assets/Mallas/Primitivas3D.h"
#include "../FunshiEngineGL/src/Behaviour/ScriptGameObject.h"
#include "../FunshiEngineGL/src/Configuracion/ConfigRendimiento.h"
#include "../FunshiEngineGL/src/Configuracion/EditorConfig.h"
#include "../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../FunshiEngineGL/src/Iluminacion/LightSystem.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorTransform.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/Material.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/Materiales.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/Model.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/ResolvedorMateriales.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Sombras/Sombras.h"
#include "../FunshiEngineGL/src/Objetos/GameObject.h"
#include "../FunshiEngineGL/src/Objetos/GameObjectFactory.h"
#include "../FunshiEngineGL/src/Rendering/Backend/IRenderBackend.h"
#include "../FunshiEngineGL/src/Rendering/Estadisticas/EstadisticasCuadro.h"
#include "../FunshiEngineGL/src/Rendering/Mallas/CacheShadersMaterial.h"
#include "../FunshiEngineGL/src/Rendering/Mallas/MeshRenderer.h"
#include "../FunshiEngineGL/src/Rendering/Shaders/GestorShaders.h"
#include "../FunshiEngineGL/src/Rendering/Shaders/ShaderException.h"
#include "../FunshiEngineGL/src/Rendering/Sombras/PasadaSombras.h"

namespace fs = std::filesystem;

using Rendering::Backend::BlendMode;
using Rendering::Backend::DepthFunc;
using Rendering::Backend::Handle;
using Rendering::Backend::Image2D;
using Rendering::Backend::IRenderBackend;
using Rendering::Backend::kInvalidHandle;
using Rendering::Backend::MeshData;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        ++total;                                                               \
        if (!(cond)) {                                                         \
            ++fallos;                                                          \
            std::cout << "  [FALLO] " << msg << " (linea " << __LINE__ << ")"  \
                      << std::endl;                                            \
        }                                                                      \
    } while (0)

namespace RenderV45TestsDetalle {

extern int total;
extern int fallos;
// Cuenta de reservas de memoria (operator new) mientras contarReservasRender
// esta prendido. Se definen en RenderV45Tests4.cpp.
extern bool contarReservasRender;
extern long reservasRender;

class BackendV45Falso : public IRenderBackend {
public:
    bool fallarCompilacion = false;
    bool soportaCopiaProf = true;
    int mallasCreadas = 0;
    int mallasDestruidas = 0;
    int mallasDibujadas = 0;
    // Dibujos instanciados y copias que dibujaron entre todos.
    int dibujosInstanciados = 0;
    int instanciasDibujadas = 0;
    int programasCreados = 0;
    int copiasProfundidad = 0;
    Handle programaActivo = kInvalidHandle;
    Handle programaAlDibujar = kInvalidHandle;
    bool depthMaskActual = true;
    bool depthMaskAlDibujar = true;
    bool blendActual = false;
    bool blendAlDibujar = false;
    float ultimoTimeSubido = -1.0f;
    std::string ultimoVertex;
    std::string ultimoFragment;
    std::unordered_map<std::string, int> locations;
    int locTime = -1;
    // Ultimo entero subido y cantidad de subidas, por location.
    std::unordered_map<int, int> ultimoIntPorLocation;
    std::unordered_map<int, int> subidasIntPorLocation;
    // Objetivos de render creados y enlazados (las vistas previas de camara
    // dibujan cada una en el suyo).
    int objetivosCreados = 0;
    int objetivosEnlazados = 0;

    // Ultimo entero subido al uniform 'nombre' (-1 si nunca se subio).
    int ultimoInt(const char* nombre) const {
        const auto loc = locations.find(nombre);
        if (loc == locations.end()) return -1;
        const auto it = ultimoIntPorLocation.find(loc->second);
        return it == ultimoIntPorLocation.end() ? -1 : it->second;
    }
    // Veces que se subio un entero al uniform 'nombre'.
    int subidasInt(const char* nombre) const {
        const auto loc = locations.find(nombre);
        if (loc == locations.end()) return 0;
        const auto it = subidasIntPorLocation.find(loc->second);
        return it == subidasIntPorLocation.end() ? 0 : it->second;
    }

    bool init() override { return true; }
    bool available() const override { return true; }

    Handle createMesh(const MeshData&) override {
        ++mallasCreadas;
        return static_cast<Handle>(10 + mallasCreadas);
    }
    void destroyMesh(Handle) override { ++mallasDestruidas; }
    void drawMesh(Handle, unsigned int, unsigned int) override {
        ++mallasDibujadas;
        depthMaskAlDibujar = depthMaskActual;
        blendAlDibujar = blendActual;
        programaAlDibujar = programaActivo;
    }
    bool soportaInstanciado() const override { return true; }
    void drawMeshInstanced(Handle, const float*, unsigned int cantidad, unsigned int,
                           unsigned int) override {
        ++mallasDibujadas;
        ++dibujosInstanciados;
        instanciasDibujadas += static_cast<int>(cantidad);
        depthMaskAlDibujar = depthMaskActual;
        blendAlDibujar = blendActual;
        programaAlDibujar = programaActivo;
    }

    Handle createLineBatch(const float*, std::size_t) override { return 1; }
    void destroyLineBatch(Handle) override {}
    void updateLineBatch(Handle, const float*, std::size_t) override {}
    void drawLineBatch(Handle, unsigned int) override {}

    Handle createParticulasBatch(const float*, std::size_t) override { return 1; }
    void destroyParticulasBatch(Handle) override {}
    void updateParticulasBatch(Handle, const float*, std::size_t) override {}
    void drawParticulasBatch(Handle, unsigned int) override {}

    Handle createTexture2D(const Image2D&) override { return 1; }
    void destroyTexture2D(Handle) override {}
    void bindTexture2D(Handle, int) override {}
    void updateTexture2D(Handle, const Image2D&) override {}
    void updateTexture2DRegion(Handle, int, int, const Image2D&) override {}

    Handle createTextureCube(const ImageCube&) override { return 1; }
    void destroyTextureCube(Handle) override {}
    void bindTextureCube(Handle, int) override {}

    Handle createProgram(const char* v, const char* f) override {
        if (fallarCompilacion) {
            throw ShaderCompileException("fragment", "error simulado");
        }
        ++programasCreados;
        ultimoVertex = v ? v : "";
        ultimoFragment = f ? f : "";
        return static_cast<Handle>(100 + programasCreados);
    }
    void destroyProgram(Handle) override {}
    void useProgram(Handle program) override { programaActivo = program; }
    int uniformLocation(Handle, const char* name) override {
        if (!name) return -1;
        std::string s(name);
        auto it = locations.find(s);
        if (it == locations.end()) {
            const int id = 1 + static_cast<int>(locations.size());
            it = locations.emplace(s, id).first;
            if (s == "uTime") locTime = id;
        }
        return it->second;
    }
    void setUniformMat4(int, const glm::mat4&) override {}
    void setUniformMat3(int, const glm::mat3&) override {}
    void setUniformVec3(int, const glm::vec3&) override {}
    void setUniformVec4(int, const float*) override {}
    void setUniformFloat(int location, float v) override {
        if (location == locTime) ultimoTimeSubido = v;
    }
    void setUniformInt(int location, int v) override {
        ultimoIntPorLocation[location] = v;
        ++subidasIntPorLocation[location];
    }

    Handle createRenderTarget(int, int) override {
        ++objetivosCreados;
        return 20;
    }
    void destroyRenderTarget(Handle) override {}
    void bindRenderTarget(Handle) override { ++objetivosEnlazados; }
    void bindDefaultFramebuffer() override {}
    Handle renderTargetColorTexture(Handle t) const override { return t + 100; }
    void* imguiTextureId(Handle) const override { return nullptr; }

    Handle createDepthTarget(int) override { return ++siguienteDepth_; }
    Handle createDepthTargetCubo(int) override { return ++siguienteDepth_; }
    void bindDepthTargetCuboFace(Handle, int) override {}
    void destroyDepthTarget(Handle) override {}
    void bindDepthTarget(Handle) override {}
    Handle depthTargetTexture(Handle target) const override { return target + 1000; }
    bool soportaCopiaProfundidad() const override { return soportaCopiaProf; }
    bool copyDepthTarget(Handle, Handle, int) override {
        if (!soportaCopiaProf) return false;
        ++copiasProfundidad;
        return true;
    }

    void setViewport(int, int, int, int) override {}
    void clearScreen(const float[3]) override {}
    void applyBaseState() override {}
    void setClearColor(const float[3]) override {}
    const char* diagnosticoGPU() const override { return "backend-v45"; }
    void setBlendEnabled(bool enabled) override { blendActual = enabled; }
    void setBlendMode(BlendMode) override {}
    void setDepthTestEnabled(bool) override {}
    void setDepthMask(bool write) override { depthMaskActual = write; }
    void setDepthFunc(DepthFunc) override {}
    void drawFullscreenTriangle() override {}

private:
    Handle siguienteDepth_ = 500;
};

// Triangulo con normales, UV y tangentes ("rev" es su revisionGeometria).
std::shared_ptr<Mesh> crearTrianguloConNormales(float tam = 1.0f,
                                                std::uint64_t rev = 0u);

}  // namespace RenderV45TestsDetalle

using namespace RenderV45TestsDetalle;

// Pruebas repartidas entre las unidades.
void testBanderasTexturaPorDibujo();
void testAvisoLimiteSombrasSoloAlCambiar();
void testSombrasInstanciadasEntreCuadros();
void testVistasPreviasDeCamarasQuePintan();

#endif
