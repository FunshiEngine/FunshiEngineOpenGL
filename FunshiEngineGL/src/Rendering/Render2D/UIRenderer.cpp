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
#include "UIRenderer.h"

#include "../../Assets/Imagenes/TextureManager.h"
#include "../../UI/EstiloWidgetUI.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <exception>
#include <iostream>

namespace {

using EstiloWidgetUI::kMargenTexto;
// Redondeo de los rectangulos (en pixeles).
constexpr float kRedondeo = 2.0f;

// Convierte un color 0..1 al color empaquetado de ImGui.
ImU32 colorU32(const ColorUI& color) {
    const auto canal = [](float valor) -> int {
        const float acotado = std::max(0.0f, std::min(1.0f, valor));
        return static_cast<int>(acotado * 255.0f + 0.5f);
    };
    return IM_COL32(canal(color.r), canal(color.g), canal(color.b),
                    canal(color.a));
}

// Tamano con el que se dibuja el texto de un widget (0 = el de la fuente
// activa). La fuente de ImGui es una sola (la que trae el motor) y su tamano
// se escala por widget.
float tamanoTextoEfectivo(const WidgetUI& widget) {
    if (widget.tamanoTexto > 0.0f) return widget.tamanoTexto;
    return ImGui::GetFontSize();
}

} // namespace

UIRenderer::UIRenderer(Rendering::Backend::IRenderBackend& backend) noexcept
    : backend_(backend) {}

UIRenderer::~UIRenderer() {
    limpiarTexturas();
}

void UIRenderer::limpiarTexturas() {
    // Las texturas de la interfaz se destruyen antes de que muera el backend.
    for (auto& par : texturas_) {
        if (par.second != Rendering::Backend::kInvalidHandle)
            backend_.destroyTexture2D(par.second);
    }
    texturas_.clear();
}

ImTextureID UIRenderer::texturaDe(const std::string& ruta) {
    if (ruta.empty() || textureManager_ == nullptr) return ImTextureID_Invalid;

    const auto existente = texturas_.find(ruta);
    if (existente != texturas_.end()) {
        if (existente->second == Rendering::Backend::kInvalidHandle)
            return ImTextureID_Invalid;
        const void* descriptor = backend_.imguiTextureId(existente->second);
        return descriptor ? static_cast<ImTextureID>(
                                reinterpret_cast<std::intptr_t>(descriptor))
                          : ImTextureID_Invalid;
    }

    // El cache de la escena devuelve la imagen ya decodificada en RGBA.
    std::shared_ptr<const Image> imagen;
    try {
        imagen = textureManager_->getTexture(ruta);
    } catch (const std::exception& error) {
        std::cerr << "[interfaz] no se pudo cargar la imagen '" << ruta
                  << "': " << error.what() << "\n";
        texturas_[ruta] = Rendering::Backend::kInvalidHandle;
        return ImTextureID_Invalid;
    }
    if (!imagen || imagen->isEmpty()) {
        texturas_[ruta] = Rendering::Backend::kInvalidHandle;
        return ImTextureID_Invalid;
    }

    Rendering::Backend::Image2D gpuImage;
    gpuImage.width = imagen->width;
    gpuImage.height = imagen->height;
    gpuImage.pixels = imagen->pixels.data();
    gpuImage.generateMipmaps = true;
    const Rendering::Backend::Handle textura =
        backend_.createTexture2D(gpuImage);
    texturas_[ruta] = textura;
    if (textura == Rendering::Backend::kInvalidHandle) {
        std::cerr << "[interfaz] no se pudo subir la imagen '" << ruta
                  << "'\n";
        return ImTextureID_Invalid;
    }

    const void* descriptor = backend_.imguiTextureId(textura);
    return descriptor ? static_cast<ImTextureID>(
                            reinterpret_cast<std::intptr_t>(descriptor))
                      : ImTextureID_Invalid;
}

void UIRenderer::dibujar(const LienzoUI& lienzo, const SistemaUI& sistema,
                          ImDrawList* dibujo, float origenX, float origenY,
                          float escala) {
    if (dibujo == nullptr) return;
    if (escala <= 0.0f) escala = 1.0f;

    const std::vector<WidgetUI>& widgets = lienzo.widgets();
    const std::vector<RectUI>& rectangulos = lienzo.rectangulos();
    if (rectangulos.size() != widgets.size()) return;

    ImFont* fuente = ImGui::GetFont();

    for (std::size_t i = 0; i < widgets.size(); ++i) {
        const WidgetUI& widget = widgets[i];
        if (!widget.visible) continue;

        const RectUI& rectOrig = rectangulos[i];
        RectUI rect;
        rect.x = origenX + rectOrig.x * escala;
        rect.y = origenY + rectOrig.y * escala;
        rect.ancho = rectOrig.ancho * escala;
        rect.alto = rectOrig.alto * escala;
        const ImVec2 minimo(rect.x, rect.y);
        const ImVec2 maximo(rect.x + rect.ancho, rect.y + rect.alto);

        switch (widget.tipo) {
        case TipoWidgetUI::Panel: {
            dibujo->AddRectFilled(minimo, maximo, colorU32(widget.color),
                                  kRedondeo * escala);
            break;
        }
        case TipoWidgetUI::Imagen: {
            const ImTextureID textura = texturaDe(widget.rutaTextura);
            if (textura == ImTextureID_Invalid) break;
            // El loader de imagenes las deja volteadas para OpenGL (origen
            // abajo-izquierda); ImGui usa el origen arriba-izquierda, asi que
            // las coordenadas de textura van invertidas.
            dibujo->AddImage(ImTextureRef(textura), minimo, maximo,
                             ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f),
                             colorU32(widget.color));
            break;
        }
        case TipoWidgetUI::Etiqueta: {
            if (widget.texto.empty()) break;
            const float tamano = std::max(6.0f, tamanoTextoEfectivo(widget) * escala);
            const float margen = kMargenTexto * escala;
            const float wrapAncho =
                widget.ajustarLinea ? std::max(1.0f, rect.ancho - 2.0f * margen) : 0.0f;
            const ImVec2 medidas =
                fuente ? fuente->CalcTextSizeA(tamano, FLT_MAX, wrapAncho,
                                               widget.texto.c_str(), nullptr,
                                               nullptr)
                       : ImVec2(0.0f, 0.0f);
            float posX = rect.x + margen;
            if (widget.alineacionTexto == AlineacionTextoUI::Centro) {
                posX = rect.x + (rect.ancho - medidas.x) * 0.5f;
            } else if (widget.alineacionTexto == AlineacionTextoUI::Derecha) {
                posX = rect.x + rect.ancho - margen - medidas.x;
            }
            const float posY = widget.centrarVertical
                                   ? rect.y + (rect.alto - medidas.y) * 0.5f
                                   : rect.y + margen;
            const ImVec2 posicion(posX, posY);
            dibujo->AddText(fuente, tamano, posicion, colorU32(widget.colorTexto),
                            widget.texto.c_str(), nullptr, wrapAncho);
            break;
        }
        case TipoWidgetUI::Boton: {
            const ColorUI fondo = EstiloWidgetUI::fondoBoton(
                widget, sistema.sobreIndice(i), sistema.pulsadoIndice(i));
            const ImTextureID texturaBoton = widget.rutaTextura.empty()
                                                 ? ImTextureID_Invalid
                                                 : texturaDe(widget.rutaTextura);
            if (texturaBoton != ImTextureID_Invalid) {
                // Con imagen, el color del estado la tine.
                dibujo->AddImage(ImTextureRef(texturaBoton), minimo, maximo,
                                 ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f),
                                 colorU32(fondo));
            } else {
                dibujo->AddRectFilled(minimo, maximo, colorU32(fondo),
                                      kRedondeo * escala);
            }
            if (widget.texto.empty()) break;
            const float tamano = std::max(6.0f, tamanoTextoEfectivo(widget) * escala);
            const float margen = kMargenTexto * escala;
            const float wrapAncho =
                widget.ajustarLinea ? std::max(1.0f, rect.ancho - 2.0f * margen) : 0.0f;
            const ImVec2 medidas =
                fuente ? fuente->CalcTextSizeA(tamano, FLT_MAX, wrapAncho,
                                               widget.texto.c_str(), nullptr,
                                               nullptr)
                       : ImVec2(0.0f, 0.0f);
            float posX = rect.x + (rect.ancho - medidas.x) * 0.5f;
            if (widget.alineacionTexto == AlineacionTextoUI::Izquierda && widget.ajustarLinea) {
                posX = rect.x + margen;
            } else if (widget.alineacionTexto == AlineacionTextoUI::Derecha) {
                posX = rect.x + rect.ancho - margen - medidas.x;
            }
            const ImVec2 posicion(posX, rect.y + (rect.alto - medidas.y) * 0.5f);
            dibujo->AddText(fuente, tamano, posicion, colorU32(widget.colorTexto),
                            widget.texto.c_str(), nullptr, wrapAncho);
            break;
        }
        case TipoWidgetUI::Deslizador: {
            const float valor = sistema.valorDeslizadorIndice(i, widget.valor);
            const float vmin = std::min(widget.valorMin, widget.valorMax);
            const float vmax = std::max(widget.valorMin, widget.valorMax);
            const float frac = (vmax - vmin > 1e-6f)
                                   ? std::clamp((valor - vmin) / (vmax - vmin), 0.0f, 1.0f)
                                   : 0.0f;
            const float trackH = std::max(4.0f * escala, rect.alto * 0.34f);
            const float trackY = rect.y + (rect.alto - trackH) * 0.5f;
            const float rnd = trackH * 0.5f;
            dibujo->AddRectFilled(ImVec2(rect.x, trackY),
                                  ImVec2(rect.x + rect.ancho, trackY + trackH),
                                  colorU32(widget.color), rnd);
            if (frac > 0.001f) {
                dibujo->AddRectFilled(ImVec2(rect.x, trackY),
                                      ImVec2(rect.x + rect.ancho * frac, trackY + trackH),
                                      colorU32(widget.colorRelleno), rnd);
            }
            const float knobR = std::max(5.0f * escala, rect.alto * 0.44f);
            const float knobX = std::clamp(rect.x + rect.ancho * frac,
                                           rect.x + knobR,
                                           std::max(rect.x + knobR, rect.x + rect.ancho - knobR));
            const float knobY = rect.y + rect.alto * 0.5f;
            ColorUI cPerilla = widget.colorPerilla;
            if (!widget.interactivo) {
                cPerilla.r *= 0.6f; cPerilla.g *= 0.6f; cPerilla.b *= 0.6f;
            } else if (sistema.sobreIndice(i) || sistema.pulsadoIndice(i)) {
                cPerilla.r = std::min(1.0f, cPerilla.r + 0.15f);
                cPerilla.g = std::min(1.0f, cPerilla.g + 0.15f);
                cPerilla.b = std::min(1.0f, cPerilla.b + 0.15f);
            }
            dibujo->AddCircleFilled(ImVec2(knobX, knobY), knobR, colorU32(cPerilla), 16);
            break;
        }
        case TipoWidgetUI::Casilla: {
            const bool marcada = sistema.marcadoCasillaIndice(i, widget.marcada);
            const float lado = std::min(rect.alto, std::max(14.0f * escala, rect.alto * 0.82f));
            const float bx = rect.x;
            const float by = rect.y + (rect.alto - lado) * 0.5f;
            const ImVec2 bMin(bx, by);
            const ImVec2 bMax(bx + lado, by + lado);
            ColorUI cFondo = widget.color;
            if (widget.interactivo && sistema.sobreIndice(i)) {
                cFondo.r = std::min(1.0f, cFondo.r + 0.14f);
                cFondo.g = std::min(1.0f, cFondo.g + 0.14f);
                cFondo.b = std::min(1.0f, cFondo.b + 0.14f);
            }
            dibujo->AddRectFilled(bMin, bMax, colorU32(cFondo), kRedondeo * escala);
            ColorUI cBorde = widget.colorTexto;
            cBorde.a *= 0.55f;
            dibujo->AddRect(bMin, bMax, colorU32(cBorde), kRedondeo * escala, 0,
                            std::max(1.0f, 1.5f * escala));
            if (marcada) {
                const float pad = lado * 0.22f;
                dibujo->AddRectFilled(ImVec2(bx + pad, by + pad),
                                      ImVec2(bx + lado - pad, by + lado - pad),
                                      colorU32(widget.colorMarca), kRedondeo * escala);
            }
            if (!widget.texto.empty()) {
                const float tamano = std::max(6.0f, tamanoTextoEfectivo(widget) * escala);
                const ImVec2 med = fuente
                    ? fuente->CalcTextSizeA(tamano, FLT_MAX, 0.0f, widget.texto.c_str())
                    : ImVec2(0.0f, 0.0f);
                dibujo->AddText(fuente, tamano,
                                ImVec2(bx + lado + 8.0f * escala,
                                       rect.y + (rect.alto - med.y) * 0.5f),
                                colorU32(widget.colorTexto), widget.texto.c_str());
            }
            break;
        }
        case TipoWidgetUI::Desplegable: {
            const int sel = sistema.seleccionDesplegableIndice(i, widget.indiceSeleccionado);
            ColorUI cFondo = widget.color;
            if (widget.interactivo && (sistema.sobreIndice(i) || sistema.desplegableAbiertoIndice(i))) {
                cFondo.r = std::min(1.0f, cFondo.r + 0.12f);
                cFondo.g = std::min(1.0f, cFondo.g + 0.12f);
                cFondo.b = std::min(1.0f, cFondo.b + 0.12f);
            }
            dibujo->AddRectFilled(minimo, maximo, colorU32(cFondo), kRedondeo * escala);
            ColorUI cBorde = widget.colorTexto;
            cBorde.a *= 0.45f;
            dibujo->AddRect(minimo, maximo, colorU32(cBorde), kRedondeo * escala, 0,
                            std::max(1.0f, 1.2f * escala));
            const std::string etiqueta =
                (sel >= 0 && static_cast<std::size_t>(sel) < widget.opciones.size())
                    ? widget.opciones[static_cast<std::size_t>(sel)]
                    : widget.texto;
            const float tamano = std::max(6.0f, tamanoTextoEfectivo(widget) * escala);
            const float margen = 8.0f * escala;
            if (!etiqueta.empty()) {
                const ImVec2 med = fuente
                    ? fuente->CalcTextSizeA(tamano, FLT_MAX, 0.0f, etiqueta.c_str())
                    : ImVec2(0.0f, 0.0f);
                dibujo->AddText(fuente, tamano,
                                ImVec2(rect.x + margen, rect.y + (rect.alto - med.y) * 0.5f),
                                colorU32(widget.colorTexto), etiqueta.c_str());
            }
            // Flecha desplegable a la derecha
            const float ax = rect.x + rect.ancho - 14.0f * escala;
            const float ay = rect.y + rect.alto * 0.5f;
            const float sz = 4.5f * escala;
            if (sistema.desplegableAbiertoIndice(i)) {
                dibujo->AddTriangleFilled(ImVec2(ax - sz, ay + sz * 0.5f),
                                          ImVec2(ax + sz, ay + sz * 0.5f),
                                          ImVec2(ax, ay - sz * 0.7f),
                                          colorU32(widget.colorTexto));
            } else {
                dibujo->AddTriangleFilled(ImVec2(ax - sz, ay - sz * 0.5f),
                                          ImVec2(ax + sz, ay - sz * 0.5f),
                                          ImVec2(ax, ay + sz * 0.7f),
                                          colorU32(widget.colorTexto));
            }
            break;
        }
        default:
            break;
        }
    }

    // Segunda pasada: listas de desplegables abiertos siempre por encima de los
    // demas widgets del lienzo para que no queden tapadas por filas inferiores.
    for (std::size_t i = 0; i < widgets.size(); ++i) {
        const WidgetUI& widget = widgets[i];
        if (!widget.visible || widget.tipo != TipoWidgetUI::Desplegable) continue;
        if (!sistema.desplegableAbiertoIndice(i) || widget.opciones.empty()) continue;

        const RectUI& rectOrig = rectangulos[i];
        const float rx = origenX + rectOrig.x * escala;
        const float ry = origenY + rectOrig.y * escala;
        const float rw = rectOrig.ancho * escala;
        const float rh = rectOrig.alto * escala;
        const float itemH = std::max(24.0f * escala, rh);
        const float tamano = std::max(6.0f, tamanoTextoEfectivo(widget) * escala);
        const float margen = 8.0f * escala;
        const int sel = sistema.seleccionDesplegableIndice(i, widget.indiceSeleccionado);
        const int hoverOp = sistema.opcionSobreIndice(i);

        const ImVec2 lMin(rx, ry + rh);
        const ImVec2 lMax(rx + rw, ry + rh + itemH * static_cast<float>(widget.opciones.size()));
        dibujo->AddRectFilled(lMin, lMax, colorU32(widget.colorLista), kRedondeo * escala);

        for (std::size_t k = 0; k < widget.opciones.size(); ++k) {
            const float iy = ry + rh + itemH * static_cast<float>(k);
            if (static_cast<int>(k) == hoverOp || static_cast<int>(k) == sel) {
                ColorUI cRes = widget.colorResalte;
                if (static_cast<int>(k) != hoverOp) cRes.a *= 0.65f;
                dibujo->AddRectFilled(ImVec2(rx, iy), ImVec2(rx + rw, iy + itemH),
                                      colorU32(cRes), 0.0f);
            }
            const std::string& opt = widget.opciones[k];
            const ImVec2 med = fuente
                ? fuente->CalcTextSizeA(tamano, FLT_MAX, 0.0f, opt.c_str())
                : ImVec2(0.0f, 0.0f);
            dibujo->AddText(fuente, tamano,
                            ImVec2(rx + margen, iy + (itemH - med.y) * 0.5f),
                            colorU32(widget.colorTexto), opt.c_str());
        }
        ColorUI cBorde = widget.colorTexto;
        cBorde.a *= 0.45f;
        dibujo->AddRect(lMin, lMax, colorU32(cBorde), kRedondeo * escala, 0,
                        std::max(1.0f, 1.2f * escala));
    }
}
