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
#include "TerminalInterface.h"
#include "TerminalGlifos.h"
#include "../../Terminal/TerminalUnicode.h"
#include "../Tema/FuentesEditor.h"
#include "../Tema/TemaEditor.h"
#include "../WindowNames.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"
#include "../../Localizacion/Localizacion.h"

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <utility>

#if !defined(_WIN32)
#include <unistd.h>
#endif

using Localizacion::Texto;

namespace {

constexpr ImU32 kFondoTerminal = IM_COL32(20, 20, 20, 255);
constexpr ImU32 kTextoDefecto = IM_COL32(229, 229, 229, 255);
constexpr ImU32 kColorSeleccion = IM_COL32(80, 145, 235, 95);

std::string caracterUtf8(unsigned int caracter) {
    std::string resultado;
    if (caracter <= 0x7Fu) {
        resultado.push_back(static_cast<char>(caracter));
    } else if (caracter <= 0x7FFu) {
        resultado.push_back(static_cast<char>(0xC0u | (caracter >> 6)));
        resultado.push_back(static_cast<char>(0x80u | (caracter & 0x3Fu)));
    } else if (caracter <= 0xFFFFu &&
               (caracter < 0xD800u || caracter > 0xDFFFu)) {
        resultado.push_back(static_cast<char>(0xE0u | (caracter >> 12)));
        resultado.push_back(static_cast<char>(0x80u | ((caracter >> 6) & 0x3Fu)));
        resultado.push_back(static_cast<char>(0x80u | (caracter & 0x3Fu)));
    } else if (caracter > 0xFFFFu && caracter <= 0x10FFFFu) {
        resultado.push_back(static_cast<char>(0xF0u | (caracter >> 18)));
        resultado.push_back(static_cast<char>(0x80u | ((caracter >> 12) & 0x3Fu)));
        resultado.push_back(static_cast<char>(0x80u | ((caracter >> 6) & 0x3Fu)));
        resultado.push_back(static_cast<char>(0x80u | (caracter & 0x3Fu)));
    }
    return resultado;
}

void resolverColoresCelda(const TerminalEmulator::Celda& c, ImU32& fg, ImU32& bg,
                          bool& pintarBg) {
    std::uint8_t fr = 229, fgG = 229, fb = 229;
    if (c.primerPlanoRgb) {
        fr = c.fgR;
        fgG = c.fgG;
        fb = c.fgB;
    } else {
        int idx = c.primerPlano;
        if (c.negrita && idx >= 0 && idx <= 7) idx += 8;
        TerminalEmulator::resolverColor256(idx, fr, fgG, fb);
    }

    std::uint8_t br = 20, bgG = 20, bb = 20;
    pintarBg = c.fondoDefinido;
    if (c.fondoDefinido) {
        if (c.fondoRgb) {
            br = c.bgR;
            bgG = c.bgG;
            bb = c.bgB;
        } else {
            TerminalEmulator::resolverColor256(c.fondo, br, bgG, bb);
        }
    }

    if (c.inverso) {
        std::swap(fr, br);
        std::swap(fgG, bgG);
        std::swap(fb, bb);
        pintarBg = true;
    }

    const auto alfaFg = static_cast<std::uint8_t>(c.tenue ? 155 : 255);
    fg = IM_COL32(fr, fgG, fb, alfaFg);
    bg = IM_COL32(br, bgG, bb, 255);
}

int codigoModificadorXterm(const ImGuiIO& io) {
    int mod = 1;
    if (io.KeyShift) mod += 1;
    if (io.KeyAlt) mod += 2;
    if (io.KeyCtrl) mod += 4;
    return mod;
}

std::string secuenciaEspecialXterm(ImGuiKey tecla, int mod, bool cursorApp) {
    auto flechaOHomeEnd = [&](char letra) {
        if (mod == 1) {
            return std::string("\x1b") + (cursorApp ? "O" : "[") + letra;
        }
        return std::string("\x1b[1;") + std::to_string(mod) + letra;
    };
    auto tilde = [&](int codigo) {
        if (mod == 1) return std::string("\x1b[") + std::to_string(codigo) + "~";
        return std::string("\x1b[") + std::to_string(codigo) + ";" +
               std::to_string(mod) + "~";
    };
    auto f1a4 = [&](char letra) {
        if (mod == 1) return std::string("\x1bO") + letra;
        return std::string("\x1b[1;") + std::to_string(mod) + letra;
    };

    switch (tecla) {
        case ImGuiKey_UpArrow: return flechaOHomeEnd('A');
        case ImGuiKey_DownArrow: return flechaOHomeEnd('B');
        case ImGuiKey_RightArrow: return flechaOHomeEnd('C');
        case ImGuiKey_LeftArrow: return flechaOHomeEnd('D');
        case ImGuiKey_Home: return flechaOHomeEnd('H');
        case ImGuiKey_End: return flechaOHomeEnd('F');
        case ImGuiKey_Insert: return tilde(2);
        case ImGuiKey_Delete: return tilde(3);
        case ImGuiKey_PageUp: return tilde(5);
        case ImGuiKey_PageDown: return tilde(6);
        case ImGuiKey_F1: return f1a4('P');
        case ImGuiKey_F2: return f1a4('Q');
        case ImGuiKey_F3: return f1a4('R');
        case ImGuiKey_F4: return f1a4('S');
        case ImGuiKey_F5: return tilde(15);
        case ImGuiKey_F6: return tilde(17);
        case ImGuiKey_F7: return tilde(18);
        case ImGuiKey_F8: return tilde(19);
        case ImGuiKey_F9: return tilde(20);
        case ImGuiKey_F10: return tilde(21);
        case ImGuiKey_F11: return tilde(23);
        case ImGuiKey_F12: return tilde(24);
        default: return {};
    }
}

bool esAsciiSimpleBatch(const std::string& texto) {
    if (texto.size() != 1) return false;
    const auto b = static_cast<unsigned char>(texto[0]);
    return b >= 0x20 && b <= 0x7E;
}

}  // namespace

TerminalInterface::TerminalInterface(bool visible)
    : GeneralUserInterface(WindowNames::Terminal, visible, ImGuiWindowFlags_None) {
#if defined(_WIN32)
    shells_ = {"powershell.exe", "pwsh.exe", "cmd.exe"};
    shellActual_ = "powershell.exe";
#else
    auto agregarSiExiste = [this](const std::string& ruta) {
        if (ruta.empty()) return;
        if (::access(ruta.c_str(), X_OK) != 0) return;
        if (std::find(shells_.begin(), shells_.end(), ruta) == shells_.end()) {
            shells_.push_back(ruta);
        }
    };
    if (const char* envShell = std::getenv("SHELL")) {
        agregarSiExiste(envShell);
    }
    agregarSiExiste("/bin/bash");
    agregarSiExiste("/usr/bin/zsh");
    agregarSiExiste("/bin/zsh");
    agregarSiExiste("/usr/bin/fish");
    agregarSiExiste("/bin/sh");
    if (shells_.empty()) shells_.push_back("/bin/sh");
    shellActual_ = shells_.front();
#endif
    emulador_.redimensionar(80, 24);
}

TerminalInterface::~TerminalInterface() { sesion_.detener(); }

void TerminalInterface::setDirectorioProyecto(const std::string& directorio) {
    if (directorioProyecto_ == directorio) return;
    directorioProyecto_ = directorio;
    if (sesion_.estaActiva()) sesion_.detener();
    sesionIniciada_ = false;
    enfocada_ = false;
    limpiarSeleccion();
    desplazamientoHistorial_ = 0;
}

void TerminalInterface::iniciar() {
    if (directorioProyecto_.empty()) {
        error_ = "No hay un proyecto activo para usar como directorio";
        return;
    }
    error_.clear();
    if (!sesion_.iniciar(shellActual_, directorioProyecto_, columnas_, filas_, error_)) return;
    sesionIniciada_ = true;
    emulador_ = TerminalEmulator{};
    emulador_.redimensionar(columnas_, filas_);
    desplazamientoHistorial_ = 0;
    limpiarSeleccion();
    enfocada_ = true;
}

void TerminalInterface::limpiarSeleccion() {
    seleccionando_ = false;
    tieneSeleccion_ = false;
    selIniCol_ = selIniFila_ = selFinCol_ = selFinFila_ = 0;
}

const TerminalEmulator::Celda* TerminalInterface::celdaVisibleEn(unsigned x, unsigned y) const {
    if (x >= emulador_.columnas() || y >= emulador_.filas()) return nullptr;
    const auto& hist = emulador_.historial();
    const int offset =
        emulador_.enPantallaAlternativa()
            ? 0
            : std::clamp(desplazamientoHistorial_, 0, static_cast<int>(hist.size()));
    const int lineaGlobal = static_cast<int>(hist.size()) - offset + static_cast<int>(y);
    if (lineaGlobal < 0) return nullptr;
    if (lineaGlobal < static_cast<int>(hist.size())) {
        const auto& fila = hist[static_cast<std::size_t>(lineaGlobal)];
        return x < fila.size() ? &fila[x] : nullptr;
    }
    const unsigned yPantalla = static_cast<unsigned>(lineaGlobal - static_cast<int>(hist.size()));
    const auto& rejilla = emulador_.celdasVisibles();
    const std::size_t idx =
        static_cast<std::size_t>(yPantalla) * emulador_.columnas() + x;
    return idx < rejilla.size() ? &rejilla[idx] : nullptr;
}

void TerminalInterface::copiarSeleccionAlPortapapeles() const {
    if (!tieneSeleccion_) return;
    int r0 = selIniFila_, c0 = selIniCol_;
    int r1 = selFinFila_, c1 = selFinCol_;
    if (r0 > r1 || (r0 == r1 && c0 > c1)) {
        std::swap(r0, r1);
        std::swap(c0, c1);
    }
    std::string salida;
    for (int y = r0; y <= r1; ++y) {
        if (y < 0 || y >= static_cast<int>(emulador_.filas())) continue;
        const int colIni = (y == r0) ? std::max(0, c0) : 0;
        const int colFin =
            (y == r1) ? std::min(static_cast<int>(emulador_.columnas()) - 1, c1)
                      : static_cast<int>(emulador_.columnas()) - 1;
        std::string linea;
        for (int x = colIni; x <= colFin; ++x) {
            const auto* c = celdaVisibleEn(static_cast<unsigned>(x),
                                           static_cast<unsigned>(y));
            if (!c || c->continuacionAncha) continue;
            linea += c->texto;
        }
        while (!linea.empty() && linea.back() == ' ') linea.pop_back();
        if (y > r0) salida.push_back('\n');
        salida += linea;
    }
    if (!salida.empty()) ImGui::SetClipboardText(salida.c_str());
}

void TerminalInterface::enviarPegadoPortapapeles() {
    if (!sesion_.estaActiva()) return;
    const char* clip = ImGui::GetClipboardText();
    if (!clip || clip[0] == '\0') return;
    std::string texto;
    texto.reserve(std::strlen(clip) + 16);
    if (emulador_.pegadoCorchetes()) texto += "\x1b[200~";
    for (const char* p = clip; *p != '\0'; ++p) {
        if (*p == '\r' && *(p + 1) == '\n') {
            texto.push_back('\r');
            ++p;
        } else if (*p == '\n') {
            texto.push_back('\r');
        } else {
            texto.push_back(*p);
        }
    }
    if (emulador_.pegadoCorchetes()) texto += "\x1b[201~";
    desplazamientoHistorial_ = 0;
    sesion_.escribir(texto);
}

void TerminalInterface::enviarEventoRaton(int boton, int col1, int fila1,
                                          bool presionado, bool movimiento) {
    if (!sesion_.estaActiva()) return;
    int cb = boton;
    if (movimiento) cb += 32;
    const ImGuiIO& io = ImGui::GetIO();
    if (io.KeyShift) cb += 4;
    if (io.KeyAlt) cb += 8;
    if (io.KeyCtrl) cb += 16;

    if (emulador_.ratonSgr()) {
        std::string seq = "\x1b[<" + std::to_string(cb) + ";" +
                          std::to_string(col1) + ";" + std::to_string(fila1) +
                          (presionado ? "M" : "m");
        sesion_.escribir(seq);
    } else if (col1 <= 223 && fila1 <= 223) {
        const int cod = presionado ? cb : 3;
        std::string seq = "\x1b[M";
        seq.push_back(static_cast<char>(32 + cod));
        seq.push_back(static_cast<char>(32 + col1));
        seq.push_back(static_cast<char>(32 + fila1));
        sesion_.escribir(seq);
    }
}

void TerminalInterface::procesarRatonTerminal(const ImVec2& origen,
                                              float anchoCaracter,
                                              float altoLinea, bool hovered) {
    const ImGuiIO& io = ImGui::GetIO();
    const ImVec2 mouse = io.MousePos;
    const int col = std::clamp(
        static_cast<int>(std::floor((mouse.x - origen.x) / std::max(anchoCaracter, 1.0f))),
        0, static_cast<int>(emulador_.columnas()) - 1);
    const int fila = std::clamp(
        static_cast<int>(std::floor((mouse.y - origen.y) / std::max(altoLinea, 1.0f))),
        0, static_cast<int>(emulador_.filas()) - 1);

    // Clic fuera de la terminal quita el foco del teclado para devolver atajos al editor.
    if (!hovered && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) ||
                     ImGui::IsMouseClicked(ImGuiMouseButton_Right))) {
        enfocada_ = false;
        seleccionando_ = false;
        return;
    }

    const bool modoTuiRaton =
        sesion_.estaActiva() && emulador_.modoRaton() != 0 && !io.KeyShift;

    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        enfocada_ = true;
    }

    if (modoTuiRaton) {
        if (hovered && io.MouseWheel != 0.0f) {
            const int pasos = std::max(1, static_cast<int>(std::round(std::fabs(io.MouseWheel) * 3.0f)));
            const int btnRueda = io.MouseWheel > 0.0f ? 64 : 65;
            for (int i = 0; i < pasos; ++i) {
                enviarEventoRaton(btnRueda, col + 1, fila + 1, true, false);
            }
        }
        const int botones[3] = {ImGuiMouseButton_Left, ImGuiMouseButton_Middle,
                                ImGuiMouseButton_Right};
        const int codigos[3] = {0, 1, 2};
        for (int i = 0; i < 3; ++i) {
            if (hovered && ImGui::IsMouseClicked(botones[i])) {
                ratonBotonActivo_ = codigos[i];
                ratonUltCol_ = col;
                ratonUltFila_ = fila;
                enviarEventoRaton(codigos[i], col + 1, fila + 1, true, false);
            }
            if (ratonBotonActivo_ == codigos[i] && ImGui::IsMouseReleased(botones[i])) {
                enviarEventoRaton(codigos[i], col + 1, fila + 1, false, false);
                ratonBotonActivo_ = -1;
            }
        }
        if (col != ratonUltCol_ || fila != ratonUltFila_) {
            if (ratonBotonActivo_ >= 0 &&
                (emulador_.modoRaton() == 1002 || emulador_.modoRaton() == 1003)) {
                enviarEventoRaton(ratonBotonActivo_, col + 1, fila + 1, true, true);
                ratonUltCol_ = col;
                ratonUltFila_ = fila;
            } else if (hovered && ratonBotonActivo_ < 0 && emulador_.modoRaton() == 1003) {
                enviarEventoRaton(3, col + 1, fila + 1, true, true);
                ratonUltCol_ = col;
                ratonUltFila_ = fila;
            }
        }
        return;
    }

    // Modo normal (shell o Shift mantenido): scrollback + seleccion con raton.
    if (hovered && !emulador_.enPantallaAlternativa() && io.MouseWheel != 0.0f) {
        const int delta = static_cast<int>(std::round(io.MouseWheel * 3.0f));
        const int maxOffset = static_cast<int>(emulador_.historial().size());
        desplazamientoHistorial_ =
            std::clamp(desplazamientoHistorial_ + delta, 0, maxOffset);
    }

    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        seleccionando_ = true;
        tieneSeleccion_ = false;
        selIniCol_ = selFinCol_ = col;
        selIniFila_ = selFinFila_ = fila;
    } else if (seleccionando_ && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        selFinCol_ = col;
        selFinFila_ = fila;
        tieneSeleccion_ = (selIniCol_ != selFinCol_ || selIniFila_ != selFinFila_);
    } else if (seleccionando_) {
        seleccionando_ = false;
    }
}

void TerminalInterface::procesarTecladoTerminal() {
    if (!enfocada_ || !sesion_.estaActiva()) return;
    if (ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel))
        return;

    ImGuiIO& io = ImGui::GetIO();
    // Reclamar teclado e impedir que Escape o Ctrl+1/2/3/Z/Y disparen atajos del editor.
    ImGui::SetNextFrameWantCaptureKeyboard(true);
    if (ImGuiContext* ctx = ImGui::GetCurrentContext()) {
        ctx->WantTextInputNextFrame = 1;
    }

    auto enviar = [&](const std::string& bytes) {
        if (bytes.empty()) return;
        desplazamientoHistorial_ = 0;
        limpiarSeleccion();
        sesion_.escribir(bytes);
    };

    // Portapapeles estandar de terminal: Ctrl+Shift+C / Ctrl+Shift+V / Shift+Insert.
    if (io.KeyCtrl && io.KeyShift && !io.KeyAlt) {
        if (ImGui::IsKeyPressed(ImGuiKey_C, false)) {
            copiarSeleccionAlPortapapeles();
            io.InputQueueCharacters.resize(0);
            return;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_V, false)) {
            enviarPegadoPortapapeles();
            io.InputQueueCharacters.resize(0);
            return;
        }
    }
    if (io.KeyShift && !io.KeyCtrl && !io.KeyAlt &&
        ImGui::IsKeyPressed(ImGuiKey_Insert, false)) {
        enviarPegadoPortapapeles();
        io.InputQueueCharacters.resize(0);
        return;
    }

    // Enter / Shift+Enter / Alt+Enter.
    if (ImGui::IsKeyPressed(ImGuiKey_Enter, true) ||
        ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, true)) {
        if (io.KeyAlt) enviar("\x1b\r");
        else if (io.KeyShift) enviar("\n");
        else enviar("\r");
    }

    // Tab / Shift+Tab (cambio de modo/agente en OpenCode).
    if (ImGui::IsKeyPressed(ImGuiKey_Tab, true)) {
        enviar(io.KeyShift ? "\x1b[Z" : "\t");
    }

    // Backspace y Escape.
    if (ImGui::IsKeyPressed(ImGuiKey_Backspace, true)) {
        if (io.KeyAlt) enviar("\x1b\x7f");
        else if (io.KeyCtrl) enviar("\x08");
        else enviar("\x7f");
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        enviar("\x1b");
    }

    // Flechas, navegacion y teclas de funcion F1..F12 con modificadores xterm.
    const int mod = codigoModificadorXterm(io);
    const bool cursorApp = emulador_.cursorAplicacion();
    const ImGuiKey especiales[] = {
        ImGuiKey_UpArrow,   ImGuiKey_DownArrow, ImGuiKey_LeftArrow,
        ImGuiKey_RightArrow, ImGuiKey_Home,     ImGuiKey_End,
        ImGuiKey_Insert,    ImGuiKey_Delete,    ImGuiKey_PageUp,
        ImGuiKey_PageDown,  ImGuiKey_F1,        ImGuiKey_F2,
        ImGuiKey_F3,        ImGuiKey_F4,        ImGuiKey_F5,
        ImGuiKey_F6,        ImGuiKey_F7,        ImGuiKey_F8,
        ImGuiKey_F9,        ImGuiKey_F10,       ImGuiKey_F11,
        ImGuiKey_F12,
    };
    for (ImGuiKey tecla : especiales) {
        if (ImGui::IsKeyPressed(tecla, true)) {
            enviar(secuenciaEspecialXterm(tecla, mod, cursorApp));
        }
    }

    // Combinaciones Ctrl+A..Z y controles comunes.
    if (io.KeyCtrl && !io.KeyAlt) {
        for (int k = ImGuiKey_A; k <= ImGuiKey_Z; ++k) {
            if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(k), true)) {
                const char ctrlChar = static_cast<char>(k - ImGuiKey_A + 1);
                enviar(std::string(1, ctrlChar));
            }
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Space, true)) {
            enviar(std::string(1, '\0'));
        }
        if (ImGui::IsKeyPressed(ImGuiKey_LeftBracket, true)) {
            enviar("\x1b");
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Backslash, true)) {
            enviar("\x1c");
        }
        if (ImGui::IsKeyPressed(ImGuiKey_RightBracket, true)) {
            enviar("\x1d");
        }
        // Descartar cola de caracteres para no duplicar letras con Ctrl.
        io.InputQueueCharacters.resize(0);
        return;
    }

    // Texto imprimible (ASCII + UTF-8 + Alt+<caracter>) desde InputQueueCharacters.
    if (!io.InputQueueCharacters.empty()) {
        std::string texto;
        for (int i = 0; i < io.InputQueueCharacters.Size; ++i) {
            const unsigned int cp = static_cast<unsigned int>(io.InputQueueCharacters[i]);
            if (cp < 0x20u || cp == 0x7Fu) continue;
            if (io.KeyAlt && !io.KeyCtrl) texto.push_back('\x1b');
            texto += caracterUtf8(cp);
        }
        io.InputQueueCharacters.resize(0);
        if (!texto.empty()) enviar(texto);
    }
}

void TerminalInterface::contentGUI() {
    // Barra de controles de la terminal (proyecto, selector de shell, iniciar/detener).
    std::string nombreProyecto =
        std::filesystem::path(directorioProyecto_).lexically_normal().filename().string();
    if (nombreProyecto.empty() && !directorioProyecto_.empty()) {
        nombreProyecto = std::filesystem::path(directorioProyecto_)
                             .lexically_normal()
                             .parent_path()
                             .filename()
                             .string();
    }
    ImGui::Text(Localizacion::tr(Texto::Proyecto),
                nombreProyecto.empty() ? Localizacion::tr(Texto::SinProyecto)
                                       : nombreProyecto.c_str());
    ImGui::SameLine();
    ImGui::SetNextItemWidth(Ui::px(180.0f));
    if (!sesion_.estaActiva() &&
        ImGui::BeginCombo(Localizacion::etiqueta(Texto::Shell).c_str(),
                          shellActual_.c_str())) {
        for (const std::string& shell : shells_) {
            const bool seleccionada = (shell == shellActual_);
            if (ImGui::Selectable(shell.c_str(), seleccionada)) shellActual_ = shell;
            if (seleccionada) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    if (!sesion_.estaActiva()) {
        if (ImGui::Button(Localizacion::etiqueta(Texto::Iniciar).c_str()))
            iniciarPendiente_ = true;
    } else if (ImGui::Button(Localizacion::etiqueta(Texto::Interrumpir).c_str())) {
        sesion_.escribir("\x03");
    }
    ImGui::SameLine();
    if (sesion_.estaActiva() &&
        ImGui::Button(Localizacion::etiqueta(Texto::CerrarSesion).c_str())) {
        sesion_.detener();
        sesionIniciada_ = false;
        enfocada_ = false;
        emulador_ = TerminalEmulator{};
        emulador_.redimensionar(columnas_, filas_);
        desplazamientoHistorial_ = 0;
        limpiarSeleccion();
    }
    if (!error_.empty()) {
        ImGui::TextColored(TemaEditor::color(TemaEditor::RolColor::Error), "%s",
                           error_.c_str());
    }

    // Medir la rejilla usando la fuente monoespaciada dedicada (Noto Sans Mono).
    ImFont* fuenteMono = FuentesEditor::monoespaciada();
    ImGui::PushFont(fuenteMono);
    const float altoLinea = std::max(1.0f, std::ceil(ImGui::GetTextLineHeight()));
    const float anchoCaracter = std::max(1.0f, std::round(ImGui::CalcTextSize("M").x));
    const ImVec2 disponible = ImGui::GetContentRegionAvail();
    const float padX = Ui::px(8.0f);
    const float padY = Ui::px(6.0f);
    const float areaW = std::max(40.0f, disponible.x - padX * 2.0f);
    const float areaH = std::max(40.0f, disponible.y - padY * 2.0f);

    columnas_ = static_cast<unsigned>(
        std::clamp(std::floor(areaW / anchoCaracter), 20.0f, 500.0f));
    filas_ = static_cast<unsigned>(
        std::clamp(std::floor(areaH / altoLinea), 5.0f, 300.0f));

    if (columnas_ != emulador_.columnas() || filas_ != emulador_.filas()) {
        emulador_.redimensionar(columnas_, filas_);
        if (sesion_.estaActiva()) sesion_.redimensionar(columnas_, filas_);
        limpiarSeleccion();
    }
    if (iniciarPendiente_) {
        iniciarPendiente_ = false;
        iniciar();
    }

    // Drenar siempre la salida pendiente (incluso justo tras cerrarse la shell).
    const std::string nuevaSalida = sesion_.leerSalida();
    if (!nuevaSalida.empty()) {
        const std::size_t histAntes = emulador_.historial().size();
        emulador_.procesar(nuevaSalida);
        if (desplazamientoHistorial_ > 0 && !emulador_.enPantallaAlternativa()) {
            const std::size_t histDespues = emulador_.historial().size();
            if (histDespues > histAntes) {
                desplazamientoHistorial_ = std::min(
                    desplazamientoHistorial_ + static_cast<int>(histDespues - histAntes),
                    static_cast<int>(histDespues));
            }
        }
    }
    const std::string respuestas = emulador_.tomarRespuestas();
    if (sesion_.estaActiva() && !respuestas.empty()) sesion_.escribir(respuestas);

    if (!sesion_.estaActiva()) {
        sesionIniciada_ = false;
        enfocada_ = false;
        if (!panelMostrado_) {
            panelMostrado_ = true;
            emulador_ = TerminalEmulator{};
            emulador_.redimensionar(columnas_, filas_);
            desplazamientoHistorial_ = 0;
            limpiarSeleccion();
        }
        ImGui::PopFont();
        return;
    }
    panelMostrado_ = false;

    if (!sesionIniciada_) {
        ImGui::PopFont();
        return;
    }

    // Foco inicial si se entra a la ventana con sesion activa.
    if (ImGui::IsWindowAppearing() && sesion_.estaActiva()) {
        enfocada_ = true;
    }
    if (!ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)) {
        enfocada_ = false;
    }

    ImGui::PushStyleColor(ImGuiCol_ChildBg, kFondoTerminal);
    ImGui::PushStyleColor(
        ImGuiCol_Border,
        enfocada_ ? ImGui::GetColorU32(ImGuiCol_ButtonActive)
                  : ImGui::GetColorU32(ImGuiCol_Border));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(padX, padY));
    ImGui::BeginChild("TerminalPantalla", ImVec2(0.0f, std::max(40.0f, disponible.y)),
                      ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    if (enfocada_) {
        // Quita el foco/resaltado de navegacion de los controles superiores
        // (Iniciar/Interrumpir/pestanas) para que el cursor quede solo dentro
        // de la terminal mientras se escribe.
        if (ImGuiContext* ctx = ImGui::GetCurrentContext()) {
            ctx->NavCursorVisible = false;
        }
        if (ImGui::IsAnyItemActive()) ImGui::ClearActiveID();
    }

    const ImVec2 origen = ImGui::GetCursorScreenPos();
    const float rejillaW = anchoCaracter * static_cast<float>(emulador_.columnas());
    const float rejillaH = altoLinea * static_cast<float>(emulador_.filas());
    ImDrawList* dibujo = ImGui::GetWindowDrawList();
    dibujo->PushClipRect(origen, ImVec2(origen.x + rejillaW + 1.0f, origen.y + rejillaH + 1.0f),
                         true);

    // Normalizar rango de seleccion si existe.
    int sR0 = selIniFila_, sC0 = selIniCol_, sR1 = selFinFila_, sC1 = selFinCol_;
    if (sR0 > sR1 || (sR0 == sR1 && sC0 > sC1)) {
        std::swap(sR0, sR1);
        std::swap(sC0, sC1);
    }
    auto estaSeleccionada = [&](int x, int y) {
        if (!tieneSeleccion_) return false;
        if (y < sR0 || y > sR1) return false;
        if (y == sR0 && x < sC0) return false;
        if (y == sR1 && x > sC1) return false;
        return true;
    };

    const unsigned cols = emulador_.columnas();
    const unsigned rows = emulador_.filas();

    // Pasada 1: fondos fusionados por tramo horizontal (reduce llamadas y vertices).
    for (unsigned y = 0; y < rows; ++y) {
        const float py = origen.y + altoLinea * static_cast<float>(y);
        unsigned x = 0;
        while (x < cols) {
            const auto* celda = celdaVisibleEn(x, y);
            if (!celda) {
                ++x;
                continue;
            }
            ImU32 fg = kTextoDefecto, bg = kFondoTerminal;
            bool pintarBg = false;
            resolverColoresCelda(*celda, fg, bg, pintarBg);
            if (!pintarBg) {
                ++x;
                continue;
            }
            unsigned fin = x + 1;
            while (fin < cols) {
                const auto* sig = celdaVisibleEn(fin, y);
                if (!sig) break;
                ImU32 sFg = 0, sBg = 0;
                bool sPintar = false;
                resolverColoresCelda(*sig, sFg, sBg, sPintar);
                if (!sPintar || sBg != bg) break;
                ++fin;
            }
            dibujo->AddRectFilled(
                ImVec2(origen.x + anchoCaracter * static_cast<float>(x), py),
                ImVec2(origen.x + anchoCaracter * static_cast<float>(fin), py + altoLinea),
                bg);
            x = fin;
        }
        // Resaltado de seleccion de texto.
        if (tieneSeleccion_) {
            for (unsigned sx = 0; sx < cols; ++sx) {
                if (!estaSeleccionada(static_cast<int>(sx), static_cast<int>(y))) continue;
                unsigned sfin = sx + 1;
                while (sfin < cols &&
                       estaSeleccionada(static_cast<int>(sfin), static_cast<int>(y))) {
                    ++sfin;
                }
                dibujo->AddRectFilled(
                    ImVec2(origen.x + anchoCaracter * static_cast<float>(sx), py),
                    ImVec2(origen.x + anchoCaracter * static_cast<float>(sfin), py + altoLinea),
                    kColorSeleccion);
                sx = sfin;
            }
        }
    }

    // Pasada 2: glifos vectoriales (box-drawing/bloques/Braille), texto en
    // tramos ASCII agrupados y decoraciones (subrayado/tachado).
    std::string run;
    run.reserve(cols);
    for (unsigned y = 0; y < rows; ++y) {
        const float py = origen.y + altoLinea * static_cast<float>(y);
        unsigned x = 0;
        while (x < cols) {
            const auto* celda = celdaVisibleEn(x, y);
            if (!celda || celda->continuacionAncha) {
                ++x;
                continue;
            }
            ImU32 fg = kTextoDefecto, bg = kFondoTerminal;
            bool pintarBg = false;
            resolverColoresCelda(*celda, fg, bg, pintarBg);

            const ImVec2 pos(origen.x + anchoCaracter * static_cast<float>(x), py);
            const bool esEspacio = celda->texto.empty() || celda->texto == " ";
            if (esEspacio) {
                if (celda->subrayado) {
                    dibujo->AddLine(ImVec2(pos.x, py + altoLinea - 1.0f),
                                    ImVec2(pos.x + anchoCaracter, py + altoLinea - 1.0f), fg, 1.0f);
                }
                if (celda->tachado) {
                    dibujo->AddLine(ImVec2(pos.x, py + altoLinea * 0.5f),
                                    ImVec2(pos.x + anchoCaracter, py + altoLinea * 0.5f), fg, 1.0f);
                }
                ++x;
                continue;
            }

            if (esAsciiSimpleBatch(celda->texto)) {
                run.clear();
                const unsigned inicioX = x;
                const bool negrita = celda->negrita;
                const bool subrayado = celda->subrayado;
                const bool tachado = celda->tachado;
                while (x < cols) {
                    const auto* c = celdaVisibleEn(x, y);
                    if (!c || c->continuacionAncha || !esAsciiSimpleBatch(c->texto)) break;
                    ImU32 cFg = 0, cBg = 0;
                    bool cPintar = false;
                    resolverColoresCelda(*c, cFg, cBg, cPintar);
                    if (cFg != fg || c->negrita != negrita ||
                        c->subrayado != subrayado || c->tachado != tachado)
                        break;
                    run.push_back(c->texto[0]);
                    ++x;
                }
                const float runW = anchoCaracter * static_cast<float>(x - inicioX);
                dibujo->AddText(pos, fg, run.c_str(), run.c_str() + run.size());
                if (negrita) {
                    dibujo->AddText(ImVec2(pos.x + 0.6f, pos.y), fg, run.c_str(),
                                    run.c_str() + run.size());
                }
                if (subrayado) {
                    dibujo->AddLine(ImVec2(pos.x, py + altoLinea - 1.0f),
                                    ImVec2(pos.x + runW, py + altoLinea - 1.0f), fg, 1.0f);
                }
                if (tachado) {
                    dibujo->AddLine(ImVec2(pos.x, py + altoLinea * 0.5f),
                                    ImVec2(pos.x + runW, py + altoLinea * 0.5f), fg, 1.0f);
                }
                continue;
            }

            // Glifo Unicode no-ASCII: box-drawing/bloques/Braille vectoriales o texto.
            const char32_t cp = TerminalUnicode::decodificarUtf8(celda->texto);
            const bool esAncho =
                (x + 1 < cols) && celdaVisibleEn(x + 1, y) &&
                celdaVisibleEn(x + 1, y)->continuacionAncha;
            const float wCelda = esAncho ? anchoCaracter * 2.0f : anchoCaracter;
            if (!TerminalGlifos::dibujarVectorial(dibujo, cp, pos, wCelda, altoLinea, fg)) {
                dibujo->AddText(pos, fg, celda->texto.c_str());
                if (celda->negrita) {
                    dibujo->AddText(ImVec2(pos.x + 0.6f, pos.y), fg, celda->texto.c_str());
                }
            }
            if (celda->subrayado) {
                dibujo->AddLine(ImVec2(pos.x, py + altoLinea - 1.0f),
                                ImVec2(pos.x + wCelda, py + altoLinea - 1.0f), fg, 1.0f);
            }
            if (celda->tachado) {
                dibujo->AddLine(ImVec2(pos.x, py + altoLinea * 0.5f),
                                ImVec2(pos.x + wCelda, py + altoLinea * 0.5f), fg, 1.0f);
            }
            x += esAncho ? 2u : 1u;
        }
    }

    // Cursor de la terminal (solo cuando estamos en la vista en vivo).
    if (sesion_.estaActiva() && emulador_.cursorVisible() &&
        (emulador_.enPantallaAlternativa() || desplazamientoHistorial_ == 0)) {
        const unsigned cx = std::min(emulador_.cursorX(), cols - 1);
        const unsigned cy = std::min(emulador_.cursorY(), rows - 1);
        const ImVec2 cp(origen.x + anchoCaracter * static_cast<float>(cx),
                        origen.y + altoLinea * static_cast<float>(cy));
        if (enfocada_) {
            if (ImGuiContext* ctx = ImGui::GetCurrentContext()) {
                ctx->PlatformImeData.WantVisible = true;
                ctx->PlatformImeData.InputPos = cp;
                ctx->PlatformImeData.InputLineHeight = altoLinea;
            }
        }
        const ImU32 colCursor = IM_COL32(235, 235, 235, enfocada_ ? 210 : 120);
        switch (emulador_.formaCursor()) {
            case TerminalEmulator::FormaCursor::Barra:
                dibujo->AddRectFilled(cp, ImVec2(cp.x + std::max(2.0f, Ui::px(2.0f)),
                                                 cp.y + altoLinea),
                                      colCursor);
                break;
            case TerminalEmulator::FormaCursor::Subrayado:
                dibujo->AddRectFilled(
                    ImVec2(cp.x, cp.y + altoLinea - std::max(2.0f, Ui::px(2.0f))),
                    ImVec2(cp.x + anchoCaracter, cp.y + altoLinea), colCursor);
                break;
            case TerminalEmulator::FormaCursor::Bloque:
                if (enfocada_) {
                    dibujo->AddRectFilled(cp, ImVec2(cp.x + anchoCaracter, cp.y + altoLinea),
                                          IM_COL32(230, 230, 230, 120));
                }
                dibujo->AddRect(cp, ImVec2(cp.x + anchoCaracter, cp.y + altoLinea),
                                colCursor);
                break;
        }
    }

    dibujo->PopClipRect();
    ImGui::Dummy(ImVec2(rejillaW, rejillaH));

    const bool hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
    procesarRatonTerminal(origen, anchoCaracter, altoLinea, hovered);

    // Menu contextual con clic derecho cuando la app TUI no captura el raton.
    if (!sesion_.estaActiva() || emulador_.modoRaton() == 0 || ImGui::GetIO().KeyShift) {
        Widgets::comenzarEstiloMenus();
        if (ImGui::BeginPopupContextWindow("##MenuTerminal",
                                            ImGuiPopupFlags_MouseButtonRight)) {
            if (Widgets::opcionMenu("Copiar", ImTextureID_Invalid, "Ctrl+Shift+C", false,
                                    tieneSeleccion_)) {
                copiarSeleccionAlPortapapeles();
            }
            if (Widgets::opcionMenu("Pegar", ImTextureID_Invalid, "Ctrl+Shift+V", false,
                                    sesion_.estaActiva())) {
                enviarPegadoPortapapeles();
            }
            ImGui::Separator();
            if (Widgets::opcionMenu("Limpiar pantalla", ImTextureID_Invalid, "Ctrl+L", false,
                                    sesion_.estaActiva())) {
                emulador_.limpiarHistorial();
                desplazamientoHistorial_ = 0;
                sesion_.escribir("\x0c");
            }
            if (Widgets::opcionMenu("Reiniciar sesion")) {
                iniciarPendiente_ = true;
            }
            ImGui::EndPopup();
        }
        Widgets::terminarEstiloMenus();
    }

    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);
    ImGui::PopFont();

    procesarTecladoTerminal();
}

void TerminalInterface::setContenidoRegistro(std::function<void()> dibujar) {
    contenidoRegistro_ = std::move(dibujar);
}

void TerminalInterface::mostrarRegistro() { elegirRegistro_ = true; }

void TerminalInterface::setBarraRegistro(std::function<void()> dibujar) {
    barraRegistro_ = std::move(dibujar);
}

void TerminalInterface::printGUI() {
    if (!stateGUI) {
        enfocada_ = false;
        return;
    }
    Widgets::comenzarEstilo();
    const bool mostrar = ImGui::Begin(WindowNames::titulo(nameGUI).c_str(), &stateGUI, flagGUI);
    if (mostrar) {
        if (elegirRegistro_) vista_ = 0;
        elegirRegistro_ = false;
        if (!contenidoRegistro_) vista_ = 1;
        const std::string registro = Localizacion::tr(Texto::PestanaRegistro);
        const std::string terminal = Localizacion::tr(Texto::PestanaTerminal);
        const Widgets::Segmento vistas[] = {{ImTextureID_Invalid, registro.c_str(), nullptr},
                                            {ImTextureID_Invalid, terminal.c_str(), nullptr}};
        Widgets::comenzarBarraPanel();
        Widgets::grupoSegmentado("##vistaConsola", vistas, 2, &vista_);
        if (vista_ == 0 && barraRegistro_) {
            ImGui::SameLine(0.0f, Ui::px(12.0f));
            barraRegistro_();
        }
        Widgets::terminarBarraPanel();
        if (vista_ == 0 && contenidoRegistro_) {
            enfocada_ = false;
            ImGui::BeginChild("##ContenidoRegistro");
            contenidoRegistro_();
            ImGui::EndChild();
        } else {
            contentGUI();
        }
    } else {
        enfocada_ = false;
    }
    ImGui::End();
    Widgets::terminarEstilo();
}
