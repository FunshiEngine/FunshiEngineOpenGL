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
#include "../Rendering/Efectos/EfectosPantalla.h"
#include "../Ventana.h"
#include <algorithm>
#include <atomic>

namespace MotorScript {

int serviciosReproducirSonido(const char* ruta, float volumen, bool bucle) {
    if (!g_audio || !ruta) return -1;
    // La ruta se resuelve contra la raiz de assets del proyecto (src<nombre>):
    // el script pide "sonidos/disparo.wav" sin saber donde esta el proyecto.
    // Una ruta absoluta se deja tal cual.
    const std::string archivo = EditorConfig::absolutizarRuta(ruta);
    const int handle = g_audio->reproducir(archivo, volumen, bucle);
    g_sonidosScript.registrar(handle);
    return handle;
}

int serviciosReproducirSonidoEn(const char* ruta, float x, float y, float z,
                                float volumen, bool bucle) {
    if (!g_audio || !ruta) return -1;
    const std::string archivo = EditorConfig::absolutizarRuta(ruta);
    const float pos[3] = {x, y, z};
    const int handle = g_audio->reproducir(archivo, volumen, bucle, pos);
    g_sonidosScript.registrar(handle);
    return handle;
}

int serviciosReproducirSonidoEnConAtenuacion(const char* ruta,
                                             float x, float y, float z,
                                             float volumen, bool bucle,
                                             float distMin, float rolloff,
                                             float distMax) {
    if (!g_audio || !ruta) return -1;
    const std::string archivo = EditorConfig::absolutizarRuta(ruta);
    const float pos[3] = {x, y, z};
    const int handle = g_audio->reproducirConAtenuacion(
        archivo, volumen, bucle, pos, distMin, rolloff, distMax);
    g_sonidosScript.registrar(handle);
    return handle;
}

void serviciosDetenerSonido(int handle) {
    if (g_audio) g_audio->detener(handle);
    g_sonidosScript.retirar(handle);
}

void serviciosVolumenEfectos(float volumen) {
    if (g_audio) g_audio->setVolumenEfectos(volumen);
}

void serviciosFijarVolumenSonido(int handle, float volumen) {
    if (g_audio && handle >= 0) g_audio->setVolumenSonido(handle, volumen);
}

void serviciosFijarPosicionSonido(int handle, float x, float y, float z) {
    if (g_audio && handle >= 0) g_audio->setPosicionSonido(handle, x, y, z);
}

void serviciosFijarAtenuacionSonido(int handle, float distMin, float rolloff,
                                    float distMax) {
    if (g_audio && handle >= 0) {
        g_audio->setAtenuacionSonido(handle, distMin, rolloff, distMax);
    }
}

namespace {
std::atomic<bool> g_cierreJuegoSolicitado{false};
std::atomic<float> g_escalaTiempo{1.0f};
std::atomic<float> g_deltaTimeSinEscala{0.0f};
int g_ventanaAnchoHeadless = 1280;
int g_ventanaAltoHeadless = 720;
bool g_ventanaFullscreenHeadless = false;
bool g_ventanaVsyncHeadless = true;
bool g_ventanaModificadaEnPlay = false;
bool g_snapshotHeadlessValido = false;
int g_snapshotHeadlessAncho = 1280;
int g_snapshotHeadlessAlto = 720;
bool g_snapshotHeadlessFullscreen = false;
bool g_snapshotHeadlessVsync = true;
Ventana::EstadoVentana g_snapshotVentanaEditor{};
EstadoPantallaCarga g_pantallaCarga{};
}  // namespace

bool cierreJuegoSolicitado() noexcept {
    return g_cierreJuegoSolicitado.load(std::memory_order_acquire);
}

bool consumirSolicitudCierreJuego() noexcept {
    return g_cierreJuegoSolicitado.exchange(false, std::memory_order_acq_rel);
}

void fijarDeltaTimeSinEscala(float dt) noexcept {
    g_deltaTimeSinEscala.store(dt, std::memory_order_release);
}

float obtenerEscalaTiempo() noexcept {
    return g_escalaTiempo.load(std::memory_order_acquire);
}

void fijarEscalaTiempoMotor(float escala) noexcept {
    const float acotado = std::isfinite(escala) ? std::clamp(escala, 0.0f, 10.0f) : 1.0f;
    g_escalaTiempo.store(acotado, std::memory_order_release);
}

const EstadoPantallaCarga& estadoPantallaCarga() noexcept {
    return g_pantallaCarga;
}

void fijarPantallaCargaVisibleMotor(bool visible) noexcept {
    g_pantallaCarga.visible = visible;
}

void reiniciarEstadoRuntimeV32() noexcept {
    g_cierreJuegoSolicitado.store(false, std::memory_order_release);
    g_escalaTiempo.store(1.0f, std::memory_order_release);
    g_deltaTimeSinEscala.store(0.0f, std::memory_order_release);
    // Restaura por completo la pantalla de carga (habilitada, imagen, texto y
    // color por defecto) para que el siguiente Play en el editor arranque limpio.
    g_pantallaCarga = EstadoPantallaCarga{};
    g_ventanaModificadaEnPlay = false;
}

void capturarEstadoVentanaEditor() noexcept {
    g_ventanaModificadaEnPlay = false;
    g_snapshotHeadlessAncho = g_ventanaAnchoHeadless;
    g_snapshotHeadlessAlto = g_ventanaAltoHeadless;
    g_snapshotHeadlessFullscreen = g_ventanaFullscreenHeadless;
    g_snapshotHeadlessVsync = g_ventanaVsyncHeadless;
    g_snapshotHeadlessValido = true;
    if (Ventana* v = Ventana::getInstanceOrNull()) {
        g_snapshotVentanaEditor = v->capturarEstado();
    } else {
        g_snapshotVentanaEditor = Ventana::EstadoVentana{};
    }
}

void restaurarEstadoVentanaEditorSiModificada() noexcept {
    if (!g_ventanaModificadaEnPlay) return;
    g_ventanaModificadaEnPlay = false;
    if (g_snapshotHeadlessValido) {
        g_ventanaAnchoHeadless = g_snapshotHeadlessAncho;
        g_ventanaAltoHeadless = g_snapshotHeadlessAlto;
        g_ventanaFullscreenHeadless = g_snapshotHeadlessFullscreen;
        g_ventanaVsyncHeadless = g_snapshotHeadlessVsync;
    }
    if (g_snapshotVentanaEditor.valido) {
        if (Ventana* v = Ventana::getInstanceOrNull()) {
            v->restaurarEstado(g_snapshotVentanaEditor);
        }
    }
}

void serviciosCerrarJuego() {
    g_cierreJuegoSolicitado.store(true, std::memory_order_release);
}

int serviciosVentanaAncho() {
    if (Ventana* v = Ventana::getInstanceOrNull()) return v->getWidth();
    return g_ventanaAnchoHeadless;
}

int serviciosVentanaAlto() {
    if (Ventana* v = Ventana::getInstanceOrNull()) return v->getHeight();
    return g_ventanaAltoHeadless;
}

bool serviciosVentanaFijarResolucion(int ancho, int alto) {
    if (ancho < 320 || alto < 240) return false;
    g_ventanaModificadaEnPlay = true;
    g_ventanaAnchoHeadless = ancho;
    g_ventanaAltoHeadless = alto;
    if (Ventana* v = Ventana::getInstanceOrNull()) {
        return v->setResolucion(ancho, alto);
    }
    return true;
}

bool serviciosVentanaPantallaCompleta() {
    if (Ventana* v = Ventana::getInstanceOrNull()) return v->esPantallaCompleta();
    return g_ventanaFullscreenHeadless;
}

bool serviciosVentanaFijarPantallaCompleta(bool activo) {
    g_ventanaModificadaEnPlay = true;
    g_ventanaFullscreenHeadless = activo;
    if (Ventana* v = Ventana::getInstanceOrNull()) {
        return v->setPantallaCompleta(activo);
    }
    return true;
}

bool serviciosVentanaVsync() {
    if (Ventana* v = Ventana::getInstanceOrNull()) return v->esVsync();
    return g_ventanaVsyncHeadless;
}

bool serviciosVentanaFijarVsync(bool activo) {
    g_ventanaModificadaEnPlay = true;
    g_ventanaVsyncHeadless = activo;
    if (Ventana* v = Ventana::getInstanceOrNull()) {
        return v->setVsync(activo);
    }
    return true;
}

void serviciosFijarEscalaTiempo(float escala) {
    fijarEscalaTiempoMotor(escala);
}

float serviciosEscalaTiempo() {
    return obtenerEscalaTiempo();
}

float serviciosDeltaTimeSinEscala() {
    return g_deltaTimeSinEscala.load(std::memory_order_acquire);
}

void serviciosPantallaCargaFijarActiva(bool activa) {
    g_pantallaCarga.habilitada = activa;
}

void serviciosPantallaCargaFijarImagen(const char* rutaImagen) {
    if (!rutaImagen || !rutaImagen[0]) {
        g_pantallaCarga.rutaImagen[0] = '\0';
        return;
    }
    const std::string res = EditorConfig::absolutizarRuta(rutaImagen);
    std::snprintf(g_pantallaCarga.rutaImagen, sizeof(g_pantallaCarga.rutaImagen),
                  "%s", res.c_str());
}

void serviciosPantallaCargaFijarTexto(const char* texto) {
    std::snprintf(g_pantallaCarga.texto, sizeof(g_pantallaCarga.texto),
                  "%s", texto ? texto : "");
}

void serviciosPantallaCargaFijarColorFondo(float r, float g, float b, float a) {
    if (!std::isfinite(r) || !std::isfinite(g) || !std::isfinite(b) || !std::isfinite(a)) return;
    g_pantallaCarga.colorFondo[0] = std::clamp(r, 0.0f, 1.0f);
    g_pantallaCarga.colorFondo[1] = std::clamp(g, 0.0f, 1.0f);
    g_pantallaCarga.colorFondo[2] = std::clamp(b, 0.0f, 1.0f);
    g_pantallaCarga.colorFondo[3] = std::clamp(a, 0.0f, 1.0f);
}

bool serviciosPantallaCargaVisible() {
    return g_pantallaCarga.visible;
}

bool serviciosReproducirMusica(const char* ruta, float volumen, float fundido) {
    if (!g_audio || !ruta) return false;
    // La ruta se resuelve contra la raiz de assets del proyecto (src<nombre>),
    // igual que los efectos de sonido.
    const std::string archivo = EditorConfig::absolutizarRuta(ruta);
    return g_audio->reproducirMusica(archivo, volumen, fundido);
}

bool serviciosReproducirMusicaBucle(const char* ruta, float volumen,
                                    float fundido, bool bucle) {
    if (!g_audio || !ruta) return false;
    const std::string archivo = EditorConfig::absolutizarRuta(ruta);
    return g_audio->reproducirMusica(archivo, volumen, fundido, bucle);
}

const char* serviciosMusicaActual() {
    static thread_local std::string buffer;
    buffer = g_audio ? g_audio->musicaActual() : std::string();
    return buffer.c_str();
}

bool serviciosMusicaSonando() {
    return g_audio ? g_audio->musicaSonando() : false;
}

void serviciosDetenerMusica(float fundido) {
    if (g_audio) g_audio->detenerMusica(fundido);
}

void serviciosVolumenMusica(float volumen) {
    if (g_audio) g_audio->setVolumenMusica(volumen);
}

// Efectos de pantalla: el estado es del render (EfectosPantalla::global); el
// fragment se busca contra la raiz de assets, igual que el audio.
bool serviciosFijarEfectoPantalla(const char* nombre, float intensidad,
                                  float segundos) {
    if (!nombre) return false;
    using Rendering::EfectosPantalla;
    const std::string n(nombre);
    if (!EfectosPantalla::esArchivo(n)) return false;
    return EfectosPantalla::global().fijar(n, intensidad, segundos,
                                           EditorConfig::absolutizarRuta(n));
}

float serviciosEfectoPantalla(const char* nombre) {
    return nombre ? Rendering::EfectosPantalla::global().intensidad(nombre) : 0.0f;
}

bool serviciosFijarParametroEfectoPantalla(const char* nombre, int indice,
                                          float valor) {
    return nombre && Rendering::EfectosPantalla::global().fijarParametro(
                         nombre, indice, valor);
}

void serviciosQuitarEfectosPantalla() {
    Rendering::EfectosPantalla::global().quitarTodos();
}

namespace {

bool estaEnBajasPendientes(const GameObject* objeto) {
    for (const BajaPendiente& marcado : bajasPendientes_) {
        if (mismoObjeto(marcado.objeto, marcado.handle, objeto)) return true;
    }
    return false;
}

}  // namespace

void* serviciosObjetoPorNombre(const char* nombre) {
    if (!g_escena || !nombre) return nullptr;
    // Recorrido en preorden de la lista lineal del registro (ya ordenada por
    // jerarquia tras cada refreshTransformOrigins). next(last) lanza
    // (no devuelve null), asi que se avanza con el idiom seguro de ListaDE.
    auto* lista = g_escena->getGameObjects();
    if (!lista || lista->isEmpty()) return nullptr;
    for (auto* nodo = lista->first(); nodo;
         nodo = (nodo != lista->last()) ? lista->next(nodo) : nullptr) {
        GameObject* o = nodo->getElement();
        if (o && !estaEnBajasPendientes(o) &&
            std::strcmp(nombreDelObjeto(o), nombre) == 0)
            return o;
    }
    return nullptr;
}

void* serviciosObjetoActivoPorNombre(const char* nombre) {
    if (!g_escena || !nombre) return nullptr;
    auto* lista = g_escena->getGameObjects();
    if (!lista || lista->isEmpty()) return nullptr;
    for (auto* nodo = lista->first(); nodo;
         nodo = (nodo != lista->last()) ? lista->next(nodo) : nullptr) {
        GameObject* o = nodo->getElement();
        if (o && !estaEnBajasPendientes(o) && o->estaActivoEnJerarquia() &&
            std::strcmp(nombreDelObjeto(o), nombre) == 0) {
            return o;
        }
    }
    return nullptr;
}

void* serviciosObjetoPorId(int id) {
    if (!g_escena) return nullptr;
    if (g_escena->indicePorIdCoincideConVista()) {
        // El id 0 es el de la raiz, que no esta en la vista plana.
        if (id == 0) return nullptr;
        // Con la vista al dia y sin ids repetidos, el indice del registro da
        // el mismo objeto que el recorrido de la vista: se excluye la raiz y
        // un objeto con baja pendiente no tiene otro con su id detras.
        GameObject* o = g_escena->getObjectByID(id);
        if (!o || o == g_escena->getRoot() || estaEnBajasPendientes(o)) return nullptr;
        return o;
    }
    // Vista sin reconstruir (carga en lote o escena recien vaciada) o ids
    // repetidos: el primer objeto de la vista con ese id.
    auto* lista = g_escena->getGameObjects();
    if (!lista || lista->isEmpty()) return nullptr;
    for (auto* nodo = lista->first(); nodo;
         nodo = (nodo != lista->last()) ? lista->next(nodo) : nullptr) {
        GameObject* o = nodo->getElement();
        if (o && !estaEnBajasPendientes(o) && o->getId() == id) return o;
    }
    return nullptr;
}

void* serviciosObjetoPorEtiqueta(const char* etiqueta) {
    if (!g_escena || !etiqueta) return nullptr;
    const auto& lista = g_escena->obtenerObjetosPorEtiqueta(etiqueta);
    for (GameObject* o : lista) {
        if (o && !estaEnBajasPendientes(o)) return o;
    }
    return nullptr;
}

int serviciosObjetosPorEtiqueta(const char* etiqueta, void** salida, int maxCantidad) {
    if (!g_escena || !etiqueta) return 0;
    const auto& lista = g_escena->obtenerObjetosPorEtiqueta(etiqueta);
    int total = 0;
    for (GameObject* o : lista) {
        if (!o || estaEnBajasPendientes(o)) continue;
        if (salida && total < maxCantidad) salida[total] = o;
        ++total;
    }
    return total;
}

int serviciosCantidadObjetosPorEtiqueta(const char* etiqueta) {
    return serviciosObjetosPorEtiqueta(etiqueta, nullptr, 0);
}

int serviciosObjetosPorNombre(const char* nombre, void** salida, int maxCantidad) {
    if (!g_escena || !nombre) return 0;
    auto* lista = g_escena->getGameObjects();
    if (!lista || lista->isEmpty()) return 0;
    int total = 0;
    for (auto* nodo = lista->first(); nodo;
         nodo = (nodo != lista->last()) ? lista->next(nodo) : nullptr) {
        GameObject* o = nodo->getElement();
        if (!o || estaEnBajasPendientes(o) ||
            std::strcmp(nombreDelObjeto(o), nombre) != 0) {
            continue;
        }
        if (salida && total < maxCantidad) salida[total] = o;
        ++total;
    }
    return total;
}

int serviciosCantidadObjetosPorNombre(const char* nombre) {
    return serviciosObjetosPorNombre(nombre, nullptr, 0);
}

float serviciosDistanciaEntreObjetos(const void* a, const void* b) {
    const GameObject* oa = static_cast<const GameObject*>(a);
    const GameObject* ob = static_cast<const GameObject*>(b);
    if (!oa || !ob) return 0.0f;
    Transform* ta = const_cast<GameObject*>(oa)->getGlobalTransform();
    Transform* tb = const_cast<GameObject*>(ob)->getGlobalTransform();
    if (!ta || !tb) return 0.0f;
    const float* pa = ta->getTranslatef();
    const float* pb = tb->getTranslatef();
    const float dx = pb[0] - pa[0];
    const float dy = pb[1] - pa[1];
    const float dz = pb[2] - pa[2];
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

bool serviciosTeclaSostiene(const char* tecla) {
    return g_input ? g_input->sostiene(tecla) : false;
}

bool serviciosTeclaPresionada(const char* tecla) {
    return g_input ? g_input->presionada(tecla) : false;
}

bool serviciosTeclaSoltada(const char* tecla) {
    return g_input ? g_input->soltada(tecla) : false;
}

float serviciosDeltaMouseX() {
    return g_input ? g_input->deltaMouseX() : 0.0f;
}

float serviciosDeltaMouseY() {
    return g_input ? g_input->deltaMouseY() : 0.0f;
}

bool serviciosBotonMouseSostiene(int boton) {
    return g_input ? g_input->botonMouseSostiene(boton) : false;
}

bool serviciosBotonMousePresionado(int boton) {
    return g_input ? g_input->botonMousePresionado(boton) : false;
}

bool serviciosBotonMouseSoltado(int boton) {
    return g_input ? g_input->botonMouseSoltado(boton) : false;
}

void serviciosFijarCursorBloqueado(bool bloqueado) {
    if (g_input) g_input->fijarCursorBloqueado(bloqueado);
}

bool serviciosCursorBloqueado() {
    return g_input ? g_input->cursorBloqueado() : false;
}

bool serviciosFijarCamaraActiva(void* objetoCamara) {
    if (!g_fijarCamara || !objetoCamara) return false;
    return g_fijarCamara(g_contextoCamara,
                         static_cast<GameObject*>(objetoCamara));
}

void serviciosFijarGravedadGlobal(float x, float y, float z) {
    if (g_fisica) g_fisica->fijarGravedad(x, y, z);
    // La escena guarda su gravedad: si no se actualiza, el valor viejo
    // volveria a la fisica en cuanto alguien toque las propiedades.
    if (g_escena) {
        if (PropiedadesEscena* p = PropiedadesEscenaRaiz::de(g_escena))
            p->fijarGravedad(x, y, z);
    }
}

float serviciosGravedadGlobalEje(int eje) {
    float x = 0.0f;
    float y = -1.0f;
    float z = 0.0f;
    if (g_fisica) g_fisica->gravedad(x, y, z);
    if (eje == 0) return x;
    if (eje == 2) return z;
    return y;
}

bool serviciosAccionActiva(const char* nombre) {
    return (g_input && nombre) ? g_input->accionActiva(nombre) : false;
}

bool serviciosAccionPresionada(const char* nombre) {
    return (g_input && nombre) ? g_input->accionPresionada(nombre) : false;
}

bool serviciosAccionSoltada(const char* nombre) {
    return (g_input && nombre) ? g_input->accionSoltada(nombre) : false;
}

float serviciosAccionValor(const char* nombre) {
    return (g_input && nombre) ? g_input->accionValor(nombre) : 0.0f;
}

void serviciosAccionEje2D(const char* nombre, float* outX, float* outY) {
    float x = 0.0f;
    float y = 0.0f;
    if (g_input && nombre) g_input->accionEje2D(nombre, x, y);
    if (outX) *outX = x;
    if (outY) *outY = y;
}

bool serviciosAccionDefinir(const char* nombre, int tipo) {
    if (!g_input || !nombre || nombre[0] == '\0') return false;
    TipoAccionJuego t = TipoAccionJuego::Digital;
    if (tipo == 1) t = TipoAccionJuego::Eje1D;
    else if (tipo == 2) t = TipoAccionJuego::Eje2D;
    return g_input->mapaAcciones().definirAccion(nombre, t);
}

bool serviciosAccionAgregarBinding(const char* nombre, const char* dispositivo,
                                   const char* codigo, float escala,
                                   int componente) {
    if (!g_input || !nombre || !codigo) return false;
    DispositivoEntrada disp = DispositivoEntrada::Teclado;
    if (dispositivo && dispositivo[0] != '\0') {
        if (!dispositivoEntradaDesdeNombre(dispositivo, disp)) return false;
    }
    BindingEntrada b;
    b.dispositivo = disp;
    b.codigo = codigo;
    b.escala = escala;
    b.componente = componente;
    return g_input->mapaAcciones().agregarBinding(nombre, b);
}

bool serviciosAccionReemplazarBindings(const char* nombre,
                                       const char* dispositivo,
                                       const char* codigo) {
    if (!g_input || !nombre || !codigo) return false;
    DispositivoEntrada disp = DispositivoEntrada::Teclado;
    if (dispositivo && dispositivo[0] != '\0') {
        if (!dispositivoEntradaDesdeNombre(dispositivo, disp)) return false;
    }
    BindingEntrada b;
    b.dispositivo = disp;
    b.codigo = codigo;
    return g_input->mapaAcciones().reemplazarBindings(nombre, b);
}

const char* serviciosAccionUltimaTeclaPresionada() {
    static std::string buffer;
    if (!g_input) {
        buffer.clear();
        return buffer.c_str();
    }
    buffer = g_input->ultimaTeclaPresionada();
    return buffer.c_str();
}

const char* serviciosAccionListarJson() {
    static std::string buffer;
    if (!g_input) {
        buffer = "{\"version\":1,\"acciones\":[]}";
        return buffer.c_str();
    }
    buffer = g_input->mapaAcciones().serializarJson();
    return buffer.c_str();
}

bool serviciosAccionGuardarPerfil(const char* rutaOpcional) {
    if (!g_input) return false;
    return g_input->mapaAcciones().guardarPerfil(
        rutaOpcional ? std::string(rutaOpcional) : std::string());
}

bool serviciosAccionRestablecer() {
    if (!g_input) return false;
    return g_input->mapaAcciones().restablecer();
}

}  // namespace MotorScript
