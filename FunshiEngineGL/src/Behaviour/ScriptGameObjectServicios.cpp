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
#include "ScriptServiciosEventos.h"
#include "../Objetos/Componentes/Escena/PropiedadesEscena.h"
#include "../Scenes/Registro/PropiedadesEscenaRaiz.h"
#include "../Rendering/Efectos/EfectosPantalla.h"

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

bool serviciosCargarEscenaIndice(int indice) {
    return g_escenas.solicitarIndice && g_escenas.solicitarIndice(g_escenas.contexto, indice);
}

bool serviciosRecargarEscena() {
    return g_escenas.recargar && g_escenas.recargar(g_escenas.contexto);
}

const char* serviciosEscenaActualId() {
    if (!g_escenas.actualId) return "";
    const char* id = g_escenas.actualId(g_escenas.contexto);
    return id ? id : "";
}

int serviciosEscenaActualIndice() {
    return g_escenas.actualIndice ? g_escenas.actualIndice(g_escenas.contexto) : -1;
}

bool serviciosExisteEscena(const char* nombre) {
    return nombre && g_escenas.existe && g_escenas.existe(g_escenas.contexto, nombre);
}

bool serviciosLlevarObjetoAEscena(void* objeto) {
    return objeto && g_escenas.llevarObjeto &&
           g_escenas.llevarObjeto(g_escenas.contexto, objeto);
}

bool serviciosMantenerObjetoEntreEscenas(void* objeto, bool mantener) {
    return objeto && g_escenas.mantenerObjeto &&
           g_escenas.mantenerObjeto(g_escenas.contexto, objeto, mantener);
}

bool serviciosEsObjetoPersistente(const void* objeto) {
    return objeto && g_escenas.esPersistente &&
           g_escenas.esPersistente(g_escenas.contexto, objeto);
}

bool serviciosMantenerObjetoUnicoEntreEscenas(void* objeto, const char* clave) {
    if (!objeto || !clave || !*clave) return false;
    if (g_escenas.mantenerUnicoOpciones) {
        return g_escenas.mantenerUnicoOpciones(g_escenas.contexto, objeto,
                                               clave, false);
    }
    return g_escenas.mantenerUnico &&
           g_escenas.mantenerUnico(g_escenas.contexto, objeto, clave);
}

bool serviciosMantenerObjetoUnicoEntreEscenasOpciones(
    void* objeto, const char* clave, bool reemplazarCopiasPorNombre) {
    if (!objeto || !clave || !*clave) return false;
    if (g_escenas.mantenerUnicoOpciones) {
        return g_escenas.mantenerUnicoOpciones(
            g_escenas.contexto, objeto, clave, reemplazarCopiasPorNombre);
    }
    if (!reemplazarCopiasPorNombre && g_escenas.mantenerUnico) {
        return g_escenas.mantenerUnico(g_escenas.contexto, objeto, clave);
    }
    return false;
}

bool serviciosObjetoValido(const void* objeto) {
    if (!g_escena || !objeto) return false;
    return g_escena->contains(
        const_cast<GameObject*>(static_cast<const GameObject*>(objeto)));
}

void descartarPeticionesObjetos() {
    altasPendientes_.clear();
    componentesPendientes_.clear();
    bajasPendientes_.clear();
}

}  // namespace


// Entradas de la tabla con nombre (el guardia de hilo necesita una funcion).
namespace {
auto tablaServ_GravedadGlobalX() { return serviciosGravedadGlobalEje(0); }
auto tablaServ_GravedadGlobalY() { return serviciosGravedadGlobalEje(1); }
auto tablaServ_GravedadGlobalZ() { return serviciosGravedadGlobalEje(2); }
}  // namespace

const ScriptServices* tablaServicios() {
    static const ScriptServices tabla = {
        /* .reproducirSonido  = */ SOLO_HILO_PRINCIPAL(serviciosReproducirSonido),
        /* .detenerSonido     = */ SOLO_HILO_PRINCIPAL(serviciosDetenerSonido),
        /* .objetoPorNombre   = */ SOLO_HILO_PRINCIPAL(serviciosObjetoPorNombre),
        /* .objetoPorId       = */ SOLO_HILO_PRINCIPAL(serviciosObjetoPorId),
        /* .objetoPorEtiqueta = */ SOLO_HILO_PRINCIPAL(serviciosObjetoPorEtiqueta),
        /* .teclaSostiene     = */ SOLO_HILO_PRINCIPAL(serviciosTeclaSostiene),
        /* .teclaPresionada   = */ SOLO_HILO_PRINCIPAL(serviciosTeclaPresionada),
        /* .teclaSoltada      = */ SOLO_HILO_PRINCIPAL(serviciosTeclaSoltada),
        /* .deltaMouseX       = */ SOLO_HILO_PRINCIPAL(serviciosDeltaMouseX),
        /* .deltaMouseY       = */ SOLO_HILO_PRINCIPAL(serviciosDeltaMouseY),
        /* .fijarGravedadGlobal = */ SOLO_HILO_PRINCIPAL(serviciosFijarGravedadGlobal),
        /* .gravedadGlobalX   = */
        SOLO_HILO_PRINCIPAL(tablaServ_GravedadGlobalX),
        /* .gravedadGlobalY   = */
        SOLO_HILO_PRINCIPAL(tablaServ_GravedadGlobalY),
        /* .gravedadGlobalZ   = */
        SOLO_HILO_PRINCIPAL(tablaServ_GravedadGlobalZ),
        /* .crearObjeto       = */ SOLO_HILO_PRINCIPAL(serviciosCrearObjeto),
        /* .destruirObjeto    = */ SOLO_HILO_PRINCIPAL(serviciosDestruirObjeto),
        /* .clonarObjeto      = */ SOLO_HILO_PRINCIPAL(serviciosClonarObjeto),
        /* .agregarColliderEsfera = */ SOLO_HILO_PRINCIPAL(serviciosAgregarColliderEsfera),
        /* .agregarColliderCubo = */ SOLO_HILO_PRINCIPAL(serviciosAgregarColliderCubo),
        /* .agregarRigidBody  = */ SOLO_HILO_PRINCIPAL(serviciosAgregarRigidBody),
        /* .objetoDeCollider  = */ SOLO_HILO_PRINCIPAL(serviciosObjetoDeCollider),
        /* .raycast           = */ SOLO_HILO_PRINCIPAL(serviciosRaycast),
        /* .puntoImpactoX     = */ SOLO_HILO_PRINCIPAL(serviciosPuntoImpactoX),
        /* .puntoImpactoY     = */ SOLO_HILO_PRINCIPAL(serviciosPuntoImpactoY),
        /* .puntoImpactoZ     = */ SOLO_HILO_PRINCIPAL(serviciosPuntoImpactoZ),
        /* .normalImpactoX    = */ SOLO_HILO_PRINCIPAL(serviciosNormalImpactoX),
        /* .normalImpactoY    = */ SOLO_HILO_PRINCIPAL(serviciosNormalImpactoY),
        /* .normalImpactoZ    = */ SOLO_HILO_PRINCIPAL(serviciosNormalImpactoZ),
        /* .distanciaImpacto  = */ SOLO_HILO_PRINCIPAL(serviciosDistanciaImpacto),
        /* .instanciarPrefab  = */ SOLO_HILO_PRINCIPAL(serviciosInstanciarPrefab),
        /* .listarPrefabs     = */ SOLO_HILO_PRINCIPAL(serviciosListarPrefabs),
        /* .interfazDeObjeto  = */ SOLO_HILO_PRINCIPAL(serviciosInterfazDeObjeto),
        /* .interfazActiva    = */ SOLO_HILO_PRINCIPAL(serviciosInterfazActiva),
        /* .interfazEstablecerActiva = */ SOLO_HILO_PRINCIPAL(serviciosInterfazEstablecerActiva),
        /* .interfazEstablecerEstado = */ SOLO_HILO_PRINCIPAL(serviciosInterfazEstablecerEstado),
        /* .interfazEstablecerValor  = */ SOLO_HILO_PRINCIPAL(serviciosInterfazEstablecerValor),
        /* .interfazValor     = */ SOLO_HILO_PRINCIPAL(serviciosInterfazValor),
        /* .reproducirMusica  = */ SOLO_HILO_PRINCIPAL(serviciosReproducirMusica),
        /* .detenerMusica     = */ SOLO_HILO_PRINCIPAL(serviciosDetenerMusica),
        /* .volumenMusica     = */ SOLO_HILO_PRINCIPAL(serviciosVolumenMusica),
        /* .interfazNativaDeObjeto = */ SOLO_HILO_PRINCIPAL(serviciosInterfazNativaDeObjeto),
        /* .interfazNativaVisible = */ SOLO_HILO_PRINCIPAL(serviciosInterfazNativaVisible),
        /* .interfazNativaEstablecerVisible = */
        SOLO_HILO_PRINCIPAL(serviciosInterfazNativaEstablecerVisible),
        /* .interfazNativaEstablecerTexto = */
        SOLO_HILO_PRINCIPAL(serviciosInterfazNativaEstablecerTexto),
        /* .interfazNativaEstablecerVisibleWidget = */
        SOLO_HILO_PRINCIPAL(serviciosInterfazNativaEstablecerVisibleWidget),
        /* .interfazNativaBotonPulsado = */
        SOLO_HILO_PRINCIPAL(serviciosInterfazNativaBotonPulsado),
        /* --- v11 (runtime v14) --- */
        /* .botonMouseSostiene = */ SOLO_HILO_PRINCIPAL(serviciosBotonMouseSostiene),
        /* .botonMousePresionado = */ SOLO_HILO_PRINCIPAL(serviciosBotonMousePresionado),
        /* .botonMouseSoltado = */ SOLO_HILO_PRINCIPAL(serviciosBotonMouseSoltado),
        /* .fijarCursorBloqueado = */ SOLO_HILO_PRINCIPAL(serviciosFijarCursorBloqueado),
        /* .cursorBloqueado = */ SOLO_HILO_PRINCIPAL(serviciosCursorBloqueado),
        /* .interfazNativaEstablecerTamanoWidget = */
        SOLO_HILO_PRINCIPAL(serviciosInterfazNativaEstablecerTamanoWidget),
        /* .interfazNativaEstablecerColorWidget = */
        SOLO_HILO_PRINCIPAL(serviciosInterfazNativaEstablecerColorWidget),
        /* .interfazNativaEstablecerPosicionWidget = */
        SOLO_HILO_PRINCIPAL(serviciosInterfazNativaEstablecerPosicionWidget),
        /* .fijarCamaraActiva = */ SOLO_HILO_PRINCIPAL(serviciosFijarCamaraActiva),
        /* --- v12 (runtime v17) --- */
        /* .reproducirSonidoEn = */ SOLO_HILO_PRINCIPAL(serviciosReproducirSonidoEn),
        /* .agregarColliderCaja = */ SOLO_HILO_PRINCIPAL(serviciosAgregarColliderCaja),
        /* --- v13 (runtime v18) --- */
        /* .interfazNativaBotonSobre = */ SOLO_HILO_PRINCIPAL(serviciosInterfazNativaBotonSobre),
        /* .interfazNativaEstablecerTexturaWidget = */
        SOLO_HILO_PRINCIPAL(serviciosInterfazNativaEstablecerTexturaWidget),
        /* --- v14 (runtime v19): red UDP nativa --- */
        /* .redIniciarHost    = */ SOLO_HILO_PRINCIPAL(serviciosRedIniciarHost),
        /* .redConectar       = */ SOLO_HILO_PRINCIPAL(serviciosRedConectar),
        /* .redCerrar         = */ SOLO_HILO_PRINCIPAL(serviciosRedCerrar),
        /* .redEstado         = */ SOLO_HILO_PRINCIPAL(serviciosRedEstado),
        /* .redMiPeerId       = */ SOLO_HILO_PRINCIPAL(serviciosRedMiPeerId),
        /* .redCantidadPeers  = */ SOLO_HILO_PRINCIPAL(serviciosRedCantidadPeers),
        /* .redEnviar         = */ SOLO_HILO_PRINCIPAL(serviciosRedEnviar),
        /* .redRecibir        = */ SOLO_HILO_PRINCIPAL(serviciosRedRecibir),
        /* --- v15 (runtime v20) --- */
        /* .objetosPorEtiqueta = */ SOLO_HILO_PRINCIPAL(serviciosObjetosPorEtiqueta),
        /* .objetosPorNombre   = */ SOLO_HILO_PRINCIPAL(serviciosObjetosPorNombre),
        /* .distanciaEntreObjetos = */ SOLO_HILO_PRINCIPAL(serviciosDistanciaEntreObjetos),
        /* .interfazNativaListarWidgets = */ SOLO_HILO_PRINCIPAL(serviciosInterfazNativaListarWidgets),
        /* --- v16 (runtime v21): Input Actions --- */
        /* .accionActiva      = */ SOLO_HILO_PRINCIPAL(serviciosAccionActiva),
        /* .accionPresionada  = */ SOLO_HILO_PRINCIPAL(serviciosAccionPresionada),
        /* .accionSoltada     = */ SOLO_HILO_PRINCIPAL(serviciosAccionSoltada),
        /* .accionValor       = */ SOLO_HILO_PRINCIPAL(serviciosAccionValor),
        /* .accionEje2D       = */ SOLO_HILO_PRINCIPAL(serviciosAccionEje2D),
        /* .accionDefinir     = */ SOLO_HILO_PRINCIPAL(serviciosAccionDefinir),
        /* .accionAgregarBinding = */ SOLO_HILO_PRINCIPAL(serviciosAccionAgregarBinding),
        /* .accionReemplazarBindings = */ SOLO_HILO_PRINCIPAL(serviciosAccionReemplazarBindings),
        /* .accionUltimaTeclaPresionada = */ SOLO_HILO_PRINCIPAL(serviciosAccionUltimaTeclaPresionada),
        /* .accionListarJson  = */ SOLO_HILO_PRINCIPAL(serviciosAccionListarJson),
        /* .accionGuardarPerfil = */ SOLO_HILO_PRINCIPAL(serviciosAccionGuardarPerfil),
        /* .accionRestablecer = */ SOLO_HILO_PRINCIPAL(serviciosAccionRestablecer),
        /* --- v17 (runtime v22): InterfazGrafica unificada --- */
        /* .interfazGraficaDeObjeto = */ SOLO_HILO_PRINCIPAL(serviciosInterfazGraficaDeObjeto),
        /* .interfazCapaActiva = */ SOLO_HILO_PRINCIPAL(serviciosInterfazCapaActiva),
        /* .interfazCapaEstablecerActiva = */ SOLO_HILO_PRINCIPAL(serviciosInterfazCapaEstablecerActiva),
        /* .interfazEstadoFijar = */ SOLO_HILO_PRINCIPAL(serviciosInterfazEstadoFijar),
        /* .interfazEstadoLeer = */ SOLO_HILO_PRINCIPAL(serviciosInterfazEstadoLeer),
        /* .interfazCapaBotonPulsado = */ SOLO_HILO_PRINCIPAL(serviciosInterfazCapaBotonPulsado),
        /* --- v18 (runtime v23): escenas del proyecto --- */
        /* .cargarEscena      = */ SOLO_HILO_PRINCIPAL(serviciosCargarEscena),
        /* .escenaActual      = */ SOLO_HILO_PRINCIPAL(serviciosEscenaActual),
        /* .cantidadEscenas   = */ SOLO_HILO_PRINCIPAL(serviciosCantidadEscenas),
        /* .nombreEscena      = */ SOLO_HILO_PRINCIPAL(serviciosNombreEscena),
        /* --- v19 (runtime v24): propiedades de la escena abierta --- */
        /* .luzAmbiente       = */ SOLO_HILO_PRINCIPAL(serviciosLuzAmbiente),
        /* .fijarLuzAmbiente  = */ SOLO_HILO_PRINCIPAL(serviciosFijarLuzAmbiente),
        /* .nieblaActiva      = */ SOLO_HILO_PRINCIPAL(serviciosNieblaActiva),
        /* .fijarNieblaActiva = */ SOLO_HILO_PRINCIPAL(serviciosFijarNieblaActiva),
        /* .colorNiebla       = */ SOLO_HILO_PRINCIPAL(serviciosColorNiebla),
        /* .fijarColorNiebla  = */ SOLO_HILO_PRINCIPAL(serviciosFijarColorNiebla),
        /* .nieblaInicio      = */ SOLO_HILO_PRINCIPAL(serviciosNieblaInicio),
        /* .nieblaFin         = */ SOLO_HILO_PRINCIPAL(serviciosNieblaFin),
        /* .fijarDistanciaNiebla = */ SOLO_HILO_PRINCIPAL(serviciosFijarDistanciaNiebla),
        /* .tareaEnSegundoPlano  = */ serviciosTareaEnSegundoPlano,
        /* .tareaEnHiloPrincipal = */ serviciosTareaEnHiloPrincipal,
        /* .tareaDespues      = */ serviciosTareaDespues,
        /* .tareaCancelar     = */ serviciosTareaCancelar,
        /* .tareaCancelada    = */ serviciosTareaCancelada,
        /* .esHiloPrincipal   = */ serviciosEsHiloPrincipal,
        /* --- v21 (runtime v26): red para partidas --- */
        /* .redIniciarServidor = */ SOLO_HILO_PRINCIPAL(serviciosRedIniciarServidor),
        /* .redConectarA      = */ SOLO_HILO_PRINCIPAL(serviciosRedConectarA),
        /* .redExpulsar       = */ SOLO_HILO_PRINCIPAL(serviciosRedExpulsar),
        /* .redJugadores      = */ SOLO_HILO_PRINCIPAL(serviciosRedJugadores),
        /* .redPing           = */ SOLO_HILO_PRINCIPAL(serviciosRedPing),
        /* .redPerdida        = */ SOLO_HILO_PRINCIPAL(serviciosRedPerdida),
        /* .redUltimoMotivo   = */ SOLO_HILO_PRINCIPAL(serviciosRedUltimoMotivo),
        /* .redEnviarMensaje  = */ SOLO_HILO_PRINCIPAL(serviciosRedEnviarMensaje),
        /* .redRecibirMensaje = */ SOLO_HILO_PRINCIPAL(serviciosRedRecibirMensaje),
        /* .redSuscribir      = */ SOLO_HILO_PRINCIPAL(serviciosRedSuscribir),
        /* .redDesuscribir    = */ SOLO_HILO_PRINCIPAL(serviciosRedDesuscribir),
        /* --- v22 (runtime v27): escenas y datos de la partida --- */
        /* .cargarEscenaIndice = */ SOLO_HILO_PRINCIPAL(serviciosCargarEscenaIndice),
        /* .recargarEscena    = */ SOLO_HILO_PRINCIPAL(serviciosRecargarEscena),
        /* .escenaActualId    = */ SOLO_HILO_PRINCIPAL(serviciosEscenaActualId),
        /* .escenaActualIndice = */ SOLO_HILO_PRINCIPAL(serviciosEscenaActualIndice),
        /* .existeEscena      = */ SOLO_HILO_PRINCIPAL(serviciosExisteEscena),
        /* .escenaSuscribir   = */ SOLO_HILO_PRINCIPAL(serviciosEscenaSuscribir),
        /* .escenaDesuscribir = */ SOLO_HILO_PRINCIPAL(serviciosEscenaDesuscribir),
        /* .redCambiarEscenaParaTodos = */ SOLO_HILO_PRINCIPAL(serviciosRedCambiarEscenaParaTodos),
        /* .partidaFijarNumero = */ SOLO_HILO_PRINCIPAL(serviciosPartidaFijarNumero),
        /* .partidaFijarTexto = */ SOLO_HILO_PRINCIPAL(serviciosPartidaFijarTexto),
        /* .partidaFijarLogico = */ SOLO_HILO_PRINCIPAL(serviciosPartidaFijarLogico),
        /* .partidaFijarJson  = */ SOLO_HILO_PRINCIPAL(serviciosPartidaFijarJson),
        /* .partidaTipo       = */ SOLO_HILO_PRINCIPAL(serviciosPartidaTipo),
        /* .partidaNumero     = */ SOLO_HILO_PRINCIPAL(serviciosPartidaNumero),
        /* .partidaTexto      = */ SOLO_HILO_PRINCIPAL(serviciosPartidaTexto),
        /* .partidaLogico     = */ SOLO_HILO_PRINCIPAL(serviciosPartidaLogico),
        /* .partidaJson       = */ SOLO_HILO_PRINCIPAL(serviciosPartidaJson),
        /* .partidaBorrar     = */ SOLO_HILO_PRINCIPAL(serviciosPartidaBorrar),
        /* .partidaLimpiar    = */ SOLO_HILO_PRINCIPAL(serviciosPartidaLimpiar),
        /* .partidaCantidad   = */ SOLO_HILO_PRINCIPAL(serviciosPartidaCantidad),
        /* .partidaClave      = */ SOLO_HILO_PRINCIPAL(serviciosPartidaClave),
        /* .partidaGuardar    = */ SOLO_HILO_PRINCIPAL(serviciosPartidaGuardar),
        /* .partidaCargar     = */ SOLO_HILO_PRINCIPAL(serviciosPartidaCargar),
        /* --- v23 (runtime v29) --- */
        /* .llevarObjetoAEscena = */ SOLO_HILO_PRINCIPAL(serviciosLlevarObjetoAEscena),
        /* .mantenerObjetoEntreEscenas = */
        SOLO_HILO_PRINCIPAL(serviciosMantenerObjetoEntreEscenas),
        /* .esObjetoPersistente = */ SOLO_HILO_PRINCIPAL(serviciosEsObjetoPersistente),
        /* --- v24 (runtime v30): sistema global de eventos --- */
        /* .eventoSuscribir = */ SOLO_HILO_PRINCIPAL(serviciosEventoSuscribir),
        /* .eventoDesuscribir = */ SOLO_HILO_PRINCIPAL(serviciosEventoDesuscribir),
        /* .eventoPublicar = */ SOLO_HILO_PRINCIPAL(serviciosEventoPublicar),
        /* .eventoEsDelMotor = */ SOLO_HILO_PRINCIPAL(serviciosEventoEsDelMotor),
        /* .eventoCantidadSuscriptores = */
        SOLO_HILO_PRINCIPAL(serviciosEventoCantidadSuscriptores),
        /* .objetoValido = */ SOLO_HILO_PRINCIPAL(serviciosObjetoValido),
        /* --- v25 (runtime v31): boton mantenido en UI nativa y capas --- */
        /* .interfazNativaBotonSostiene = */
        SOLO_HILO_PRINCIPAL(serviciosInterfazNativaBotonSostiene),
        /* .interfazCapaBotonSostiene = */
        SOLO_HILO_PRINCIPAL(serviciosInterfazCapaBotonSostiene),
        /* .interfazCapaBotonSobre = */
        SOLO_HILO_PRINCIPAL(serviciosInterfazCapaBotonSobre),
        /* --- v26 (runtime v32): musica con bucle/estado, busqueda activa,
           persistencia unica, guardado portable y boton sostenido global --- */
        /* .reproducirMusicaBucle = */
        SOLO_HILO_PRINCIPAL(serviciosReproducirMusicaBucle),
        /* .musicaActual = */ SOLO_HILO_PRINCIPAL(serviciosMusicaActual),
        /* .musicaSonando = */ SOLO_HILO_PRINCIPAL(serviciosMusicaSonando),
        /* .objetoActivoPorNombre = */
        SOLO_HILO_PRINCIPAL(serviciosObjetoActivoPorNombre),
        /* .mantenerObjetoUnicoEntreEscenas = */
        SOLO_HILO_PRINCIPAL(serviciosMantenerObjetoUnicoEntreEscenas),
        /* .directorioGuardado = */
        SOLO_HILO_PRINCIPAL(serviciosDirectorioGuardado),
        /* .partidaGuardarEnUsuario = */
        SOLO_HILO_PRINCIPAL(serviciosPartidaGuardarEnUsuario),
        /* .partidaCargarDeUsuario = */
        SOLO_HILO_PRINCIPAL(serviciosPartidaCargarDeUsuario),
        /* .partidaGuardarEnUsuarioAsincrono = */
        SOLO_HILO_PRINCIPAL(serviciosPartidaGuardarEnUsuarioAsincrono),
        /* .interfazNativaAlgunBotonSostenido = */
        SOLO_HILO_PRINCIPAL(serviciosInterfazNativaAlgunBotonSostenido),
        /* .interfazCapaAlgunBotonSostenido = */
        SOLO_HILO_PRINCIPAL(serviciosInterfazCapaAlgunBotonSostenido),
        /* --- v27 (runtime v33): mantenerUnico cross-scene, guardado/carga
           parcial de DatosPartida por prefijo/mezcla y oyentes reactivos --- */
        /* .mantenerObjetoUnicoEntreEscenasOpciones = */
        SOLO_HILO_PRINCIPAL(serviciosMantenerObjetoUnicoEntreEscenasOpciones),
        /* .partidaGuardarEnUsuarioPorPrefijo = */
        SOLO_HILO_PRINCIPAL(serviciosPartidaGuardarEnUsuarioPorPrefijo),
        /* .partidaGuardarEnUsuarioPorPrefijoAsincrono = */
        SOLO_HILO_PRINCIPAL(serviciosPartidaGuardarEnUsuarioPorPrefijoAsincrono),
        /* .partidaCargarDeUsuarioOpciones = */
        SOLO_HILO_PRINCIPAL(serviciosPartidaCargarDeUsuarioOpciones),
        /* .partidaSuscribirCambio = */
        SOLO_HILO_PRINCIPAL(serviciosPartidaSuscribirCambio),
        /* .partidaDesuscribirCambio = */
        SOLO_HILO_PRINCIPAL(serviciosPartidaDesuscribirCambio),
        /* --- v28 (runtime v34): efectos de pantalla --- */
        /* .fijarEfectoPantalla = */
        SOLO_HILO_PRINCIPAL(serviciosFijarEfectoPantalla),
        /* .efectoPantalla = */ SOLO_HILO_PRINCIPAL(serviciosEfectoPantalla),
        /* .fijarParametroEfectoPantalla = */
        SOLO_HILO_PRINCIPAL(serviciosFijarParametroEfectoPantalla),
        /* .quitarEfectosPantalla = */
        SOLO_HILO_PRINCIPAL(serviciosQuitarEfectosPantalla),
        /* --- v29 (runtime v35): capas, dormir y calidad --- */
        /* .raycastCapas = */ SOLO_HILO_PRINCIPAL(serviciosRaycastCapas),
        /* .mascaraDeCapa = */ SOLO_HILO_PRINCIPAL(serviciosMascaraDeCapa),
        /* .cuerpoDormido = */ SOLO_HILO_PRINCIPAL(serviciosCuerpoDormido),
        /* .despertarCuerpo = */ SOLO_HILO_PRINCIPAL(serviciosDespertarCuerpo),
        /* .calidadPerfil = */ SOLO_HILO_PRINCIPAL(serviciosCalidadPerfil),
        /* .calidadFijarPerfil = */ SOLO_HILO_PRINCIPAL(serviciosCalidadFijarPerfil),
        /* --- v30 (runtime v38): raycast ignorando objeto --- */
        /* .raycastIgnorando = */ SOLO_HILO_PRINCIPAL(serviciosRaycastIgnorando),
        /* --- v31 (runtime v39): navegacion 2.5D nativa --- */
        /* .navHornear = */ SOLO_HILO_PRINCIPAL(serviciosNavHornear),
        /* .navBuscarCamino = */ SOLO_HILO_PRINCIPAL(serviciosNavBuscarCamino),
        /* --- v32 (runtime v42) --- */
        /* .volumenEfectos = */ SOLO_HILO_PRINCIPAL(serviciosVolumenEfectos),
        /* .fijarVolumenSonido = */ SOLO_HILO_PRINCIPAL(serviciosFijarVolumenSonido),
        /* .fijarPosicionSonido = */ SOLO_HILO_PRINCIPAL(serviciosFijarPosicionSonido),
        /* .fijarAtenuacionSonido = */ SOLO_HILO_PRINCIPAL(serviciosFijarAtenuacionSonido),
        /* .reproducirSonidoEnConAtenuacion = */ SOLO_HILO_PRINCIPAL(serviciosReproducirSonidoEnConAtenuacion),
        /* .cerrarJuego = */ SOLO_HILO_PRINCIPAL(serviciosCerrarJuego),
        /* .ventanaAncho = */ SOLO_HILO_PRINCIPAL(serviciosVentanaAncho),
        /* .ventanaAlto = */ SOLO_HILO_PRINCIPAL(serviciosVentanaAlto),
        /* .ventanaFijarResolucion = */ SOLO_HILO_PRINCIPAL(serviciosVentanaFijarResolucion),
        /* .ventanaPantallaCompleta = */ SOLO_HILO_PRINCIPAL(serviciosVentanaPantallaCompleta),
        /* .ventanaFijarPantallaCompleta = */ SOLO_HILO_PRINCIPAL(serviciosVentanaFijarPantallaCompleta),
        /* .ventanaVsync = */ SOLO_HILO_PRINCIPAL(serviciosVentanaVsync),
        /* .ventanaFijarVsync = */ SOLO_HILO_PRINCIPAL(serviciosVentanaFijarVsync),
        /* .fijarEscalaTiempo = */ SOLO_HILO_PRINCIPAL(serviciosFijarEscalaTiempo),
        /* .escalaTiempo = */ SOLO_HILO_PRINCIPAL(serviciosEscalaTiempo),
        /* .deltaTimeSinEscala = */ SOLO_HILO_PRINCIPAL(serviciosDeltaTimeSinEscala),
        /* .cantidadObjetosPorEtiqueta = */ SOLO_HILO_PRINCIPAL(serviciosCantidadObjetosPorEtiqueta),
        /* .cantidadObjetosPorNombre = */ SOLO_HILO_PRINCIPAL(serviciosCantidadObjetosPorNombre),
        /* .interfazNativaEstablecerAlfaGrupo = */ SOLO_HILO_PRINCIPAL(serviciosInterfazNativaEstablecerAlfaGrupo),
        /* .interfazNativaAlfaGrupo = */ SOLO_HILO_PRINCIPAL(serviciosInterfazNativaAlfaGrupo),
        /* .interfazNativaValor = */ SOLO_HILO_PRINCIPAL(serviciosInterfazNativaValor),
        /* .interfazNativaFijarValor = */ SOLO_HILO_PRINCIPAL(serviciosInterfazNativaFijarValor),
        /* .interfazNativaMarcado = */ SOLO_HILO_PRINCIPAL(serviciosInterfazNativaMarcado),
        /* .interfazNativaFijarMarcado = */ SOLO_HILO_PRINCIPAL(serviciosInterfazNativaFijarMarcado),
        /* .interfazNativaIndiceSeleccionado = */ SOLO_HILO_PRINCIPAL(serviciosInterfazNativaIndiceSeleccionado),
        /* .interfazNativaFijarIndiceSeleccionado = */ SOLO_HILO_PRINCIPAL(serviciosInterfazNativaFijarIndiceSeleccionado),
        /* .interfazNativaFijarOpciones = */ SOLO_HILO_PRINCIPAL(serviciosInterfazNativaFijarOpciones),
        /* .interfazNativaValorCambio = */ SOLO_HILO_PRINCIPAL(serviciosInterfazNativaValorCambio),
        /* .pantallaCargaFijarActiva = */ SOLO_HILO_PRINCIPAL(serviciosPantallaCargaFijarActiva),
        /* .pantallaCargaFijarImagen = */ SOLO_HILO_PRINCIPAL(serviciosPantallaCargaFijarImagen),
        /* .pantallaCargaFijarTexto = */ SOLO_HILO_PRINCIPAL(serviciosPantallaCargaFijarTexto),
        /* .pantallaCargaFijarColorFondo = */ SOLO_HILO_PRINCIPAL(serviciosPantallaCargaFijarColorFondo),
        /* .pantallaCargaVisible = */ SOLO_HILO_PRINCIPAL(serviciosPantallaCargaVisible),
        /* .version           = */ 32,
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
    if (!audio && !escena && !input) {
        detenerSonidosScript();
        // Los efectos de pantalla no sobreviven a la partida ni a la escena.
        Rendering::EfectosPantalla::global().quitarTodos();
    }
    if (!escena) {
        descartarPeticionesObjetos();
        limpiarNavGridServicios();
    }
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
    {
        // Las altas entran en modo lote: la vista plana se reconstruye una
        // sola vez al cerrar el lote y no por cada objeto. El lote se cierra
        // antes de aplicar componentes y bajas, que leen la vista.
        struct LoteAltas {
            SceneRegistry* escena;
            explicit LoteAltas(SceneRegistry* e) : escena(e) { escena->iniciarCargaLote(); }
            ~LoteAltas() { escena->finalizarCargaLote(); }
            LoteAltas(const LoteAltas&) = delete;
            LoteAltas& operator=(const LoteAltas&) = delete;
        } lote(g_escena);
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
