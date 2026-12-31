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
#ifndef OPENGL3BACKEND_H
#define OPENGL3BACKEND_H

#include <cstdint>
#include <unordered_map>
#include <vector>
#include <utility>

#include "CacheEstadoGL.h"
#include "GLFuncs.h"
#include "IRenderBackend.h"

namespace Rendering {
namespace Backend {

// Backend concreto sobre OpenGL 3.3 core (todo lo moderno se carga por puntero
// con GLFuncs). Implementa IRenderBackend: los recursos GL vivos se traducen a los
// GLuint reales. Ya no expone superficie fixed-function: no hay matrices de
// compatibilidad, ni stack de matrices, ni materiales, ni primitivas
// inmediatas. Posee el unico acceso a GLFuncs (funciones modernas) y a los FBO;
// nadie mas del engine llama a OpenGL directamente a traves de la capa de
// entidades.
class OpenGL3Backend : public IRenderBackend {
public:
    bool init() override;
    bool available() const override { return GLFuncs::available(); }
    void shutdown() override;

    // --- Malla GPU ---
    Handle createMesh(const MeshData& data) override;
    void destroyMesh(Handle mesh) override;
    void drawMesh(Handle mesh, unsigned int firstIndex,
                  unsigned int indexCount) override;
    bool soportaInstanciado() const override;
    CapacidadesGrafico capacidades() const override;
    std::uint64_t iniciarLecturaColor(Handle target, int ancho, int alto) override;
    bool tomarLecturaColor(std::vector<std::uint8_t>& rgba, int& ancho, int& alto,
                           std::uint64_t& copia) override;
    void drawMeshRangos(Handle mesh, const unsigned int* inicios, const unsigned int* cantidades,
                        unsigned int rangos) override;
    void drawMeshInstanced(Handle mesh, const float* modelos, unsigned int cantidad,
                           unsigned int firstIndex, unsigned int indexCount) override;

    // --- Batch de lineas ---
    Handle createLineBatch(const float* vertices,
                           std::size_t vertexCount) override;
    void destroyLineBatch(Handle batch) override;
    void updateLineBatch(Handle batch, const float* vertices,
                         std::size_t vertexCount) override;
    void drawLineBatch(Handle batch, unsigned int vertexCount) override;
    Handle createParticulasBatch(const float* vertices,
                                 std::size_t vertexCount) override;
    void destroyParticulasBatch(Handle batch) override;
    void updateParticulasBatch(Handle batch, const float* vertices,
                               std::size_t vertexCount) override;
    void drawParticulasBatch(Handle batch, unsigned int vertexCount) override;

    // --- Textura 2D ---
    Handle createTexture2D(const Image2D& image) override;
    void destroyTexture2D(Handle texture) override;
    void bindTexture2D(Handle texture, int unit) override;
    void updateTexture2D(Handle texture, const Image2D& image) override;
    Handle createTexture2DArray(const DescArregloTexturas2D& desc) override;
    void destroyTexture2DArray(Handle texture) override;
    void bindTexture2DArray(Handle texture, int unit) override;
    void updateTexture2DArray(Handle texture, int capa, int x, int y,
                              const Image2D& image) override;
    void generateMipmaps2DArray(Handle texture) override;
    void updateTexture2DRegion(Handle texture, int x, int y,
                               const Image2D& image) override;

    // --- Textura Cubemap ---
    Handle createTextureCube(const ImageCube& image) override;
    void destroyTextureCube(Handle texture) override;
    void bindTextureCube(Handle texture, int unit) override;

    // --- Programa ---
    Handle createProgram(const char* vertexSource,
                         const char* fragmentSource) override;
    void destroyProgram(Handle program) override;
    void useProgram(Handle program) override;
    int uniformLocation(Handle program, const char* name) override;
    void setUniformMat4(int location, const glm::mat4& value) override;
    void setUniformMat4Array(int location, const glm::mat4* values,
                             int count) override;
    void setUniformMat3(int location, const glm::mat3& value) override;
    void setUniformVec2(int location, float x, float y) override;
    void setUniformVec3(int location, const glm::vec3& value) override;
    void setUniformVec4(int location, const float* value) override;
    void setUniformFloat(int location, float value) override;
    void setUniformInt(int location, int value) override;

    // --- Render target ---
    Handle createRenderTarget(int width, int height) override;
    void destroyRenderTarget(Handle target) override;
    void bindRenderTarget(Handle target) override;
    void bindDefaultFramebuffer() override;
    Handle renderTargetColorTexture(Handle target) const override;
    Handle renderTargetDepthTexture(Handle target) const override;
    void* imguiTextureId(Handle texture) const override;

    // --- Objetivo de profundidad (mapa de sombras) ---
    Handle createDepthTarget(int size) override;
    Handle createDepthTargetCubo(int size) override;
    void bindDepthTargetCuboFace(Handle fbo, int cara) override;
    void destroyDepthTarget(Handle target) override;
    void bindDepthTarget(Handle target) override;
    Handle depthTargetTexture(Handle target) const override;
    bool soportaCopiaProfundidad() const override;
    bool copyDepthTarget(Handle origen, Handle destino, int cara = -1) override;

    // --- Estado de la pasada y del framebuffer ---
    void setViewport(int x, int y, int width, int height) override;
    void clearScreen(const float color[3]) override;
    void clearScreenRgba(const float color[4]) override;
    void clearDepth() override;
    void applyBaseState() override;
    void invalidarEstadoCacheado() override;
    void setClearColor(const float color[3]) override;
    const char* diagnosticoGPU() const override;
    void setBlendEnabled(bool enabled) override;
    void setDescarteCarasTraseras(bool activo) override;
    void setFrenteHorario(bool horario) override;
    void setBlendMode(BlendMode mode) override;

    // --- Estado de profundidad (para el cielo: depth test on + depth mask off)
    void setDepthTestEnabled(bool enabled) override;
    void setDepthMask(bool enabled) override;
    void setPolygonOffset(bool enabled, float factor = 0.0f, float units = 0.0f) override;
    bool supportsWireframe() const override;
    void setWireframeEnabled(bool enabled) override;
    bool readWindowPixels(int width, int height, std::vector<unsigned char>& rgba) override;
    void setDepthFunc(DepthFunc func) override;

    // --- Pasada a pantalla completa (sin atributos) ---
    void drawFullscreenTriangle() override;

private:
    // Estado de GL anotado (programa, mezcla, profundidad, desplazamiento,
    // unidad activa y texturas por unidad): los setters solo llaman a GL si el
    // valor cambia. Se invalida en init(), applyBaseState() e
    // invalidarEstadoCacheado().
    CacheEstadoGL cache_;
    // glBindTexture en la unidad activa (crear, subir y enlazar texturas),
    // pasando por la cache.
    void enlazarEnActiva(CacheEstadoGL::ObjetivoTextura objetivo, unsigned int nombre);
    // glActiveTexture + glBindTexture, pasando por la cache.
    void enlazarEnUnidad(CacheEstadoGL::ObjetivoTextura objetivo, Handle textura, int unidad);
    // glDeleteTextures de una textura: las unidades que la tenian enlazada
    // pasan a desconocidas en la cache.
    void borrarTextura(unsigned int nombre);
    // Estado de caras en cache (-1 = desconocido) para no repetir llamadas GL
    // en cada malla. applyBaseState lo vuelve a fijar.
    int descarteCaras_ = -1;
    int frenteHorario_ = -1;
    // VBO compartido para las matrices de las instancias (se rellena en cada
    // dibujo instanciado).
    unsigned int vboInstancias_ = 0;
    struct GpuMesh { unsigned int vao; unsigned int buffers[8]; };
    // El batch de lineas es un unico VBO interleaved (el layout lo fija
    // LineBuilder): VAO + el VBO, sin EBO porque la expansion a quads no
    // comparte vertices.
    struct GpuLineBatch { unsigned int vao; unsigned int vbo; };
    // El batch de particulas es, igual que el de lineas, un unico VBO
    // interleaved (el layout lo fija ParticulasBuilder): VAO + el VBO, sin EBO
    // porque cada particula es un quad de dos triangulos sin vertices
    // compartidos.
    struct GpuParticulasBatch { unsigned int vao; unsigned int vbo; };
    struct GpuTarget {
        unsigned int fbo;
        unsigned int depthTex;
        unsigned int colorTex;
    };
    // Mapa de sombras: FBO con una textura de profundidad (sin color) y el
    // lado del mapa (es cuadrado).
    struct GpuDepthTarget {
        unsigned int fbo;
        unsigned int depthTex;
        int size;
    };

    // Mapa de sombras de cubemap (luz puntual): un FBO compartido por las 6
    // caras y una textura de profundidad de cubemap. Antes de dibujar cada cara
    // se reconfigura el attachment de profundidad con bindDepthTargetCuboFace.
    struct GpuDepthCuboTarget {
        unsigned int fbo;
        unsigned int depthCuboTex;
        int size;
    };

    bool fboFuncionesCargadas();
    std::unordered_map<Handle, GpuMesh> meshes_;
    std::unordered_map<Handle, GpuLineBatch> lineBatches_;
    std::unordered_map<Handle, GpuParticulasBatch> particulasBatches_;
    std::unordered_map<Handle, GpuTarget> targets_;
    std::unordered_map<Handle, GpuDepthTarget> depthTargets_;
    std::unordered_map<Handle, GpuDepthCuboTarget> depthCuboTargets_;
    // Dimensiones vigentes de cada textura 2D creada: updateTexture2D las
    // consulta para decidir entre glTexSubImage2D (mismo tamano) y reasignar
    // (tamano distinto). Sin este registro no se puede saber el tamano actual
    // sin preguntarselo a GL.
    struct InfoTextura2D {
        int ancho = 0;
        int alto = 0;
        TextureFormat formato = TextureFormat::RGBA8;
    };
    std::unordered_map<Handle, InfoTextura2D> tamanosTextura2D_;
    // Lo mismo para los arreglos de texturas (OpenGL3BackendArreglos.cpp).
    struct InfoArreglo2D {
        int ancho = 0;
        int alto = 0;
        int capas = 0;
        TextureFormat formato = TextureFormat::RGBA8;
        bool mipmaps = false;
    };
    std::unordered_map<Handle, InfoArreglo2D> arreglos2D_;
    bool fboCargadas_ = false;
    // Modo de mezcla vigente: lo recuerda el backend para que al volver a
    // habilitar la mezcla siga siendo el que eligio el consumidor.
    BlendMode modoBlend_ = BlendMode::Alpha;
    // Traduce el modo de mezcla a la funcion de GL que corresponde.
    void aplicarBlend();
    // VAO sin atributos de la pasada a pantalla completa (cielo degradado): se
    // crea en el primer dibujo y se reusa. Vive hasta que termina el proceso,
    // igual que el resto de los recursos GPU del backend (no hay apagado de GL
    // con contexto vivo despues del bucle principal).
    unsigned int vaoPantallaCompleta_ = 0;
    // Copias en curso de iniciarLecturaColor (PBO + fence). Tres alcanzan:
    // la GPU va a lo sumo dos cuadros atras.
    struct LecturaColor {
        unsigned int pbo = 0;
        void* fence = nullptr;
        int ancho = 0;
        int alto = 0;
        std::size_t capacidad = 0;
        std::uint64_t orden = 0;
    };
    LecturaColor lecturas_[3];
    std::uint64_t ordenLecturas_ = 0;
    // Arreglos de drawMeshRangos, reutilizados entre llamadas.
    std::vector<GLsizei> rangosCantidades_;
    std::vector<const void*> rangosDesplazamientos_;
};

} // namespace Backend
} // namespace Rendering

#endif
