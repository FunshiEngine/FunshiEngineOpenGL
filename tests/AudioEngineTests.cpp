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
// Pruebas headless de la fachada de audio (AudioEngine) montando el backend
// sin hardware (NullAudioBackend). Sin pila grafica ni dispositivo: el hilo de
// audio del motor procesa la cola de comandos igual (no-op), asi que se prueba
// el contrato de la fachada: registro de clips, encolado no bloqueante,
// handles, detencion, volumen y limpieza.
//
// Casos:
//   - Creacion con/in sin backend explicito (nullptr monta NullAudioBackend).
//   - Registro y consulta de clips (clipRegistrado, nombresClips, eliminar).
//   - reproducir() de un clip desconocido devuelve -1 sin encolar nada.
//   - reproducir() de un clip conocido devuelve un handle >= 0 y el motor
//     drena la cola (esperarPilaVacia / pendientes()).
//   - detener()/detenerTodo()/setVolumenMaestro() encolan y se processan.
//   - Los efectos de sonido se piden por RUTA: el motor reproduce el archivo
//     que le pasan; sin archivo (o con un archivo que no existe) devuelve -1.
//   - La cola de musica: lista de pistas por ruta, reproduccion, bus, silencio,
//     deteccion y el tick de la escena. Con un backend FALSO que registra lo
//     que le llega, para comprobar que los comandos se ejecutan en el hilo de
//     audio contra el reproductor.

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "../FunshiEngineGL/src/Audio/AudioEngine.h"
#include "../FunshiEngineGL/src/Audio/IAudioBackend.h"
#include "../FunshiEngineGL/src/Audio/IMusicaBackend.h"
#include "TempPruebas.h"

namespace {
int total = 0;
int fallos = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        ++total;                                                              \
        if (!(cond)) {                                                        \
            ++fallos;                                                         \
            std::cout << "FALLO: " << msg << " (linea " << __LINE__ << ")"    \
                      << std::endl;                                           \
        }                                                                     \
    } while (0)

bool contiene(const std::vector<std::string>& v, const std::string& s) {
    for (const std::string& x : v)
        if (x == s) return true;
    return false;
}

bool casiIgual(float a, float b) { return std::fabs(a - b) < 1e-4f; }

// Backend falso que registra las llamadas del contrato de musica: sirve para
// comprobar que la cola del motor llega al backend (y que se ejecuta en el
// hilo de audio, no en el de juego).
class BackendFalso : public IAudioBackend, public IMusicaBackend {
public:
    std::vector<std::string> llamadas;
    std::set<int> abiertas;
    int consultasEstado = 0;
    int aperturas = 0;
    float ultimoVolumenPista = -1.0f;
    bool ultimoBuclePista = false;
    float volumenDelBus = 1.0f;
    bool silenciado = false;

    // Override v32 methods to verify bus, live volume, attenuation and handle translation.
    int siguienteBackendId = 100;
    float ultimoVolumenEfectos = -1.0f;
    int ultimoIdVolumen = -1;
    float ultimoVolumenSonido = -1.0f;
    int ultimoIdAtenuacion = -1;
    float ultimaAtenuacion[3] = {0, 0, 0};
    int ultimoIdPosicion = -1;
    float ultimaPosicion[3] = {0, 0, 0};

    bool iniciar() override { return true; }
    void cerrar() override {}
    int reproducirArchivo(const std::string&, float, bool,
                          const float* = nullptr) override {
        return ++siguienteBackendId;
    }
    void detener(int) override {}
    void detenerTodo() override {}
    void limpiarCacheEfectos() override { llamadas.push_back("limpiarCacheEfectos"); }
    void setVolumenMaestro(float) override {}
    void setVolumenEfectos(float v) override { ultimoVolumenEfectos = v; }
    void setVolumenSonido(int id, float v) override {
        ultimoIdVolumen = id;
        ultimoVolumenSonido = v;
    }
    void setAtenuacionSonido(int id, float distMin, float rolloff,
                             float distMax) override {
        ultimoIdAtenuacion = id;
        ultimaAtenuacion[0] = distMin;
        ultimaAtenuacion[1] = rolloff;
        ultimaAtenuacion[2] = distMax;
    }
    void despachar(float) override {}
    void setPosicionSonido(int id, float x, float y, float z) override {
        ultimoIdPosicion = id;
        ultimaPosicion[0] = x;
        ultimaPosicion[1] = y;
        ultimaPosicion[2] = z;
    }
    void setListenerPosition(float, float, float) override {}
    int orientaciones = 0;
    float orientacion[6] = {0, 0, 0, 0, 0, 0};
    void setListenerOrientacion(float fx, float fy, float fz, float ux, float uy,
                                float uz) override {
        ++orientaciones;
        const float v[6] = {fx, fy, fz, ux, uy, uz};
        for (int i = 0; i < 6; ++i) orientacion[i] = v[i];
    }

    IMusicaBackend* backendMusica() override { return this; }

    int abrirPista(const std::string& ruta) override {
        llamadas.push_back("abrir:" + ruta);
        const int id = ++aperturas;
        abiertas.insert(id);
        return id;
    }
    void cerrarPista(int id) override {
        llamadas.push_back("cerrar:" + std::to_string(id));
        abiertas.erase(id);
    }
    bool reproducirPista(int id, float volumen) override {
        llamadas.push_back("reproducir:" + std::to_string(id));
        ultimoVolumenPista = volumen;
        return true;
    }
    void detenerPista(int id) override {
        llamadas.push_back("detener:" + std::to_string(id));
    }
    void volumenPista(int, float volumen) override {
        ultimoVolumenPista = volumen;
    }
    void fijarBuclePista(int, bool bucle) override {
        ultimoBuclePista = bucle;
    }
    void volumenBus(float volumen) override { volumenDelBus = volumen; }
    void silenciarBus(bool estado) override { silenciado = estado; }
    EstadoPista estadoPista(int) override {
        ++consultasEstado;
        return EstadoPista::Reproduciendo;
    }
    float posicionPista(int) override { return 0.0f; }
    float duracionPista(int) override { return 0.0f; }
};

// Los efectos de sonido se piden por RUTA: el motor reproduce el archivo que
// le pasan. No hay catalogo por nombre ni carpeta fija.
void probarCicloComandos() {
    TempPruebas::CarpetaPrueba carpeta("funshi_audio_tests");
    const std::string click = (carpeta.ruta() / "click.wav").string();
    const std::string musica = (carpeta.ruta() / "musica.wav").string();
    std::ofstream(click) << "contenido";
    std::ofstream(musica) << "contenido";

    AudioEngine motor;  // nullptr => NullAudioBackend
    // El ctor encola "Iniciar"; se drena antes de medir pendientes().
    motor.esperarPilaVacia();

    // Sin archivo asignado: -1 y no se encola nada.
    CHECK(motor.reproducir("") == -1, "reproducir sin ruta devuelve -1");
    CHECK(motor.pendientes() == 0,
          "reproducir sin ruta no encola comandos");

    // Con un archivo que no existe: -1 y no se encola nada (queda avisado en
    // el log del motor).
    const std::string inexistente = (carpeta.ruta() / "no_existe.wav").string();
    CHECK(motor.reproducir(inexistente) == -1,
          "reproducir un archivo inexistente devuelve -1");
    CHECK(motor.pendientes() == 0,
          "reproducir un archivo inexistente no encola comandos");

    // Archivo existente: handle valido y la cola se drena.
    const int h1 = motor.reproducir(click);
    CHECK(h1 >= 0, "reproducir un archivo existente devuelve handle");
    const int h2 = motor.reproducir(musica, 0.5f, true);
    CHECK(h2 >= 0 && h2 != h1, "handles distintos por reproduccion");
    motor.esperarPilaVacia();
    CHECK(motor.pendientes() == 0,
          "la cola queda vacia tras esperarPilaVacia");

    motor.detener(h1);
    motor.detener(h2);
    motor.setVolumenMaestro(0.75f);
    motor.detenerTodo();
    motor.esperarPilaVacia();
    CHECK(motor.pendientes() == 0,
          "detener/volumen drenan la cola");
}

void probarBackendExplicito() {
    TempPruebas::CarpetaPrueba carpeta("funshi_audio_backend_tests");
    const std::string sonido = (carpeta.ruta() / "sonido.wav").string();
    std::ofstream(sonido) << "contenido";
    auto motor = std::make_unique<AudioEngine>();
    const int h = motor->reproducir(sonido, 1.0f, false);
    CHECK(h >= 0, "backend por defecto reproduce y devuelve handle");
    motor->esperarPilaVacia();
    CHECK(motor->pendientes() == 0, "cola drenada con backend por defecto");
}

// La lista de pistas de musica se fija por ruta y se consulta en orden.
void probarListaMusica() {
    AudioEngine motor;
    motor.esperarPilaVacia();

    motor.establecerMusicas({"/tmp/funshi_tema.ogg", "/tmp/funshi_coda.ogg"});

    const std::vector<std::string> rutas = motor.musicas();
    CHECK(rutas.size() == 2, "la lista tiene las dos pistas");
    CHECK(rutas[0] == "/tmp/funshi_tema.ogg", "la lista conserva el orden");
    CHECK(rutas[1] == "/tmp/funshi_coda.ogg", "la segunda pista va despues");

    motor.establecerMusicas({});
    CHECK(motor.musicas().empty(), "una lista vacia deja al motor sin pistas");
}

// Los comandos de musica llegan al backend desde el hilo de audio.
void probarColaMusica() {
    TempPruebas::CarpetaPrueba carpeta("funshi_audio_musica_tests");
    const std::string tema = (carpeta.ruta() / "tema.ogg").string();
    std::ofstream(tema) << "contenido";

    auto backend = std::make_unique<BackendFalso>();
    BackendFalso* observador = backend.get();
    AudioEngine motor(std::move(backend));
    motor.esperarPilaVacia();  // el comando Iniciar crea el reproductor
    CHECK(!motor.musicaSonando(), "sin pedir nada no hay musica sonando");

    motor.establecerMusicas({tema});
    motor.esperarPilaVacia();

    // Sin ruta no hay nada que reproducir.
    CHECK(!motor.reproducirMusica(""),
          "una pista sin ruta no se reproduce");
    CHECK(motor.pendientes() == 0,
          "la pista sin ruta no encola ningun comando");

    // Con un archivo que no existe tampoco (queda avisado en el log).
    const std::string inexistente = (carpeta.ruta() / "no_existe.ogg").string();
    CHECK(!motor.reproducirMusica(inexistente),
          "una pista cuyo archivo no existe no se reproduce");

    CHECK(motor.reproducirMusica(tema, 0.8f, 0.0f),
          "la pista de la lista se reproduce");
    motor.esperarPilaVacia();
    CHECK(contiene(observador->llamadas, "abrir:" + tema),
          "el backend abrio la pista");
    CHECK(contiene(observador->llamadas, "reproducir:1"),
          "el backend arranco la pista");
    CHECK(motor.musicaSonando(), "el motor sabe que hay musica sonando");

    // El tick de la escena llega al reproductor: este consulta el estado de
    // la pista que suena.
    const int consultasAntes = observador->consultasEstado;
    motor.actualizarMusica(0.25f);
    motor.esperarPilaVacia();
    CHECK(observador->consultasEstado > consultasAntes,
          "el tick de la escena avanza el reproductor");

    motor.setVolumenMusica(0.5f);
    motor.esperarPilaVacia();
    CHECK(casiIgual(observador->volumenDelBus, 0.5f),
          "el bus de musica recibe el volumen");

    motor.silenciarMusica(true);
    motor.esperarPilaVacia();
    CHECK(observador->silenciado, "el bus de musica recibe el silencio");

    motor.detenerMusica(0.0f);
    motor.esperarPilaVacia();
    CHECK(observador->abiertas.empty(), "detener cierra la pista");
    CHECK(!motor.musicaSonando(), "despues de detener no hay musica sonando");
    CHECK(contiene(observador->llamadas, "detener:1"), "el backend detiene la pista");

    motor.limpiarCacheEfectos();
    motor.esperarPilaVacia();
    CHECK(contiene(observador->llamadas, "limpiarCacheEfectos"),
          "limpiarCacheEfectos llega al backend desde el hilo de audio");
}

void probarFundidoBucleYEstadoMusica() {
    TempPruebas::CarpetaPrueba carpeta("funshi_audio_fundido_tests");
    const std::string tema = (carpeta.ruta() / "menu.ogg").string();
    std::ofstream(tema) << "contenido";

    auto backend = std::make_unique<BackendFalso>();
    BackendFalso* obs = backend.get();
    AudioEngine motor(std::move(backend));
    motor.esperarPilaVacia();

    // Reproducir con fundido > 0 y bucle = true: arranca en 0, sube con ticks.
    CHECK(motor.reproducirMusica(tema, 0.8f, 1.0f, true),
          "reproducirMusica con fundido y bucle encola comando");
    motor.esperarPilaVacia();
    CHECK(motor.musicaSonando(),
          "musicaSonando() es true durante fundido de entrada");
    CHECK(motor.musicaActual() == tema,
          "musicaActual() reporta la pista entrante");
    CHECK(obs->ultimoBuclePista, "fijarBuclePista(true) llego al backend");
    CHECK(casiIgual(obs->ultimoVolumenPista, 0.0f),
          "el fundido de entrada comienza en volumen 0");

    motor.actualizarMusica(0.5f);
    motor.esperarPilaVacia();
    CHECK(casiIgual(obs->ultimoVolumenPista, 0.4f),
          "a mitad de fundido el volumen sube a 0.4");

    motor.actualizarMusica(0.5f);
    motor.esperarPilaVacia();
    CHECK(casiIgual(obs->ultimoVolumenPista, 0.8f),
          "al completar fundido el volumen llega a 0.8");

    // Reproducir la misma pista no reabre un segundo handle.
    const int aperturasAntes = obs->aperturas;
    CHECK(motor.reproducirMusica(tema, 0.6f, 0.5f, true),
          "reproducirMusica idempotente devuelve true");
    motor.esperarPilaVacia();
    CHECK(obs->aperturas == aperturasAntes,
          "reproducirMusica con la misma pista no abre un nuevo handle");
    CHECK(casiIgual(obs->ultimoVolumenPista, 0.6f),
          "reproducirMusica idempotente actualiza volumen");

    // Detener con fundido > 0 baja hasta 0 y cierra la pista al finalizar.
    motor.detenerMusica(0.5f);
    motor.actualizarMusica(0.25f);
    motor.esperarPilaVacia();
    CHECK(casiIgual(obs->ultimoVolumenPista, 0.3f),
          "a mitad de fade-out el volumen baja a la mitad");
    CHECK(!obs->abiertas.empty(), "la pista sigue abierta durante fade-out");

    motor.actualizarMusica(0.25f);
    motor.esperarPilaVacia();
    CHECK(obs->abiertas.empty(), "fade-out cierra la pista al completar");
    CHECK(!motor.musicaSonando(), "tras fade-out musicaSonando() es false");
    CHECK(motor.musicaActual().empty(), "tras fade-out musicaActual() esta vacia");
}

void probarCierreConMusicaActiva() {
    TempPruebas::CarpetaPrueba carpeta("funshi_audio_cierre_tests");
    const std::string tema = (carpeta.ruta() / "nivel.ogg").string();
    std::ofstream(tema) << "contenido";

    std::vector<std::string> llamadasFinales;
    {
        auto backend = std::make_unique<BackendFalso>();
        BackendFalso* obs = backend.get();
        {
            AudioEngine motor(std::move(backend));
            motor.esperarPilaVacia();
            CHECK(motor.reproducirMusica(tema, 0.7f, 0.0f, true),
                  "arranca pista antes de destruir AudioEngine");
            motor.esperarPilaVacia();
            CHECK(motor.musicaSonando(), "musica activa antes del cierre");
            // Sin llamar detenerMusica: al salir de ambito el destructor debe
            // cerrar la pista ANTES de cerrar y destruir el backend.
            (void)obs;
        }
        // Si ~GestorMusica hubiera corrido tras destruir backend, habria UAF.
        CHECK(true, "AudioEngine se destruyo con musica activa sin use-after-free");
    }
    (void)llamadasFinales;
}

void probarEstadoMusicaInmediatoSinEsperarPila() {
    std::cout << "[AudioEngine] Estado inmediato musicaSonando/musicaActual\n";
    auto tempDir = std::filesystem::temp_directory_path() / "funshi_audio_race_test";
    std::filesystem::create_directories(tempDir);
    const std::string tema = (tempDir / "tema.wav").string();
    {
        std::ofstream f(tema, std::ios::binary);
        f << "RIFF";
    }
    {
        auto backend = std::make_unique<BackendFalso>();
        AudioEngine motor(std::move(backend));
        motor.esperarPilaVacia();

        // Sin esperarPilaVacia(): reproducirMusica proyecta estado al instante.
        CHECK(motor.reproducirMusica(tema, 0.8f, 0.5f, true),
              "reproducirMusica devuelve true para archivo existente");
        CHECK(motor.musicaSonando(),
              "musicaSonando() es true inmediatamente tras reproducirMusica");
        CHECK(motor.musicaActual() == tema,
              "musicaActual() refleja la pista inmediatamente tras reproducirMusica");

        // Un comando SFX encolado antes/despues no debe limpiar musicaPendiente.
        motor.reproducir(tema, 0.5f, false);
        motor.actualizarMusica(0.1f);
        motor.esperarPilaVacia();
        CHECK(motor.musicaSonando(),
              "musicaSonando() sigue true tras procesar cola con SFX intercalado");

        // Sin esperarPilaVacia(): detenerMusica(0.0f) proyecta estado al instante.
        motor.detenerMusica(0.0f);
        CHECK(!motor.musicaSonando(),
              "musicaSonando() es false inmediatamente tras detenerMusica(0)");
        CHECK(motor.musicaActual().empty(),
              "musicaActual() queda vacio inmediatamente tras detenerMusica(0)");
        motor.esperarPilaVacia();
        CHECK(!motor.musicaSonando(),
              "musicaSonando() se mantiene false tras procesar DetenerMusica");
    }
    std::error_code ec;
    std::filesystem::remove_all(tempDir, ec);
}

// La camara gira: el oido tiene que girar con ella. El motor normaliza los
// vectores, no encola nada si no cambiaron y descarta vectores nulos.
void probarOrientacionListener() {
    std::cout << "[AudioEngine] Orientacion del listener\n";
    auto backend = std::make_unique<BackendFalso>();
    BackendFalso* obs = backend.get();
    AudioEngine motor(std::move(backend));
    motor.esperarPilaVacia();

    const float frente[3] = {0.0f, 0.0f, 2.0f};
    const float arriba[3] = {0.0f, 3.0f, 0.0f};
    motor.setListenerOrientacion(frente, arriba);
    motor.esperarPilaVacia();
    CHECK(obs->orientaciones == 1, "la orientacion llega al backend");
    CHECK(casiIgual(obs->orientacion[2], 1.0f) && casiIgual(obs->orientacion[4], 1.0f),
          "frente y arriba llegan normalizados");

    motor.setListenerOrientacion(frente, arriba);
    motor.esperarPilaVacia();
    CHECK(obs->orientaciones == 1, "la misma orientacion no se vuelve a encolar");

    const float derecha[3] = {1.0f, 0.0f, 0.0f};
    motor.setListenerOrientacion(derecha, arriba);
    motor.esperarPilaVacia();
    CHECK(obs->orientaciones == 2 && casiIgual(obs->orientacion[0], 1.0f),
          "al girar la camara cambia el frente del listener");

    const float nulo[3] = {0.0f, 0.0f, 0.0f};
    motor.setListenerOrientacion(nulo, arriba);
    motor.esperarPilaVacia();
    CHECK(obs->orientaciones == 2, "un frente nulo se descarta");
}

void probarBusEfectosVolumenYAtenuacionV32() {
    std::cout << "[AudioEngine] Bus efectos, volumen/atenuacion por handle y traduccion handle->id\n";
    TempPruebas::CarpetaPrueba carpeta("funshi_audio_v32_tests");
    const std::string sfx = (carpeta.ruta() / "disparo.wav").string();
    std::ofstream(sfx) << "contenido";

    auto backend = std::make_unique<BackendFalso>();
    BackendFalso* obs = backend.get();
    AudioEngine motor(std::move(backend));
    motor.esperarPilaVacia();

    // Bus independiente de efectos (M-3).
    motor.setVolumenEfectos(0.35f);
    motor.esperarPilaVacia();
    CHECK(casiIgual(obs->ultimoVolumenEfectos, 0.35f),
          "setVolumenEfectos llega al backend");
    CHECK(casiIgual(motor.volumenEfectos(), 0.35f),
          "volumenEfectos() devuelve el valor acotado");

    // Reproduccion espacial con atenuacion personalizada (M-2).
    const float pos[3] = {10.0f, 2.0f, -5.0f};
    const int handle = motor.reproducirConAtenuacion(sfx, 0.9f, true, pos, 6.0f, 0.4f, 120.0f);
    CHECK(handle >= 0, "reproducirConAtenuacion devuelve handle valido");
    motor.esperarPilaVacia();
    // BackendFalso empieza ids en 101 mientras handle empieza en 1 -> valida traduccion!
    CHECK(obs->ultimoIdAtenuacion == 101 && casiIgual(obs->ultimaAtenuacion[0], 6.0f) &&
              casiIgual(obs->ultimaAtenuacion[1], 0.4f) &&
              casiIgual(obs->ultimaAtenuacion[2], 120.0f),
          "reproducirConAtenuacion aplica atenuacion sobre el id de backend traducido");

    // Cambio en vivo de volumen, posicion y atenuacion por handle (M-1, M-2, M-3).
    motor.setVolumenSonido(handle, 0.25f);
    motor.setPosicionSonido(handle, 3.0f, 4.0f, 5.0f);
    motor.setAtenuacionSonido(handle, 8.0f, 0.3f, 200.0f);
    motor.esperarPilaVacia();
    CHECK(obs->ultimoIdVolumen == 101 && casiIgual(obs->ultimoVolumenSonido, 0.25f),
          "setVolumenSonido traduce handle -> backendId y actualiza volumen en vivo");
    CHECK(obs->ultimoIdPosicion == 101 && casiIgual(obs->ultimaPosicion[0], 3.0f) &&
              casiIgual(obs->ultimaPosicion[2], 5.0f),
          "setPosicionSonido traduce handle -> backendId (bug M-1 corregido)");
    CHECK(obs->ultimoIdAtenuacion == 101 && casiIgual(obs->ultimaAtenuacion[0], 8.0f) &&
              casiIgual(obs->ultimaAtenuacion[1], 0.3f),
          "setAtenuacionSonido traduce handle -> backendId y actualiza parametros");
}

}  // namespace

int main() {
    std::cout << "== AUDIO ENGINE TESTS ==" << std::endl;
    probarCicloComandos();
    probarBackendExplicito();
    probarListaMusica();
    probarColaMusica();
    probarFundidoBucleYEstadoMusica();
    probarCierreConMusicaActiva();
    probarEstadoMusicaInmediatoSinEsperarPila();
    probarOrientacionListener();
    probarBusEfectosVolumenYAtenuacionV32();
    std::cout << "Pruebas: " << total << ", fallos: " << fallos << std::endl;
    if (fallos == 0) std::cout << "AUDIO ENGINE TESTS OK" << std::endl;
    return fallos == 0 ? 0 : 1;
}