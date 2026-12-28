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
#include "AudioEngine.h"

#include "GestorMusica.h"
#include "IAudioBackend.h"
#include "IMusicaBackend.h"
#include "NullAudioBackend.h"

#include "Configuracion/EditorConfig.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <filesystem>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#ifdef __ANDROID__
#include <android/log.h>
#endif

namespace {

// Comando de la cola de audio. El hilo de juego nunca ejecuta audio; solo
// arma comandos y los encola (non-blocking).
enum class TipoComando {
    Iniciar,      // abre el backend (lo maneja el hilo de audio)
    Reproducir,   // clip (ruta), handle, volumen, bucle
    Detener,      // handle
    DetenerTodo,
    LimpiarCacheEfectos,
    Volumen,      // volumen maestro
    VolumenEfectos, // volumen del bus de efectos
    VolumenSonido,  // volumen en vivo de un sonido concreto (handle, volumen)
    AtenuacionSonido, // atenuacion 3D de un sonido concreto (handle, min, rolloff, max)
    PosicionSonido, // reposiciona un sonido activo (handle, x, y, z)
    PosicionListener, // reposiciona el listener (camara) para el audio 3D
    OrientacionListener, // frente (posicion) y arriba (arriba) del listener
    Cierre,       // apaga el hilo
    // --- musica (se ejecutan en el hilo de audio, sobre el reproductor) ---
    EstablecerMusicas, // lista de rutas (en orden) y si se repite
    ReproducirMusica,   // ruta, volumen, duracion del fundido
    DetenerMusica,      // duracion del fundido de salida
    VolumenMusica,      // volumen del bus
    SilenciarMusica,    // silencio del bus
    TickMusica          // deltaTime de la escena
};

struct Comando {
    TipoComando tipo = TipoComando::Iniciar;
    int handle = -1;
    std::string ruta;   // ruta del archivo (clip de efecto o pista de musica)
    std::vector<std::string> rutas; // lista de pistas de musica (en orden)
    float volumen = 1.0f;
    float duracionFundido = 0.0f;
    float deltaTime = 0.0f;
    bool bucle = false;
    bool tienePosicion = false;
    float posicion[3] = {0.f, 0.f, 0.f};
    float arriba[3] = {0.f, 1.f, 0.f};
    bool tieneAtenuacion = false;
    float atenuacion[3] = {4.0f, 0.5f, 150.0f};
    bool silenciado = false;
    bool repetirLista = true;
    std::uint64_t secuenciaMusica = 0;
};

void ejecutarComando(struct AudioEngine::Impl* imp, const Comando& c);

} // namespace

struct AudioEngine::Impl {
    mutable std::mutex mtx;
    std::condition_variable cv;
    std::queue<Comando> pila;
    // Lista de pistas de musica (rutas, en orden de reproduccion).
    std::vector<std::string> musicas;
    bool repetirMusicas = true;
    // handle propio del motor -> id devuelto por el backend.
    std::unordered_map<int, int> handleAId;
    // El backend se declara ANTES de gestorMusica para que gestorMusica se
    // destruya primero y pueda cerrar pistas abiertas sobre un backend valido.
    std::unique_ptr<IAudioBackend> backend;
    // Reproductor de musica. Vive en el hilo de audio (lo crea el comando
    // Iniciar y solo se usa desde ese hilo), asi que su estado no necesita
    // candados.
    std::unique_ptr<GestorMusica> gestorMusica;
    // Estado observable de musica (protegido por mtx junto con las secuencias
    // para evitar lecturas partidas y carreras entre encolar y ejecutar).
    bool musicaSonando = false;
    bool musicaPendiente = false;
    std::string musicaActual;
    std::uint64_t secuenciaMusicaEmitida = 0;
    std::uint64_t secuenciaMusicaProcesada = 0;
    std::thread hilo;
    int proximoHandle = 0;
    bool cerrado = false;
    bool enEjecucion = false;
    bool tieneListener = false;
    float ultimoListener[3] = {0.f, 0.f, 0.f};
    bool tieneOrientacion = false;
    float ultimaOrientacion[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
    float volumenEfectosActual = 1.0f;
    std::unordered_set<std::string> archivosValidados;

    explicit Impl(std::unique_ptr<IAudioBackend> b) : backend(std::move(b)) {}
};

namespace {

void ejecutarComando(AudioEngine::Impl* imp, const Comando& c) {
    if (!imp->backend) return;
    switch (c.tipo) {
        case TipoComando::Iniciar:
            imp->backend->iniciar();
            // El reproductor de musica necesita el backend de musica: se crea
            // aqui, en el hilo de audio, y a partir de aqui solo se usa desde
            // este hilo.
            if (IMusicaBackend* musica = imp->backend->backendMusica()) {
                imp->gestorMusica = std::make_unique<GestorMusica>(*musica);
            }
            break;
        case TipoComando::Reproducir:
            // El handle del motor ya esta asignado; se traduce al id del backend
            // (que puede fallar con 0 si el archivo no existe o no hay driver).
            if (c.handle >= 0) {
                const int id = imp->backend->reproducirArchivo(
                    c.ruta, c.volumen, c.bucle,
                    c.tienePosicion ? c.posicion : nullptr);
                imp->handleAId[c.handle] = id;
                if (id > 0 && c.tieneAtenuacion) {
                    imp->backend->setAtenuacionSonido(
                        id, c.atenuacion[0], c.atenuacion[1], c.atenuacion[2]);
                }
            }
            break;
        case TipoComando::PosicionSonido:
            if (c.handle >= 0) {
                const auto it = imp->handleAId.find(c.handle);
                if (it != imp->handleAId.end() && it->second > 0) {
                    imp->backend->setPosicionSonido(
                        it->second, c.posicion[0], c.posicion[1], c.posicion[2]);
                }
            }
            break;
        case TipoComando::VolumenEfectos:
            imp->backend->setVolumenEfectos(c.volumen);
            break;
        case TipoComando::VolumenSonido:
            if (c.handle >= 0) {
                const auto it = imp->handleAId.find(c.handle);
                if (it != imp->handleAId.end() && it->second > 0) {
                    imp->backend->setVolumenSonido(it->second, c.volumen);
                }
            }
            break;
        case TipoComando::AtenuacionSonido:
            if (c.handle >= 0) {
                const auto it = imp->handleAId.find(c.handle);
                if (it != imp->handleAId.end() && it->second > 0) {
                    imp->backend->setAtenuacionSonido(
                        it->second, c.atenuacion[0], c.atenuacion[1], c.atenuacion[2]);
                }
            }
            break;
        case TipoComando::PosicionListener:
            imp->backend->setListenerPosition(c.posicion[0], c.posicion[1],
                                              c.posicion[2]);
            break;
        case TipoComando::OrientacionListener:
            imp->backend->setListenerOrientacion(c.posicion[0], c.posicion[1],
                                                 c.posicion[2], c.arriba[0],
                                                 c.arriba[1], c.arriba[2]);
            break;
        case TipoComando::Detener:
            if (c.handle >= 0) {
                const auto it = imp->handleAId.find(c.handle);
                if (it != imp->handleAId.end()) {
                    if (it->second > 0) imp->backend->detener(it->second);
                    imp->handleAId.erase(it);
                }
            }
            break;
        case TipoComando::DetenerTodo:
            imp->backend->detenerTodo();
            imp->handleAId.clear();
            break;
        case TipoComando::LimpiarCacheEfectos:
            imp->backend->limpiarCacheEfectos();
            imp->handleAId.clear();
            break;
        case TipoComando::Volumen:
            imp->backend->setVolumenMaestro(c.volumen);
            break;
        case TipoComando::Cierre:
            // Destruir el reproductor de musica ANTES de cerrar el backend para
            // que cierre las pistas abiertas mientras el dispositivo sigue vivo.
            imp->gestorMusica.reset();
            imp->backend->cerrar();
            break;
        // --- musica ---
        case TipoComando::EstablecerMusicas:
            if (imp->gestorMusica) {
                imp->gestorMusica->establecerPistas(c.rutas);
                imp->gestorMusica->establecerRepetirLista(c.repetirLista);
            }
            break;
        case TipoComando::ReproducirMusica:
            if (imp->gestorMusica)
                imp->gestorMusica->reproducir(c.ruta, c.volumen,
                                              c.duracionFundido, c.bucle);
            break;
        case TipoComando::DetenerMusica:
            if (imp->gestorMusica) imp->gestorMusica->detener(c.duracionFundido);
            break;
        case TipoComando::VolumenMusica:
            if (imp->gestorMusica) imp->gestorMusica->volumenBus(c.volumen);
            break;
        case TipoComando::SilenciarMusica:
            if (imp->gestorMusica) imp->gestorMusica->silenciarBus(c.silenciado);
            break;
        case TipoComando::TickMusica:
            if (imp->gestorMusica) imp->gestorMusica->actualizar(c.deltaTime);
            break;
    }
    const bool comandoDeMusica =
        c.tipo == TipoComando::EstablecerMusicas ||
        c.tipo == TipoComando::ReproducirMusica ||
        c.tipo == TipoComando::DetenerMusica ||
        c.tipo == TipoComando::TickMusica ||
        c.tipo == TipoComando::Cierre;
    if (!comandoDeMusica) return;

    const bool sonando = imp->gestorMusica && imp->gestorMusica->sonando();
    const bool enFundido = imp->gestorMusica && imp->gestorMusica->enFundido();
    std::string visible;
    if (imp->gestorMusica) {
        const std::string& siguiente = imp->gestorMusica->pistaSiguiente();
        const std::string& actual = imp->gestorMusica->pistaActual();
        visible = !siguiente.empty() ? siguiente : actual;
    }

    std::lock_guard<std::mutex> lock(imp->mtx);
    if (c.secuenciaMusica > imp->secuenciaMusicaProcesada) {
        imp->secuenciaMusicaProcesada = c.secuenciaMusica;
    }
    if (c.tipo == TipoComando::Cierre) {
        imp->musicaSonando = false;
        imp->musicaPendiente = false;
        imp->musicaActual.clear();
        return;
    }
    // Solo reconciliar con el estado real del backend cuando ya no hay un
    // comando mas nuevo de reproducir/detener esperando en la pila.
    if (imp->secuenciaMusicaProcesada == imp->secuenciaMusicaEmitida) {
        imp->musicaSonando = sonando;
        imp->musicaPendiente = sonando || enFundido;
        imp->musicaActual = std::move(visible);
    }
}

// Hilo de trabajo: proceso comandos y, cada ~200 ms incluso en reposo, llama al
// despacho del backend para recolectar reproducciones que terminaron solas.
void bucleAudio(AudioEngine::Impl* imp) {
    const auto tick = std::chrono::milliseconds(200);
    while (true) {
        Comando c;
        {
            std::unique_lock<std::mutex> lock(imp->mtx);
            imp->cv.wait_for(lock, tick, [imp] {
                return imp->cerrado || !imp->pila.empty();
            });
            if (imp->cerrado && imp->pila.empty()) break;
            if (!imp->pila.empty()) {
                c = std::move(imp->pila.front());
                imp->pila.pop();
                imp->enEjecucion = true;
            }
        }

        if (imp->enEjecucion) ejecutarComando(imp, c);
        if (imp->backend) imp->backend->despachar(0.2f);

        {
            std::lock_guard<std::mutex> lock(imp->mtx);
            imp->enEjecucion = false;
        }
        imp->cv.notify_all();
    }
}

} // namespace

AudioEngine::AudioEngine()
    : AudioEngine(nullptr) {}

AudioEngine::AudioEngine(std::unique_ptr<IAudioBackend> backend)
    : impl_(std::make_unique<Impl>(
          backend ? std::move(backend)
                  : std::make_unique<NullAudioBackend>())) {
    Comando c;
    c.tipo = TipoComando::Iniciar;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->pila.push(std::move(c));
    }
    impl_->hilo = std::thread(bucleAudio, impl_.get());
}

AudioEngine::~AudioEngine() {
    Comando c;
    c.tipo = TipoComando::Cierre;
    c.ruta.clear();
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->cerrado = true;
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_all();
    if (impl_->hilo.joinable()) impl_->hilo.join();
}

int AudioEngine::reproducir(const std::string& ruta, float volumen, bool bucle,
                            const float* posicion) {
    return reproducirConAtenuacion(ruta, volumen, bucle, posicion, -1.0f, -1.0f, -1.0f);
}

int AudioEngine::reproducirConAtenuacion(const std::string& ruta, float volumen,
                                         bool bucle, const float* posicion,
                                         float distMin, float rolloff,
                                         float distMax) {
    if (ruta.empty()) return -1; // sin archivo asignado
    // Ruta relativa: resolver contra la raiz de assets del proyecto (si hay)
    // para que el check de existencia funcione desde cualquier cwd.
    std::string rutaResuelta = ruta;
    if (!std::filesystem::path(ruta).is_absolute() && !EditorConfig::raizAssetsFijada().empty())
        rutaResuelta = EditorConfig::absolutizarRuta(ruta);
    // El archivo se comprueba aqui (hilo de juego) para poder avisar al que
    // lo pidio. Las rutas ya validadas se cachean en memoria para evitar
    // syscalls de disco en cada reproduccion de efectos frecuentes.
    bool yaValidado = false;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        yaValidado = impl_->archivosValidados.count(rutaResuelta) > 0;
    }
    if (!yaValidado) {
        std::error_code ec;
        if (!std::filesystem::is_regular_file(rutaResuelta, ec)) {
#ifdef __ANDROID__
            __android_log_print(ANDROID_LOG_ERROR, "FunshiAudio",
                                "No se reproduce '%s' (resuelta='%s'): el archivo no existe",
                                ruta.c_str(), rutaResuelta.c_str());
#endif
            std::cerr << "[Audio] No se reproduce '" << ruta
                      << "': el archivo no existe\n";
            return -1;
        }
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->archivosValidados.insert(rutaResuelta);
    }
    Comando c;
    c.tipo = TipoComando::Reproducir;
    c.volumen = volumen;
    c.bucle = bucle;
    c.ruta = rutaResuelta;
    if (posicion) {
        c.tienePosicion = true;
        c.posicion[0] = posicion[0];
        c.posicion[1] = posicion[1];
        c.posicion[2] = posicion[2];
    }
    if (distMin > 0.0f && rolloff >= 0.0f) {
        c.tieneAtenuacion = true;
        c.atenuacion[0] = distMin;
        c.atenuacion[1] = rolloff;
        c.atenuacion[2] = (distMax > distMin) ? distMax : (distMin + 1.0f);
    }
    int handle = -1;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        handle = impl_->proximoHandle++;
        c.handle = handle;
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
    return handle;
}

void AudioEngine::detener(int handle) {
    Comando c;
    c.tipo = TipoComando::Detener;
    c.handle = handle;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
}

void AudioEngine::detenerTodo() {
    Comando c;
    c.tipo = TipoComando::DetenerTodo;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
}

void AudioEngine::limpiarCacheEfectos() {
    Comando c;
    c.tipo = TipoComando::LimpiarCacheEfectos;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->archivosValidados.clear();
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
}

void AudioEngine::setVolumenMaestro(float volumen) {
    Comando c;
    c.tipo = TipoComando::Volumen;
    c.volumen = volumen;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
}

void AudioEngine::setVolumenEfectos(float volumen) {
    const float acotado = (volumen < 0.0f) ? 0.0f : volumen;
    Comando c;
    c.tipo = TipoComando::VolumenEfectos;
    c.volumen = acotado;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->volumenEfectosActual = acotado;
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
}

float AudioEngine::volumenEfectos() const {
    std::lock_guard<std::mutex> lock(impl_->mtx);
    return impl_->volumenEfectosActual;
}

void AudioEngine::setVolumenSonido(int handle, float volumen) {
    if (handle < 0) return;
    Comando c;
    c.tipo = TipoComando::VolumenSonido;
    c.handle = handle;
    c.volumen = (volumen < 0.0f) ? 0.0f : volumen;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
}

void AudioEngine::setAtenuacionSonido(int handle, float distMin, float rolloff,
                                      float distMax) {
    if (handle < 0) return;
    Comando c;
    c.tipo = TipoComando::AtenuacionSonido;
    c.handle = handle;
    c.atenuacion[0] = (distMin > 0.01f) ? distMin : 0.01f;
    c.atenuacion[1] = (rolloff >= 0.0f) ? rolloff : 0.0f;
    c.atenuacion[2] =
        (distMax > c.atenuacion[0]) ? distMax : (c.atenuacion[0] + 1.0f);
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
}

void AudioEngine::setPosicionSonido(int handle, float x, float y, float z) {
    Comando c;
    c.tipo = TipoComando::PosicionSonido;
    c.handle = handle;
    c.posicion[0] = x;
    c.posicion[1] = y;
    c.posicion[2] = z;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
}

void AudioEngine::setListenerPosition(float x, float y, float z) {
    Comando c;
    c.tipo = TipoComando::PosicionListener;
    c.posicion[0] = x;
    c.posicion[1] = y;
    c.posicion[2] = z;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        if (impl_->tieneListener &&
            std::fabs(impl_->ultimoListener[0] - x) < 1e-4f &&
            std::fabs(impl_->ultimoListener[1] - y) < 1e-4f &&
            std::fabs(impl_->ultimoListener[2] - z) < 1e-4f) {
            return;
        }
        impl_->tieneListener = true;
        impl_->ultimoListener[0] = x;
        impl_->ultimoListener[1] = y;
        impl_->ultimoListener[2] = z;
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
}

void AudioEngine::setListenerOrientacion(const float frente[3],
                                         const float arriba[3]) {
    if (!frente || !arriba) return;
    const float largoF = std::sqrt(frente[0] * frente[0] + frente[1] * frente[1] +
                                   frente[2] * frente[2]);
    const float largoA = std::sqrt(arriba[0] * arriba[0] + arriba[1] * arriba[1] +
                                   arriba[2] * arriba[2]);
    if (largoF < 1e-6f || largoA < 1e-6f) return;
    Comando c;
    c.tipo = TipoComando::OrientacionListener;
    for (int i = 0; i < 3; ++i) {
        c.posicion[i] = frente[i] / largoF;
        c.arriba[i] = arriba[i] / largoA;
    }
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        bool igual = impl_->tieneOrientacion;
        for (int i = 0; i < 3 && igual; ++i) {
            igual = std::fabs(impl_->ultimaOrientacion[i] - c.posicion[i]) < 1e-4f &&
                    std::fabs(impl_->ultimaOrientacion[3 + i] - c.arriba[i]) < 1e-4f;
        }
        if (igual) return;
        impl_->tieneOrientacion = true;
        for (int i = 0; i < 3; ++i) {
            impl_->ultimaOrientacion[i] = c.posicion[i];
            impl_->ultimaOrientacion[3 + i] = c.arriba[i];
        }
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
}

// ---------------------------------------------------------------------------
// Musica
// ---------------------------------------------------------------------------

void AudioEngine::establecerMusicas(const std::vector<std::string>& rutas,
                                     bool repetir) {
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->musicas = rutas;
        impl_->repetirMusicas = repetir;
    }
    Comando c;
    c.tipo = TipoComando::EstablecerMusicas;
    c.rutas = rutas;
    c.repetirLista = repetir;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
}

std::vector<std::string> AudioEngine::musicas() const {
    std::lock_guard<std::mutex> lock(impl_->mtx);
    return impl_->musicas;
}

bool AudioEngine::reproducirMusica(const std::string& ruta, float volumen,
                                    float duracionFundido, bool bucle) {
    if (ruta.empty()) return false; // sin archivo asignado
    std::string rutaResuelta = ruta;
    if (!std::filesystem::path(ruta).is_absolute() &&
        !EditorConfig::raizAssetsFijada().empty()) {
        rutaResuelta = EditorConfig::absolutizarRuta(ruta);
    }
    // El archivo se comprueba aqui (hilo de juego) para poder avisar al que
    // lo pidio: el backend solo puede fallar en su hilo, y entonces el que
    // reproduce creeria que la pista salio.
    std::error_code ec;
    if (!std::filesystem::is_regular_file(rutaResuelta, ec)) {
        std::cerr << "[Audio] No se reproduce la pista de musica '" << ruta
                  << "': el archivo no existe\n";
        return false;
    }
    Comando c;
    c.tipo = TipoComando::ReproducirMusica;
    c.ruta = rutaResuelta;
    c.volumen = volumen;
    c.duracionFundido = duracionFundido;
    c.bucle = bucle;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        c.secuenciaMusica = ++impl_->secuenciaMusicaEmitida;
        impl_->musicaSonando = true;
        impl_->musicaPendiente = true;
        impl_->musicaActual = rutaResuelta;
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
    return true;
}

bool AudioEngine::musicaSonando() const {
    if (!impl_) return false;
    std::lock_guard<std::mutex> lock(impl_->mtx);
    return impl_->musicaSonando;
}

std::string AudioEngine::musicaActual() const {
    if (!impl_) return {};
    std::lock_guard<std::mutex> lock(impl_->mtx);
    return impl_->musicaActual;
}

void AudioEngine::detenerMusica(float duracionFundido) {
    Comando c;
    c.tipo = TipoComando::DetenerMusica;
    c.duracionFundido = duracionFundido;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        c.secuenciaMusica = ++impl_->secuenciaMusicaEmitida;
        impl_->musicaPendiente = true;
        if (duracionFundido <= 0.0f) {
            impl_->musicaSonando = false;
            impl_->musicaActual.clear();
        }
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
}

void AudioEngine::setVolumenMusica(float volumen) {
    Comando c;
    c.tipo = TipoComando::VolumenMusica;
    c.volumen = volumen;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
}

void AudioEngine::silenciarMusica(bool silenciado) {
    Comando c;
    c.tipo = TipoComando::SilenciarMusica;
    c.silenciado = silenciado;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
}

void AudioEngine::actualizarMusica(float deltaTime) {
    if (deltaTime < 0.0f || !impl_) return;
    Comando c;
    c.tipo = TipoComando::TickMusica;
    c.deltaTime = deltaTime;
    {
        std::lock_guard<std::mutex> lock(impl_->mtx);
        if (!impl_->musicaSonando && !impl_->musicaPendiente) {
            return;
        }
        impl_->pila.push(std::move(c));
    }
    impl_->cv.notify_one();
}

void AudioEngine::esperarPilaVacia() {
    std::unique_lock<std::mutex> lock(impl_->mtx);
    // Con el motor cerrado ya nobody drena la cola: seguir esperando seria
    // esperar forever.
    impl_->cv.wait(lock, [this] {
        return impl_->cerrado || (impl_->pila.empty() && !impl_->enEjecucion);
    });
}

std::size_t AudioEngine::pendientes() const {
    std::lock_guard<std::mutex> lock(impl_->mtx);
    return impl_->pila.size() + (impl_->enEjecucion ? 1u : 0u);
}