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
#include "ScriptGameObjectDetalle.h"
#include "../Objetos/Componentes/Escena/PropiedadesEscena.h"
#include "../Scenes/Registro/PropiedadesEscenaRaiz.h"
#include "../Red/SesionRed.h"

namespace MotorScript {

namespace {

void detenerSonidosScript() {
    g_sonidosScript.detenerTodos(
        [](int handle) { if (g_audio) g_audio->detener(handle); });
}

ServiciosEscenasScript g_escenas;

PropiedadesEscena* propiedadesAbiertas() {
    return g_escena ? PropiedadesEscenaRaiz::de(g_escena) : nullptr;
}

float canal(const float* color, int indice) {
    return (color && indice >= 0 && indice < 3) ? color[indice] : 0.0f;
}

float serviciosLuzAmbiente(int indice) {
    PropiedadesEscena* p = propiedadesAbiertas();
    return p ? canal(p->luzAmbiente(), indice) : 0.0f;
}

void serviciosFijarLuzAmbiente(float r, float g, float b) {
    if (PropiedadesEscena* p = propiedadesAbiertas())
        p->fijarLuzAmbiente(r, g, b);
}

bool serviciosNieblaActiva() {
    PropiedadesEscena* p = propiedadesAbiertas();
    return p && p->nieblaActiva();
}

void serviciosFijarNieblaActiva(bool activa) {
    if (PropiedadesEscena* p = propiedadesAbiertas())
        p->fijarNieblaActiva(activa);
}

float serviciosColorNiebla(int indice) {
    PropiedadesEscena* p = propiedadesAbiertas();
    return p ? canal(p->nieblaColor(), indice) : 0.0f;
}

void serviciosFijarColorNiebla(float r, float g, float b) {
    if (PropiedadesEscena* p = propiedadesAbiertas())
        p->fijarNieblaColor(r, g, b);
}

float serviciosNieblaInicio() {
    PropiedadesEscena* p = propiedadesAbiertas();
    return p ? p->nieblaInicio() : 0.0f;
}

float serviciosNieblaFin() {
    PropiedadesEscena* p = propiedadesAbiertas();
    return p ? p->nieblaFin() : 0.0f;
}

void serviciosFijarDistanciaNiebla(float inicio, float fin) {
    if (PropiedadesEscena* p = propiedadesAbiertas())
        p->fijarNieblaDistancias(inicio, fin);
}

bool serviciosCargarEscena(const char* nombre) {
    if (!nombre || !g_escenas.solicitar) return false;
    return g_escenas.solicitar(g_escenas.contexto, nombre);
}

const char* serviciosEscenaActual() {
    if (!g_escenas.actual) return "";
    const char* nombre = g_escenas.actual(g_escenas.contexto);
    return nombre ? nombre : "";
}

int serviciosCantidadEscenas() {
    return g_escenas.cantidad ? g_escenas.cantidad(g_escenas.contexto) : 0;
}

const char* serviciosNombreEscena(int indice) {
    if (!g_escenas.nombre) return "";
    const char* nombre = g_escenas.nombre(g_escenas.contexto, indice);
    return nombre ? nombre : "";
}

void descartarPeticionesObjetos() {
    altasPendientes_.clear();
    componentesPendientes_.clear();
    bajasPendientes_.clear();
}

}  // namespace

const ScriptServices* tablaServicios() {
    static const ScriptServices tabla = {
        /* .reproducirSonido  = */ serviciosReproducirSonido,
        /* .detenerSonido     = */ serviciosDetenerSonido,
        /* .objetoPorNombre   = */ serviciosObjetoPorNombre,
        /* .objetoPorId       = */ serviciosObjetoPorId,
        /* .objetoPorEtiqueta = */ serviciosObjetoPorEtiqueta,
        /* .teclaSostiene     = */ serviciosTeclaSostiene,
        /* .teclaPresionada   = */ serviciosTeclaPresionada,
        /* .teclaSoltada      = */ serviciosTeclaSoltada,
        /* .deltaMouseX       = */ serviciosDeltaMouseX,
        /* .deltaMouseY       = */ serviciosDeltaMouseY,
        /* .fijarGravedadGlobal = */ serviciosFijarGravedadGlobal,
        /* .gravedadGlobalX   = */
        []() { return serviciosGravedadGlobalEje(0); },
        /* .gravedadGlobalY   = */
        []() { return serviciosGravedadGlobalEje(1); },
        /* .gravedadGlobalZ   = */
        []() { return serviciosGravedadGlobalEje(2); },
        /* .crearObjeto       = */ serviciosCrearObjeto,
        /* .destruirObjeto    = */ serviciosDestruirObjeto,
        /* .clonarObjeto      = */ serviciosClonarObjeto,
        /* .agregarColliderEsfera = */ serviciosAgregarColliderEsfera,
        /* .agregarColliderCubo = */ serviciosAgregarColliderCubo,
        /* .agregarRigidBody  = */ serviciosAgregarRigidBody,
        /* .objetoDeCollider  = */ serviciosObjetoDeCollider,
        /* .raycast           = */ serviciosRaycast,
        /* .puntoImpactoX     = */ serviciosPuntoImpactoX,
        /* .puntoImpactoY     = */ serviciosPuntoImpactoY,
        /* .puntoImpactoZ     = */ serviciosPuntoImpactoZ,
        /* .normalImpactoX    = */ serviciosNormalImpactoX,
        /* .normalImpactoY    = */ serviciosNormalImpactoY,
        /* .normalImpactoZ    = */ serviciosNormalImpactoZ,
        /* .distanciaImpacto  = */ serviciosDistanciaImpacto,
        /* .instanciarPrefab  = */ serviciosInstanciarPrefab,
        /* .listarPrefabs     = */ serviciosListarPrefabs,
        /* .interfazDeObjeto  = */ serviciosInterfazDeObjeto,
        /* .interfazActiva    = */ serviciosInterfazActiva,
        /* .interfazEstablecerActiva = */ serviciosInterfazEstablecerActiva,
        /* .interfazEstablecerEstado = */ serviciosInterfazEstablecerEstado,
        /* .interfazEstablecerValor  = */ serviciosInterfazEstablecerValor,
        /* .interfazValor     = */ serviciosInterfazValor,
        /* .reproducirMusica  = */ serviciosReproducirMusica,
        /* .detenerMusica     = */ serviciosDetenerMusica,
        /* .volumenMusica     = */ serviciosVolumenMusica,
        /* .interfazNativaDeObjeto = */ serviciosInterfazNativaDeObjeto,
        /* .interfazNativaVisible = */ serviciosInterfazNativaVisible,
        /* .interfazNativaEstablecerVisible = */
        serviciosInterfazNativaEstablecerVisible,
        /* .interfazNativaEstablecerTexto = */
        serviciosInterfazNativaEstablecerTexto,
        /* .interfazNativaEstablecerVisibleWidget = */
        serviciosInterfazNativaEstablecerVisibleWidget,
        /* .interfazNativaBotonPulsado = */
        serviciosInterfazNativaBotonPulsado,
        /* --- v11 (runtime v14) --- */
        /* .botonMouseSostiene = */ serviciosBotonMouseSostiene,
        /* .botonMousePresionado = */ serviciosBotonMousePresionado,
        /* .botonMouseSoltado = */ serviciosBotonMouseSoltado,
        /* .fijarCursorBloqueado = */ serviciosFijarCursorBloqueado,
        /* .cursorBloqueado = */ serviciosCursorBloqueado,
        /* .interfazNativaEstablecerTamanoWidget = */
        serviciosInterfazNativaEstablecerTamanoWidget,
        /* .interfazNativaEstablecerColorWidget = */
        serviciosInterfazNativaEstablecerColorWidget,
        /* .interfazNativaEstablecerPosicionWidget = */
        serviciosInterfazNativaEstablecerPosicionWidget,
        /* .fijarCamaraActiva = */ serviciosFijarCamaraActiva,
        /* --- v12 (runtime v17) --- */
        /* .reproducirSonidoEn = */ serviciosReproducirSonidoEn,
        /* .agregarColliderCaja = */ serviciosAgregarColliderCaja,
        /* --- v13 (runtime v18) --- */
        /* .interfazNativaBotonSobre = */ serviciosInterfazNativaBotonSobre,
        /* .interfazNativaEstablecerTexturaWidget = */
        serviciosInterfazNativaEstablecerTexturaWidget,
        /* --- v14 (runtime v19): red UDP nativa --- */
        /* .redIniciarHost    = */ serviciosRedIniciarHost,
        /* .redConectar       = */ serviciosRedConectar,
        /* .redCerrar         = */ serviciosRedCerrar,
        /* .redEstado         = */ serviciosRedEstado,
        /* .redMiPeerId       = */ serviciosRedMiPeerId,
        /* .redCantidadPeers  = */ serviciosRedCantidadPeers,
        /* .redEnviar         = */ serviciosRedEnviar,
        /* .redRecibir        = */ serviciosRedRecibir,
        /* --- v15 (runtime v20) --- */
        /* .objetosPorEtiqueta = */ serviciosObjetosPorEtiqueta,
        /* .objetosPorNombre   = */ serviciosObjetosPorNombre,
        /* .distanciaEntreObjetos = */ serviciosDistanciaEntreObjetos,
        /* .interfazNativaListarWidgets = */ serviciosInterfazNativaListarWidgets,
        /* --- v16 (runtime v21): Input Actions --- */
        /* .accionActiva      = */ serviciosAccionActiva,
        /* .accionPresionada  = */ serviciosAccionPresionada,
        /* .accionSoltada     = */ serviciosAccionSoltada,
        /* .accionValor       = */ serviciosAccionValor,
        /* .accionEje2D       = */ serviciosAccionEje2D,
        /* .accionDefinir     = */ serviciosAccionDefinir,
        /* .accionAgregarBinding = */ serviciosAccionAgregarBinding,
        /* .accionReemplazarBindings = */ serviciosAccionReemplazarBindings,
        /* .accionUltimaTeclaPresionada = */ serviciosAccionUltimaTeclaPresionada,
        /* .accionListarJson  = */ serviciosAccionListarJson,
        /* .accionGuardarPerfil = */ serviciosAccionGuardarPerfil,
        /* .accionRestablecer = */ serviciosAccionRestablecer,
        /* --- v17 (runtime v22): InterfazGrafica unificada --- */
        /* .interfazGraficaDeObjeto = */ serviciosInterfazGraficaDeObjeto,
        /* .interfazCapaActiva = */ serviciosInterfazCapaActiva,
        /* .interfazCapaEstablecerActiva = */ serviciosInterfazCapaEstablecerActiva,
        /* .interfazEstadoFijar = */ serviciosInterfazEstadoFijar,
        /* .interfazEstadoLeer = */ serviciosInterfazEstadoLeer,
        /* .interfazCapaBotonPulsado = */ serviciosInterfazCapaBotonPulsado,
        /* --- v18 (runtime v23): escenas del proyecto --- */
        /* .cargarEscena      = */ serviciosCargarEscena,
        /* .escenaActual      = */ serviciosEscenaActual,
        /* .cantidadEscenas   = */ serviciosCantidadEscenas,
        /* .nombreEscena      = */ serviciosNombreEscena,
        /* --- v19 (runtime v24): propiedades de la escena abierta --- */
        /* .luzAmbiente       = */ serviciosLuzAmbiente,
        /* .fijarLuzAmbiente  = */ serviciosFijarLuzAmbiente,
        /* .nieblaActiva      = */ serviciosNieblaActiva,
        /* .fijarNieblaActiva = */ serviciosFijarNieblaActiva,
        /* .colorNiebla       = */ serviciosColorNiebla,
        /* .fijarColorNiebla  = */ serviciosFijarColorNiebla,
        /* .nieblaInicio      = */ serviciosNieblaInicio,
        /* .nieblaFin         = */ serviciosNieblaFin,
        /* .fijarDistanciaNiebla = */ serviciosFijarDistanciaNiebla,
        /* .version           = */ 19,
    };
    return &tabla;
}

// Llamada por GameScene al entrar en play (y al salir, con nullptrs) para
// cablear el contexto real de la escena a la tabla de servicios.
void inyectarServiciosScript(
    AudioEngine* audio, SceneRegistry* escena, InputScripts* input,
    PhysicsEngine* fisica, EditorController* editor,
    EstadoInterfaces* interfaces, SistemaParticulas* particulas,
    bool (*fijarCamara)(void* contexto, GameObject* camara),
    void* contextoCamara) {
    // La sesion de red no se cierra aca: GameScene la cierra al terminar la
    // partida y la deja abierta en un cambio de escena.
    if (!audio && !escena && !input) detenerSonidosScript();
    if (!escena) descartarPeticionesObjetos();
    g_audio = audio;
    g_escena = escena;
    g_input = input;
    g_fisica = fisica;
    g_editor = editor;
    g_interfaces = interfaces;
    g_particulas = particulas;
    g_fijarCamara = fijarCamara;
    g_contextoCamara = contextoCamara;
}

void inyectarEscenasScript(const ServiciosEscenasScript* servicios) {
    g_escenas = servicios ? *servicios : ServiciosEscenasScript{};
}

void procesarPeticionesObjetos() {
    if (!g_editor || !g_escena) {
        descartarPeticionesObjetos();
        return;
    }
    for (AltaPendiente& alta : altasPendientes_) {
        if (!alta.objeto) continue;
        GameObject* padre = (alta.padre && g_escena->contains(alta.padre))
                                ? alta.padre
                                : nullptr;
        GameObject* insertado =
            g_editor->createGameObject(std::move(alta.objeto), padre);
        // createGameObject no registra cuerpos (solo addComponent lo hace):
        // el clon o el objeto nuevo con RigidBody entraria al mundo jamas.
        if (insertado && insertado->getComponent<RigidBody>())
            g_editor->refreshRigidBody(insertado);
    }
    altasPendientes_.clear();
    for (ComponentePendiente& item : componentesPendientes_) {
        if (!item.objeto || !item.componente ||
            !g_escena->contains(item.objeto))
            continue;
        if (dynamic_cast<Collider*>(item.componente.get())) {
            if (item.objeto->getComponent<Collider>()) continue;
        }
        if (dynamic_cast<RigidBody*>(item.componente.get())) {
            if (!item.objeto->getComponent<Collider>() ||
                item.objeto->getComponent<RigidBody>())
                continue;
        }
        g_editor->addComponent(item.objeto, std::move(item.componente));
    }
    componentesPendientes_.clear();
    for (GameObject* o : bajasPendientes_) {
        if (o && g_escena->contains(o)) g_editor->deleteGameObject(o);
    }
    bajasPendientes_.clear();
}

}  // namespace MotorScript
