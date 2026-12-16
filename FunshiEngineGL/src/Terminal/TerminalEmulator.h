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
#ifndef TERMINAL_EMULATOR_H
#define TERMINAL_EMULATOR_H

#include <cstdint>
#include <deque>
#include <string>
#include <vector>

class TerminalEmulator {
public:
    enum class FormaCursor : std::uint8_t { Bloque, Subrayado, Barra };

    struct Celda {
        std::string texto = " ";
        int primerPlano = 7;          // 0..255 cuando !primerPlanoRgb
        int fondo = 0;                // 0..255 cuando fondoDefinido && !fondoRgb
        bool negrita = false;
        bool tenue = false;           // SGR 2 (dim/faint)
        bool cursiva = false;         // SGR 3
        bool subrayado = false;       // SGR 4
        bool inverso = false;         // SGR 7
        bool tachado = false;         // SGR 9
        bool fondoDefinido = false;
        bool primerPlanoRgb = false;  // SGR 38;2;R;G;B
        bool fondoRgb = false;        // SGR 48;2;R;G;B
        std::uint8_t fgR = 229;
        std::uint8_t fgG = 229;
        std::uint8_t fgB = 229;
        std::uint8_t bgR = 20;
        std::uint8_t bgG = 20;
        std::uint8_t bgB = 20;
        // Segunda celda ocupada por un glifo de ancho doble (wcwidth == 2).
        bool continuacionAncha = false;
    };

    TerminalEmulator();

    void redimensionar(unsigned columnas, unsigned filas);
    void procesar(const std::string& bytes);
    std::string tomarRespuestas();

    // Rejilla interna actual (siempre actualizada, util para inspeccion/tests).
    const std::vector<Celda>& celdas() const { return pantalla_; }
    // Rejilla recomendada para pintar: congela el ultimo cuadro completo
    // mientras DEC 2026 (Synchronized Output) esta activo.
    const std::vector<Celda>& celdasVisibles() const;

    // Historial de lineas desplazadas fuera de la pantalla principal.
    const std::deque<std::vector<Celda>>& historial() const { return historial_; }
    void limpiarHistorial() { historial_.clear(); }

    unsigned columnas() const { return columnas_; }
    unsigned filas() const { return filas_; }
    unsigned cursorX() const { return cursorX_; }
    unsigned cursorY() const { return cursorY_; }
    bool cursorVisible() const { return cursorVisible_; }
    FormaCursor formaCursor() const { return formaCursor_; }
    bool enPantallaAlternativa() const { return alternativaActiva_; }
    bool cursorAplicacion() const { return cursorAplicacion_; }
    bool pegadoCorchetes() const { return pegadoCorchetes_; }
    int modoRaton() const { return modoRaton_; }
    bool ratonSgr() const { return ratonSgr_; }
    bool salidaSincronizada() const { return salidaSincronizada_; }

    // Convierte un indice xterm-256 (0..255) a RGB de 8 bits.
    static void resolverColor256(int indice, std::uint8_t& r,
                                 std::uint8_t& g, std::uint8_t& b);

private:
    enum class Estado {
        Texto,
        Escape,
        EscapeIntermedio,
        Csi,
        Osc,
        OscEscape,
        Dcs,
        DcsEscape,
        Apc,
        ApcEscape,
    };

    struct Atributos {
        int primerPlano = 7;
        int fondo = 0;
        bool negrita = false;
        bool tenue = false;
        bool cursiva = false;
        bool subrayado = false;
        bool inverso = false;
        bool tachado = false;
        bool fondoDefinido = false;
        bool primerPlanoRgb = false;
        bool fondoRgb = false;
        std::uint8_t fgR = 229;
        std::uint8_t fgG = 229;
        std::uint8_t fgB = 229;
        std::uint8_t bgR = 20;
        std::uint8_t bgG = 20;
        std::uint8_t bgB = 20;
    };

    struct CursorGuardado {
        unsigned x = 0;
        unsigned y = 0;
        Atributos atr{};
        bool valido = false;
    };

    static constexpr std::size_t kMaxHistorial = 2000;

    unsigned columnas_ = 80;
    unsigned filas_ = 24;
    unsigned cursorX_ = 0;
    unsigned cursorY_ = 0;
    unsigned cursorPrincipalX_ = 0;
    unsigned cursorPrincipalY_ = 0;
    unsigned margenSuperior_ = 0;
    unsigned margenInferior_ = 23;
    Atributos atr_{};
    CursorGuardado cursorGuardado_{};
    bool cursorVisible_ = true;
    FormaCursor formaCursor_ = FormaCursor::Bloque;
    bool wrap_ = true;
    bool alternativaActiva_ = false;
    bool cursorAplicacion_ = false;
    bool pegadoCorchetes_ = false;
    int modoRaton_ = 0;        // 0 = apagado, 1000 / 1002 / 1003
    bool ratonSgr_ = false;    // DEC 1006
    bool salidaSincronizada_ = false;  // DEC 2026
    bool charsetGraficoG0_ = false;
    char intermedioEscape_ = 0;
    unsigned bytesUtf8Restantes_ = 0;
    std::string secuenciaUtf8_;
    std::string ultimoGrafico_;
    Estado estado_ = Estado::Texto;
    std::string secuencia_;
    std::string oscBuffer_;
    std::vector<Celda> pantalla_;
    std::vector<Celda> pantallaPrincipal_;
    std::vector<Celda> pantallaSincronizada_;
    std::deque<std::vector<Celda>> historial_;
    std::string respuestas_;

    Celda celdaConFondoActual() const;
    void reiniciarAtributos();
    void guardarCursor();
    void restaurarCursor();
    void poner(unsigned char byte);
    void escribirGrafico(const std::string& utf8);
    void limpiarMitadAncha(unsigned x, unsigned y);
    void ajustarCursorEscritura(int anchoNecesario);
    void ejecutarCsi(char final);
    void ejecutarSgr(const std::string& cuerpo);
    void ejecutarOsc();
    void limpiarLinea(unsigned modo);
    void limpiarPantalla(unsigned modo);
    void borrarCaracteres(unsigned n);
    void insertarCaracteres(unsigned n);
    void eliminarCaracteres(unsigned n);
    void insertarLineas(unsigned n);
    void eliminarLineas(unsigned n);
    void desplazarArriba(unsigned lineas);
    void desplazarAbajo(unsigned lineas);
    void indiceReverso();
    unsigned indice(unsigned x, unsigned y) const;
    unsigned parametro(std::size_t indice, unsigned defecto) const;
    std::vector<unsigned> parametros() const;
};

#endif
