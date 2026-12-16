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
#include "../FunshiEngineGL/src/Terminal/TerminalEmulator.h"

#include <iostream>

namespace {
int total = 0;
int fallos = 0;
#define CHECK(cond, msg) do { ++total; if (!(cond)) { ++fallos; std::cout << "FALLO: " << msg << " (linea " << __LINE__ << ")\n"; } } while (0)
}

int main() {
    TerminalEmulator terminal;
    terminal.redimensionar(8, 4);
    terminal.procesar("abc\rZ\nQ");
    CHECK(terminal.celdas()[0].texto == "Z", "CR posiciona cursor al inicio de fila");
    CHECK(terminal.celdas()[9].texto == "Q", "LF avanza una fila y conserva la columna");
    terminal.procesar("\x1b[2;3Hxy");
    CHECK(terminal.celdas()[10].texto == "x", "H ubica cursor con coordenadas 1-based");
    CHECK(terminal.celdas()[11].texto == "y", "texto contiguo ocupa celdas sucesivas");
    terminal.procesar("\x1b[31;1mR");
    CHECK(terminal.celdas()[12].primerPlano == 1, "SGR aplica color frontal");
    CHECK(terminal.celdas()[12].negrita, "SGR aplica negrita");
    CHECK(terminal.celdas()[10].texto == "x", "pantalla principal mantiene celdas escritas");
    terminal.procesar("\x1b[40mB\x1b[6n");
    CHECK(terminal.celdas()[13].fondoDefinido, "SGR permite fondo negro explicito");
    CHECK(terminal.tomarRespuestas() == "\x1b[2;7R", "DSR devuelve la posicion del cursor");
    terminal.procesar("\x1b[2K");
    CHECK(terminal.celdas()[8].texto == " ", "K limpia la fila actual");
    terminal.procesar("\x1b[?1049hALT");
    CHECK(terminal.enPantallaAlternativa(), "1049h activa pantalla alternativa");
    terminal.procesar("\x1b[?1049l");
    CHECK(!terminal.enPantallaAlternativa(), "1049l restaura pantalla principal");
    CHECK(terminal.celdas()[10].texto == " ", "borrado de fila se conserva al restaurar pantalla");
    terminal.procesar("\x1b[?25l");
    CHECK(!terminal.cursorVisible(), "25l oculta cursor");
    terminal.procesar("\x1b[?25h");
    CHECK(terminal.cursorVisible(), "25h muestra cursor");
    terminal.procesar("\x1b[");
    terminal.procesar("6n");
    CHECK(terminal.cursorY() < terminal.filas(), "secuencia incompleta persiste entre bloques");
    terminal.procesar("ñ");
    CHECK(terminal.celdas()[terminal.cursorY() * terminal.columnas() + terminal.cursorX() - 1].texto == "ñ", "UTF-8 se conserva en una celda");
    terminal.redimensionar(10, 5);
    CHECK(terminal.columnas() == 10 && terminal.filas() == 5, "redimensionado cambia la cuadrilla");
    TerminalEmulator ajuste;
    ajuste.redimensionar(2, 2);
    ajuste.procesar("abñ");
    CHECK(ajuste.celdas()[2].texto == "ñ", "UTF-8 ajusta línea al llegar al borde");

    // CSI 1K (borrar desde el inicio hasta el cursor) con el cursor en wrap
    // pendiente de la ultima fila: cursorX_ vale columnas_ (la posicion se
    // paso de borde y el wrap se difiere), de modo que el extremo derecho es
    // min(cursor, columnas-1); sin esa cota el indice llega al tamaño de la
    // rejilla y sale del vector.
    TerminalEmulator wrap;
    wrap.redimensionar(4, 2);
    wrap.procesar("\x1b[2;1Habcd");
    CHECK(wrap.cursorX() == wrap.columnas(),
          "escribir la ultima columna deja el cursor en wrap pendiente");
    wrap.procesar("\x1b[1K");
    CHECK(wrap.celdas()[7].texto == " ",
          "CSI 1K con wrap pendiente limpia la ultima celda sin salir de la rejilla");
    CHECK(wrap.celdas()[4].texto == " ",
          "CSI 1K con wrap pendiente limpia la fila completa");

    // Resize con pantalla alternativa activa: al salir (1049l) se restaura el
    // cursor de la pantalla principal y debe quedar acotado a la rejilla nueva;
    // un CSI que use ese cursor no debe salir del vector.
    TerminalEmulator alt;
    alt.redimensionar(80, 24);
    alt.procesar("\x1b[21;71H");
    alt.procesar("\x1b[?1049h");
    alt.procesar("\x1b[2;1HX");
    alt.redimensionar(40, 10);
    alt.procesar("\x1b[?1049l");
    CHECK(alt.cursorX() == alt.columnas() - 1 && alt.cursorY() == alt.filas() - 1,
          "restaurar la pantalla principal tras redimensionar acota el cursor");
    alt.procesar("\x1b[1J");
    CHECK(alt.cursorX() < alt.columnas() && alt.cursorY() < alt.filas(),
          "CSI 1J tras la restauracion mantiene el cursor dentro de la rejilla");

    // TrueColor (38;2 / 48;2) y subparametros con ':' no corrompen SGR.
    TerminalEmulator sgr;
    sgr.redimensionar(16, 4);
    sgr.procesar("\x1b[38;2;40;44;52;48;2;10;20;30;2;3;4;7;9mA");
    const auto& ca = sgr.celdas()[0];
    CHECK(ca.texto == "A" && ca.primerPlanoRgb && ca.fgR == 40 && ca.fgG == 44 && ca.fgB == 52,
          "SGR 38;2;R;G;B aplica TrueColor primer plano sin corromper otros codigos");
    CHECK(ca.fondoDefinido && ca.fondoRgb && ca.bgR == 10 && ca.bgG == 20 && ca.bgB == 30,
          "SGR 48;2;R;G;B aplica TrueColor fondo");
    CHECK(ca.tenue && ca.cursiva && ca.subrayado && ca.inverso && ca.tachado,
          "SGR 2/3/4/7/9 aplican tenue, cursiva, subrayado, inverso y tachado");
    sgr.procesar("\x1b[0;38:2::250:120:5;4:3;58:2::1:2:3mB");
    const auto& cb = sgr.celdas()[1];
    CHECK(cb.texto == "B" && cb.primerPlanoRgb && cb.fgR == 250 && cb.fgG == 120 && cb.fgB == 5 &&
              cb.subrayado && !cb.fondoDefinido && !cb.inverso,
          "SGR con subparametros ':' (38:2::R:G:B, 4:3, 58:2) parsea sin ensuciar estado");
    sgr.procesar("\x1b[0;38;5;196;48;5;236mC");
    const auto& cc = sgr.celdas()[2];
    CHECK(!cc.primerPlanoRgb && cc.primerPlano == 196 && cc.fondoDefinido && !cc.fondoRgb &&
              cc.fondo == 236,
          "SGR 38;5 / 48;5 aplica paleta xterm-256");

    // DCS, APC y charset ESC ( B se consumen sin pintar texto basura.
    TerminalEmulator esc;
    esc.redimensionar(16, 4);
    esc.procesar("\x1bP+q544e\x1b\\\x1b_Gi=1;AAAA\x1b\\\x1b(BOK\x1b]11;?\x1b\\");
    CHECK(esc.celdas()[0].texto == "O" && esc.celdas()[1].texto == "K" &&
              esc.celdas()[2].texto == " ",
          "DCS, APC y ESC ( B no imprimen caracteres basura en pantalla");
    CHECK(esc.tomarRespuestas().find("\x1b]11;rgb:") != std::string::npos,
          "OSC 11;? responde color de fondo para deteccion de tema en TUIs");

    // CSI d (VPA), X (ECH), @ (ICH), P (DCH), L (IL), M (DL), b (REP) y ESC 7/8.
    TerminalEmulator csi;
    csi.redimensionar(8, 4);
    csi.procesar("\x1b[2d\x1b[1G-\x1b[3b");
    CHECK(csi.celdas()[8].texto == "-" && csi.celdas()[11].texto == "-" &&
              csi.celdas()[12].texto == " ",
          "CSI d (VPA) y CSI b (REP) posicionan y repiten el ultimo glifo");
    csi.procesar("\x1b[2;2H\x1b[2X");
    CHECK(csi.celdas()[8].texto == "-" && csi.celdas()[9].texto == " " &&
              csi.celdas()[10].texto == " " && csi.celdas()[11].texto == "-",
          "CSI X (ECH) borra N celdas sin mover el resto");
    csi.procesar("\x1b[1;1HABC\x1b[1;2H\x1b[1@Z\x1b[1;3H\x1b[1P");
    CHECK(csi.celdas()[0].texto == "A" && csi.celdas()[1].texto == "Z" &&
              csi.celdas()[2].texto == "C",
          "CSI @ (ICH) y CSI P (DCH) insertan y eliminan caracteres en la fila");
    csi.procesar("\x1b[2;3H\x1b" "7\x1b[4;7H\x1b" "8");
    CHECK(csi.cursorY() == 1 && csi.cursorX() == 2,
          "ESC 7 / ESC 8 guardan y restauran el cursor");

    // Modo 2026 (Synchronized Output) congela celdasVisibles hasta 2026l.
    TerminalEmulator sync;
    sync.redimensionar(8, 2);
    sync.procesar("ANTES");
    sync.procesar("\x1b[?2026h\x1b[1;1HDURANTE");
    CHECK(sync.salidaSincronizada() && sync.celdasVisibles()[0].texto == "A" &&
              sync.celdas()[0].texto == "D",
          "DEC 2026h mantiene el cuadro anterior en celdasVisibles mientras se dibuja");
    sync.procesar("\x1b[?2026l");
    CHECK(!sync.salidaSincronizada() && sync.celdasVisibles()[0].texto == "D",
          "DEC 2026l publica el cuadro completo");

    // Caracteres anchos (wcwidth == 2) ocupan 2 columnas y scrollback conserva lineas.
    TerminalEmulator wide;
    wide.redimensionar(6, 2);
    wide.procesar("\xE6\x97\xA5" "A\r\nL2\r\nL3");
    CHECK(wide.historial().size() == 1 && wide.historial()[0][0].texto == "\xE6\x97\xA5" &&
              wide.historial()[0][1].continuacionAncha && wide.historial()[0][2].texto == "A",
          "caracter CJK ocupa 2 celdas y el desplazamiento guarda la linea en scrollback");

    // Modos DECCKM (1h), Bracketed Paste (2004h) y Mouse SGR (1000h/1006h).
    TerminalEmulator modos;
    modos.procesar("\x1b[?1;1000;1006;2004h");
    CHECK(modos.cursorAplicacion() && modos.modoRaton() == 1000 &&
              modos.ratonSgr() && modos.pegadoCorchetes(),
          "modos privados 1, 1000, 1006 y 2004 se activan correctamente");

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total << " comprobaciones\n";
    return fallos == 0 ? 0 : 1;
}
