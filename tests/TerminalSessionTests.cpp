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
// Pruebas headless de TerminalSession: la E/S REAL del pseudo-terminal.
//
// - POSIX: forkpty()/read()/write() sobre un maestro de PTY (enlaza -lutil).
// - Windows: ConPTY (CreatePseudoConsole + CreateProcess) con cmd.exe.
//
// Los rechazos deterministicos (shell vacia, directorio inexistente) no
// dependen de una shell real. La prueba de E/S lanza una shell por plataforma,
// escribe un comando con una marca inequivoca y drena la salida hasta que la
// marca aparece o vence un deadline, para que la suite nunca se cuelgue. Si
// ConPTY no esta disponible el test sale con 77 (ctest lo reporta como skip).

#include "../FunshiEngineGL/src/Terminal/BufferSalidaTerminal.h"
#include "../FunshiEngineGL/src/Terminal/TerminalSession.h"

#include "TempPruebas.h"

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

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

constexpr char kMarca[] = "FUNSHI_PTY_OK";

#ifndef _WIN32
// Marca que la shell solo imprime al recibir la senal de parada, para probar
// que la salida emitida DURANTE detener() no se pierde.
constexpr char kMarcaFinal[] = "FUNSHI_FIN_HUP";

std::string comandoFinal() {
    return std::string("trap 'printf \"") + kMarcaFinal + "\\n\"' HUP\n";
}
#endif

// La marca puede aparecer primero en el eco de la propia linea de entrada
// ("echo FUNSHI_PTY_OK"); esa ocurrencia va precedida por "echo ". La marca
// emitida como SALIDA del comando no lleva ese prefijo (la precede el prompt o
// un salto de linea). Buscar una ocurrencia sin el prefijo prueba que el
// comando corrio de verdad y su salida llego por el pseudo-terminal.
bool marcaEsSalida(const std::string& salida) {
    std::size_t pos = salida.find(kMarca);
    while (pos != std::string::npos) {
        const std::size_t ini = pos >= 5 ? pos - 5 : 0;
        if (salida.substr(ini, pos - ini) != "echo ") return true;
        pos = salida.find(kMarca, pos + 1);
    }
    return false;
}

std::string shellDeLaPlataforma() {
#if defined(_WIN32)
    return "cmd.exe";
#else
    return "/bin/sh";
#endif
}

std::string comandoDeMarca() {
    const std::string base = std::string("echo ") + kMarca;
#if defined(_WIN32)
    return base + "\r\n";
#else
    return base + "\n";
#endif
}

// Drena la sesion acumulando lo leido hasta que aparece la marca o vence el
// deadline (en milisegundos).
std::string leerHastaMarca(TerminalSession& sesion, int ms) {
    std::string acumulado;
    const auto limite =
        std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
    while (std::chrono::steady_clock::now() < limite) {
        acumulado += sesion.leerSalida();
        if (marcaEsSalida(acumulado)) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    return acumulado;
}

// Corre detener() en su propio hilo y espera a un deadline. Si no regresa, se
// abandona el hilo: la implementacion puede quedar bloqueada cerrando el
// maestro del PTY con el hilo lector todavia bloqueado en read(). Quien llama
// debe terminar el proceso sin destructores cuando devuelve false, porque el
// hilo abandonado sigue usando la sesion.
bool detenerConTimeout(TerminalSession& sesion, int ms) {
    auto terminado = std::make_shared<std::atomic<bool>>(false);
    std::thread hilo([&sesion, terminado]() {
        sesion.detener();
        terminado->store(true, std::memory_order_release);
    });
    const auto limite =
        std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
    while (!terminado->load(std::memory_order_acquire) &&
           std::chrono::steady_clock::now() < limite) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    const bool completo = terminado->load(std::memory_order_acquire);
    if (completo)
        hilo.join();
    else
        hilo.detach();
    return completo;
}
// Modelo de referencia del recorte: una cadena a la que se agrega al final
// y, al pasarse del maximo, se le borra el frente desde el byte que queda a
// `maximo` del final, retrocediendo sobre los bytes de continuacion UTF-8 que
// lo preceden. Cuenta los bytes que desplaza al borrar el frente.
struct SalidaReferencia {
    std::size_t maximo;
    std::string datos;
    unsigned long long movidos = 0;

    void agregar(const char* p, std::size_t n) {
        datos.append(p, n);
        if (datos.size() <= maximo) return;
        std::size_t corte = datos.size() - maximo;
        while (corte > 0 && (static_cast<unsigned char>(datos[corte - 1]) & 0xC0) == 0x80)
            --corte;
        movidos += datos.size() - corte;
        datos.erase(0, corte);
    }
    std::string extraer() {
        std::string r;
        r.swap(datos);
        return r;
    }
};

// Flujo UTF-8 valido con ASCII y codepoints de 2, 3 y 4 bytes mezclados.
std::string flujoUtf8(std::size_t bytes, unsigned semilla) {
    static const char* piezas[] = {"a", "Z", "\n", "\xC3\xB1", "\xE2\x82\xAC",
                                   "\xF0\x9F\x98\x80", "0", "\xCE\xA9"};
    std::string s;
    unsigned x = semilla;
    while (s.size() < bytes) {
        x = x * 1103515245u + 12345u;
        s += piezas[(x >> 16) % 8];
    }
    return s;
}

// El anillo conserva exactamente lo mismo que el modelo para cualquier
// tamano de bloque y lectura intercalada, y al llenarse no desplaza lo
// guardado por cada bloque nuevo.
void probarBufferSalida() {
    {
        BufferSalidaTerminal vacio(8);
        CHECK(vacio.vacio() && vacio.extraer().empty(), "un buffer nuevo esta vacio");
        vacio.agregar("abc", 3);
        CHECK(vacio.tamano() == 3 && vacio.extraer() == "abc" && vacio.vacio(),
              "extraer devuelve lo agregado y vacia el buffer");
        vacio.agregar("0123456789", 10);
        CHECK(vacio.extraer() == "23456789", "con el maximo superado quedan los ultimos bytes");
        vacio.agregar("xy", 2);
        vacio.agregar("", 0);
        CHECK(vacio.extraer() == "xy", "tras extraer se vuelve a llenar desde vacio");
    }
    {
        // El corte cae despues de bytes de continuacion: se conservan.
        BufferSalidaTerminal corte(4);
        const std::string texto = "ab\xC3\xB1" "cd";  // a b C3 B1 c d
        corte.agregar(texto.data(), texto.size());
        SalidaReferencia ref{4};
        ref.agregar(texto.data(), texto.size());
        CHECK(corte.extraer() == ref.extraer(),
              "el corte junto a un codepoint coincide con el modelo");
    }
    const std::size_t maximos[] = {1, 5, 64, 1000, 4096};
    const std::size_t bloques[] = {1, 3, 7, 100, 4096, 10000};
    for (std::size_t maximo : maximos) {
        for (std::size_t bloque : bloques) {
            const std::string flujo = flujoUtf8(maximo * 5 + 777, static_cast<unsigned>(maximo + bloque));
            BufferSalidaTerminal anillo(maximo);
            SalidaReferencia ref{maximo};
            bool iguales = true;
            std::size_t vuelta = 0;
            for (std::size_t i = 0; i < flujo.size(); i += bloque) {
                const std::size_t n = std::min(bloque, flujo.size() - i);
                anillo.agregar(flujo.data() + i, n);
                ref.agregar(flujo.data() + i, n);
                if (anillo.tamano() != ref.datos.size()) iguales = false;
                // Lecturas intercaladas cada tanto, como la ventana abierta.
                if (++vuelta % 7 == 0 && anillo.extraer() != ref.extraer()) iguales = false;
            }
            if (anillo.extraer() != ref.extraer()) iguales = false;
            CHECK(iguales, "el anillo coincide con el modelo (maximo " + std::to_string(maximo) +
                               ", bloque " + std::to_string(bloque) + ")");
        }
    }
    {
        // Ventana cerrada: 8 MiB en bloques de 4 KiB sin leer. El modelo
        // desplaza casi un MiB por bloque; el anillo solo copia al crecer.
        const std::size_t maximo = BufferSalidaTerminal::kMaximoPorDefecto;
        const std::string bloque = flujoUtf8(4096, 7).substr(0, 4096);
        BufferSalidaTerminal anillo;
        SalidaReferencia ref{maximo};
        for (int i = 0; i < 2048; ++i) {
            anillo.agregar(bloque.data(), bloque.size());
            ref.agregar(bloque.data(), bloque.size());
        }
        CHECK(anillo.tamano() == ref.datos.size() &&
                  anillo.tamano() <= maximo + BufferSalidaTerminal::kRetrocesoMaximo,
              "8 MiB sin leer dejan el ultimo MiB");
        CHECK(anillo.bytesMovidos() < 2 * maximo,
              "el anillo lleno no desplaza lo guardado por bloque");
        CHECK(ref.movidos > 1000ull * maximo, "el modelo desplaza el MiB en cada bloque");
        CHECK(anillo.extraer() == ref.extraer(), "lo conservado coincide con el modelo");
    }
}
} // namespace

int main() {
    probarBufferSalida();

    TempPruebas::CarpetaPrueba carpeta("funshi_terminal_session_tests");
    const std::string directorio = carpeta.ruta().string();

    // 1. Shell vacia: rechazo determinista, sin shell de por medio.
    {
        TerminalSession sesion;
        std::string error;
        const bool ok = sesion.iniciar("", directorio, 80, 24, error);
        CHECK(!ok, "iniciar con shell vacia devuelve false");
        CHECK(!error.empty(), "iniciar con shell vacia deja error no vacio");
    }

    // 2. Directorio inexistente: rechazo determinista.
    {
        TerminalSession sesion;
        std::string error;
        const std::string inexistente =
            (carpeta.ruta() / "no" / "existe" / "funshi").string();
        const bool ok =
            sesion.iniciar(shellDeLaPlataforma(), inexistente, 80, 24, error);
        CHECK(!ok, "iniciar con directorio inexistente devuelve false");
        CHECK(!error.empty(),
              "iniciar con directorio inexistente deja error no vacio");
    }

    // 3. E/S real sobre el pseudo-terminal.
    TerminalSession sesion;
    std::string error;
    const bool ok =
        sesion.iniciar(shellDeLaPlataforma(), directorio, 80, 24, error);
    if (!ok && error.find("ConPTY no está disponible") != std::string::npos) {
        std::cout << "SKIP: " << error << std::endl;
        return 77;
    }
    CHECK(ok, "iniciar E/S real: la sesion arranca (" + error + ")");
    if (ok) {
        CHECK(sesion.estaActiva(), "estaActiva() es true tras iniciar");
        CHECK(sesion.escribir(comandoDeMarca()),
              "escribir devuelve true con la sesion activa");

        const std::string salida = leerHastaMarca(sesion, 10000);
        CHECK(marcaEsSalida(salida),
              "la marca de la salida del comando aparece en el PTY");

        // 5. detener() acotado: no debe colgarse.
        const bool detenida = detenerConTimeout(sesion, 10000);
        CHECK(detenida, "detener() regresa dentro del deadline");
        if (!detenida) {
            std::cout << "FALLOS: detener() no regreso en el deadline; "
                         "terminando sin esperar al hilo bloqueado\n";
            std::cout.flush();
            std::_Exit(1);
        }

        // 6. leerSalida() despues de detener() no debe crashear.
        const std::string sobrante = sesion.leerSalida();
        (void)sobrante;
        CHECK(true, "leerSalida() tras detener() no crashea");

        // 4. Escribir tras detener() es rechazado.
        CHECK(!sesion.escribir("x"), "escribir tras detener() devuelve false");
    }

#ifndef _WIN32
    // 7. La salida emitida DURANTE detener() no se pierde. La shell instala un
    //    trap que imprime una marca al recibir la senal de parada; el lector
    //    debe drenar ese ultimo tramo en lugar de descartarlo, y detener() debe
    //    regresar sin colgarse pese a la salida en vuelo. cmd.exe no tiene un
    //    equivalente a trap/senales, por eso la comprobacion es POSIX.
    {
        TerminalSession sesionParada;
        std::string errorParada;
        const bool okParada = sesionParada.iniciar(shellDeLaPlataforma(),
                                                   directorio, 80, 24,
                                                   errorParada);
        CHECK(okParada, "iniciar sesion de salida final (" + errorParada + ")");
        if (okParada) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            sesionParada.escribir(comandoFinal());
            std::this_thread::sleep_for(std::chrono::milliseconds(200));

            const bool detenida = detenerConTimeout(sesionParada, 10000);
            CHECK(detenida,
                  "detener() con salida en vuelo regresa dentro del deadline");
            if (!detenida) {
                std::cout << "FALLOS: detener() no regreso con salida en "
                             "vuelo; terminando sin esperar al hilo\n";
                std::cout.flush();
                std::_Exit(1);
            }

            const std::string restante = sesionParada.leerSalida();
            CHECK(restante.find(kMarcaFinal) != std::string::npos,
                  "la salida emitida durante detener() no se pierde");
        }
    }

    // 8. detener() con emision continua que ignora SIGHUP: el lector tiene una
    //    ventana absoluta de gracia y el join espera con deadline escalando a
    //    SIGKILL, asi que detener() regresa aunque la shell no muera con
    //    SIGHUP y siga escribiendo. Contra el codigo previo a la ventana
    //    absoluta, el join se colgaba porque cada tramo de salida reiniciaba
    //    la espera.
    {
        TerminalSession sesionSorda;
        std::string errorSorda;
        const bool okSorda = sesionSorda.iniciar(shellDeLaPlataforma(),
                                                 directorio, 80, 24,
                                                 errorSorda);
        CHECK(okSorda, "iniciar sesion de emision continua (" + errorSorda + ")");
        if (okSorda) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            sesionSorda.escribir(
                "trap '' HUP\nwhile :; do echo FLUJO_CONTINUO; done\n");
            std::this_thread::sleep_for(std::chrono::milliseconds(500));

            const bool detenida = detenerConTimeout(sesionSorda, 15000);
            CHECK(detenida,
                  "detener() con shell sorda que emite sin parar regresa "
                  "dentro del deadline");
            if (!detenida) {
                std::cout << "FALLOS: detener() no regreso con shell sorda; "
                             "terminando sin esperar al hilo\n";
                std::cout.flush();
                std::_Exit(1);
            }
        }
    }

    // 9. Entorno TERM/COLORTERM para TUIs modernas y escritura segura tras exit (sin SIGPIPE).
    {
        TerminalSession sesionEnv;
        std::string errorEnv;
        const bool okEnv = sesionEnv.iniciar(shellDeLaPlataforma(), directorio,
                                             80, 24, errorEnv);
        CHECK(okEnv, "iniciar sesion para verificar TERM/COLORTERM (" + errorEnv + ")");
        if (okEnv) {
            sesionEnv.escribir("printf 'ENV:%s:%s\\n' \"$TERM\" \"$COLORTERM\"\nexit 0\n");
            std::string salidaEnv;
            const auto limite =
                std::chrono::steady_clock::now() + std::chrono::milliseconds(5000);
            while (std::chrono::steady_clock::now() < limite) {
                salidaEnv += sesionEnv.leerSalida();
                if (salidaEnv.find("ENV:xterm-256color:truecolor") != std::string::npos &&
                    !sesionEnv.estaActiva())
                    break;
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            }
            CHECK(salidaEnv.find("ENV:xterm-256color:truecolor") != std::string::npos,
                  "la shell hereda TERM=xterm-256color y COLORTERM=truecolor");
            // Escribir cuando el hijo ya termino no debe disparar SIGPIPE.
            (void)sesionEnv.escribir("despues_de_exit\n");
            CHECK(true, "escribir tras salida del proceso hijo no dispara SIGPIPE");
            CHECK(detenerConTimeout(sesionEnv, 5000),
                  "detener() tras salida limpia regresa rapido");
        }
    }

    // 10. Salida sin drenar (la ventana de la terminal cerrada): la sesion
    //     guarda solo el ultimo MiB y no pierde la salida mas reciente. La
    //     shell emite unos 2 MiB y sale; recien entonces se lee todo junto.
    {
        TerminalSession sesionLarga;
        std::string errorLarga;
        const bool okLarga = sesionLarga.iniciar(shellDeLaPlataforma(), directorio,
                                                 80, 24, errorLarga);
        CHECK(okLarga, "iniciar sesion de salida larga (" + errorLarga + ")");
        if (okLarga) {
            sesionLarga.escribir(
                "head -c 2000000 /dev/zero | tr '\\000' 'a'; echo; echo FIN_DEL_FLUJO; exit 0\n");
            const auto limite =
                std::chrono::steady_clock::now() + std::chrono::milliseconds(20000);
            while (sesionLarga.estaActiva() && std::chrono::steady_clock::now() < limite)
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            CHECK(!sesionLarga.estaActiva(), "la shell de salida larga termina");
            const std::string guardada = sesionLarga.leerSalida();
            CHECK(guardada.size() == 1024u * 1024u,
                  "sin drenar se conserva exactamente el ultimo MiB de salida ASCII");
            const std::size_t marca = guardada.rfind("FIN_DEL_FLUJO");
            CHECK(marca != std::string::npos && guardada.size() - marca <= 64,
                  "la salida mas reciente esta al final de lo conservado");
            CHECK(marca != std::string::npos && marca > 1000 &&
                      guardada.compare(marca - 1000, 1000, std::string(998, 'a') + "\r\n") == 0,
                  "lo conservado antes de la marca es el final del flujo, en orden");
            CHECK(sesionLarga.leerSalida().empty(), "leer de nuevo no repite la salida");
            CHECK(detenerConTimeout(sesionLarga, 5000), "detener() tras la salida larga");
        }
    }
#endif

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones\n";
    return fallos == 0 ? 0 : 1;
}
