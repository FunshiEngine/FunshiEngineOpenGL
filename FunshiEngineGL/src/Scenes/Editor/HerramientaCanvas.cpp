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
#include "HerramientaCanvas.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>

#include <imgui.h>

#include "EdicionCanvasComun.h"
#include "EditorController.h"
#include "../Juego/Canvas3D.h"
#include "../Juego/InterfacesJuego.h"
#include "../Registro/SceneRegistry.h"
#include "../../Comandos/Componentes/AjustarRectUIComando.h"
#include "../../Comandos/GestorComandos.h"
#include "../../Objetos/Componentes/Interfaz/CanvasUI.h"
#include "../../Objetos/Componentes/Interfaz/InterfazGrafica.h"
#include "../../Objetos/GameObject.h"
#include "../../Rendering/Render2D/UIRenderer.h"

namespace {

using EdicionCanvasComun::escribir;
using EdicionCanvasComun::geometriaDe;
using EdicionCanvasComun::hijoHacia;
using EdicionCanvasComun::iguales;

// Margen alrededor del marco cuando se encuadra en la vista.
constexpr float kMargen = 28.0f;
// Medio lado de un asa y radio del pivote, en pixeles de la vista.
constexpr float kAsa = 4.0f;
constexpr float kPivote = 5.0f;
// Distancia extra para agarrar un asa o el pivote.
constexpr float kTolerancia = 3.0f;
// Lado minimo de un elemento al redimensionarlo (pixeles de la pantalla).
constexpr float kLadoMinimo = 2.0f;

// Coordenada en la vista de un lado del asa (-1 inicio, 0 medio, 1 fin).
float lado(float inicio, float largo, int cual) {
    return cual < 0 ? inicio : (cual > 0 ? inicio + largo : inicio + largo * 0.5f);
}

// Cursor del raton para un asa.
ImGuiMouseCursor cursorDe(LadosAsaUI lados) {
    if (lados.x == 0) return ImGuiMouseCursor_ResizeNS;
    if (lados.y == 0) return ImGuiMouseCursor_ResizeEW;
    return lados.x == lados.y ? ImGuiMouseCursor_ResizeNWSE : ImGuiMouseCursor_ResizeNESW;
}

ImU32 colorAcento(const float c[4], float alfa) {
    return ImGui::ColorConvertFloat4ToU32(ImVec4(c[0], c[1], c[2], c[3] * alfa));
}

} // namespace

void HerramientaCanvas::reiniciar() {
    canvas_ = nullptr;
    elementos_.clear();
    arrastre_ = Arrastre::Nada;
    idArrastrado_ = -1;
}

void HerramientaCanvas::preparar(GameObject* seleccionado, const VistaEscena& vista,
                                 const PantallaCanvasEditor& pantalla) {
    canvas_ = nullptr;
    elementos_.clear();
    if (!seleccionado || !vista.valida()) return;
    // Solo el modo Pantalla se edita sobre la vista.
    if (!RecolectorCanvas::enCanvasDePantalla(*seleccionado)) return;
    canvas_ = RecolectorCanvas::canvasRaiz(*seleccionado);
    const Canvas* c = canvas_->getComponent<Canvas>();

    if (pantalla.fija && pantalla.ancho > 0.0f && pantalla.alto > 0.0f) {
        anchoPantalla_ = pantalla.ancho;
        altoPantalla_ = pantalla.alto;
        marco_.x = pantalla.x;
        marco_.y = pantalla.y;
        marco_.escala = pantalla.escala > 0.0f ? pantalla.escala : 1.0f;
    } else {
        anchoPantalla_ = std::max(1.0f, static_cast<float>(c->datos().referencia[0]));
        altoPantalla_ = std::max(1.0f, static_cast<float>(c->datos().referencia[1]));
        marco_ = encuadrarPantalla(RectUI{vista.x, vista.y, vista.ancho, vista.alto},
                                   anchoPantalla_, altoPantalla_, kMargen);
    }
    escalaCanvas_ = RecolectorCanvas::escalaDe(*canvas_, anchoPantalla_, altoPantalla_);
    elementos_ = RecolectorCanvas::resolver(*canvas_, anchoPantalla_, altoPantalla_);
}

const RecolectorCanvas::ElementoCanvas*
HerramientaCanvas::elementoDe(const GameObject* objeto) const {
    for (const auto& e : elementos_)
        if (e.objeto == objeto) return &e;
    return nullptr;
}

void HerramientaCanvas::terminarArrastre(EditorController& editor,
                                         SceneRegistry* registro) {
    const Arrastre era = arrastre_;
    arrastre_ = Arrastre::Nada;
    if (era == Arrastre::Nada || !registro) return;
    GameObject* objeto = registro->getObjectByID(idArrastrado_);
    auto* rect = objeto ? objeto->getComponent<RectTransformUI>() : nullptr;
    if (!rect || iguales(rect->datos(), datosIniciales_)) return;
    editor.getGestorComandos()->ejecutar(std::make_unique<AjustarRectUIComando>(
        registro, idArrastrado_, datosIniciales_, rect->datos()));
}

bool HerramientaCanvas::procesar(EditorController& editor, SceneRegistry* registro,
                                 const VistaEscena& vista,
                                 const PantallaCanvasEditor& pantalla) {
    GameObject* seleccionado = editor.getSelectedObject();
    preparar(seleccionado, vista, pantalla);
    if (!canvas_) {
        arrastre_ = Arrastre::Nada;
        return false;
    }

    const ImGuiIO& io = ImGui::GetIO();
    const float mx = io.MousePos.x;
    const float my = io.MousePos.y;
    const float s = marco_.escala;

    // Arrastre en curso: sigue al raton hasta soltar el boton.
    if (arrastre_ != Arrastre::Nada) {
        GameObject* objeto = registro ? registro->getObjectByID(idArrastrado_) : nullptr;
        auto* rect = objeto ? objeto->getComponent<RectTransformUI>() : nullptr;
        if (!rect || objeto != seleccionado) {
            arrastre_ = Arrastre::Nada;
            return false;
        }
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            terminarArrastre(editor, registro);
            return true;
        }
        const float dx = (mx - inicioX_) / s;
        const float dy = (my - inicioY_) / s;
        GeometriaUI g = geometriaInicial_;
        if (arrastre_ == Arrastre::Mover)
            g = moverRectUI(geometriaInicial_, dx, dy, escalaCanvas_);
        else if (arrastre_ == Arrastre::Asa)
            g = redimensionarRectUI(geometriaInicial_, rectInicial_, lados_, dx, dy,
                                    escalaCanvas_, kLadoMinimo);
        else
            g = moverPivoteUI(geometriaInicial_, rectInicial_, padreInicial_,
                              (mx - marco_.x) / s, (my - marco_.y) / s, escalaCanvas_);
        funshi::escena::RectTransformUI datos = datosIniciales_;
        escribir(g, datos);
        rect->fijarDatos(datos);
        return true;
    }

    if (!vista.mouseEncima || !ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        return false;

    auto empezar = [&](GameObject* objeto, const RecolectorCanvas::ElementoCanvas& e,
                       Arrastre tipo) {
        const auto* rect = objeto->getComponent<RectTransformUI>();
        if (!rect) return;
        arrastre_ = tipo;
        idArrastrado_ = objeto->getId();
        inicioX_ = mx;
        inicioY_ = my;
        datosIniciales_ = rect->datos();
        geometriaInicial_ = geometriaDe(datosIniciales_);
        rectInicial_ = e.rect;
        padreInicial_ = e.padre;
    };

    // Primero el pivote y las asas del elemento seleccionado.
    if (const auto* sel = elementoDe(seleccionado)) {
        const RectUI& r = sel->rect;
        const auto* d = seleccionado->getComponent<RectTransformUI>();
        if (d) {
            const float piv[2] = {std::clamp(d->datos().pivote[0], 0.0f, 1.0f),
                                  std::clamp(d->datos().pivote[1], 0.0f, 1.0f)};
            const float px = marco_.x + (r.x + r.ancho * piv[0]) * s;
            const float py = marco_.y + (r.y + r.alto * piv[1]) * s;
            if (std::hypot(mx - px, my - py) <= kPivote + kTolerancia) {
                empezar(seleccionado, *sel, Arrastre::Pivote);
                return true;
            }
        }
        const float x0 = marco_.x + r.x * s;
        const float y0 = marco_.y + r.y * s;
        for (int ly = -1; ly <= 1; ++ly) {
            for (int lx = -1; lx <= 1; ++lx) {
                if (lx == 0 && ly == 0) continue;
                const float hx = lado(x0, r.ancho * s, lx);
                const float hy = lado(y0, r.alto * s, ly);
                if (std::fabs(mx - hx) <= kAsa + kTolerancia &&
                    std::fabs(my - hy) <= kAsa + kTolerancia) {
                    lados_ = LadosAsaUI{lx, ly};
                    empezar(seleccionado, *sel, Arrastre::Asa);
                    return true;
                }
            }
        }
    }

    const float cx = (mx - marco_.x) / s;
    const float cy = (my - marco_.y) / s;
    const RecolectorCanvas::ElementoCanvas* arriba = nullptr;
    for (auto it = elementos_.rbegin(); it != elementos_.rend(); ++it) {
        if (it->rect.contiene(cx, cy)) {
            arriba = &*it;
            break;
        }
    }

    // El elemento seleccionado tiene prioridad: se mueve aunque otro lo tape.
    // Con doble clic se entra al hijo que esta bajo el raton.
    if (const auto* sel = elementoDe(seleccionado); sel && sel->rect.contiene(cx, cy)) {
        GameObject* hijo = arriba ? hijoHacia(seleccionado, arriba->objeto) : nullptr;
        const auto* elementoHijo = hijo ? elementoDe(hijo) : nullptr;
        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && elementoHijo) {
            editor.selectObject(hijo);
            empezar(hijo, *elementoHijo, Arrastre::Mover);
        } else {
            empezar(seleccionado, *sel, Arrastre::Mover);
        }
        return true;
    }

    // Otro elemento: se elige el del mismo nivel que la seleccion (el hijo del
    // ancestro comun que lleva al de mas arriba), asi un clic sobre la
    // etiqueta de un boton elige el boton y no el texto.
    if (arriba) {
        GameObject* elegido = EdicionCanvasComun::elegirDelMismoNivel(
            canvas_, seleccionado, arriba->objeto);
        if (elegido != seleccionado) editor.selectObject(elegido);
        if (const auto* e = elementoDe(elegido)) empezar(elegido, *e, Arrastre::Mover);
        return true;
    }

    // Zona vacia del marco: el Canvas.
    const RectUI pantallaCanvas{0.0f, 0.0f, anchoPantalla_, altoPantalla_};
    if (pantallaCanvas.contiene(cx, cy)) {
        if (canvas_ != seleccionado) editor.selectObject(canvas_);
        return true;
    }
    return false;
}

void HerramientaCanvas::dibujar(ImDrawList* dibujo, UIRenderer* renderer,
                                GameObject* seleccionado, const VistaEscena& vista,
                                const PantallaCanvasEditor& pantalla,
                                const float acento[4]) {
    preparar(seleccionado, vista, pantalla);
    if (!canvas_ || !dibujo) return;

    const float s = marco_.escala;
    const ImVec2 m0(marco_.x, marco_.y);
    const ImVec2 m1(marco_.x + anchoPantalla_ * s, marco_.y + altoPantalla_ * s);
    const ImU32 cAcento = colorAcento(acento, 1.0f);
    const ImU32 cBlanco = IM_COL32(255, 255, 255, 255);

    dibujo->PushClipRect(ImVec2(vista.x, vista.y),
                         ImVec2(vista.x + vista.ancho, vista.y + vista.alto), true);

    // Marco de la pantalla. Sin el simulador, un velo tenue separa la
    // interfaz de la escena de atras y un rotulo dice la resolucion.
    if (!pantalla.fija) {
        dibujo->AddRectFilled(m0, m1, IM_COL32(0, 0, 0, 70));
        char rotulo[48];
        std::snprintf(rotulo, sizeof(rotulo), "%.0f x %.0f", anchoPantalla_,
                      altoPantalla_);
        dibujo->AddText(ImVec2(m0.x, m0.y - ImGui::GetFontSize() - 4.0f),
                        IM_COL32(255, 255, 255, 170), rotulo);
    }
    dibujo->AddRect(m0, m1,
                    canvas_ == seleccionado ? cAcento : IM_COL32(255, 255, 255, 140),
                    0.0f, 0, canvas_ == seleccionado ? 2.0f : 1.0f);

    // La interfaz tal como se vera en el juego.
    if (renderer) {
        RecolectorCanvas::construir(*canvas_, anchoPantalla_, altoPantalla_, lienzo_);
        lienzo_.layout(anchoPantalla_, altoPantalla_);
        dibujo->PushClipRect(m0, m1, true);
        renderer->dibujar(lienzo_, sistema_, dibujo, marco_.x, marco_.y, s);
        dibujo->PopClipRect();
    }

    // Contorno fino de cada elemento: deja ver los que no pintan nada.
    for (const auto& e : elementos_) {
        if (e.objeto == seleccionado) continue;
        dibujo->AddRect(ImVec2(marco_.x + e.rect.x * s, marco_.y + e.rect.y * s),
                        ImVec2(marco_.x + (e.rect.x + e.rect.ancho) * s,
                               marco_.y + (e.rect.y + e.rect.alto) * s),
                        IM_COL32(255, 255, 255, 70));
    }

    const auto* sel = elementoDe(seleccionado);
    const auto* rt = seleccionado ? seleccionado->getComponent<RectTransformUI>() : nullptr;
    if (sel && rt) {
        const RectUI& r = sel->rect;
        const RectUI& p = sel->padre;
        const auto& d = rt->datos();
        const float x0 = marco_.x + r.x * s;
        const float y0 = marco_.y + r.y * s;
        const float w = r.ancho * s;
        const float h = r.alto * s;

        // Anclas: un rombo en cada esquina del tramo dentro del padre.
        const float ax[2] = {std::clamp(d.anclaMin[0], 0.0f, 1.0f),
                             std::clamp(std::max(d.anclaMin[0], d.anclaMax[0]), 0.0f, 1.0f)};
        const float ay[2] = {std::clamp(d.anclaMin[1], 0.0f, 1.0f),
                             std::clamp(std::max(d.anclaMin[1], d.anclaMax[1]), 0.0f, 1.0f)};
        for (float fx : ax) {
            for (float fy : ay) {
                const float qx = marco_.x + (p.x + p.ancho * fx) * s;
                const float qy = marco_.y + (p.y + p.alto * fy) * s;
                dibujo->AddQuadFilled(ImVec2(qx, qy - 5.0f), ImVec2(qx + 5.0f, qy),
                                      ImVec2(qx, qy + 5.0f), ImVec2(qx - 5.0f, qy),
                                      colorAcento(acento, 0.55f));
            }
        }

        dibujo->AddRect(ImVec2(x0, y0), ImVec2(x0 + w, y0 + h), cAcento, 0.0f, 0, 2.0f);
        for (int ly = -1; ly <= 1; ++ly) {
            for (int lx = -1; lx <= 1; ++lx) {
                if (lx == 0 && ly == 0) continue;
                const float hx = lado(x0, w, lx);
                const float hy = lado(y0, h, ly);
                dibujo->AddRectFilled(ImVec2(hx - kAsa, hy - kAsa),
                                      ImVec2(hx + kAsa, hy + kAsa), cBlanco);
                dibujo->AddRect(ImVec2(hx - kAsa, hy - kAsa),
                                ImVec2(hx + kAsa, hy + kAsa), cAcento);
            }
        }
        const float px = x0 + w * std::clamp(d.pivote[0], 0.0f, 1.0f);
        const float py = y0 + h * std::clamp(d.pivote[1], 0.0f, 1.0f);
        dibujo->AddCircleFilled(ImVec2(px, py), kPivote, cBlanco);
        dibujo->AddCircle(ImVec2(px, py), kPivote, cAcento, 0, 2.0f);

        // Cursor segun lo que hay bajo el raton (o lo que se arrastra).
        const ImGuiIO& io = ImGui::GetIO();
        if (vista.mouseEncima || arrastre_ != Arrastre::Nada) {
            if (arrastre_ == Arrastre::Asa) {
                ImGui::SetMouseCursor(cursorDe(lados_));
            } else if (arrastre_ == Arrastre::Mover || arrastre_ == Arrastre::Pivote) {
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
            } else {
                for (int ly = -1; ly <= 1; ++ly) {
                    for (int lx = -1; lx <= 1; ++lx) {
                        if (lx == 0 && ly == 0) continue;
                        if (std::fabs(io.MousePos.x - lado(x0, w, lx)) <= kAsa + kTolerancia &&
                            std::fabs(io.MousePos.y - lado(y0, h, ly)) <= kAsa + kTolerancia)
                            ImGui::SetMouseCursor(cursorDe(LadosAsaUI{lx, ly}));
                    }
                }
            }
        }
    }

    dibujo->PopClipRect();
}

void HerramientaCanvas::dibujarEscenaCompleta(ImDrawList* dibujo,
                                              UIRenderer* renderer,
                                              ListaDE<GameObject*>* objetos,
                                              const VistaEscena& vista,
                                              const PantallaCanvasEditor& pantalla) {
    canvas_ = nullptr;
    elementos_.clear();
    if (!dibujo || !renderer || !objetos || !vista.valida()) return;

    const std::vector<GameObject*> canvases = Canvas3D::recolectarPantalla(objetos);
    const std::vector<InterfazGrafica*> interfaces =
        InterfacesJuego::recolectarInterfacesGraficas(objetos);
    if (canvases.empty() && interfaces.empty()) return;

    float origenX = vista.x;
    float origenY = vista.y;
    float ancho = vista.ancho;
    float alto = vista.alto;
    float escala = 1.0f;
    if (pantalla.fija && pantalla.ancho > 0.0f && pantalla.alto > 0.0f) {
        origenX = pantalla.x;
        origenY = pantalla.y;
        ancho = pantalla.ancho;
        alto = pantalla.alto;
        escala = pantalla.escala > 0.0f ? pantalla.escala : 1.0f;
    }

    const ImVec2 clipMin(origenX, origenY);
    const ImVec2 clipMax(origenX + ancho * escala, origenY + alto * escala);
    dibujo->PushClipRect(ImVec2(vista.x, vista.y),
                         ImVec2(vista.x + vista.ancho, vista.y + vista.alto), true);
    dibujo->PushClipRect(clipMin, clipMax, true);

    for (GameObject* objeto : canvases) {
        if (!objeto || !objeto->getComponent<Canvas>()) continue;
        RecolectorCanvas::construir(*objeto, ancho, alto, lienzo_);
        lienzo_.layout(ancho, alto);
        renderer->dibujar(lienzo_, sistema_, dibujo, origenX, origenY, escala);
    }

    for (InterfazGrafica* ig : interfaces) {
        if (!ig || !ig->estaActiva()) continue;
        const bool hayEstado = !ig->estado().entradas().empty();
        for (CapaInterfaz* capa : ig->capasActivasOrdenadas()) {
            if (!capa) continue;
            if (capa->tipo != TipoCapaInterfaz::Nativa &&
                capa->tipo != TipoCapaInterfaz::Kotlin)
                continue;
            LienzoUI copia = capa->lienzoNativo;
            if (hayEstado) {
                for (WidgetUI& w : copia.widgets()) {
                    if (!w.texto.empty() && w.texto.find("{{") != std::string::npos)
                        w.texto = ig->estado().resolverPlaceholders(w.texto);
                }
            }
            copia.layout(ancho, alto);
            renderer->dibujar(copia, sistema_, dibujo, origenX, origenY, escala);
        }
    }

    dibujo->PopClipRect();
    dibujo->PopClipRect();
}
