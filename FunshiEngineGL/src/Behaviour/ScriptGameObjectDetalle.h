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
// Preambulo compartido por las unidades de ScriptGameObject.cpp (generado al dividirlo).
#ifndef SCRIPTGAMEOBJECTDETALLE_H
#define SCRIPTGAMEOBJECTDETALLE_H

#include "ScriptGameObject.h"
#include <cmath>
#include <initializer_list>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "ScriptAudioHandles.h"
#include "ScriptServiciosTareas.h"
#include "ScriptServiciosEscenas.h"
#include "ScriptServiciosRed.h"
#include "../Objetos/GameObject.h"
#include "../Objetos/GameObjectFactory.h"
#include "../Objetos/ClonadorObjetos.h"
#include "../Objetos/NombreUnico.h"
#include "../Objetos/Componentes/Escena/Transform.h"
#include "../Objetos/Componentes/Escena/CameraComponent.h"
#include "../Objetos/Componentes/RigidBody/RigidBody.h"
#include "../Objetos/Componentes/Colliders/Collider.h"
#include "../Objetos/Componentes/Colliders/CubeCollider.h"
#include "../Objetos/Componentes/Colliders/EsfereCollider.h"
#include "../Audio/AudioEngine.h"
#include "../Configuracion/EditorConfig.h"
#include "../Scenes/Registro/SceneRegistry.h"
#include "../Scenes/Editor/EditorController.h"
#include "../Objetos/Prefab.h"
#include "../Objetos/PrefabLibrary.h"
#include "../Fisicas/PhysicsEngine.h"
#include "../Input/InputScripts.h"
#include "../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../Objetos/Componentes/Interfaz/InterfaceComponent.h"
#include "../Objetos/Componentes/Interfaz/InterfazGrafica.h"
#include "../Objetos/Componentes/Interfaz/CanvasUI.h"
#include "../Scenes/Juego/RecolectorCanvas.h"
#include "../Objetos/Componentes/Efectos/AnimadorEsqueletico.h"
#include "../Objetos/Componentes/Efectos/AnimadorTransform.h"
#include "../Objetos/Componentes/Efectos/EmisorParticulas.h"
#include "../Objetos/Componentes/Juego2D/Animador2D.h"
#include "../Objetos/Componentes/Render/SpriteRenderer.h"
#include "../Objetos/Componentes/Render/Model.h"
#include "../Objetos/Componentes/Render/Material.h"
#include "../Objetos/Componentes/Render/Materiales.h"
#include "../Objetos/Componentes/Terreno/Terreno.h"
#include "../Particulas/SistemaParticulas.h"
#include "../WebUI/EstadoInterfaces.h"
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace MotorScript {

namespace {

const char* nombreDelObjeto(const void* objeto) {
    const GameObject* o = static_cast<const GameObject*>(objeto);
    return o ? o->inputName : "";
}

}  // namespace

namespace ScriptGameObjectDetalle {

// ============================================================================
// Gestion de objetos desde scripts (v4). Toda mutacion estructural es
// DIFERIDA al final del frame (procesarPeticionesObjetos): crear o borrar
// durante el recorrido de actualizacion reconstruiria la vista lineal
// (refreshGameObjectView) e invalidaria el iterador en curso.
// ============================================================================
// Cada pedido guarda el ObjetoHandle de los objetos de la escena a los que
// se refiere y los resuelve al procesarse: si uno se borro entre medias y
// otro objeto ocupo su direccion, el handle ya no lo encuentra.
struct AltaPendiente {
    std::unique_ptr<GameObject> objeto;
    // Padre pedido: un objeto de la escena o una alta anterior de la misma
    // cola (clones y prefabs), que ya esta insertada cuando se procesa esta.
    ObjetoHandle padre{};
};

struct ComponentePendiente {
    GameObject* objeto = nullptr;
    ObjetoHandle handle{};
    std::unique_ptr<Component> componente;
};

struct BajaPendiente {
    GameObject* objeto = nullptr;
    ObjetoHandle handle{};
};

inline ObjetoHandle handleDe(const GameObject* objeto) noexcept {
    return objeto ? objeto->getHandle() : ObjetoHandle{};
}

// El objeto vivo `objeto` coincide con lo que guarda el pedido.
inline bool mismoObjeto(GameObject* guardado, ObjetoHandle handle,
                        const GameObject* objeto) noexcept {
    return guardado == objeto && objeto && handle == objeto->getHandle();
}

}  // namespace ScriptGameObjectDetalle
using namespace ScriptGameObjectDetalle;

}  // namespace MotorScript

// Auxiliares repartidas entre las unidades (enlace externo).

namespace MotorScript {

int serviciosReproducirSonido(const char* ruta, float volumen, bool bucle);
int serviciosReproducirSonidoEn(const char* ruta, float x, float y, float z,
                                float volumen, bool bucle);
int serviciosReproducirSonidoEnConAtenuacion(const char* ruta,
                                             float x, float y, float z,
                                             float volumen, bool bucle,
                                             float distMin, float rolloff,
                                             float distMax);
void serviciosDetenerSonido(int handle);
void serviciosVolumenEfectos(float volumen);
void serviciosFijarVolumenSonido(int handle, float volumen);
void serviciosFijarPosicionSonido(int handle, float x, float y, float z);
void serviciosFijarAtenuacionSonido(int handle, float distMin, float rolloff,
                                    float distMax);
void serviciosCerrarJuego();
int serviciosVentanaAncho();
int serviciosVentanaAlto();
bool serviciosVentanaFijarResolucion(int ancho, int alto);
bool serviciosVentanaPantallaCompleta();
bool serviciosVentanaFijarPantallaCompleta(bool activo);
bool serviciosVentanaVsync();
bool serviciosVentanaFijarVsync(bool activo);
void serviciosFijarEscalaTiempo(float escala);
float serviciosEscalaTiempo();
float serviciosDeltaTimeSinEscala();
int serviciosCantidadObjetosPorEtiqueta(const char* etiqueta);
int serviciosCantidadObjetosPorNombre(const char* nombre);
bool serviciosInterfazNativaEstablecerAlfaGrupo(void* interfaz,
                                                const char* idWidget,
                                                float alfa);
float serviciosInterfazNativaAlfaGrupo(const void* interfaz,
                                       const char* idWidget);
float serviciosInterfazNativaValor(const void* interfaz, const char* idWidget);
bool serviciosInterfazNativaFijarValor(void* interfaz, const char* idWidget,
                                       float valor);
bool serviciosInterfazNativaMarcado(const void* interfaz, const char* idWidget);
bool serviciosInterfazNativaFijarMarcado(void* interfaz, const char* idWidget,
                                         bool marcado);
int serviciosInterfazNativaIndiceSeleccionado(const void* interfaz,
                                              const char* idWidget);
bool serviciosInterfazNativaFijarIndiceSeleccionado(void* interfaz,
                                                    const char* idWidget,
                                                    int indice);
bool serviciosInterfazNativaFijarOpciones(void* interfaz, const char* idWidget,
                                          const char* opcionesSaltoLinea);
bool serviciosInterfazNativaValorCambio(const void* interfaz,
                                        const char* idWidget);
void serviciosPantallaCargaFijarActiva(bool activa);
void serviciosPantallaCargaFijarImagen(const char* rutaImagen);
void serviciosPantallaCargaFijarTexto(const char* texto);
void serviciosPantallaCargaFijarColorFondo(float r, float g, float b, float a);
bool serviciosPantallaCargaVisible();
bool serviciosReproducirMusica(const char* ruta, float volumen, float fundido);
bool serviciosReproducirMusicaBucle(const char* ruta, float volumen,
                                    float fundido, bool bucle);
const char* serviciosMusicaActual();
bool serviciosMusicaSonando();
bool serviciosFijarEfectoPantalla(const char* nombre, float intensidad,
                                  float segundos);
float serviciosEfectoPantalla(const char* nombre);
bool serviciosFijarParametroEfectoPantalla(const char* nombre, int indice,
                                          float valor);
void serviciosQuitarEfectosPantalla();
void serviciosDetenerMusica(float fundido);
void serviciosVolumenMusica(float volumen);
void* serviciosObjetoPorNombre(const char* nombre);
void* serviciosObjetoActivoPorNombre(const char* nombre);
void* serviciosObjetoPorId(int id);
void* serviciosObjetoPorEtiqueta(const char* etiqueta);
bool serviciosTeclaSostiene(const char* tecla);
bool serviciosTeclaPresionada(const char* tecla);
bool serviciosTeclaSoltada(const char* tecla);
float serviciosDeltaMouseX();
float serviciosDeltaMouseY();
void serviciosFijarGravedadGlobal(float x, float y, float z);
float serviciosGravedadGlobalEje(int eje);
void* serviciosCrearObjeto(const char* nombre, void* padre);
bool serviciosDestruirObjeto(void* objeto);
void* serviciosClonarObjeto(const void* original, void* padre);
bool serviciosAgregarColliderEsfera(void* objeto, float radio);
bool serviciosAgregarColliderCubo(void* objeto, float radio);
bool serviciosAgregarColliderCaja(void* objeto, float hx, float hy, float hz);
bool serviciosAgregarRigidBody(void* objeto, float masa);
void* serviciosObjetoDeCollider(const void* collider);
bool serviciosRaycast(float ox, float oy, float oz, float dx, float dy, float dz, float alcance, float* distancia, float* px, float* py, float* pz, float* nx, float* ny, float* nz, void** collider);
// v29 (runtime v35).
bool serviciosRaycastCapas(float ox, float oy, float oz, float dx, float dy, float dz, float alcance, unsigned int mascaraCapas, float* distancia, float* px, float* py, float* pz, float* nx, float* ny, float* nz, void** collider);
// v30 (runtime v38).
bool serviciosRaycastIgnorando(float ox, float oy, float oz, float dx, float dy, float dz, float alcance, unsigned int mascaraCapas, const void* ignorarObjeto, float* distancia, float* px, float* py, float* pz, float* nx, float* ny, float* nz, void** collider);
// v31 (runtime v39).
bool serviciosNavHornear(float minX, float minZ, float maxX, float maxZ, float tamCelda);
int serviciosNavBuscarCamino(float ax, float ay, float az, float bx, float by, float bz, float* outPuntosXYZ, int maxPuntos);
void limpiarNavGridServicios();
unsigned int serviciosMascaraDeCapa(const char* nombre);
bool serviciosCuerpoDormido(const void* objeto);
bool serviciosDespertarCuerpo(void* objeto);
const char* serviciosCalidadPerfil();
bool serviciosCalidadFijarPerfil(const char* perfil);
float serviciosPuntoImpactoX();
float serviciosPuntoImpactoY();
float serviciosPuntoImpactoZ();
float serviciosNormalImpactoX();
float serviciosNormalImpactoY();
float serviciosNormalImpactoZ();
float serviciosDistanciaImpacto();
void* serviciosInstanciarPrefab(const char* nombre, void* padre);
const char** serviciosListarPrefabs();
void* serviciosInterfazDeObjeto(const char* nombreObjeto);
bool serviciosInterfazActiva(const void* interfaz);
void serviciosInterfazEstablecerActiva(void* interfaz, bool activa);
bool serviciosInterfazEstablecerEstado(void* interfaz, const char* jsonEstado);
bool serviciosInterfazEstablecerValor(void* interfaz, const char* clave, const char* valorJson);
const char* serviciosInterfazValor(void* interfaz, const char* rutaJson);
void* serviciosInterfazNativaDeObjeto(const char* nombreObjeto);
bool serviciosInterfazNativaVisible(const void* interfaz);
void serviciosInterfazNativaEstablecerVisible(void* interfaz, bool visible);
bool serviciosInterfazNativaEstablecerTexto(void* interfaz, const char* idWidget, const char* texto);
bool serviciosInterfazNativaEstablecerVisibleWidget(void* interfaz, const char* idWidget, bool visible);
bool serviciosInterfazNativaBotonPulsado(void* interfaz, const char* idWidget);
bool serviciosBotonMouseSostiene(int boton);
bool serviciosBotonMousePresionado(int boton);
bool serviciosBotonMouseSoltado(int boton);
void serviciosFijarCursorBloqueado(bool bloqueado);
bool serviciosCursorBloqueado();
bool serviciosInterfazNativaEstablecerTamanoWidget(void* interfaz, const char* idWidget, float w, float h);
bool serviciosInterfazNativaEstablecerColorWidget(void* interfaz, const char* idWidget, float r, float g, float b, float a);
bool serviciosInterfazNativaEstablecerPosicionWidget(void* interfaz, const char* idWidget, float x, float y);
bool serviciosInterfazNativaBotonSobre(const void* interfaz, const char* idWidget);
bool serviciosInterfazNativaEstablecerTexturaWidget(void* interfaz, const char* idWidget, const char* ruta);
bool serviciosFijarCamaraActiva(void* objetoCamara);
// Red (v14 y v21): ver ScriptServiciosRed.h.
// Tareas (v20) y guardia de hilo: ver ScriptServiciosTareas.h.

// Envuelve una funcion de las tablas de scripts: fuera del hilo principal no
// la llama y devuelve un valor neutro (0, false, nullptr o "").
template <typename R>
inline R valorNeutroScript() { return R(); }
template <>
inline const char* valorNeutroScript<const char*>() { return ""; }
template <>
inline void valorNeutroScript<void>() {}

template <typename Firma, Firma F>
struct GuardiaHiloScript;
template <typename R, typename... A, R (*F)(A...)>
struct GuardiaHiloScript<R (*)(A...), F> {
    static R llamar(A... args) {
        if (!enHiloPrincipalScript(nullptr)) return valorNeutroScript<R>();
        return F(args...);
    }
};
#define SOLO_HILO_PRINCIPAL(f) \
    (&::MotorScript::GuardiaHiloScript<decltype(&(f)), &(f)>::llamar)
int serviciosObjetosPorEtiqueta(const char* etiqueta, void** salida, int maxCantidad);
int serviciosObjetosPorNombre(const char* nombre, void** salida, int maxCantidad);
float serviciosDistanciaEntreObjetos(const void* a, const void* b);
const char* serviciosInterfazNativaListarWidgets(const void* interfaz);
bool serviciosAccionActiva(const char* nombre);
bool serviciosAccionPresionada(const char* nombre);
bool serviciosAccionSoltada(const char* nombre);
float serviciosAccionValor(const char* nombre);
void serviciosAccionEje2D(const char* nombre, float* outX, float* outY);
bool serviciosAccionDefinir(const char* nombre, int tipo);
bool serviciosAccionAgregarBinding(const char* nombre, const char* dispositivo,
                                   const char* codigo, float escala,
                                   int componente);
bool serviciosAccionReemplazarBindings(const char* nombre,
                                       const char* dispositivo,
                                       const char* codigo);
const char* serviciosAccionUltimaTeclaPresionada();
const char* serviciosAccionListarJson();
bool serviciosAccionGuardarPerfil(const char* rutaOpcional);
bool serviciosAccionRestablecer();
void* serviciosInterfazGraficaDeObjeto(const char* nombreObjeto);
bool serviciosInterfazCapaActiva(const void* interfazGrafica, const char* idCapa);
bool serviciosInterfazCapaEstablecerActiva(void* interfazGrafica,
                                           const char* idCapa, bool activa);
bool serviciosInterfazEstadoFijar(void* interfazGrafica, const char* clave,
                                  const char* valorJson);
const char* serviciosInterfazEstadoLeer(const void* interfazGrafica,
                                        const char* clave);
bool serviciosInterfazCapaBotonPulsado(const void* interfazGrafica,
                                       const char* idCapa, const char* idWidget);
bool serviciosInterfazNativaBotonSostiene(const void* interfaz, const char* idWidget);
bool serviciosInterfazCapaBotonSostiene(const void* interfazGrafica,
                                        const char* idCapa, const char* idWidget);
bool serviciosInterfazCapaBotonSobre(const void* interfazGrafica,
                                     const char* idCapa, const char* idWidget);
bool serviciosInterfazNativaAlgunBotonSostenido(const void* interfaz);
bool serviciosInterfazCapaAlgunBotonSostenido(const void* interfazGrafica,
                                              const char* idCapa);

}  // namespace MotorScript

// Estado de la unidad original: una sola instancia (se define en ScriptGameObject.cpp).

namespace MotorScript {

namespace ScriptGameObjectDetalle {

extern AudioEngine* g_audio;
extern SceneRegistry* g_escena;
extern InputScripts* g_input;
extern PhysicsEngine* g_fisica;
extern EditorController* g_editor;
extern EstadoInterfaces* g_interfaces;
extern SistemaParticulas* g_particulas;
extern bool (*g_fijarCamara)(void* contexto, GameObject* camara);
extern void* g_contextoCamara;
extern ScriptAudioHandles g_sonidosScript;
extern std::vector<AltaPendiente> altasPendientes_;
extern std::vector<ComponentePendiente> componentesPendientes_;
extern std::vector<BajaPendiente> bajasPendientes_;

}  // namespace ScriptGameObjectDetalle
using namespace ScriptGameObjectDetalle;

}  // namespace MotorScript

#endif
