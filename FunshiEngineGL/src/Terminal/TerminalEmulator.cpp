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
#include "TerminalEmulator.h"
#include "TerminalUnicode.h"

#include <algorithm>
#include <cstdlib>

namespace {

TerminalEmulator::Celda celdaVacia() { return {}; }

std::string mapearGraficoDec(char c) {
    switch (c) {
        case 'j': return "\xE2\x94\x98";  // ┘
        case 'k': return "\xE2\x94\x90";  // ┐
        case 'l': return "\xE2\x94\x8C";  // ┌
        case 'm': return "\xE2\x94\x94";  // └
        case 'n': return "\xE2\x94\xBC";  // ┼
        case 'q': return "\xE2\x94\x80";  // ─
        case 't': return "\xE2\x94\x9C";  // ├
        case 'u': return "\xE2\x94\xA4";  // ┤
        case 'v': return "\xE2\x94\xB4";  // ┴
        case 'w': return "\xE2\x94\xAC";  // ┬
        case 'x': return "\xE2\x94\x82";  // │
        case 'a': return "\xE2\x96\x92";  // ▒
        case '`': return "\xE2\x97\x86";  // ◆
        case '~': return "\xC2\xB7";      // ·
        default: return std::string(1, c);
    }
}

std::vector<unsigned> dividirSubparametros(const std::string& token) {
    std::vector<unsigned> res;
    std::size_t pos = 0;
    while (pos <= token.size()) {
        const std::size_t sep = token.find(':', pos);
        const std::string sub =
            token.substr(pos, sep == std::string::npos ? sep : sep - pos);
        res.push_back(sub.empty()
                          ? 0u
                          : static_cast<unsigned>(std::strtoul(sub.c_str(), nullptr, 10)));
        if (sep == std::string::npos) break;
        pos = sep + 1;
    }
    return res;
}

}  // namespace

TerminalEmulator::TerminalEmulator() {
    pantalla_.assign(static_cast<std::size_t>(columnas_) * filas_, celdaVacia());
}

void TerminalEmulator::resolverColor256(int indice, std::uint8_t& r,
                                        std::uint8_t& g, std::uint8_t& b) {
    static const std::uint8_t kBase16[16][3] = {
        {0, 0, 0},       {205, 49, 49},   {13, 188, 121},  {229, 229, 16},
        {36, 114, 200},  {188, 63, 188},  {17, 168, 205},  {229, 229, 229},
        {102, 102, 102}, {241, 76, 76},   {35, 209, 139},  {245, 245, 67},
        {59, 142, 234},  {214, 112, 214}, {41, 184, 219},  {255, 255, 255},
    };
    const int idx = std::clamp(indice, 0, 255);
    if (idx < 16) {
        r = kBase16[idx][0];
        g = kBase16[idx][1];
        b = kBase16[idx][2];
        return;
    }
    if (idx < 232) {
        static const std::uint8_t kNiveles[6] = {0, 95, 135, 175, 215, 255};
        const int v = idx - 16;
        r = kNiveles[(v / 36) % 6];
        g = kNiveles[(v / 6) % 6];
        b = kNiveles[v % 6];
        return;
    }
    const auto gris = static_cast<std::uint8_t>(8 + (idx - 232) * 10);
    r = g = b = gris;
}

const std::vector<TerminalEmulator::Celda>& TerminalEmulator::celdasVisibles() const {
    if (salidaSincronizada_ && pantallaSincronizada_.size() == pantalla_.size())
        return pantallaSincronizada_;
    return pantalla_;
}

TerminalEmulator::Celda TerminalEmulator::celdaConFondoActual() const {
    Celda c;
    c.fondo = atr_.fondo;
    c.fondoDefinido = atr_.fondoDefinido;
    c.fondoRgb = atr_.fondoRgb;
    c.bgR = atr_.bgR;
    c.bgG = atr_.bgG;
    c.bgB = atr_.bgB;
    return c;
}

void TerminalEmulator::reiniciarAtributos() { atr_ = Atributos{}; }

void TerminalEmulator::guardarCursor() {
    cursorGuardado_.x = cursorX_;
    cursorGuardado_.y = cursorY_;
    cursorGuardado_.atr = atr_;
    cursorGuardado_.valido = true;
}

void TerminalEmulator::restaurarCursor() {
    if (!cursorGuardado_.valido) return;
    cursorX_ = std::min(cursorGuardado_.x, columnas_ - 1);
    cursorY_ = std::min(cursorGuardado_.y, filas_ - 1);
    atr_ = cursorGuardado_.atr;
}

void TerminalEmulator::redimensionar(unsigned columnas, unsigned filas) {
    columnas = std::max(1u, std::min(columnas, 500u));
    filas = std::max(1u, std::min(filas, 300u));
    if (columnas == columnas_ && filas == filas_ &&
        pantalla_.size() == static_cast<std::size_t>(columnas) * filas)
        return;
    std::vector<Celda> nueva(static_cast<std::size_t>(columnas) * filas);
    const unsigned conservarColumnas = std::min(columnas, columnas_);
    const unsigned conservarFilas = std::min(filas, filas_);
    if (!pantalla_.empty()) {
        for (unsigned y = 0; y < conservarFilas; ++y)
            for (unsigned x = 0; x < conservarColumnas; ++x)
                nueva[static_cast<std::size_t>(y) * columnas + x] =
                    pantalla_[static_cast<std::size_t>(y) * columnas_ + x];
    }
    if (!pantallaPrincipal_.empty() && alternativaActiva_) {
        std::vector<Celda> principal(static_cast<std::size_t>(columnas) * filas);
        for (unsigned y = 0; y < conservarFilas; ++y)
            for (unsigned x = 0; x < conservarColumnas; ++x)
                principal[static_cast<std::size_t>(y) * columnas + x] =
                    pantallaPrincipal_[static_cast<std::size_t>(y) * columnas_ + x];
        pantallaPrincipal_.swap(principal);
    }
    columnas_ = columnas;
    filas_ = filas;
    pantalla_.swap(nueva);
    pantallaSincronizada_.clear();
    margenSuperior_ = 0;
    margenInferior_ = filas_ - 1;
    cursorX_ = std::min(cursorX_, columnas_ - 1);
    cursorY_ = std::min(cursorY_, filas_ - 1);
    cursorPrincipalX_ = std::min(cursorPrincipalX_, columnas_ - 1);
    cursorPrincipalY_ = std::min(cursorPrincipalY_, filas_ - 1);
    if (cursorGuardado_.valido) {
        cursorGuardado_.x = std::min(cursorGuardado_.x, columnas_ - 1);
        cursorGuardado_.y = std::min(cursorGuardado_.y, filas_ - 1);
    }
}

std::string TerminalEmulator::tomarRespuestas() {
    std::string resultado;
    resultado.swap(respuestas_);
    return resultado;
}

void TerminalEmulator::procesar(const std::string& bytes) {
    if (pantalla_.size() != static_cast<std::size_t>(columnas_) * filas_) {
        redimensionar(columnas_, filas_);
    }
    for (unsigned char byte : bytes) {
        switch (estado_) {
            case Estado::Texto:
                if (byte == 0x1b) estado_ = Estado::Escape;
                else poner(byte);
                break;
            case Estado::Escape:
                if (byte == '[') {
                    secuencia_.clear();
                    estado_ = Estado::Csi;
                } else if (byte == ']') {
                    oscBuffer_.clear();
                    estado_ = Estado::Osc;
                } else if (byte == 'P') {
                    estado_ = Estado::Dcs;
                } else if (byte == '_' || byte == '^' || byte == 'X') {
                    estado_ = Estado::Apc;
                } else if (byte == '(' || byte == ')' || byte == '*' ||
                           byte == '+' || byte == '#') {
                    intermedioEscape_ = static_cast<char>(byte);
                    estado_ = Estado::EscapeIntermedio;
                } else if (byte == '7') {
                    guardarCursor();
                    estado_ = Estado::Texto;
                } else if (byte == '8') {
                    restaurarCursor();
                    estado_ = Estado::Texto;
                } else if (byte == 'M') {
                    indiceReverso();
                    estado_ = Estado::Texto;
                } else if (byte == 'D') {
                    if (cursorY_ == margenInferior_) desplazarArriba(1);
                    else cursorY_ = std::min(cursorY_ + 1, filas_ - 1);
                    estado_ = Estado::Texto;
                } else if (byte == 'E') {
                    cursorX_ = 0;
                    if (cursorY_ == margenInferior_) desplazarArriba(1);
                    else cursorY_ = std::min(cursorY_ + 1, filas_ - 1);
                    estado_ = Estado::Texto;
                } else if (byte == 'c') {
                    pantalla_.assign(pantalla_.size(), celdaVacia());
                    pantallaPrincipal_.clear();
                    pantallaSincronizada_.clear();
                    alternativaActiva_ = false;
                    salidaSincronizada_ = false;
                    cursorX_ = cursorY_ = 0;
                    margenSuperior_ = 0;
                    margenInferior_ = filas_ - 1;
                    reiniciarAtributos();
                    cursorVisible_ = true;
                    wrap_ = true;
                    cursorAplicacion_ = false;
                    pegadoCorchetes_ = false;
                    modoRaton_ = 0;
                    ratonSgr_ = false;
                    charsetGraficoG0_ = false;
                    estado_ = Estado::Texto;
                } else {
                    // DECKPAM (=), DECKPNM (>), etc.: consumir limpiamente.
                    estado_ = Estado::Texto;
                }
                break;
            case Estado::EscapeIntermedio:
                if (intermedioEscape_ == '(') {
                    charsetGraficoG0_ = (byte == '0');
                }
                intermedioEscape_ = 0;
                estado_ = Estado::Texto;
                break;
            case Estado::Csi:
                if (byte == 0x1b) {
                    secuencia_.clear();
                    estado_ = Estado::Escape;
                } else if (byte >= 0x40 && byte <= 0x7e) {
                    ejecutarCsi(static_cast<char>(byte));
                    secuencia_.clear();
                    estado_ = Estado::Texto;
                } else if (secuencia_.size() < 512) {
                    secuencia_.push_back(static_cast<char>(byte));
                }
                // Si la secuencia excede 512 bytes, seguimos en Csi consumiendo
                // hasta el byte final para no escupir basura en pantalla.
                break;
            case Estado::Osc:
                if (byte == 0x07) {
                    ejecutarOsc();
                    oscBuffer_.clear();
                    estado_ = Estado::Texto;
                } else if (byte == 0x1b) {
                    estado_ = Estado::OscEscape;
                } else if (oscBuffer_.size() < 256) {
                    oscBuffer_.push_back(static_cast<char>(byte));
                }
                break;
            case Estado::OscEscape:
                if (byte == '\\') {
                    ejecutarOsc();
                    oscBuffer_.clear();
                    estado_ = Estado::Texto;
                } else {
                    estado_ = Estado::Osc;
                }
                break;
            case Estado::Dcs:
                if (byte == 0x07) estado_ = Estado::Texto;
                else if (byte == 0x1b) estado_ = Estado::DcsEscape;
                break;
            case Estado::DcsEscape:
                estado_ = (byte == '\\') ? Estado::Texto : Estado::Dcs;
                break;
            case Estado::Apc:
                if (byte == 0x07) estado_ = Estado::Texto;
                else if (byte == 0x1b) estado_ = Estado::ApcEscape;
                break;
            case Estado::ApcEscape:
                estado_ = (byte == '\\') ? Estado::Texto : Estado::Apc;
                break;
        }
    }
}

void TerminalEmulator::ejecutarOsc() {
    // Responder consultas de color de primer plano (OSC 10;?) y fondo (OSC 11;?)
    // que OpenCode / Bubble Tea / Lipgloss usan al arrancar para detectar tema.
    if (oscBuffer_ == "10;?") {
        respuestas_ += "\x1b]10;rgb:e5e5/e5e5/e5e5\x1b\\";
    } else if (oscBuffer_ == "11;?") {
        respuestas_ += "\x1b]11;rgb:1414/1414/1414\x1b\\";
    }
}

void TerminalEmulator::limpiarMitadAncha(unsigned x, unsigned y) {
    if (x >= columnas_ || y >= filas_) return;
    Celda& c = pantalla_[indice(x, y)];
    if (c.continuacionAncha && x > 0) {
        pantalla_[indice(x - 1, y)] = celdaVacia();
        c = celdaVacia();
    } else if (!c.continuacionAncha && x + 1 < columnas_ &&
               pantalla_[indice(x + 1, y)].continuacionAncha) {
        pantalla_[indice(x + 1, y)] = celdaVacia();
    }
}

void TerminalEmulator::escribirGrafico(const std::string& utf8) {
    const char32_t cp = TerminalUnicode::decodificarUtf8(utf8);
    const int ancho = TerminalUnicode::anchoColumnas(cp);
    if (ancho == 0) {
        // Marca combinable: anexar a la celda previa si existe.
        if (cursorX_ > 0 && cursorX_ <= columnas_) {
            unsigned tx = cursorX_ - 1;
            if (pantalla_[indice(tx, cursorY_)].continuacionAncha && tx > 0) --tx;
            Celda& prev = pantalla_[indice(tx, cursorY_)];
            if (prev.texto.size() < 24) prev.texto += utf8;
        }
        return;
    }

    const int columnasUsadas = (ancho == 2 && columnas_ >= 2) ? 2 : 1;
    ajustarCursorEscritura(columnasUsadas);

    limpiarMitadAncha(cursorX_, cursorY_);
    if (columnasUsadas == 2 && cursorX_ + 1 < columnas_) {
        limpiarMitadAncha(cursorX_ + 1, cursorY_);
    }

    Celda& celda = pantalla_[indice(cursorX_, cursorY_)];
    celda.texto = utf8;
    celda.primerPlano = atr_.primerPlano;
    celda.fondo = atr_.fondo;
    celda.negrita = atr_.negrita;
    celda.tenue = atr_.tenue;
    celda.cursiva = atr_.cursiva;
    celda.subrayado = atr_.subrayado;
    celda.inverso = atr_.inverso;
    celda.tachado = atr_.tachado;
    celda.fondoDefinido = atr_.fondoDefinido;
    celda.primerPlanoRgb = atr_.primerPlanoRgb;
    celda.fondoRgb = atr_.fondoRgb;
    celda.fgR = atr_.fgR;
    celda.fgG = atr_.fgG;
    celda.fgB = atr_.fgB;
    celda.bgR = atr_.bgR;
    celda.bgG = atr_.bgG;
    celda.bgB = atr_.bgB;
    celda.continuacionAncha = false;

    if (columnasUsadas == 2 && cursorX_ + 1 < columnas_) {
        Celda& cont = pantalla_[indice(cursorX_ + 1, cursorY_)];
        cont = celda;
        cont.texto = " ";
        cont.continuacionAncha = true;
    }
    ultimoGrafico_ = utf8;
    cursorX_ += static_cast<unsigned>(columnasUsadas);
}

void TerminalEmulator::poner(unsigned char byte) {
    if (bytesUtf8Restantes_ > 0) {
        if ((byte & 0xc0) == 0x80) {
            secuenciaUtf8_.push_back(static_cast<char>(byte));
            if (--bytesUtf8Restantes_ == 0) {
                escribirGrafico(secuenciaUtf8_);
                secuenciaUtf8_.clear();
            }
            return;
        }
        bytesUtf8Restantes_ = 0;
        secuenciaUtf8_.clear();
    }
    if (byte == '\r') { cursorX_ = 0; return; }
    if (byte == '\n' || byte == '\v' || byte == '\f') {
        if (cursorY_ == margenInferior_) desplazarArriba(1);
        else cursorY_ = std::min(cursorY_ + 1, filas_ - 1);
        return;
    }
    if (byte == '\b') {
        if (cursorX_ >= columnas_) cursorX_ = columnas_ > 1 ? columnas_ - 2 : 0;
        else if (cursorX_ > 0) --cursorX_;
        return;
    }
    if (byte == '\t') {
        const unsigned cur = std::min(cursorX_, columnas_ - 1);
        cursorX_ = std::min(((cur / 8) + 1) * 8, columnas_ - 1);
        return;
    }
    if (byte < 0x20 || byte == 0x7f) return;
    if (byte >= 0xc2 && byte <= 0xf4) {
        bytesUtf8Restantes_ = byte <= 0xdf ? 1u : (byte <= 0xef ? 2u : 3u);
        secuenciaUtf8_.assign(1, static_cast<char>(byte));
        return;
    }
    if (byte >= 0x80) return;

    const char ch = static_cast<char>(byte);
    if (charsetGraficoG0_) {
        escribirGrafico(mapearGraficoDec(ch));
    } else {
        escribirGrafico(std::string(1, ch));
    }
}

void TerminalEmulator::ajustarCursorEscritura(int anchoNecesario) {
    const unsigned req = static_cast<unsigned>(std::max(1, anchoNecesario));
    if (cursorX_ + req <= columnas_) return;
    if (!wrap_) {
        cursorX_ = columnas_ > req ? columnas_ - req : 0;
        return;
    }
    // Si un glifo de ancho 2 cae en la ultima columna, limpiar esa columna
    // antes de saltar a la siguiente fila.
    if (req == 2 && cursorX_ == columnas_ - 1) {
        limpiarMitadAncha(cursorX_, cursorY_);
        pantalla_[indice(cursorX_, cursorY_)] = celdaConFondoActual();
    }
    cursorX_ = 0;
    if (cursorY_ == margenInferior_) desplazarArriba(1);
    else cursorY_ = std::min(cursorY_ + 1, filas_ - 1);
}

unsigned TerminalEmulator::indice(unsigned x, unsigned y) const {
    return std::min(y, filas_ - 1) * columnas_ + std::min(x, columnas_ - 1);
}

std::vector<unsigned> TerminalEmulator::parametros() const {
    std::vector<unsigned> resultado;
    std::size_t inicio = 0;
    while (inicio < secuencia_.size() &&
           (secuencia_[inicio] == '?' || secuencia_[inicio] == '>' ||
            secuencia_[inicio] == '<' || secuencia_[inicio] == '=')) {
        ++inicio;
    }
    std::size_t limite = secuencia_.size();
    while (limite > inicio &&
           static_cast<unsigned char>(secuencia_[limite - 1]) >= 0x20 &&
           static_cast<unsigned char>(secuencia_[limite - 1]) <= 0x2f) {
        --limite;
    }
    if (inicio >= limite) return resultado;

    while (inicio <= limite) {
        const std::size_t fin = secuencia_.find(';', inicio);
        const std::size_t hasta = (fin == std::string::npos || fin > limite) ? limite : fin;
        const std::string parte = secuencia_.substr(inicio, hasta - inicio);
        resultado.push_back(parte.empty()
                                ? 0u
                                : static_cast<unsigned>(std::strtoul(parte.c_str(), nullptr, 10)));
        if (fin == std::string::npos || fin >= limite) break;
        inicio = fin + 1;
    }
    return resultado;
}

unsigned TerminalEmulator::parametro(std::size_t idx, unsigned defecto) const {
    const auto valores = parametros();
    return idx >= valores.size() || valores[idx] == 0 ? defecto : valores[idx];
}

void TerminalEmulator::ejecutarSgr(const std::string& cuerpo) {
    if (cuerpo.empty()) {
        reiniciarAtributos();
        return;
    }

    // Separar tokens por ';'. Cada token puede contener subparametros ':'
    // (ej. 38:2::255:128:0 o 4:3).
    std::vector<std::string> tokens;
    std::size_t pos = 0;
    while (pos <= cuerpo.size()) {
        const std::size_t sep = cuerpo.find(';', pos);
        tokens.push_back(cuerpo.substr(pos, sep == std::string::npos ? sep : sep - pos));
        if (sep == std::string::npos) break;
        pos = sep + 1;
    }

    auto aplicarColorExtendido = [&](bool esFondo, const std::vector<unsigned>& sub,
                                     std::size_t& idxToken) {
        if (sub.size() >= 2) {
            // Formato con ':' dentro del mismo token:
            //   38:5:N
            //   38:2:R:G:B  o  38:2:CS:R:G:B (ISO-8613-6 con slot colorspace)
            if (sub[1] == 5 && sub.size() >= 3) {
                const int idx = std::clamp(static_cast<int>(sub[2]), 0, 255);
                if (esFondo) {
                    atr_.fondo = idx;
                    atr_.fondoDefinido = true;
                    atr_.fondoRgb = false;
                } else {
                    atr_.primerPlano = idx;
                    atr_.primerPlanoRgb = false;
                }
            } else if (sub[1] == 2 && sub.size() >= 5) {
                const std::size_t off = sub.size() >= 6 ? 3 : 2;
                const auto r = static_cast<std::uint8_t>(std::min(sub[off], 255u));
                const auto g = static_cast<std::uint8_t>(std::min(sub[off + 1], 255u));
                const auto b = static_cast<std::uint8_t>(std::min(sub[off + 2], 255u));
                if (esFondo) {
                    atr_.fondoDefinido = true;
                    atr_.fondoRgb = true;
                    atr_.bgR = r;
                    atr_.bgG = g;
                    atr_.bgB = b;
                } else {
                    atr_.primerPlanoRgb = true;
                    atr_.fgR = r;
                    atr_.fgG = g;
                    atr_.fgB = b;
                }
            }
            return;
        }
        // Formato clasico con ';' entre tokens:
        //   38;5;N  o  38;2;R;G;B
        if (idxToken + 1 >= tokens.size()) return;
        const unsigned modo = static_cast<unsigned>(std::strtoul(tokens[idxToken + 1].c_str(), nullptr, 10));
        if (modo == 5 && idxToken + 2 < tokens.size()) {
            const int idx = std::clamp(
                static_cast<int>(std::strtoul(tokens[idxToken + 2].c_str(), nullptr, 10)),
                0, 255);
            if (esFondo) {
                atr_.fondo = idx;
                atr_.fondoDefinido = true;
                atr_.fondoRgb = false;
            } else {
                atr_.primerPlano = idx;
                atr_.primerPlanoRgb = false;
            }
            idxToken += 2;
        } else if (modo == 2 && idxToken + 4 < tokens.size()) {
            const auto r = static_cast<std::uint8_t>(
                std::min(std::strtoul(tokens[idxToken + 2].c_str(), nullptr, 10), 255ul));
            const auto g = static_cast<std::uint8_t>(
                std::min(std::strtoul(tokens[idxToken + 3].c_str(), nullptr, 10), 255ul));
            const auto b = static_cast<std::uint8_t>(
                std::min(std::strtoul(tokens[idxToken + 4].c_str(), nullptr, 10), 255ul));
            if (esFondo) {
                atr_.fondoDefinido = true;
                atr_.fondoRgb = true;
                atr_.bgR = r;
                atr_.bgG = g;
                atr_.bgB = b;
            } else {
                atr_.primerPlanoRgb = true;
                atr_.fgR = r;
                atr_.fgG = g;
                atr_.fgB = b;
            }
            idxToken += 4;
        }
    };

    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const auto sub = dividirSubparametros(tokens[i]);
        const unsigned v = sub.empty() ? 0u : sub[0];

        if (v == 0) {
            reiniciarAtributos();
        } else if (v == 1) {
            atr_.negrita = true;
        } else if (v == 2) {
            atr_.tenue = true;
        } else if (v == 3) {
            atr_.cursiva = true;
        } else if (v == 4) {
            atr_.subrayado = (sub.size() < 2 || sub[1] != 0);
        } else if (v == 7) {
            atr_.inverso = true;
        } else if (v == 9) {
            atr_.tachado = true;
        } else if (v == 22) {
            atr_.negrita = false;
            atr_.tenue = false;
        } else if (v == 23) {
            atr_.cursiva = false;
        } else if (v == 24) {
            atr_.subrayado = false;
        } else if (v == 27) {
            atr_.inverso = false;
        } else if (v == 29) {
            atr_.tachado = false;
        } else if (v >= 30 && v <= 37) {
            atr_.primerPlano = static_cast<int>(v - 30);
            atr_.primerPlanoRgb = false;
        } else if (v >= 90 && v <= 97) {
            atr_.primerPlano = static_cast<int>(v - 90 + 8);
            atr_.primerPlanoRgb = false;
        } else if (v == 38) {
            aplicarColorExtendido(false, sub, i);
        } else if (v == 39) {
            atr_.primerPlano = 7;
            atr_.primerPlanoRgb = false;
        } else if (v >= 40 && v <= 47) {
            atr_.fondo = static_cast<int>(v - 40);
            atr_.fondoDefinido = true;
            atr_.fondoRgb = false;
        } else if (v >= 100 && v <= 107) {
            atr_.fondo = static_cast<int>(v - 100 + 8);
            atr_.fondoDefinido = true;
            atr_.fondoRgb = false;
        } else if (v == 48) {
            aplicarColorExtendido(true, sub, i);
        } else if (v == 49) {
            atr_.fondo = 0;
            atr_.fondoDefinido = false;
            atr_.fondoRgb = false;
        } else if (v == 58) {
            // Color de subrayado (Kitty/OpenTUI): consumir parametros sin corromper SGR.
            if (sub.size() == 1 && i + 1 < tokens.size()) {
                const unsigned modo = static_cast<unsigned>(
                    std::strtoul(tokens[i + 1].c_str(), nullptr, 10));
                if (modo == 5 && i + 2 < tokens.size()) i += 2;
                else if (modo == 2 && i + 4 < tokens.size()) i += 4;
            }
        }
    }
}

void TerminalEmulator::ejecutarCsi(char final) {
    const char prefijo = (!secuencia_.empty() &&
                          (secuencia_[0] == '?' || secuencia_[0] == '>' ||
                           secuencia_[0] == '<' || secuencia_[0] == '='))
                             ? secuencia_[0]
                             : 0;
    const bool privado = (prefijo == '?');
    const bool tieneEspacio = (!secuencia_.empty() && secuencia_.back() == ' ');
    const auto valores = parametros();
    const unsigned n = parametro(0, 1);

    switch (final) {
        case 'A':
            cursorY_ = cursorY_ > n ? cursorY_ - n : 0;
            break;
        case 'B':
            cursorY_ = std::min(cursorY_ + n, filas_ - 1);
            break;
        case 'C':
            cursorX_ = std::min(cursorX_ + n, columnas_ - 1);
            break;
        case 'D':
            cursorX_ = cursorX_ > n ? cursorX_ - n : 0;
            break;
        case 'E':
            cursorY_ = std::min(cursorY_ + n, filas_ - 1);
            cursorX_ = 0;
            break;
        case 'F':
            cursorY_ = cursorY_ > n ? cursorY_ - n : 0;
            cursorX_ = 0;
            break;
        case 'G':
        case '`':
            cursorX_ = std::min(parametro(0, 1) - 1, columnas_ - 1);
            break;
        case 'd':
            cursorY_ = std::min(parametro(0, 1) - 1, filas_ - 1);
            break;
        case 'H':
        case 'f':
            cursorY_ = std::min(parametro(0, 1) - 1, filas_ - 1);
            cursorX_ = std::min(parametro(1, 1) - 1, columnas_ - 1);
            break;
        case 'J':
            limpiarPantalla(valores.empty() ? 0 : valores[0]);
            break;
        case 'K':
            limpiarLinea(valores.empty() ? 0 : valores[0]);
            break;
        case 'X':
            borrarCaracteres(n);
            break;
        case '@':
            insertarCaracteres(n);
            break;
        case 'P':
            eliminarCaracteres(n);
            break;
        case 'L':
            insertarLineas(n);
            break;
        case 'M':
            eliminarLineas(n);
            break;
        case 'b':
            if (!ultimoGrafico_.empty()) {
                const unsigned rep = std::min(n, columnas_ * filas_);
                const std::string copia = ultimoGrafico_;
                for (unsigned i = 0; i < rep; ++i) escribirGrafico(copia);
            }
            break;
        case 'S':
            desplazarArriba(n);
            break;
        case 'T':
            desplazarAbajo(n);
            break;
        case 'm':
            if (prefijo == 0) ejecutarSgr(secuencia_);
            break;
        case 'n':
            if (!privado && !valores.empty() && valores[0] == 5) {
                respuestas_ += "\x1b[0n";
            } else if (!valores.empty() && valores[0] == 6) {
                respuestas_ += privado ? "\x1b[?" : "\x1b[";
                respuestas_ += std::to_string(cursorY_ + 1) + ";" +
                               std::to_string(std::min(cursorX_, columnas_ - 1) + 1) + "R";
            }
            break;
        case 'c':
            if (prefijo == '>') respuestas_ += "\x1b[>0;10;1c";
            else if (prefijo == 0) respuestas_ += "\x1b[?62;22c";
            break;
        case 'q':
            if (prefijo == '>') {
                respuestas_ += "\x1bP>|FunshiTerminal 1.0\x1b\\";
            } else if (tieneEspacio) {
                const unsigned forma = valores.empty() ? 0u : valores[0];
                if (forma == 3 || forma == 4) formaCursor_ = FormaCursor::Subrayado;
                else if (forma == 5 || forma == 6) formaCursor_ = FormaCursor::Barra;
                else formaCursor_ = FormaCursor::Bloque;
            }
            break;
        case 't':
            if (prefijo == 0 && !valores.empty() && valores[0] == 18) {
                respuestas_ += "\x1b[8;" + std::to_string(filas_) + ";" +
                               std::to_string(columnas_) + "t";
            }
            break;
        case 'r':
            if (prefijo == 0) {
                margenSuperior_ = std::min(parametro(0, 1) - 1, filas_ - 1);
                margenInferior_ = std::min(parametro(1, filas_) - 1, filas_ - 1);
                if (margenInferior_ < margenSuperior_) {
                    margenSuperior_ = 0;
                    margenInferior_ = filas_ - 1;
                }
                cursorX_ = cursorY_ = 0;
            }
            break;
        case 'h':
        case 'l':
            if (privado) {
                const bool activar = (final == 'h');
                for (unsigned v : valores) {
                    if (v == 1) cursorAplicacion_ = activar;
                    else if (v == 7) wrap_ = activar;
                    else if (v == 25) cursorVisible_ = activar;
                    else if (v == 2004) pegadoCorchetes_ = activar;
                    else if (v == 1000 || v == 1002 || v == 1003) {
                        modoRaton_ = activar ? static_cast<int>(v) : 0;
                    } else if (v == 1006) {
                        ratonSgr_ = activar;
                    } else if (v == 2026) {
                        if (activar && !salidaSincronizada_) {
                            pantallaSincronizada_ = pantalla_;
                            salidaSincronizada_ = true;
                        } else if (!activar && salidaSincronizada_) {
                            salidaSincronizada_ = false;
                            pantallaSincronizada_.clear();
                        }
                    } else if (v == 1049 || v == 47 || v == 1047) {
                        if (activar && !alternativaActiva_) {
                            if (v == 1049) guardarCursor();
                            pantallaPrincipal_ = pantalla_;
                            cursorPrincipalX_ = cursorX_;
                            cursorPrincipalY_ = cursorY_;
                            pantalla_.assign(pantalla_.size(), celdaVacia());
                            alternativaActiva_ = true;
                            margenSuperior_ = 0;
                            margenInferior_ = filas_ - 1;
                            cursorX_ = cursorY_ = 0;
                        } else if (!activar && alternativaActiva_) {
                            if (pantallaPrincipal_.size() == pantalla_.size()) {
                                pantalla_ = pantallaPrincipal_;
                            } else {
                                pantalla_.assign(pantalla_.size(), celdaVacia());
                            }
                            pantallaPrincipal_.clear();
                            alternativaActiva_ = false;
                            margenSuperior_ = 0;
                            margenInferior_ = filas_ - 1;
                            cursorX_ = std::min(cursorPrincipalX_, columnas_ - 1);
                            cursorY_ = std::min(cursorPrincipalY_, filas_ - 1);
                            if (v == 1049 && cursorGuardado_.valido) {
                                atr_ = cursorGuardado_.atr;
                            }
                        }
                    }
                }
            }
            break;
        case 's':
            if (prefijo == 0) guardarCursor();
            break;
        case 'u':
            if (prefijo == 0) restaurarCursor();
            break;
        default:
            break;
    }
}

void TerminalEmulator::limpiarLinea(unsigned modo) {
    const Celda vacia = celdaConFondoActual();
    const unsigned desde = modo == 1 || modo == 2 ? 0 : std::min(cursorX_, columnas_ - 1);
    const unsigned hasta =
        modo == 0 || modo == 2 ? columnas_ - 1 : std::min(cursorX_, columnas_ - 1);
    if (modo == 0 && cursorX_ >= columnas_) return;
    for (unsigned x = desde; x <= hasta; ++x)
        pantalla_[indice(x, cursorY_)] = vacia;
}

void TerminalEmulator::limpiarPantalla(unsigned modo) {
    const Celda vacia = celdaConFondoActual();
    if (modo == 2 || modo == 3) {
        pantalla_.assign(pantalla_.size(), vacia);
        if (modo == 3) historial_.clear();
    } else if (modo == 0) {
        limpiarLinea(0);
        for (unsigned y = cursorY_ + 1; y < filas_; ++y)
            for (unsigned x = 0; x < columnas_; ++x)
                pantalla_[indice(x, y)] = vacia;
    } else if (modo == 1) {
        limpiarLinea(1);
        for (unsigned y = 0; y < cursorY_; ++y)
            for (unsigned x = 0; x < columnas_; ++x)
                pantalla_[indice(x, y)] = vacia;
    }
}

void TerminalEmulator::borrarCaracteres(unsigned n) {
    const unsigned x0 = std::min(cursorX_, columnas_ - 1);
    const unsigned limite = std::min(x0 + n, columnas_);
    const Celda vacia = celdaConFondoActual();
    for (unsigned x = x0; x < limite; ++x) {
        limpiarMitadAncha(x, cursorY_);
        pantalla_[indice(x, cursorY_)] = vacia;
    }
}

void TerminalEmulator::insertarCaracteres(unsigned n) {
    const unsigned x0 = std::min(cursorX_, columnas_ - 1);
    const unsigned despl = std::min(n, columnas_ - x0);
    const Celda vacia = celdaConFondoActual();
    for (unsigned x = columnas_; x-- > x0 + despl;) {
        pantalla_[indice(x, cursorY_)] = pantalla_[indice(x - despl, cursorY_)];
    }
    for (unsigned x = x0; x < x0 + despl; ++x) {
        pantalla_[indice(x, cursorY_)] = vacia;
    }
}

void TerminalEmulator::eliminarCaracteres(unsigned n) {
    const unsigned x0 = std::min(cursorX_, columnas_ - 1);
    const unsigned despl = std::min(n, columnas_ - x0);
    const Celda vacia = celdaConFondoActual();
    for (unsigned x = x0; x + despl < columnas_; ++x) {
        pantalla_[indice(x, cursorY_)] = pantalla_[indice(x + despl, cursorY_)];
    }
    for (unsigned x = columnas_ - despl; x < columnas_; ++x) {
        pantalla_[indice(x, cursorY_)] = vacia;
    }
}

void TerminalEmulator::insertarLineas(unsigned n) {
    if (cursorY_ < margenSuperior_ || cursorY_ > margenInferior_) return;
    const unsigned lineas = std::min(n, margenInferior_ - cursorY_ + 1);
    const Celda vacia = celdaConFondoActual();
    for (unsigned k = 0; k < lineas; ++k) {
        for (unsigned y = margenInferior_; y > cursorY_; --y) {
            for (unsigned x = 0; x < columnas_; ++x) {
                pantalla_[indice(x, y)] = pantalla_[indice(x, y - 1)];
            }
        }
        for (unsigned x = 0; x < columnas_; ++x) {
            pantalla_[indice(x, cursorY_)] = vacia;
        }
    }
}

void TerminalEmulator::eliminarLineas(unsigned n) {
    if (cursorY_ < margenSuperior_ || cursorY_ > margenInferior_) return;
    const unsigned lineas = std::min(n, margenInferior_ - cursorY_ + 1);
    const Celda vacia = celdaConFondoActual();
    for (unsigned k = 0; k < lineas; ++k) {
        for (unsigned y = cursorY_; y < margenInferior_; ++y) {
            for (unsigned x = 0; x < columnas_; ++x) {
                pantalla_[indice(x, y)] = pantalla_[indice(x, y + 1)];
            }
        }
        for (unsigned x = 0; x < columnas_; ++x) {
            pantalla_[indice(x, margenInferior_)] = vacia;
        }
    }
}

void TerminalEmulator::indiceReverso() {
    if (cursorY_ == margenSuperior_) desplazarAbajo(1);
    else if (cursorY_ > 0) --cursorY_;
}

void TerminalEmulator::desplazarArriba(unsigned lineas) {
    lineas = std::min(lineas, margenInferior_ - margenSuperior_ + 1);
    const Celda vacia = celdaConFondoActual();
    const bool guardarEnHistorial =
        !alternativaActiva_ && margenSuperior_ == 0 && margenInferior_ == filas_ - 1;
    for (unsigned n = 0; n < lineas; ++n) {
        if (guardarEnHistorial) {
            std::vector<Celda> fila(columnas_);
            for (unsigned x = 0; x < columnas_; ++x) {
                fila[x] = pantalla_[indice(x, 0)];
            }
            historial_.push_back(std::move(fila));
            if (historial_.size() > kMaxHistorial) historial_.pop_front();
        }
        for (unsigned y = margenSuperior_; y < margenInferior_; ++y)
            for (unsigned x = 0; x < columnas_; ++x)
                pantalla_[static_cast<std::size_t>(y) * columnas_ + x] =
                    pantalla_[static_cast<std::size_t>(y + 1) * columnas_ + x];
        for (unsigned x = 0; x < columnas_; ++x)
            pantalla_[static_cast<std::size_t>(margenInferior_) * columnas_ + x] = vacia;
    }
}

void TerminalEmulator::desplazarAbajo(unsigned lineas) {
    lineas = std::min(lineas, margenInferior_ - margenSuperior_ + 1);
    const Celda vacia = celdaConFondoActual();
    for (unsigned n = 0; n < lineas; ++n) {
        for (unsigned y = margenInferior_; y > margenSuperior_; --y)
            for (unsigned x = 0; x < columnas_; ++x)
                pantalla_[static_cast<std::size_t>(y) * columnas_ + x] =
                    pantalla_[static_cast<std::size_t>(y - 1) * columnas_ + x];
        for (unsigned x = 0; x < columnas_; ++x)
            pantalla_[static_cast<std::size_t>(margenSuperior_) * columnas_ + x] = vacia;
    }
}
