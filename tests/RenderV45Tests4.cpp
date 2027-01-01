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
// Pruebas headless de render-v45-tests (cuarta unidad): llamadas de estado de
// OpenGL por pasada.
//
// BackendRegistro reproduce, sobre un estado de GL simulado, las llamadas que
// hace OpenGL3Backend en cada metodo de estado (programa, mezcla, prueba y
// mascara de profundidad, desplazamiento de poligonos, unidad activa y
// texturas por unidad, incluidas las que deja una textura creada en medio de
// la pasada). Cuenta esas llamadas y guarda el estado completo en cada dibujo.
// Con eso se fija el estado con que se dibuja cada malla de una escena con
// luces, sombras, texturas, transparencias y prioridades.
//
// Con una CacheEstadoGL el backend de registro filtra las llamadas igual que
// OpenGL3Backend: el estado al dibujar tiene que ser identico y las llamadas,
// menos. CacheEstadoGL tambien se prueba sola (no depende de GL).

#include "RenderV45TestsDetalle.h"

#include <cstdlib>
#include <cstring>
#include <new>

#include "../FunshiEngineGL/src/Assets/Imagenes/Image.h"
#include "../FunshiEngineGL/src/Assets/Imagenes/TextureManager.h"
#include "../FunshiEngineGL/src/Rendering/Backend/CacheEstadoGL.h"

using Rendering::Backend::CacheEstadoGL;

// Reservas de memoria del proceso mientras contarReservasRender esta prendido
// (declaradas en RenderV45TestsDetalle.h).
namespace RenderV45TestsDetalle {
bool contarReservasRender = false;
long reservasRender = 0;
}  // namespace RenderV45TestsDetalle

void* operator new(std::size_t bytes) {
    if (contarReservasRender) ++reservasRender;
    if (void* p = std::malloc(bytes ? bytes : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

namespace {

constexpr int kUnidadesSimuladas = 16;

// Estado de OpenGL que cambian los metodos de estado del backend.
struct EstadoGLSimulado {
    Handle programa = kInvalidHandle;
    bool mezcla = false;
    int funcionMezcla = -1;
    bool pruebaProfundidad = true;
    bool mascaraProfundidad = true;
    bool desplazamiento = false;
    float factor = 0.0f;
    float unidades = 0.0f;
    int unidadActiva = 0;
    Handle textura2D[kUnidadesSimuladas] = {};
    Handle cubo[kUnidadesSimuladas] = {};
    Handle arreglo[kUnidadesSimuladas] = {};

    bool operator==(const EstadoGLSimulado& o) const {
        return programa == o.programa && mezcla == o.mezcla &&
               funcionMezcla == o.funcionMezcla &&
               pruebaProfundidad == o.pruebaProfundidad &&
               mascaraProfundidad == o.mascaraProfundidad &&
               desplazamiento == o.desplazamiento && factor == o.factor &&
               unidades == o.unidades && unidadActiva == o.unidadActiva &&
               std::memcmp(textura2D, o.textura2D, sizeof(textura2D)) == 0 &&
               std::memcmp(cubo, o.cubo, sizeof(cubo)) == 0 &&
               std::memcmp(arreglo, o.arreglo, sizeof(arreglo)) == 0;
    }
};

// Backend de registro: las llamadas que haria OpenGL3Backend, aplicadas al
// estado simulado. Cada llamada a GL cuenta una vez. Con `cache` las llamadas
// pasan por ella como en OpenGL3Backend.
class BackendRegistro : public BackendV45Falso {
public:
    CacheEstadoGL* cache = nullptr;
    EstadoGLSimulado gl;
    std::vector<EstadoGLSimulado> estadosAlDibujar;
    int llamadasPrograma = 0;
    int llamadasMezcla = 0;
    int llamadasProfundidad = 0;
    int llamadasDesplazamiento = 0;
    int llamadasTextura = 0;

    int llamadasEstado() const {
        return llamadasPrograma + llamadasMezcla + llamadasProfundidad +
               llamadasDesplazamiento + llamadasTextura;
    }
    void reiniciarCuentas() {
        llamadasPrograma = llamadasMezcla = llamadasProfundidad = 0;
        llamadasDesplazamiento = llamadasTextura = 0;
        estadosAlDibujar.clear();
    }

    void invalidarEstadoCacheado() override {
        if (cache) cache->invalidar();
    }
    void useProgram(Handle program) override {
        BackendV45Falso::useProgram(program);
        if (cache && !cache->programa(static_cast<std::uint32_t>(program))) return;
        ++llamadasPrograma;
        gl.programa = program;
    }
    void destroyProgram(Handle program) override {
        if (cache) cache->programaBorrado(static_cast<std::uint32_t>(program));
    }
    void setBlendEnabled(bool enabled) override {
        BackendV45Falso::setBlendEnabled(enabled);
        if (!cache || cache->mezcla(enabled)) {
            ++llamadasMezcla;
            gl.mezcla = enabled;
        }
        if (enabled) aplicarFuncionMezcla();
    }
    void setBlendMode(BlendMode mode) override {
        modo_ = mode;
        aplicarFuncionMezcla();
    }
    void setDepthTestEnabled(bool enabled) override {
        if (cache && !cache->pruebaProfundidad(enabled)) return;
        ++llamadasProfundidad;
        gl.pruebaProfundidad = enabled;
    }
    void setDepthMask(bool write) override {
        BackendV45Falso::setDepthMask(write);
        if (cache && !cache->mascaraProfundidad(write)) return;
        ++llamadasProfundidad;
        gl.mascaraProfundidad = write;
    }
    void setPolygonOffset(bool enabled, float factor, float units) override {
        if (!cache || cache->desplazamiento(enabled)) {
            ++llamadasDesplazamiento;
            gl.desplazamiento = enabled;
        }
        if (enabled && (!cache || cache->valoresDesplazamiento(factor, units))) {
            ++llamadasDesplazamiento;
            gl.factor = factor;
            gl.unidades = units;
        }
    }

    Handle createTexture2D(const Image2D&) override {
        const Handle nueva = siguienteTextura_++;
        enlazarEnActiva(kObj2D, gl.textura2D, nueva);
        enlazarEnActiva(kObj2D, gl.textura2D, kInvalidHandle);
        return nueva;
    }
    // GL suelta la textura borrada de cada unidad que la tenia enlazada.
    void destroyTexture2D(Handle texture) override {
        for (int u = 0; u < kUnidadesSimuladas; ++u)
            if (gl.textura2D[u] == texture) gl.textura2D[u] = kInvalidHandle;
        if (cache) cache->texturaBorrada(static_cast<std::uint32_t>(texture));
    }
    void bindTexture2D(Handle texture, int unit) override {
        activar(unit);
        enlazarEnActiva(kObj2D, gl.textura2D, texture);
    }
    void bindTextureCube(Handle texture, int unit) override {
        activar(unit);
        enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Cubo, gl.cubo, texture);
    }
    void bindTexture2DArray(Handle texture, int unit) override {
        activar(unit);
        enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Arreglo2D, gl.arreglo, texture);
    }

    void drawMesh(Handle mesh, unsigned int primero, unsigned int cantidad) override {
        BackendV45Falso::drawMesh(mesh, primero, cantidad);
        estadosAlDibujar.push_back(gl);
    }
    void drawMeshInstanced(Handle mesh, const float* modelos, unsigned int cantidad,
                           unsigned int primero, unsigned int indices) override {
        BackendV45Falso::drawMeshInstanced(mesh, modelos, cantidad, primero, indices);
        estadosAlDibujar.push_back(gl);
    }

private:
    BlendMode modo_ = BlendMode::Alpha;
    Handle siguienteTextura_ = 700;

    void aplicarFuncionMezcla() {
        if (cache && !cache->funcionMezcla(static_cast<int>(modo_))) return;
        ++llamadasMezcla;
        gl.funcionMezcla = static_cast<int>(modo_);
    }
    static constexpr CacheEstadoGL::ObjetivoTextura kObj2D =
        CacheEstadoGL::ObjetivoTextura::Textura2D;
    void activar(int unidad) {
        if (cache && !cache->unidadActiva(unidad)) return;
        ++llamadasTextura;
        gl.unidadActiva = unidad;
    }
    void enlazarEnActiva(CacheEstadoGL::ObjetivoTextura tipo, Handle* objetivo, Handle textura) {
        if (cache && !cache->textura(tipo, static_cast<std::uint32_t>(textura))) return;
        ++llamadasTextura;
        if (gl.unidadActiva >= 0 && gl.unidadActiva < kUnidadesSimuladas)
            objetivo[gl.unidadActiva] = textura;
    }
};

std::shared_ptr<Image> imagenDePrueba() {
    auto img = std::make_shared<Image>();
    img->width = 1;
    img->height = 1;
    img->channels = 4;
    img->pixels = {255, 255, 255, 255};
    return img;
}

// Escena de prueba: objetos con material texturizado, sin textura, translucido,
// con prioridad de render y doble cara; tres luces y dos sombras (un mapa 2D y
// un cubemap).
struct EscenaEstado {
    BackendRegistro backend;
    Rendering::GestorShaders gestor{backend};
    ResolvedorMateriales resolvedor;
    TextureManager texturas;
    MeshRenderer renderer;
    std::shared_ptr<Mesh> malla = crearTrianguloConNormales(1.0f, 0u);
    std::vector<std::unique_ptr<GameObject>> objetos;
    glm::mat4 vista = glm::lookAt(glm::vec3(0, 0, 5), glm::vec3(0), glm::vec3(0, 1, 0));
    glm::mat4 proyeccion = glm::perspective(glm::radians(60.0f), 1.0f, 0.1f, 50.0f);
    LightData luces[3] = {};
    Rendering::ProyectorSombra sombras[2];

    EscenaEstado() {
        texturas.putTexture("Texturas/a.png", imagenDePrueba());
        texturas.putTexture("Texturas/b.png", imagenDePrueba());
        renderer.setBackend(backend);
        renderer.setGestorShaders(&gestor);
        renderer.setResolvedorMateriales(&resolvedor);
        renderer.setTextureManager(&texturas);
        for (int i = 0; i < 3; ++i) {
            luces[i].type = i;
            luces[i].worldPos[0] = static_cast<float>(i);
        }
        sombras[0].textura = 901;
        sombras[0].indiceLuz = 0;
        sombras[1].textura = 902;
        sombras[1].esCubemap = true;
        sombras[1].indiceLuz = 1;

        for (int i = 0; i < 12; ++i) {
            auto obj = GameObjectFactory::createSimpleObject(nullptr);
            auto* mat = new Material();
            switch (i % 6) {
            case 0: mat->setDiffuseMapPath("Texturas/a.png"); break;
            case 1: break;
            case 2:
                mat->setModoTransparencia(IMaterial::ModoTransparencia::Transparente);
                break;
            case 3: mat->setDiffuseMapPath("Texturas/b.png"); break;
            case 4: mat->setDobleCara(true); break;
            case 5: {
                auto modelo = std::make_unique<Model>();
                modelo->setPrioridadRender(2);
                obj->addComponent(std::move(modelo));
                break;
            }
            }
            obj->addComponent(std::unique_ptr<Component>(mat));
            objetos.push_back(std::move(obj));
        }
    }

    // Un cuadro: luces y sombras del cuadro y un dibujo por objeto.
    void cuadro() {
        renderer.setLuces(luces, 3, nullptr);
        renderer.setSombras(sombras, 2);
        const glm::mat4 id(1.0f);
        for (auto& obj : objetos) {
            renderer.intentarRenderMesh(obj.get(), malla.get(), glm::value_ptr(id),
                                        glm::value_ptr(vista), glm::value_ptr(proyeccion),
                                        0.016f, 5.0f);
        }
    }
};

void testEstadoGLPorDibujo() {
    EscenaEstado escena;
    BackendRegistro& backend = escena.backend;

    escena.cuadro();
    CHECK(backend.estadosAlDibujar.size() == 12, "un dibujo por objeto de la escena");
    bool conPrograma = true;
    bool mezclaYMascara = true;
    bool desplazamiento = true;
    bool sombrasEnlazadas = true;
    bool difusaEnlazada = true;
    for (std::size_t i = 0; i < backend.estadosAlDibujar.size(); ++i) {
        const EstadoGLSimulado& e = backend.estadosAlDibujar[i];
        const int tipo = static_cast<int>(i % 6);
        conPrograma = conPrograma && e.programa != kInvalidHandle;
        const bool translucido = tipo == 2;
        // Lejos del fundido de horizonte solo el translucido mezcla y apaga la
        // escritura de profundidad.
        mezclaYMascara = mezclaYMascara && e.mezcla == translucido &&
                         e.mascaraProfundidad == !translucido &&
                         (!e.mezcla || e.funcionMezcla == static_cast<int>(BlendMode::Alpha));
        desplazamiento = desplazamiento && e.desplazamiento == (tipo == 5) &&
                         (tipo != 5 || (e.factor == -2.5f && e.unidades == -5.0f));
        sombrasEnlazadas = sombrasEnlazadas && e.textura2D[4] == 901 && e.cubo[9] == 902;
        if (tipo == 0 || tipo == 3)
            difusaEnlazada = difusaEnlazada && e.textura2D[0] != kInvalidHandle;
    }
    CHECK(conPrograma, "cada dibujo tiene un programa en uso");
    CHECK(mezclaYMascara,
          "solo el dibujo translucido mezcla (alfa) y apaga la escritura de profundidad");
    CHECK(desplazamiento,
          "el desplazamiento de poligonos solo esta activo en el objeto con prioridad");
    CHECK(sombrasEnlazadas, "los mapas de sombra estan en sus unidades en cada dibujo");
    CHECK(difusaEnlazada, "la textura difusa esta en la unidad 0 al dibujar los texturizados");

    // La API suelta deja el estado restablecido al terminar cada dibujo.
    CHECK(backend.gl.programa == kInvalidHandle && !backend.gl.mezcla &&
              backend.gl.mascaraProfundidad && !backend.gl.desplazamiento,
          "al terminar la pasada no queda programa, mezcla ni desplazamiento y la "
          "profundidad se escribe");

    // Los cuadros siguientes dibujan con el mismo estado (las texturas ya estan
    // subidas) y hacen las mismas llamadas.
    const std::vector<EstadoGLSimulado> primero = backend.estadosAlDibujar;
    backend.reiniciarCuentas();
    escena.cuadro();
    const int llamadas = backend.llamadasEstado();
    const std::vector<EstadoGLSimulado> segundo = backend.estadosAlDibujar;
    backend.reiniciarCuentas();
    escena.cuadro();
    CHECK(segundo == backend.estadosAlDibujar,
          "dos cuadros iguales dibujan con el mismo estado de GL");
    CHECK(llamadas == backend.llamadasEstado(),
          "dos cuadros iguales hacen las mismas llamadas de estado");
    CHECK(segundo.size() == primero.size(), "cada cuadro dibuja los mismos objetos");
    std::cout << "  [estado GL] llamadas de estado por cuadro (12 dibujos): " << llamadas
              << " (programa " << backend.llamadasPrograma << ", mezcla "
              << backend.llamadasMezcla << ", profundidad " << backend.llamadasProfundidad
              << ", desplazamiento " << backend.llamadasDesplazamiento << ", texturas "
              << backend.llamadasTextura << ")" << std::endl;
}

// Una textura que se crea en medio de la pasada se enlaza en la unidad activa
// y la deja vacia: el siguiente dibujo vuelve a enlazar lo que necesita.
void testTexturaCreadaEnMedioDeLaPasada() {
    EscenaEstado escena;
    BackendRegistro& backend = escena.backend;
    // El cubemap va primero (unidad 8) y el mapa 2D despues (unidad 5): tras
    // enlazar las sombras la unidad activa es la del mapa 2D.
    std::swap(escena.sombras[0], escena.sombras[1]);
    const glm::mat4 id(1.0f);
    escena.renderer.setLuces(escena.luces, 3, nullptr);
    escena.renderer.setSombras(escena.sombras, 2);
    escena.renderer.intentarRenderMesh(escena.objetos[1].get(), escena.malla.get(),
                                       glm::value_ptr(id), glm::value_ptr(escena.vista),
                                       glm::value_ptr(escena.proyeccion), 0.016f, 5.0f);
    CHECK(backend.gl.unidadActiva == 5 && backend.gl.textura2D[5] == 901,
          "tras enlazar las sombras la unidad activa es la del mapa 2D");
    // El objeto texturizado sube su textura con esa unidad activa: la subida
    // deja vacia la unidad 5.
    backend.reiniciarCuentas();
    escena.renderer.intentarRenderMesh(escena.objetos[0].get(), escena.malla.get(),
                                       glm::value_ptr(id), glm::value_ptr(escena.vista),
                                       glm::value_ptr(escena.proyeccion), 0.016f, 5.0f);
    CHECK(backend.estadosAlDibujar.size() == 1, "dibuja el objeto texturizado");
    const EstadoGLSimulado& e = backend.estadosAlDibujar.front();
    CHECK(e.textura2D[0] != kInvalidHandle && e.textura2D[5] == 901 && e.cubo[8] == 902,
          "despues de crear la textura en medio de la pasada la difusa y las sombras estan "
          "enlazadas al dibujar");
}

// CacheEstadoGL sola: cada estado va a GL la primera vez y cuando cambia;
// invalidar() y borrar el programa anotado lo vuelven desconocido.
void testCacheEstadoGLSinGL() {
    CacheEstadoGL cache;
    CHECK(cache.programa(5) && !cache.programa(5) && cache.programa(6),
          "el programa va a GL la primera vez y al cambiar, no si se repite");
    CHECK(cache.programa(0) && !cache.programa(0), "soltar el programa tambien se anota");
    CHECK(cache.mezcla(false) && !cache.mezcla(false) && cache.mezcla(true),
          "la mezcla va a GL la primera vez aunque se apague");
    CHECK(cache.funcionMezcla(0) && !cache.funcionMezcla(0) && cache.funcionMezcla(1),
          "la funcion de mezcla solo cambia con el modo");
    CHECK(cache.pruebaProfundidad(true) && !cache.pruebaProfundidad(true) &&
              cache.pruebaProfundidad(false),
          "la prueba de profundidad se anota");
    CHECK(cache.mascaraProfundidad(true) && !cache.mascaraProfundidad(true) &&
              cache.mascaraProfundidad(false) && !cache.mascaraProfundidad(false),
          "la mascara de profundidad se anota");
    CHECK(cache.desplazamiento(true) && !cache.desplazamiento(true) &&
              cache.desplazamiento(false),
          "el desplazamiento de poligonos se anota");
    CHECK(cache.valoresDesplazamiento(-1.25f, -2.5f) &&
              !cache.valoresDesplazamiento(-1.25f, -2.5f) &&
              cache.valoresDesplazamiento(-1.25f, -5.0f),
          "los valores del desplazamiento van a GL solo si cambian");

    cache.invalidar();
    CHECK(cache.programa(0) && cache.mezcla(true) && cache.funcionMezcla(1) &&
              cache.pruebaProfundidad(false) && cache.mascaraProfundidad(false) &&
              cache.desplazamiento(false) && cache.valoresDesplazamiento(-1.25f, -5.0f),
          "despues de invalidar todo estado vuelve a ir a GL aunque no cambie");

    CHECK(cache.programa(7), "usa el programa 7");
    cache.programaBorrado(8);
    CHECK(!cache.programa(7), "borrar otro programa no cambia el anotado");
    cache.programaBorrado(7);
    CHECK(cache.programa(7),
          "borrar el programa en uso lo vuelve desconocido (GL puede reutilizar el nombre)");

    // Texturas por (unidad, objetivo) en la unidad activa.
    using Obj = CacheEstadoGL::ObjetivoTextura;
    cache.invalidar();
    CHECK(cache.textura(Obj::Textura2D, 3) && cache.textura(Obj::Textura2D, 3),
          "con la unidad activa desconocida cada enlace va a GL");
    CHECK(cache.unidadActiva(4) && !cache.unidadActiva(4), "la unidad activa se anota");
    CHECK(cache.textura(Obj::Textura2D, 10) && !cache.textura(Obj::Textura2D, 10),
          "la textura de la unidad activa se anota");
    CHECK(cache.textura(Obj::Cubo, 10) && !cache.textura(Obj::Cubo, 10) &&
              !cache.textura(Obj::Textura2D, 10),
          "cada objetivo de la unidad se anota por separado");
    CHECK(cache.unidadActiva(5) && cache.textura(Obj::Textura2D, 10) &&
              !cache.textura(Obj::Textura2D, 10),
          "cada unidad se anota por separado");
    // Crear o subir una textura enlaza en la unidad activa y la deja en 0.
    CHECK(cache.textura(Obj::Textura2D, 77) && cache.textura(Obj::Textura2D, 0),
          "crear una textura en la unidad activa cambia lo anotado en esa unidad");
    CHECK(cache.textura(Obj::Textura2D, 10),
          "despues de crear una textura se vuelve a enlazar la que habia");
    CHECK(cache.unidadActiva(4) && !cache.textura(Obj::Textura2D, 10),
          "la textura de otra unidad sigue anotada");
    cache.texturaBorrada(10);
    CHECK(cache.textura(Obj::Textura2D, 10) && cache.textura(Obj::Cubo, 10) &&
              cache.unidadActiva(5) && cache.textura(Obj::Textura2D, 10),
          "borrar una textura vuelve desconocidas las unidades que la tenian");
    CHECK(cache.unidadActiva(CacheEstadoGL::kUnidades) && cache.textura(Obj::Textura2D, 4) &&
              cache.textura(Obj::Textura2D, 4),
          "una unidad mayor que las anotadas va siempre a GL");
    cache.invalidar();
    CHECK(cache.unidadActiva(5) && cache.textura(Obj::Textura2D, 10),
          "invalidar olvida la unidad activa y las texturas");
}

// "ImGui" entre cuadros: cambia el estado de GL por su cuenta y despues el
// backend invalida lo anotado, como en el bucle principal.
void imguiEntreCuadros(BackendRegistro& backend) {
    backend.gl.programa = 999;
    backend.gl.mezcla = true;
    backend.gl.funcionMezcla = 7;
    backend.gl.mascaraProfundidad = false;
    backend.gl.desplazamiento = true;
    backend.gl.unidadActiva = 0;
    backend.gl.textura2D[0] = 555;
    backend.gl.textura2D[4] = 555;
    backend.gl.cubo[9] = 556;
    backend.invalidarEstadoCacheado();
}

// Con la cache el estado al dibujar es identico en cada dibujo de cada cuadro
// y las llamadas de estado bajan.
void testCacheMismoEstadoMenosLlamadas() {
    EscenaEstado sinCache;
    EscenaEstado conCache;
    CacheEstadoGL cache;
    conCache.backend.cache = &cache;

    bool mismos = true;
    int llamadasSin = 0;
    int llamadasCon = 0;
    for (int cuadro = 0; cuadro < 3; ++cuadro) {
        for (EscenaEstado* e : {&sinCache, &conCache}) {
            e->backend.reiniciarCuentas();
            e->cuadro();
            imguiEntreCuadros(e->backend);
        }
        mismos = mismos && !sinCache.backend.estadosAlDibujar.empty() &&
                 sinCache.backend.estadosAlDibujar == conCache.backend.estadosAlDibujar;
        llamadasSin = sinCache.backend.llamadasEstado();
        llamadasCon = conCache.backend.llamadasEstado();
    }
    CHECK(mismos, "con la cache cada dibujo se hace con el mismo estado de GL");
    CHECK(llamadasCon < llamadasSin, "con la cache hay menos llamadas de estado por cuadro");
    const BackendRegistro& b = conCache.backend;
    std::cout << "  [estado GL] llamadas de estado por cuadro (12 dibujos): " << llamadasSin
              << " -> " << llamadasCon << " (programa " << b.llamadasPrograma << ", mezcla "
              << b.llamadasMezcla << ", profundidad " << b.llamadasProfundidad
              << ", desplazamiento " << b.llamadasDesplazamiento << ", texturas "
              << b.llamadasTextura << ")" << std::endl;
}

// Luces y sombras llegan a los uniforms de cada slot del programa de mallas.
void testUniformsLucesYSombras() {
    EscenaEstado escena;
    escena.cuadro();
    const BackendRegistro& b = escena.backend;
    CHECK(b.ultimoInt("uLightCount") == 3 && b.ultimoInt("uLightTypes[0]") == 0 &&
              b.ultimoInt("uLightTypes[1]") == 1 && b.ultimoInt("uLightTypes[2]") == 2,
          "cada luz sube su tipo a su slot");
    CHECK(b.ultimoInt("uShadowCount") == 2 && b.ultimoInt("uShadowEsCubo[0]") == 0 &&
              b.ultimoInt("uShadowEsCubo[1]") == 1 &&
              b.ultimoInt("uShadowLightIndex[0]") == 0 &&
              b.ultimoInt("uShadowLightIndex[1]") == 1,
          "cada sombra sube su tipo y su luz a su slot");
    CHECK(b.ultimoInt("uShadowMap0") == 4 && b.ultimoInt("uShadowMap3") == 7 &&
              b.ultimoInt("uShadowCube0") == 8 && b.ultimoInt("uShadowCube3") == 11,
          "los samplers de sombra apuntan a sus unidades");

    // Reservas de memoria de un cuadro ya en regimen (informativo).
    escena.cuadro();
    reservasRender = 0;
    contarReservasRender = true;
    escena.cuadro();
    contarReservasRender = false;
    std::cout << "  [uniforms] reservas de memoria en un cuadro (12 dibujos, 3 luces, 2 "
                 "sombras): "
              << reservasRender << std::endl;
}

}  // namespace

void pruebasEstadoGL() {
    testEstadoGLPorDibujo();
    testTexturaCreadaEnMedioDeLaPasada();
    testCacheEstadoGLSinGL();
    testCacheMismoEstadoMenosLlamadas();
    testUniformsLucesYSombras();
}
