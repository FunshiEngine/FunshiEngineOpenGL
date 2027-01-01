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
#ifndef IRENDERBACKEND_H
#define IRENDERBACKEND_H

#include <cstddef>
#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

#include "CapacidadesGrafico.h"

namespace Rendering {
namespace Backend {

// Handle opaco a un recurso GPU (0 = vacio/null). El engine trabaja a traves
// de la interfaz; el backend concreto (OpenGL3Backend hoy) traduce cada handle
// a su objeto nativo (GLuint, ...). La interfaz no filtra detalles de la API.
using Handle = std::uint64_t;
constexpr Handle kInvalidHandle = 0;

// Geometria CPU a subir a GPU (misma informacion que los parametros posicionales
// de MeshGPU::upload, pero agrupada para la interfaz).
struct MeshData {
    const float* vertices = nullptr;
    std::size_t vertexCount = 0;
    const float* normals = nullptr;
    std::size_t normalCount = 0;
    const float* uvs = nullptr;
    std::size_t uvCount = 0;
    const float* tangents = nullptr;
    std::size_t tangentCount = 0;
    const float* bitangents = nullptr;
    std::size_t bitangentCount = 0;
    const unsigned int* indices = nullptr;
    std::size_t indexCount = 0;
    // Skinning esqueletico opcional: 4 floats por vertice (indices y pesos).
    const float* boneIds = nullptr;
    std::size_t boneIdCount = 0;
    const float* boneWeights = nullptr;
    std::size_t boneWeightCount = 0;
};

// Filtro de muestreo de texturas 2D: Linear suaviza texels (por defecto),
// Nearest conserva bordes nitidos de sprites pixel-art / arcade.
enum class TextureFilter { Linear, Nearest };

// Formato de los pixels de una imagen 2D:
//  - RGBA8: 4 bytes por pixel (color), el caso general.
//  - R8:    1 byte por pixel (mascaras: huecos de un terreno, densidades).
//  - R16:   un uint16_t por pixel, en el orden de bytes de la maquina
//           (alturas de un terreno sin escalones). El shader lo lee en [0, 1].
enum class TextureFormat { RGBA8, R8, R16 };

// Bytes por pixel de un formato.
constexpr int bytesPorPixel(TextureFormat formato) {
    return formato == TextureFormat::RGBA8 ? 4 : (formato == TextureFormat::R16 ? 2 : 1);
}

// Pixels de una imagen CPU (para subir texturas 2D), en el formato indicado
// (RGBA8 si no se dice otro).
struct Image2D {
    int width = 0;
    int height = 0;
    const unsigned char* pixels = nullptr;
    TextureFormat format = TextureFormat::RGBA8;
    // Genera la cadena de mipmaps (muestreo trilinear al minificar). Si el
    // backend no puede generarlos cae a lineal (solo el nivel base).
    bool generateMipmaps = false;
    TextureFilter filter = TextureFilter::Linear;
    bool clampToEdge = false;
};

// Funcion de comparacion de profundidad, en los terminos de la interfaz (no los
// de GL). Solo se exponen las dos que el engine usa: la base del pipeline
// (GL_LESS, la que deja applyBaseState) y la que acepta un fragmento en el
// plano lejano (GL_LEQUAL), que es como se dibuja el fondo del Skybox.
enum class DepthFunc { Less, LessEqual };
constexpr DepthFunc kDepthFuncLess = DepthFunc::Less;
constexpr DepthFunc kDepthFuncLessEqual = DepthFunc::LessEqual;

// Modo de mezcla del lote. "Alfa" es la mezcla normal (el resultado se funde
// con lo que hay debajo); "aditivo" suma el color (fuego, chispas, humo
// caliente). El modo se elige por el consumidor del batch, no por el backend.
enum class BlendMode { Alpha, Additive };
constexpr BlendMode kBlendModeAlpha = BlendMode::Alpha;
constexpr BlendMode kBlendModeAdditive = BlendMode::Additive;

// Contrato de backend grafico. Los recursos se crean/destruyen por handle y
// las operaciones de dibujado son el pipeline moderno completo: no queda
// superficie fixed-function (ni glBegin/glEnd, ni stack de matrices, ni
// GL_LIGHT*). Los consumidores de la capa de entidades nunca ven GL: todo pasa
// por aca (o por sus wrappers RAII).
class IRenderBackend {
public:
    virtual ~IRenderBackend() = default;

    // Carga las funciones de GPU (por puntero, "same fashion as GLFW"). Devuelve
    // false si el pipeline moderno no esta disponible.
    virtual bool init() = 0;
    virtual bool available() const = 0;
    // Libera recursos internos del backend mientras el contexto grafico sigue vivo.
    virtual void shutdown() {}

    // --- Malla GPU (VAO/VBO/EBO o su analogo nativo) -------------------------
    virtual Handle createMesh(const MeshData& data) = 0;
    virtual void destroyMesh(Handle mesh) = 0;
    // Dibuja un rango de la malla: firstIndex es el indice del primer elemento
    // del EBO y indexCount cuantos dibuja. Con firstIndex = 0 y el total de
    // indices, es la malla entera; con un rango, es una region (una sub-malla
    // con material propio).
    virtual void drawMesh(Handle mesh, unsigned int firstIndex,
                           unsigned int indexCount) = 0;
    // Varios rangos de la misma malla (los pedazos visibles de una malla
    // grande): `inicios[i]` y `cantidades[i]` como en drawMesh. Un backend
    // sin dibujo multiple los dibuja de a uno.
    virtual void drawMeshRangos(Handle mesh, const unsigned int* inicios,
                                const unsigned int* cantidades, unsigned int rangos) {
        for (unsigned int i = 0; i < rangos; ++i) drawMesh(mesh, inicios[i], cantidades[i]);
    }

    // --- Instanciado: muchas copias de una malla en una sola llamada ---------
    // `modelos`: `cantidad` matrices mundo de 4x4 (column-major, 16 floats
    // cada una), que el shader de mallas lee como atributos 7-10. Un backend
    // sin soporte devuelve false en soportaInstanciado() y no se usa.
    virtual bool soportaInstanciado() const { return false; }
    // Version real del contexto y caminos opcionales que ofrece. Un backend
    // sin contexto devuelve todo apagado.
    virtual CapacidadesGrafico capacidades() const { return {}; }
    virtual void drawMeshInstanced(Handle /*mesh*/, const float* /*modelos*/,
                                   unsigned int /*cantidad*/, unsigned int /*firstIndex*/,
                                   unsigned int /*indexCount*/) {}

    // --- Batch de lineas (VAO/VBO de la geometria expandida por LineBuilder) --
    // Los vertices vienen en el layout de LineBuilder (12 floats: inicio, fin,
    // lado, avance, rgba) y se dibujan como triangulos con glDrawArrays (la
    // expansion a quads es lo que reemplaza a GL_LINES/glLineWidth). update
    // vuelve a subir el buffer del mismo recurso, que es el caso por frame de la
    // grilla y los marcadores.
    virtual Handle createLineBatch(const float* vertices,
                                   std::size_t vertexCount) = 0;
    virtual void destroyLineBatch(Handle batch) = 0;
    virtual void updateLineBatch(Handle batch, const float* vertices,
                                 std::size_t vertexCount) = 0;
    virtual void drawLineBatch(Handle batch, unsigned int vertexCount) = 0;

    // --- Batch de particulas (VAO/VBO de la geometria expandida por
    // ParticulasBuilder) ---------------------------------------------------
    // Los vertices vienen en el layout de ParticulasBuilder (9 floats:
    // posicion, uv y rgba) y se dibujan como triangulos con glDrawArrays (cada
    // particula es un quad de dos triangulos). Es el mismo patron que el batch
    // de lineas: un unico VBO interleaved que se vuelve a subir cada frame.
    virtual Handle createParticulasBatch(const float* vertices,
                                          std::size_t vertexCount) = 0;
    virtual void destroyParticulasBatch(Handle batch) = 0;
    virtual void updateParticulasBatch(Handle batch, const float* vertices,
                                      std::size_t vertexCount) = 0;
    virtual void drawParticulasBatch(Handle batch, unsigned int vertexCount) = 0;

    // --- Textura 2D ----------------------------------------------------------
    virtual Handle createTexture2D(const Image2D& image) = 0;
    virtual void destroyTexture2D(Handle texture) = 0;
    // Bindeo del sampleo en la unidad indicada (GL_TEXTURE0 + unit).
    virtual void bindTexture2D(Handle texture, int unit) = 0;
    // Reescribe el contenido de una textura 2D ya creada. Si las dimensiones de
    // la imagen coinciden con las de la textura, sube por region
    // (glTexSubImage2D) sin reasignar el almacenamiento; si cambian, el backend
    // reasigna. Pensado para fuentes que entregan un bitmap nuevo por frame
    // (p. ej. la vista web offscreen), evitando crear/destruir la textura cada
    // frame.
    virtual void updateTexture2D(Handle texture, const Image2D& image) = 0;
    // Reescribe solo un rectangulo de una textura 2D ya creada (x, y desde la
    // esquina del primer pixel). image.width/height son el tamano del
    // rectangulo y image.pixels sus pixels, en el formato con que se creo la
    // textura. Es lo que usa un pincel: sube la zona tocada y no la textura
    // entera.
    virtual void updateTexture2DRegion(Handle texture, int x, int y,
                                       const Image2D& image) = 0;

    // --- Arreglo de texturas 2D ----------------------------------------------
    // Varias imagenes del mismo tamano y formato en una sola textura que el
    // shader lee como sampler2DArray. El terreno guarda ahi sus capas de
    // pintura y sus texturas: asi la cantidad de capas no depende de las
    // unidades de textura. Se crea vacio y cada capa se escribe con
    // updateTexture2DArray. Las implementaciones por defecto no hacen nada
    // (un backend sin arreglos devuelve kInvalidHandle).
    struct DescArregloTexturas2D {
        int width = 0;
        int height = 0;
        int layers = 0;
        TextureFormat format = TextureFormat::RGBA8;
        TextureFilter filter = TextureFilter::Linear;
        bool generateMipmaps = false;
        bool clampToEdge = false;
    };
    virtual Handle createTexture2DArray(const DescArregloTexturas2D&) { return kInvalidHandle; }
    virtual void destroyTexture2DArray(Handle) {}
    virtual void bindTexture2DArray(Handle, int /*unit*/) {}
    // Escribe un rectangulo de una capa; image.pixels en el formato del
    // arreglo (el filtro y el clamp de image no se usan).
    virtual void updateTexture2DArray(Handle, int /*capa*/, int /*x*/, int /*y*/,
                                      const Image2D&) {}
    // Rehace la cadena de mipmaps (si el arreglo se creo con mipmaps) despues
    // de escribir las capas.
    virtual void generateMipmaps2DArray(Handle) {}

    // --- Textura Cubemap -----------------------------------------------------
    // 6 imagenes, una por cara (+X, -X, +Y, -Y, +Z, -Z). Todas deben tener
    // las mismas dimensiones y formato RGBA8.
    struct ImageCube {
        int width = 0;
        int height = 0;
        // En orden: +X, -X, +Y, -Y, +Z, -Z
        const unsigned char* faces[6] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
        bool generateMipmaps = false;
    };
    virtual Handle createTextureCube(const ImageCube& image) = 0;
    virtual void destroyTextureCube(Handle texture) = 0;
    virtual void bindTextureCube(Handle texture, int unit) = 0;

    // --- Programa de shaders (pipeline moderno) ------------------------------
    // createProgram puede lanzar (falla de compilacion/limite): la excepcion
    // es especifica del backend (ShaderCompile/Link/Unavailable) pero el
    // contrato no impone un tipo.
    virtual Handle createProgram(const char* vertexSource,
                                 const char* fragmentSource) = 0;
    virtual void destroyProgram(Handle program) = 0;
    virtual void useProgram(Handle program) = 0;
    virtual int uniformLocation(Handle program, const char* name) = 0;
    virtual void setUniformMat4(int location, const glm::mat4& value) = 0;
    // Sube un arreglo contiguo de matrices 4x4 (p. ej. uBones[MAX_BONES] para
    // skinning en GPU). Tiene implementacion por defecto para no romper mocks.
    virtual void setUniformMat4Array(int location, const glm::mat4* values,
                                     int count) {
        if (count > 0 && values) setUniformMat4(location, values[0]);
    }
    virtual void setUniformMat3(int location, const glm::mat3& value) = 0;
    // vec2 (efectos de pantalla). Por defecto no hace nada, para no romper
    // los backends falsos de las pruebas.
    virtual void setUniformVec2(int /*location*/, float /*x*/, float /*y*/) {}
    virtual void setUniformVec3(int location, const glm::vec3& value) = 0;
    virtual void setUniformVec4(int location, const float* value) = 0;
    virtual void setUniformFloat(int location, float value) = 0;
    virtual void setUniformInt(int location, int value) = 0;

    // --- Render target (FBO texturizado para viewports) ----------------------
    virtual Handle createRenderTarget(int width, int height) = 0;
    virtual void destroyRenderTarget(Handle target) = 0;
    virtual void bindRenderTarget(Handle target) = 0;
    virtual void bindDefaultFramebuffer() = 0;
    // Handle de la textura de color del target (para mostrarla como ImTextureID).
    virtual Handle renderTargetColorTexture(Handle target) const = 0;
    // Handle de la textura de profundidad del target, para leerla desde un
    // shader despues de dibujar (el resaltado de la seleccion la compara con la
    // del objeto). Un backend que guarda la profundidad en un buffer que no se
    // puede leer devuelve kInvalidHandle, y quien la pide sigue sin ella.
    virtual Handle renderTargetDepthTexture(Handle /*target*/) const {
        return kInvalidHandle;
    }

    // --- Lectura asincrona del color de un render target ---------------------
    // Empieza a copiar el color (RGBA8, `ancho` x `alto` desde la esquina de
    // abajo a la izquierda, filas de abajo hacia arriba) a memoria sin esperar
    // a la GPU. false si el backend no puede o todas las copias en curso
    // siguen ocupadas (devuelve 0); si no, un numero de copia creciente. Lo
    // usa la oclusion Hi-Z.
    virtual std::uint64_t iniciarLecturaColor(Handle /*target*/, int /*ancho*/, int /*alto*/) {
        return 0;
    }
    // Si alguna copia ya termino, deja la mas nueva en `rgba` (ancho*alto*4)
    // con su numero en `copia` y devuelve true; nunca espera.
    virtual bool tomarLecturaColor(std::vector<std::uint8_t>& /*rgba*/, int& /*ancho*/,
                                   int& /*alto*/, std::uint64_t& /*copia*/) {
        return false;
    }

    // --- Objetivo de profundidad (mapa de sombras) ---------------------------
    // FBO con una textura de profundidad y sin color: el pase de sombras
    // dibuja en el la profundidad de la escena y el shader de mallas la
    // consulta con comparacion (sampler2DShadow, que es lo que permite el
    // filtrado por hardware).
    virtual Handle createDepthTarget(int size) = 0;
    // Como createDepthTarget pero para un cubemap de 6 caras (luz puntual):
    // crea un FBO por cara y una textura de profundidad de cubemap. Las caras
    // van en orden +X, -X, +Y, -Y, +Z, -Z.
    virtual Handle createDepthTargetCubo(int size) = 0;
    // Liga el FBO del cubemap y configura el attachment de profundidad para
    // la cara indicada (0=+X, 1=-X, 2=+Y, 3=-Y, 4=+Z, 5=-Z) antes de dibujar
    // la geometria vista desde esa cara. La textura de cubemap ya se conoce
    // por el FBO.
    virtual void bindDepthTargetCuboFace(Handle fbo, int cara) = 0;
    virtual void destroyDepthTarget(Handle target) = 0;
    // Liga el target como framebuffer de destino y ajusta el viewport a su
    // lado (el mapa de sombras es cuadrado).
    virtual void bindDepthTarget(Handle target) = 0;
    // Handle de la textura de profundidad del target: la que consulta el
    // shader de mallas.
    virtual Handle depthTargetTexture(Handle target) const = 0;
    // Copia el buffer de profundidad entre dos objetivos del mismo tamano y
    // tipo (cara < 0: 2D; cara 0..5: cara del cubemap) y deja ligado `destino`
    // con su viewport listo para dibujar geometria dinamica encima.
    virtual bool soportaCopiaProfundidad() const { return false; }
    virtual bool copyDepthTarget(Handle /*origen*/, Handle /*destino*/,
                                 int /*cara*/ = -1) {
        return false;
    }

    // Handle como descriptor opaco para la GUI (ImGui::Image): en GL vuelve el
    // GLuint como puntero. La GUI nunca ve el valor concreto, solo lo reenvia
    // como ImTextureID.
    virtual void* imguiTextureId(Handle texture) const = 0;

    // --- Estado de la pasada y del framebuffer -------------------------------
    // Viewport del framebuffer actual (glViewport): lo necesitan la pasada
    // principal y las vistas previas (cada una con su propio encuadre).
    virtual void setViewport(int x, int y, int width, int height) = 0;
    // Limpia el framebuffer actual con el fondo dado (color + profundidad).
    virtual void clearScreen(const float color[3]) = 0;
    // Limpia el framebuffer actual con color RGBA explicito (incluyendo alfa
    // transparente para hornear impostores en un RenderTarget).
    virtual void clearScreenRgba(const float color[4]) {
        clearScreen(color);
    }
    // Limpia unicamente el buffer de profundidad (pase de primer plano / viewmodel FPS).
    virtual void clearDepth() {}
    // Estado base de un contexto recien creado: depth test y multisample. Se
    // llama una vez al arrancar, despues de crear el contexto y antes del bucle.
    virtual void applyBaseState() = 0;
    // Olvida el estado que el backend tiene anotado para no repetir llamadas
    // (programa, mezcla, profundidad, texturas por unidad). Se llama despues
    // de codigo que cambia el estado sin pasar por el backend (el dibujo de
    // ImGui): la proxima llamada de cada estado va a la API grafica. Un backend
    // sin estado anotado no hace nada.
    virtual void invalidarEstadoCacheado() {}
    // Color de limpieza del framebuffer. clearScreen(null) limpia con este
    // color sin tocarlo.
    virtual void setClearColor(const float color[3]) = 0;
    // Info del GPU/contexto (renderer, version de GL y GLSL, perfil) como
    // texto para los logs de arranque de la ventana.
    virtual const char* diagnosticoGPU() const = 0;
    // Blend del framebuffer (GL_BLEND). Lo necesitan las lineas con alpha por
    // vertice del pipeline moderno (el difuminado de la grilla se funde con el
    // fondo). No se confunde con el suavizado de lineas: glLineSmooth no existe
    // en un perfil core y el ancho ya no se toma de glLineWidth.
    virtual void setBlendEnabled(bool enabled) = 0;
    // Modo de mezcla con el que se dibuja el lote. El modo se recuerda: al
    // volver a habilitar la mezcla se conserva el ultimo puesto.
    virtual void setBlendMode(BlendMode mode) = 0;

    // --- Estado de profundidad (para el cielo: depth test on + depth mask off)
    virtual void setDepthTestEnabled(bool enabled) = 0;
    virtual void setDepthMask(bool enabled) = 0;
    // Sesgo de profundidad por poligono (glPolygonOffset) para desempatar mallas
    // coplanares o solapadas segun Model::prioridadRender().
    virtual void setPolygonOffset(bool /*enabled*/, float /*factor*/ = 0.0f,
                                  float /*units*/ = 0.0f) {}
    // Funcion de comparacion de profundidad (glDepthFunc). Vive en el backend
    // porque es estado GL puro, igual que el test y la mascara. La necesita la
    // pasada del cubemap del Skybox, que dibuja en el plano lejano (NDC z = 1.0,
    // el mismo valor con el que se limpia el z-buffer): con la comparacion por
    // defecto (GL_LESS) ese empate se descarta y el fondo no se dibuja. Se usan
    // las constantes de abajo para no filtrar valores de GL a la capa de
    // escena.
    virtual void setDepthFunc(DepthFunc func) = 0;

    // --- Dibujo en aristas (vista "Malla" del editor) -------------------------
    // Con el modo prendido los triangulos se dibujan solo con sus aristas
    // (glPolygonMode). OpenGL ES no tiene ese modo: alli supportsWireframe()
    // devuelve false y el setter no hace nada (lo mismo en un backend que no
    // lo implemente).
    virtual bool supportsWireframe() const { return false; }
    virtual void setWireframeEnabled(bool /*enabled*/) {}

    // --- Caras traseras ----------------------------------------------------
    // Descarte de las caras traseras (GL_CULL_FACE con GL_BACK) y sentido del
    // frente: antihorario por defecto, horario para un objeto con escala
    // negativa (invierte el orden de sus vertices en pantalla). El dibujo de
    // mallas los prende por llamada y los apaga al terminar; el resto (sprites,
    // tilemaps, particulas, interfaz, cielo) dibuja con el estado apagado.
    // No hacen nada en un backend que no los implemente.
    virtual void setDescarteCarasTraseras(bool /*activo*/) {}
    virtual void setFrenteHorario(bool /*horario*/) {}

    // --- Lectura de la ventana (capturas) -------------------------------------
    // Lee el framebuffer por defecto (lo que se va a mostrar en la ventana) en
    // RGBA8, con la fila 0 abajo como glReadPixels. Se llama antes del swap. Un
    // backend que no lo implemente devuelve false.
    virtual bool readWindowPixels(int /*width*/, int /*height*/,
                                  std::vector<unsigned char>& /*rgba*/) {
        return false;
    }

    // --- Pasada a pantalla completa (sin atributos) ---------------------------
    // Dibuja un triangulo que cubre el viewport con el programa YA en uso. El
    // vertex shader lo arma con gl_VertexID y no lee atributos, asi que no lleva
    // geometria ni VBO. Va por el backend y no por un glDrawArrays suelto porque
    // en un contexto core todo dibujo necesita un VAO ligado (el VAO 0 no
    // existe): el backend posee ese VAO y lo liga por dentro.
    virtual void drawFullscreenTriangle() = 0;
};

// Backend activo del engine (un solo contexto GL; el singleton se cambia en la
// migracion a Vulkan). El concreto vive en OpenGL3Backend.cpp.
IRenderBackend& activeBackend();
// Con el contexto ya creado: guarda las capacidades del backend activo en las
// estadisticas y las anota en el log de arranque.
void registrarCapacidadesGrafico();

} // namespace Backend
} // namespace Rendering

#endif
