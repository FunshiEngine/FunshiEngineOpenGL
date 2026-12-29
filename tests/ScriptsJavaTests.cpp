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
#include "ScriptsJavaTestsDetalle.h"

namespace ScriptsJavaTestsDetalle {

int total = 0;
int fallos = 0;

}  // namespace ScriptsJavaTestsDetalle
using namespace ScriptsJavaTestsDetalle;

namespace MotorScript {

namespace ScriptsJavaTestsDetalle {

float posicion[3] = {1.0f, 2.0f, 3.0f};
float escala[3] = {1.5f, 2.5f, 3.5f};
float rotacion[4] = {0.25f, 0.0f, 1.0f, 0.0f};
int handleSonidoDetenido = -1;
std::string textoImpreso;
float masaCuerpo = 2.0f;
float escalaGrav = 1.0f;
float friccionCuerpo = 0.5f;
bool freezeP[3] = {false, false, false};
bool freezeR[3] = {false, false, false};
float gravMundo[3] = {0.0f, -1.0f, 0.0f};
float fundidoSalida = -1.0f;
float volumenBus = -1.0f;

}  // namespace ScriptsJavaTestsDetalle
using namespace ScriptsJavaTestsDetalle;

}  // namespace MotorScript

namespace MotorScript {

namespace {

bool usaGrav = true;

void* objetoCreado = reinterpret_cast<void*>(static_cast<intptr_t>(0x4000));

void* objetoClonado = reinterpret_cast<void*>(static_cast<intptr_t>(0x5000));

bool musicaReproducida = false;
bool cursorLockStub = false;
bool objetoActivoStub = true;
void* objetoLlevadoStub = nullptr;
bool objetoPersistenteStub = false;

}  // namespace

const ApiScriptGameObject* tablaApi() {
    static const ApiScriptGameObject tabla = {
        [](const void* objeto) {
            return objeto ==
                           reinterpret_cast<void*>(
                               static_cast<intptr_t>(0x1234))
                       ? "meta"
                       : "stub";
        },
        [](const void*) { return posicion[0]; },
        [](const void*) { return posicion[1]; },
        [](const void*) { return posicion[2]; },
        [](void*, float x, float y, float z) {
            posicion[0] = x;
            posicion[1] = y;
            posicion[2] = z;
        },
        [](void*, float x, float y, float z) {
            escala[0] = x;
            escala[1] = y;
            escala[2] = z;
        },
        [](void*, float a, float x, float y, float z) {
            rotacion[0] = a;
            rotacion[1] = x;
            rotacion[2] = y;
            rotacion[3] = z;
        },
        [](const char* texto) { textoImpreso = texto ? texto : ""; },
        [](const void*) { return rotacion[0]; },
        [](const void*) { return rotacion[1]; },
        [](const void*) { return rotacion[2]; },
        [](const void*) { return rotacion[3]; },
        [](const void*) { return escala[0]; },
        [](const void*) { return escala[1]; },
        [](const void*) { return escala[2]; },
        [](void*, float, float) { return true; },
        [](void*, float) { return true; },
        [](const void* objeto) {
            return objeto ==
                           reinterpret_cast<void*>(
                               static_cast<intptr_t>(0x1234))
                       ? "suelo"
                       : "jugador";
        },
        [](const void* objeto, const char* tag) {
            return objeto ==
                       reinterpret_cast<void*>(
                           static_cast<intptr_t>(0x1234)) &&
                   tag && std::string(tag) == "suelo";
        },
        [](const void* collider) {
            return collider ==
                            reinterpret_cast<void*>(
                                static_cast<intptr_t>(0xBEEF))
                        ? reinterpret_cast<void*>(
                              static_cast<intptr_t>(0x1234))
                        : nullptr;
        },
        [](const void*) { return masaCuerpo; },
        [](void*, float m) {
            masaCuerpo = m;
            return true;
        },
        [](const void*) { return usaGrav; },
        [](void*, bool u) {
            usaGrav = u;
            return true;
        },
        [](const void*) { return escalaGrav; },
        [](void*, float e) {
            escalaGrav = e;
            return true;
        },
        [](const void*) { return friccionCuerpo; },
        [](void*, float f) {
            friccionCuerpo = f;
            return true;
        },
        [](const void*, int eje) {
            return eje >= 0 && eje < 3 && freezeP[eje];
        },
        [](void*, bool x, bool y, bool z) {
            freezeP[0] = x;
            freezeP[1] = y;
            freezeP[2] = z;
            return true;
        },
        [](const void*, int eje) {
            return eje >= 0 && eje < 3 && freezeR[eje];
        },
        [](void*, bool x, bool y, bool z) {
            freezeR[0] = x;
            freezeR[1] = y;
            freezeR[2] = z;
            return true;
        },
        // --- v6 (runtime v14) ---
        [](const void*) { return true; },  // emisorActivo
        [](void*, bool) { return true; },  // emisorEstablecerActivo
        [](void*, int) { return true; },  // emisorFijarTasa
        [](void*, int cantidad) { return cantidad > 0; },  // emisorEmitirRafaga
        [](void*, int, int, float fps, bool) { return fps > 0.0f; },  // animador2DFijarRango
        [](void*, bool) { return true; },  // animador2DReproducir
        [](void*) { return true; },  // animador2DReiniciar
        [](void*, float, float, float, float) { return true; },  // spriteFijarTinte
        [](void*, bool) { return true; },  // spriteFijarFlipX
        [](const void*) { return objetoActivoStub; },  // estaActivo
        [](void*, bool activo) { objetoActivoStub = activo; },  // fijarActivo
        [](void*, float, float, float) { return true; },  // materialFijarDifuso
        [](void*, float, float, float) { return true; },  // materialFijarEmision
        // --- v7 (runtime v15) ---
        [](void*, const char* ruta) { return ruta && std::string(ruta) == "Animaciones/idle.anim.json"; },
        [](void*) { return true; },  // animadorReproducir
        [](void*) { return true; },  // animadorPausar
        [](void*) { return true; },  // animadorReiniciar
        // --- v8 (runtime v16) ---
        [](void*, const char* clip, float, bool) {
            return clip && std::string(clip) == "Correr";
        },
        [](void*, float vel) { return vel >= 0.0f; },
        [](void*) { return true; },
        [](void*) { return true; },
        // --- v9 (runtime v17) ---
        [](void*, float) { return true; },
        [](const void*) { return 60.0f; },
        // --- v10 (runtime v18) ---
        [](void*, const char*, float, float, float) { return true; },
        [](void*, const char*, float, float, float) { return true; },
        // --- v11 (runtime v20) ---
        [](const void*, float, float) { return 12.5f; },
        [](const void*, float, float, float* nx, float* ny, float* nz) {
            if (nx) *nx = 0.0f;
            if (ny) *ny = 1.0f;
            if (nz) *nz = 0.0f;
            return true;
        },
        [](const void*, float, float) { return false; },
        [](const void*, float, float) { return 2; },
        [](void*, const char* ruta) { return ruta && ruta[0] != '\0'; },
        // --- v12 (runtime v23) ---
        [](void*, const char*, bool) { return true; },
        [](void*, const char*, int) { return true; },
        [](void*, const char*, float) { return true; },
        [](void*, const char*) { return true; },
        [](const void*) { return "Idle"; },
        // --- v13 (runtime v36) ---
        [](void*, float, float, float) {},
        [](void*, float, float, float, float) {},
        [](void*, float) { return true; },
        [](const void*) { return 0.1f; },
        // --- v14 (runtime v37) ---
        [](void*, int) { return true; },
        [](const void*) { return 0; },
        [](void*, float) { return true; },
        [](const void*) { return 0.005f; },
        [](void*, float) { return true; },
        [](const void*) { return 60.0f; },
        // --- v15 (runtime v38) ---
        [](void*, const char*) {},
        [](void*, bool) { return true; },
        [](const void*) { return true; },
        // --- v16 (runtime v39) ---
        [](const void*) { return posicion[0]; },
        [](const void*) { return posicion[1]; },
        [](const void*) { return posicion[2]; },
        [](const void*, float* x, float* y, float* z) {
            if (x) *x = 0.0f; if (y) *y = 0.0f; if (z) *z = -1.0f;
        },
        [](void*, float, float, float) { return true; },
        [](void*, const char*) { return true; },
        [](const void*, const char*, float* x, float* y, float* z) {
            if (x) *x = 0.0f; if (y) *y = 0.0f; if (z) *z = 0.0f;
            return true;
        },
        // --- v17 (runtime v40) ---
        [](const void*, float* mnx, float* mny, float* mnz, float* mxx, float* mxy, float* mxz) {
            if (mnx) *mnx = -0.5f; if (mny) *mny = 0.0f; if (mnz) *mnz = -0.5f;
            if (mxx) *mxx =  0.5f; if (mxy) *mxy = 1.0f; if (mxz) *mxz =  0.5f;
            return true;
        },
        [](void*, float, float, float) { return true; },
        [](void*, float, float, float, float, float, float) { return true; },
        [](void*, float, float, float) { return true; },
        [](void*, float, float, float) { return true; },
        [](const void*, float* x, float* y, float* z) {
            if (x) *x = 0.0f; if (y) *y = 0.0f; if (z) *z = 0.0f;
            return true;
        },
        [](void*, float, float, float) { return true; },
        [](const void*, float* x, float* y, float* z) {
            if (x) *x = 0.0f; if (y) *y = 0.0f; if (z) *z = 0.0f;
            return true;
        },
        // --- v18 (runtime v41) ---
        [](const void*, const char*, float*, float*) { return false; },
        [](void*, bool) { return false; },
        [](const void*) { return false; },
        [](void*, const char*) { return false; },
        [](void*, bool) { return false; },
        // --- v19 (runtime v45) ---
        [](void*, float) { return true; },
        [](void*, int, float) { return true; },
        [](void*, float, float) { return true; },
        [](void*, float, float) { return true; },
        [](void*, const char*, const char*) { return true; },
        [](void*, const char*, float) { return true; },
        [](void*, const char*, float, float) { return true; },
        [](void*, const char*, float, float) { return true; },
        [](const void*) { return 0; },
        [](const void*, float*, int) { return 0; },
        [](void*, const float*, int, bool) { return false; },
        19,
    };
    return &tabla;
}

const ScriptServices* tablaServicios() {
    static const ScriptServices servicios = {
        // --- v1 ---
        [](const char* ruta, float volumen, bool bucle) {
            return ruta && std::string(ruta) == "disparo.wav" &&
                           volumen == 0.5f && !bucle
                       ? 73
                       : -1;
        },
        [](int handle) { handleSonidoDetenido = handle; },
        // --- v3 ---
        [](const char* nombre) {
            return nombre && std::string(nombre) == "Meta"
                       ? reinterpret_cast<void*>(static_cast<intptr_t>(0x1234))
                       : nullptr;
        },
        [](int id) {
            return id == 7 ? reinterpret_cast<void*>(static_cast<intptr_t>(0x1234))
                           : nullptr;
        },
        [](const char* etiqueta) {
            return etiqueta && std::string(etiqueta) == "suelo"
                       ? reinterpret_cast<void*>(static_cast<intptr_t>(0x1234))
                       : nullptr;
        },
        // teclado
        [](const char* tecla) { return tecla && std::string(tecla) == "W"; },
        [](const char* tecla) { return tecla && std::string(tecla) == "SPACE"; },
        [](const char* tecla) { return tecla && std::string(tecla) == "D0"; },
        // mouse
        []() { return 12.5f; },
        []() { return -4.0f; },
        // --- v4: gravedad global y gestion de objetos ---
        [](float x, float y, float z) {
            gravMundo[0] = x;
            gravMundo[1] = y;
            gravMundo[2] = z;
        },
        []() { return gravMundo[0]; },
        []() { return gravMundo[1]; },
        []() { return gravMundo[2]; },
        [](const char*, void*) { return objetoCreado; },
        [](void* o) { return o == objetoCreado || o == objetoClonado; },
        [](const void*, void*) { return objetoClonado; },
        // v4 continuacion: colliders y rigidbody
        [](void*, float) { return true; },  // agregarColliderEsfera
        [](void*, float) { return true; },  // agregarColliderCubo
        [](void*, float) { return true; },  // agregarRigidBody
        // --- v5: colisiones y raycast ---
        [](const void*) { return objetoCreado; },  // objetoDeCollider
        [](float, float, float, float, float, float, float,
             float*, float*, float*, float*, float*, float*, float*, void**)
            { return false; },  // raycaste
        []() { return 0.0f; },  // puntoImpactoX
        []() { return 0.0f; },  // puntoImpactoY
        []() { return 0.0f; },  // puntoImpactoZ
        []() { return 0.0f; },  // normalImpactoX
        []() { return 0.0f; },  // normalImpactoY
        []() { return 0.0f; },  // normalImpactoZ
        []() { return 0.0f; },  // distanciaImpacto
        // --- v6: prefabs e interfaz web ---
        [](const char*, void*) { return objetoCreado; },  // instanciarPrefab
        []() {
            static const char* prefabs[] = { "Enemigo", "Jugador", nullptr };
            return prefabs;
        },  // listarPrefabs
        [](const char*) { return reinterpret_cast<void*>(static_cast<intptr_t>(0x1234)); },  // interfazDeObjeto
        [](const void*) { return true; },  // interfazActiva
        [](void*, bool) {},  // interfazEstablecerActiva
        [](void*, const char*) { return true; },  // interfazEstablecerEstado
        [](void*, const char*, const char*) { return true; },  // interfazEstablecerValor
        [](void*, const char*) { return "3"; },  // interfazValor
        // --- v8: musica ---
        [](const char* ruta, float volumen, float fundido) {
            musicaReproducida = ruta && std::string(ruta) == "tema.ogg" &&
                                volumen == 0.8f && fundido == 0.0f;
            return musicaReproducida;
        },  // reproducirMusica
        [](float fundido) { fundidoSalida = fundido; },  // detenerMusica
        [](float volumen) { volumenBus = volumen; },  // volumenMusica
        // --- v9: interfaz de juego nativa ---
        [](const char* nombre) {
            return nombre && std::string(nombre) == "HUD"
                       ? reinterpret_cast<void*>(static_cast<intptr_t>(0x5678))
                       : nullptr;
        },  // interfazNativaDeObjeto
        [](const void*) { return true; },  // interfazNativaVisible
        [](void*, bool) {},  // interfazNativaEstablecerVisible
        [](void*, const char*, const char*) { return true; },  // interfazNativaEstablecerTexto
        [](void*, const char*, bool) { return true; },  // interfazNativaEstablecerVisibleWidget
        [](void*, const char*) { return false; },  // interfazNativaBotonPulsado
        // --- v11 (runtime v14) ---
        [](int boton) { return boton == 0; },  // botonMouseSostiene
        [](int boton) { return boton == 1; },  // botonMousePresionado
        [](int boton) { return boton == 2; },  // botonMouseSoltado
        [](bool bloqueado) { cursorLockStub = bloqueado; },  // fijarCursorBloqueado
        []() { return cursorLockStub; },  // cursorBloqueado
        [](void*, const char* id, float w, float h) {
            return id && std::string(id) == "barra" && w > 0.0f && h > 0.0f;
        },  // interfazNativaEstablecerTamanoWidget
        [](void*, const char* id, float, float, float, float) {
            return id && std::string(id) == "barra";
        },  // interfazNativaEstablecerColorWidget
        [](void*, const char* id, float, float) {
            return id && std::string(id) == "barra";
        },  // interfazNativaEstablecerPosicionWidget
        [](void* cam) {
            return cam == reinterpret_cast<void*>(static_cast<intptr_t>(0x1234));
        },  // fijarCamaraActiva
        // --- v12 (runtime v17) ---
        [](const char*, float, float, float, float, bool) { return 1; },  // reproducirSonidoEn
        [](void*, float, float, float) { return true; },  // agregarColliderCaja
        // --- v13 (runtime v18) ---
        [](const void*, const char*) { return false; },  // interfazNativaBotonSobre
        [](void*, const char*, const char*) { return true; },  // interfazNativaEstablecerTexturaWidget
        // --- v14 (runtime v19): red UDP (real: la prueba el script de red) ---
        &serviciosRedIniciarHost,
        &serviciosRedConectar,
        &serviciosRedCerrar,
        &serviciosRedEstado,
        &serviciosRedMiPeerId,
        &serviciosRedCantidadPeers,
        &serviciosRedEnviar,
        &serviciosRedRecibir,
        // --- v15 (runtime v20): consultas multiples, distancia y listado HUD ---
        [](const char*, void**, int) { return 0; },          // objetosPorEtiqueta
        [](const char*, void**, int) { return 0; },          // objetosPorNombre
        [](const void*, const void*) { return 5.0f; },       // distanciaEntreObjetos
        [](const void*) { return "lbl_titulo\nbtn_jugar"; }, // interfazNativaListarWidgets
        // --- v16 (runtime v21): Input Actions ---
        [](const char* n) { return n && std::string(n) == "Saltar"; },  // accionActiva
        [](const char* n) { return n && std::string(n) == "Saltar"; },  // accionPresionada
        [](const char*) { return false; },                               // accionSoltada
        [](const char* n) { return (n && std::string(n) == "MoverX") ? 0.75f : 0.0f; },  // accionValor
        [](const char*, float* x, float* y) { if (x) *x = 0.5f; if (y) *y = -0.5f; },    // accionEje2D
        [](const char*, int) { return true; },                           // accionDefinir
        [](const char*, const char*, const char*, float, int) { return true; },          // accionAgregarBinding
        [](const char*, const char*, const char*) { return true; },      // accionReemplazarBindings
        []() { return "SPACE"; },                                        // accionUltimaTeclaPresionada
        []() { return "{\"version\":1,\"acciones\":[]}"; },              // accionListarJson
        [](const char*) { return true; },                                // accionGuardarPerfil
        []() { return true; },                                           // accionRestablecer
        // --- v17 (runtime v22): InterfazGrafica unificada ---
        [](const char*) { return reinterpret_cast<void*>(static_cast<intptr_t>(0x9abc)); },
        [](const void*, const char*) { return true; },
        [](void*, const char*, bool) { return true; },
        [](void*, const char*, const char*) { return true; },
        [](const void*, const char*) { return "100"; },
        [](const void*, const char*, const char*) { return false; },
        // --- v18 (runtime v23): escenas del proyecto ---
        [](const char* nombre) { return nombre && std::string(nombre) == "Nivel 1"; },
        []() { return "Principal"; },
        []() { return 2; },
        [](int indice) {
            return indice == 0 ? "Principal" : indice == 1 ? "Nivel 1" : "";
        },
        // --- v19 (runtime v24): propiedades de la escena abierta ---
        [](int canal) { return canal == 1 ? 0.5f : 0.25f; },
        [](float, float, float) {},
        []() { return true; },
        [](bool) {},
        [](int) { return 0.75f; },
        [](float, float, float) {},
        []() { return 10.0f; },
        []() { return 80.0f; },
        [](float, float) {},
        // --- v20 (runtime v25): tareas (los nativos de Java usan
        // ScriptRuntime::tareas() directamente) ---
        [](void (*)(void*), void (*)(void*), void (*)(void*), void*) { return 0; },
        [](void (*)(void*), void (*)(void*), void*) { return 0; },
        [](float, void (*)(void*), void (*)(void*), void*) { return 0; },
        [](int) { return false; },
        []() { return false; },
        []() { return true; },
        // --- v21 (runtime v26): red para partidas (real) ---
        &serviciosRedIniciarServidor,
        &serviciosRedConectarA,
        &serviciosRedExpulsar,
        &serviciosRedJugadores,
        &serviciosRedPing,
        &serviciosRedPerdida,
        &serviciosRedUltimoMotivo,
        &serviciosRedEnviarMensaje,
        &serviciosRedRecibirMensaje,
        &serviciosRedSuscribir,
        &serviciosRedDesuscribir,
        // --- v22 (runtime v27): escenas (de prueba) y datos de la partida (reales) ---
        [](int indice) { return indice == 1; },               // cargarEscenaIndice
        []() { return true; },                                // recargarEscena
        []() { return "esc_menu"; },                          // escenaActualId
        []() { return 0; },                                   // escenaActualIndice
        [](const char* n) { return n && std::string(n) == "Nivel 2"; },  // existeEscena
        &serviciosEscenaSuscribir,
        &serviciosEscenaDesuscribir,
        &serviciosRedCambiarEscenaParaTodos,
        &serviciosPartidaFijarNumero,
        &serviciosPartidaFijarTexto,
        &serviciosPartidaFijarLogico,
        &serviciosPartidaFijarJson,
        &serviciosPartidaTipo,
        &serviciosPartidaNumero,
        &serviciosPartidaTexto,
        &serviciosPartidaLogico,
        &serviciosPartidaJson,
        &serviciosPartidaBorrar,
        &serviciosPartidaLimpiar,
        &serviciosPartidaCantidad,
        &serviciosPartidaClave,
        &serviciosPartidaGuardar,
        &serviciosPartidaCargar,
        // --- v23 (runtime v29): transferencia y persistencia de objetos ---
        [](void* obj) {
            if (!obj) return false;
            objetoLlevadoStub = obj;
            return true;
        },
        [](void* obj, bool mantener) {
            if (!obj) return false;
            objetoPersistenteStub = mantener;
            return true;
        },
        [](const void* obj) { return obj != nullptr && objetoPersistenteStub; },
        // --- v24 (runtime v30): sistema global de eventos ---
        &serviciosEventoSuscribir,
        &serviciosEventoDesuscribir,
        &serviciosEventoPublicar,
        &serviciosEventoEsDelMotor,
        &serviciosEventoCantidadSuscriptores,
        [](const void* obj) { return obj != nullptr; },
        // --- v25 (runtime v31): boton mantenido en UI nativa y capas ---
        [](const void* interfaz, const char* id) {
            return interfaz != nullptr && id != nullptr &&
                   std::string(id) == "btn_sostenido";
        },
        [](const void* ig, const char* capa, const char* id) {
            return ig != nullptr && capa != nullptr && id != nullptr &&
                   std::string(id) == "btn_capa_sostenido";
        },
        [](const void* ig, const char* capa, const char* id) {
            return ig != nullptr && capa != nullptr && id != nullptr &&
                   std::string(id) == "btn_capa_sobre";
        },
        // --- v26 (runtime v32) ---
        [](const char* ruta, float, float, bool) {
            return ruta != nullptr && *ruta != '\0';
        },
        []() { return "musica/menu.ogg"; },
        []() { return true; },
        [](const char* nombre) -> void* {
            return (nombre && std::string(nombre) == "MenuActivo")
                       ? reinterpret_cast<void*>(static_cast<intptr_t>(0x5678))
                       : nullptr;
        },
        [](void* obj, const char* clave) {
            return obj != nullptr && clave != nullptr && *clave != '\0';
        },
        &serviciosDirectorioGuardado,
        &serviciosPartidaGuardarEnUsuario,
        &serviciosPartidaCargarDeUsuario,
        &serviciosPartidaGuardarEnUsuarioAsincrono,
        [](const void* interfaz) { return interfaz != nullptr; },
        [](const void* ig, const char* capa) {
            return ig != nullptr && capa != nullptr && *capa != '\0';
        },
        // --- v27 (runtime v33): mantenerUnico entre escenas con opciones y
        // guardado/carga parcial de la partida ---
        [](void* obj, const char* clave, bool) {
            if (!obj || !clave || *clave == '\0') return false;
            objetoPersistenteStub = true;
            return true;
        },
        &serviciosPartidaGuardarEnUsuarioPorPrefijo,
        &serviciosPartidaGuardarEnUsuarioPorPrefijoAsincrono,
        &serviciosPartidaCargarDeUsuarioOpciones,
        &serviciosPartidaSuscribirCambio,
        &serviciosPartidaDesuscribirCambio,
        [](const char*, float, float) { return false; },
        [](const char*) { return 0.0f; },
        [](const char*, int, float) { return false; },
        []() {},
        // v29: capas, cuerpos dormidos y calidad (sin mundo fisico aca).
        [](float, float, float, float, float, float, float, unsigned int, float*, float*,
           float*, float*, float*, float*, float*, void**) { return false; },
        [](const char*) { return 0u; },
        [](const void*) { return false; },
        [](void*) { return false; },
        []() { return "personalizado"; },
        [](const char*) { return false; },
        // v30: raycastIgnorando.
        [](float, float, float, float, float, float, float, unsigned int, const void*,
           float*, float*, float*, float*, float*, float*, float*, void**) { return false; },
        // v31: navegacion 2.5D.
        [](float, float, float, float, float) { return false; },
        [](float, float, float, float, float, float, float*, int) { return 0; },
        // v32: audio bus/atenuacion/volumen, ventana, cierre, tiempo, conteos, Canvas v32, pantalla carga.
        [](float) {},
        [](int, float) {},
        [](int, float, float, float) {},
        [](int, float, float, float) {},
        [](const char*, float, float, float, float, bool, float, float, float) { return -1; },
        []() {},
        []() { return 1280; },
        []() { return 720; },
        [](int, int) { return false; },
        []() { return false; },
        [](bool) { return false; },
        []() { return true; },
        [](bool) { return false; },
        [](float) {},
        []() { return 1.0f; },
        []() { return 0.016f; },
        [](const char*) { return 0; },
        [](const char*) { return 0; },
        [](void*, const char*, float) { return false; },
        [](const void*, const char*) { return 1.0f; },
        [](const void*, const char*) { return 0.0f; },
        [](void*, const char*, float) { return false; },
        [](const void*, const char*) { return false; },
        [](void*, const char*, bool) { return false; },
        [](const void*, const char*) { return -1; },
        [](void*, const char*, int) { return false; },
        [](void*, const char*, const char*) { return false; },
        [](const void*, const char*) { return false; },
        [](bool) {},
        [](const char*) {},
        [](const char*) {},
        [](float, float, float, float) {},
        []() { return false; },
        32,  // version
    };
    return &servicios;
}

}  // namespace MotorScript

// Sondeo del toolchain Java con la MISMA resolucion que usa el backend
// (BackendJava::javacRuta: JAVAC > raices del JDK como JAVA_HOME > default
// horneado por CMake). Sin shell (H-3 nivel 2): sondear() ejecuta javac
// directamente y el output va al dispositivo nulo de la plataforma (H-14:
// NUL / /dev/null, ahora abierto por el runner en vez de escrito por
// cmd.exe). Si la resolucion da una ruta (lo normal), tampoco hay shell que
// intermedie — lo que se verifica es que javac realmente corre.
bool hayJavac() {
    const std::string ruta = BackendJava::javacRuta();
    return SondeoToolchain::sondear(ruta, "-version");
}
