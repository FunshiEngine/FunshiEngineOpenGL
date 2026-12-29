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
#ifndef ISCRIPTBEHAVIOUR_H
#define ISCRIPTBEHAVIOUR_H
#include "Reflection/BehaviourReflection.h"
#include "ScriptGameObject.h"
#include "EscenaScript.h"
#include "RedScript.h"

#include <cstdint>
#include <cstdlib>
#include <functional>
#include <utility>

class Collider;

// Marca de exportacion de la fabrica FUNSHI_CREAR_COMPORTAMIENTO (H-15).
// En Windows/MSVC una funcion de una .dll NO se exporta sola: sin
// __declspec(dllexport) la .dll compila pero su tabla de exportaciones no
// contiene la fabrica, GetProcAddress devuelve NULL y el motor reporta "El
// .so no exporta 'FUNSHI_CREAR_COMPORTAMIENTO'". En MinGW/Linux/macOS los
// simbolos se exportan por defecto, por eso el bug no se veia ahi.
// Uso en el fuente del script:
//
//   extern "C" FUNSHI_COMPORTAMIENTO_EXPORT IScriptBehaviour*
//   FUNSHI_CREAR_COMPORTAMIENTO(const MotorScript::ApiScriptGameObject* api) {
//       ...
//   }
#if defined(_WIN32) && defined(_MSC_VER)
#define FUNSHI_COMPORTAMIENTO_EXPORT __declspec(dllexport)
#else
#define FUNSHI_COMPORTAMIENTO_EXPORT
#endif

class IScriptBehaviour {
public:
    // Tabla de acceso a GameObject que inyecta el motor al cargar el script.
    // Los scripts la usan como `if (api) api->posicionX(owner)`.
    const MotorScript::ApiScriptGameObject* api = nullptr;

    // Tabla de servicios de escena (audio, busqueda, teclado), inyectada por
    // el motor al cargar. Los scripts C++ la usan como
    // `if (servicios) servicios->reproducirSonido(...)`; Java usa Nativo.*.
    const MotorScript::ScriptServices* servicios = nullptr;

    virtual ~IScriptBehaviour() {}
    virtual void onStart(GameObject* owner) = 0;
    virtual void onUpdate(GameObject* owner, float deltaTime) = 0;
    virtual void onCollisionEnter(GameObject* owner, Collider* propio,
                                  Collider* otro) {
        (void)owner;
        (void)propio;
        (void)otro;
    }
    virtual void onCollisionStay(GameObject* owner, Collider* propio,
                                 Collider* otro) {
        (void)owner;
        (void)propio;
        (void)otro;
    }
    virtual void onCollisionExit(GameObject* owner, Collider* propio,
                                 Collider* otro) {
        (void)owner;
        (void)propio;
        (void)otro;
    }

    // Opcional: recibe la tabla de punteros que implementa el motor en la TU
    // del ejecutable (así el .so del script no enlaza símbolos del motor).
    virtual void conectarApi(const MotorScript::ApiScriptGameObject* tabla) {
        api = tabla;
    }

    // Ciclo opcional invocado al activarse o desactivarse el GameObject en
    // Play (incluyendo cambios en ancestros de la jerarquia).
    virtual void onEnable(GameObject* owner) { (void)owner; }
    virtual void onDisable(GameObject* owner) { (void)owner; }

    // Ciclo opcional invocado al salir de play mode (limpieza del script).
    virtual void onStop(GameObject* owner) { (void)owner; }

    // --- Tareas (servicios v20) ---
    // Las funciones pueden ser lambdas con captura. Todo lo pedido es de
    // este script: se cancela al detenerlo, recargarlo o cambiar de escena.
    //
    //   enSegundoPlano([this] { ruta = buscarCamino(); },   // otro hilo
    //                  [this] { seguir(ruta); });           // hilo principal
    //
    // En el trabajo no se usan `api` ni `servicios` (no hacen nada): se leen
    // los datos antes, se calcula y el resultado se aplica en alTerminar.
    // Devuelven el id de la tarea, o 0 si no se pudo.
    int enSegundoPlano(std::function<void()> trabajo,
                       std::function<void()> alTerminar = {}) {
        if (!servicios || servicios->version < 20 || !trabajo) return 0;
        auto* datos = new ParTareas{std::move(trabajo), std::move(alTerminar)};
        return servicios->tareaEnSegundoPlano(
            &ParTareas::correrPrimera,
            datos->segunda ? &ParTareas::correrSegunda : nullptr,
            &ParTareas::liberar, datos);
    }
    // Corre la funcion en el hilo principal antes del proximo onUpdate. Se
    // puede llamar desde un trabajo en segundo plano.
    int enHiloPrincipal(std::function<void()> funcion) {
        if (!servicios || servicios->version < 20 || !funcion) return 0;
        auto* datos = new ParTareas{std::move(funcion), {}};
        return servicios->tareaEnHiloPrincipal(&ParTareas::correrPrimera,
                                               &ParTareas::liberar, datos);
    }
    // Corre la funcion pasados esos segundos de juego (la pausa no cuenta).
    int despues(float segundos, std::function<void()> funcion) {
        if (!servicios || servicios->version < 20 || !funcion) return 0;
        auto* datos = new ParTareas{std::move(funcion), {}};
        return servicios->tareaDespues(segundos, &ParTareas::correrPrimera,
                                       &ParTareas::liberar, datos);
    }
    bool cancelarTarea(int id) {
        return servicios && servicios->version >= 20 && servicios->tareaCancelar(id);
    }
    // Dentro de un trabajo largo: true si se cancelo, para cortar antes.
    bool tareaCancelada() const {
        return servicios && servicios->version >= 20 && servicios->tareaCancelada();
    }
    bool esHiloPrincipal() const {
        return !servicios || servicios->version < 20 || servicios->esHiloPrincipal();
    }

    // --- Efectos de pantalla (servicios v28) ---
    // Ruta de un fragment del proyecto (.frag o .glsl), intensidad de 0 a 1
    // y segundos para llegar (0 = de una vez). Solo se ven en el juego.
    //
    //   fijarEfectoPantalla("Shaders/lento.frag", 1.0f, 0.2f);  // entra en 0,2 s
    //   fijarEfectoPantalla("Shaders/lento.frag", 0.0f, 0.5f);  // sale en 0,5 s
    bool fijarEfectoPantalla(const char* nombre, float intensidad,
                             float segundos = 0.0f) {
        return servicios && servicios->version >= 28 &&
               servicios->fijarEfectoPantalla(nombre, intensidad, segundos);
    }
    float efectoPantalla(const char* nombre) const {
        return (servicios && servicios->version >= 28)
                   ? servicios->efectoPantalla(nombre)
                   : 0.0f;
    }
    bool fijarParametroEfectoPantalla(const char* nombre, int indice, float valor) {
        return servicios && servicios->version >= 28 &&
               servicios->fijarParametroEfectoPantalla(nombre, indice, valor);
    }
    void quitarEfectosPantalla() {
        if (servicios && servicios->version >= 28) servicios->quitarEfectosPantalla();
    }

    // --- Capas, cuerpos dormidos y calidad (servicios v29) ---
    // Rayo que solo toca las capas de la mascara. La mascara se arma con
    // mascaraDeCapa("Enemigos") | mascaraDeCapa("Paredes").
    bool raycastCapas(float ox, float oy, float oz, float dx, float dy, float dz,
                      float alcance, unsigned int mascaraCapas, float* distancia = nullptr,
                      void** collider = nullptr) {
        return servicios && servicios->version >= 29 &&
               servicios->raycastCapas(ox, oy, oz, dx, dy, dz, alcance, mascaraCapas, distancia,
                                       nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
                                       collider);
    }
    bool raycastIgnorando(float ox, float oy, float oz, float dx, float dy, float dz,
                          float alcance, const GameObject* ignorarObjeto,
                          unsigned int mascaraCapas = 0xFFFFFFFFu,
                          float* distancia = nullptr, void** collider = nullptr) {
        return servicios && servicios->version >= 30 &&
               servicios->raycastIgnorando(ox, oy, oz, dx, dy, dz, alcance, mascaraCapas,
                                           ignorarObjeto, distancia,
                                           nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
                                           collider);
    }
    unsigned int mascaraDeCapa(const char* nombre) const {
        return (servicios && servicios->version >= 29) ? servicios->mascaraDeCapa(nombre) : 0u;
    }
    bool cuerpoDormido(const GameObject* objeto) const {
        return servicios && servicios->version >= 29 && servicios->cuerpoDormido(objeto);
    }
    bool despertarCuerpo(GameObject* objeto) {
        return servicios && servicios->version >= 29 && servicios->despertarCuerpo(objeto);
    }
    // "bajo", "medio", "alto" o "personalizado"; para un menu de opciones.
    const char* calidadPerfil() const {
        return (servicios && servicios->version >= 29) ? servicios->calidadPerfil() : "personalizado";
    }
    bool calidadFijarPerfil(const char* perfil) {
        return servicios && servicios->version >= 29 && servicios->calidadFijarPerfil(perfil);
    }
    // Llama a Metodo(segundos) al empezar cada subpaso fijo de la fisica
    // (evento PasoFijo, 1/hz del proyecto): fuerzas y logica al ritmo de la
    // simulacion. Se libera sola al detener o descargar el script.
    //
    //   void onStart(GameObject*) override { alPasoFijo<MiScript, &MiScript::fisica>(this); }
    //   void fisica(float dt) { ... }
    template <class T, void (T::*Metodo)(float)>
    std::int64_t alPasoFijo(T* propio) {
        if (!servicios || servicios->version < 29 || !propio) return 0;
        MotorScript::FiltroEventoScriptC filtro{};
        filtro.nombreEvento = "PasoFijo";
        return servicios->eventoSuscribir(
            &filtro,
            [](void* datos, const MotorScript::EventoScriptC* evento) {
                const float segundos = (evento && evento->datos)
                                           ? std::strtof(evento->datos, nullptr)
                                           : 0.0f;
                (static_cast<T*>(datos)->*Metodo)(segundos);
            },
            nullptr, propio);
    }

    // --- Red (servicios v21): ver RedScript.h ---
    MotorScript::Red red() const { return MotorScript::Red(servicios); }
    // --- Escenas y datos de la partida (v18 y v22): ver EscenaScript.h ---
    MotorScript::Escenas escenas() const { return MotorScript::Escenas(servicios); }
    MotorScript::Partida partida() const { return MotorScript::Partida(servicios); }

    // --- Helpers v32 (sin limites de arreglo fijo, audio, tiempo y cierre) ---
    void cerrarJuego() const {
        if (servicios && servicios->version >= 32 && servicios->cerrarJuego) {
            servicios->cerrarJuego();
        }
    }
    void fijarEscalaTiempo(float escala) const {
        if (servicios && servicios->version >= 32 && servicios->fijarEscalaTiempo) {
            servicios->fijarEscalaTiempo(escala);
        }
    }
    float escalaTiempo() const {
        return (servicios && servicios->version >= 32 && servicios->escalaTiempo)
                   ? servicios->escalaTiempo()
                   : 1.0f;
    }
    float deltaTimeSinEscala() const {
        return (servicios && servicios->version >= 32 && servicios->deltaTimeSinEscala)
                   ? servicios->deltaTimeSinEscala()
                   : 0.0f;
    }
    std::vector<GameObject*> objetosConEtiqueta(const char* etiqueta) const {
        std::vector<GameObject*> res;
        if (!servicios || servicios->version < 15 || !servicios->objetosPorEtiqueta || !etiqueta) {
            return res;
        }
        const int total = servicios->objetosPorEtiqueta(etiqueta, nullptr, 0);
        if (total <= 0) return res;
        std::vector<void*> crudos(static_cast<std::size_t>(total), nullptr);
        const int escritos = servicios->objetosPorEtiqueta(etiqueta, crudos.data(), total);
        const int n = (escritos < total) ? escritos : total;
        res.reserve(static_cast<std::size_t>(n));
        for (int i = 0; i < n; ++i) {
            if (crudos[static_cast<std::size_t>(i)]) {
                res.push_back(static_cast<GameObject*>(crudos[static_cast<std::size_t>(i)]));
            }
        }
        return res;
    }
    std::vector<GameObject*> objetosConNombre(const char* nombre) const {
        std::vector<GameObject*> res;
        if (!servicios || servicios->version < 15 || !servicios->objetosPorNombre || !nombre) {
            return res;
        }
        const int total = servicios->objetosPorNombre(nombre, nullptr, 0);
        if (total <= 0) return res;
        std::vector<void*> crudos(static_cast<std::size_t>(total), nullptr);
        const int escritos = servicios->objetosPorNombre(nombre, crudos.data(), total);
        const int n = (escritos < total) ? escritos : total;
        res.reserve(static_cast<std::size_t>(n));
        for (int i = 0; i < n; ++i) {
            if (crudos[static_cast<std::size_t>(i)]) {
                res.push_back(static_cast<GameObject*>(crudos[static_cast<std::size_t>(i)]));
            }
        }
        return res;
    }

    // --- Helpers v19 (runtime v45): material dinamico, shader por material y vertices ---
    bool materialFijarOpacidad(GameObject* objeto, float opacidad) const {
        return api && api->version >= 19 && api->materialFijarOpacidad &&
               api->materialFijarOpacidad(objeto, opacidad);
    }
    bool materialFijarModoTransparencia(GameObject* objeto, int modo,
                                        float umbralRecorte = 0.5f) const {
        return api && api->version >= 19 && api->materialFijarModoTransparencia &&
               api->materialFijarModoTransparencia(objeto, modo, umbralRecorte);
    }
    bool materialFijarUvOffset(GameObject* objeto, float u, float v) const {
        return api && api->version >= 19 && api->materialFijarUvOffset &&
               api->materialFijarUvOffset(objeto, u, v);
    }
    bool materialFijarUvScale(GameObject* objeto, float u, float v) const {
        return api && api->version >= 19 && api->materialFijarUvScale &&
               api->materialFijarUvScale(objeto, u, v);
    }
    bool materialFijarShader(GameObject* objeto, const char* rutaFragment,
                             const char* rutaVertex = nullptr) const {
        return api && api->version >= 19 && api->materialFijarShader &&
               api->materialFijarShader(objeto, rutaFragment, rutaVertex);
    }
    int modeloCantidadVertices(const GameObject* objeto) const {
        return (api && api->version >= 19 && api->modeloCantidadVertices)
                   ? api->modeloCantidadVertices(objeto)
                   : 0;
    }
    int modeloLeerVertices(const GameObject* objeto, float* outXyz,
                           int maxVertices) const {
        return (api && api->version >= 19 && api->modeloLeerVertices)
                   ? api->modeloLeerVertices(objeto, outXyz, maxVertices)
                   : 0;
    }
    bool modeloActualizarVertices(GameObject* objeto, const float* xyz,
                                  int cantidadVertices,
                                  bool recalcularNormales = true) const {
        return api && api->version >= 19 && api->modeloActualizarVertices &&
               api->modeloActualizarVertices(objeto, xyz, cantidadVertices,
                                             recalcularNormales);
    }

    // Campos editables (SerializeField). Los scripts que usan las macros
    // REFLECT_* la implementan automaticamente; sin reflexion devuelve vacio.
    virtual std::vector<ReflejoScripts::DefCampo> camposReflejados() const {
        return {};
    }

private:
    struct ParTareas {
        std::function<void()> primera;
        std::function<void()> segunda;
        static void correrPrimera(void* d) { static_cast<ParTareas*>(d)->primera(); }
        static void correrSegunda(void* d) { static_cast<ParTareas*>(d)->segunda(); }
        static void liberar(void* d) { delete static_cast<ParTareas*>(d); }
    };
};
#endif