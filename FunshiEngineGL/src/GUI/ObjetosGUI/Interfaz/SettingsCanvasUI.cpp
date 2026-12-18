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
#include "SettingsCanvasUI.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include <imgui.h>

#include "../../../Assets/Imagenes/StbImageLoader.h"
#include "../../../Localizacion/Localizacion.h"
#include "../../../Objetos/Componentes/Escena/CameraComponent.h"
#include "../../../Scenes/Editor/EditorController.h"
#include "../../../Scenes/Registro/SceneRegistry.h"
#include "../../Tema/TemaEditor.h"
#include "../../Widgets/Widgets.h"

using Localizacion::Texto;
using Localizacion::etiqueta;

namespace {

// Aviso comun de los elementos: sin Canvas arriba o sin rectangulo no se
// dibujan.
void avisosElemento(GameObject* objeto) {
    if (!objeto) return;
    if (!canvasQueContiene(*objeto))
        TemaEditor::texto(TemaEditor::RolColor::Aviso, "%s", Localizacion::tr(Texto::UINecesitaCanvas));
    if (!objeto->getComponent<RectTransformUI>())
        TemaEditor::texto(TemaEditor::RolColor::Aviso, "%s", Localizacion::tr(Texto::UINecesitaRect));
}

// Combo sobre un byte.
bool comboByte(const char* nombre, std::uint8_t& valor, const Texto* opciones, int cantidad) {
    int actual = std::min<int>(valor, cantidad - 1);
    bool cambio = false;
    if (ImGui::BeginCombo(nombre, Localizacion::tr(opciones[actual]))) {
        for (int i = 0; i < cantidad; ++i) {
            const bool elegido = i == actual;
            if (ImGui::Selectable(Localizacion::tr(opciones[i]), elegido)) {
                valor = static_cast<std::uint8_t>(i);
                cambio = true;
            }
            if (elegido) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    return cambio;
}

void editarFraccion2(const char* nombre, float* v) {
    if (ImGui::DragFloat2(nombre, v, 0.01f, 0.0f, 1.0f, "%.2f")) {
        v[0] = std::clamp(v[0], 0.0f, 1.0f);
        v[1] = std::clamp(v[1], 0.0f, 1.0f);
    }
}

// Boton con la ruta de la textura que acepta archivos de imagen arrastrados.
void editarTextura(std::string& ruta) {
    const char* texto = ruta.empty() ? Localizacion::tr(Texto::ArrastraTextura) : ruta.c_str();
    ImGui::Button(texto);
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
            const char* nueva = static_cast<const char*>(payload->Data);
            int ancho = 0;
            int alto = 0;
            if (StbImageLoader::dimensiones(nueva, ancho, alto)) ruta = nueva;
        }
        ImGui::EndDragDropTarget();
    }
    if (!ruta.empty()) {
        ImGui::SameLine();
        if (ImGui::Button(etiqueta(Texto::Quitar).c_str())) ruta.clear();
    }
}

// Texto de ayuda en gris que se ajusta al ancho del panel.
void ayuda(Texto t) {
    ImGui::PushStyleColor(ImGuiCol_Text, TemaEditor::color(TemaEditor::RolColor::Atenuado));
    ImGui::TextWrapped("%s", Localizacion::tr(t));
    ImGui::PopStyleColor();
}

// Texto de varias lineas sobre un std::string.
bool editarTextoLargo(const char* nombre, std::string& texto) {
    std::vector<char> buffer(texto.size() + 1024, '\0');
    std::copy(texto.begin(), texto.end(), buffer.begin());
    if (!ImGui::InputTextMultiline(nombre, buffer.data(), buffer.size(),
                                   ImVec2(0.0f, ImGui::GetTextLineHeight() * 3.5f)))
        return false;
    texto = buffer.data();
    return true;
}

} // namespace

void SettingsCanvas::dibujar(Canvas& canvas) {
    auto& d = canvas.datos();
    // Origen de arrastre: lleva el nombre del objeto del Canvas para
    // asignarlo a un campo de script de tipo Canvas.
    ImGui::Button(Localizacion::tr(Texto::AsignarInterfazAUnScript));
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", Localizacion::tr(Texto::ArrastraAUnCampoDe));
    if (gameObject_ && ImGui::BeginDragDropSource()) {
        const char* dueno = gameObject_->inputName;
        ImGui::SetDragDropPayload("COMPONENTE_INTERFAZ", dueno, std::strlen(dueno) + 1);
        ImGui::TextUnformatted(gameObject_->inputName);
        ImGui::EndDragDropSource();
    }

    const Texto modos[] = {Texto::CanvasModoPantalla, Texto::CanvasModoCamara,
                           Texto::CanvasModoMundo};
    comboByte(etiqueta(Texto::CanvasModoDibujo).c_str(), d.modo, modos, 3);
    if (d.modo == 1) {
        editarCamara(d);
        if (ImGui::DragFloat(etiqueta(Texto::CanvasDistanciaPlano).c_str(), &d.distancia,
                             0.05f, 0.01f, 10000.0f, "%.2f"))
            d.distancia = std::clamp(d.distancia, 0.01f, 10000.0f);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", Localizacion::tr(Texto::CanvasDistanciaAyuda));
    } else if (d.modo == 2) {
        if (ImGui::DragFloat(etiqueta(Texto::CanvasPixelesPorUnidad).c_str(),
                             &d.pixelesPorUnidad, 1.0f, 1.0f, 100000.0f, "%.0f"))
            d.pixelesPorUnidad = std::clamp(d.pixelesPorUnidad, 1.0f, 100000.0f);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", Localizacion::tr(Texto::CanvasPixelesPorUnidadAyuda));
    }

    int orden = d.orden;
    if (ImGui::DragInt(etiqueta(Texto::CanvasOrden).c_str(), &orden, 0.1f)) d.orden = orden;

    const Texto escalados[] = {Texto::CanvasPixelesConstantes, Texto::CanvasEscalarConPantalla};
    comboByte(etiqueta(Texto::CanvasEscalado).c_str(), d.modoEscalado, escalados, 2);
    if (d.modoEscalado == 0) {
        if (ImGui::DragFloat(etiqueta(Texto::CanvasFactorEscala).c_str(), &d.factorFijo, 0.01f,
                             0.05f, 20.0f, "%.2f"))
            d.factorFijo = std::clamp(d.factorFijo, 0.05f, 20.0f);
    } else {
        if (ImGui::DragFloat2(etiqueta(Texto::CanvasResolucionReferencia).c_str(), d.referencia,
                              1.0f, 1.0f, 16384.0f, "%.0f")) {
            d.referencia[0] = std::clamp(d.referencia[0], 1.0f, 16384.0f);
            d.referencia[1] = std::clamp(d.referencia[1], 1.0f, 16384.0f);
        }
        if (ImGui::SliderFloat(etiqueta(Texto::CanvasMezcla).c_str(), &d.mezcla, 0.0f, 1.0f, "%.2f"))
            d.mezcla = std::clamp(d.mezcla, 0.0f, 1.0f);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", Localizacion::tr(Texto::CanvasMezclaAyuda));
    }
}

void SettingsCanvas::editarCamara(funshi::escena::Canvas& d) {
    // Las camaras de la escena, por nombre; la primera opcion (vacia) es la
    // camara activa del juego.
    std::vector<std::string> camaras;
    SceneRegistry* escena = editor_ ? editor_->getScene() : nullptr;
    if (ListaDE<GameObject*>* objetos = escena ? escena->getGameObjects() : nullptr;
        objetos && !objetos->isEmpty()) {
        for (Position<GameObject*>* pos = objetos->first(); pos;
             pos = (pos != objetos->last()) ? objetos->next(pos) : nullptr) {
            GameObject* o = pos->getElement();
            if (o && o->getComponent<CameraComponent>()) camaras.emplace_back(o->inputName);
        }
    }
    const char* actual =
        d.camara.empty() ? Localizacion::tr(Texto::CanvasCamaraActiva) : d.camara.c_str();
    if (ImGui::BeginCombo(etiqueta(Texto::CanvasCamaraObjeto).c_str(), actual)) {
        if (ImGui::Selectable(Localizacion::tr(Texto::CanvasCamaraActiva), d.camara.empty()))
            d.camara.clear();
        for (const std::string& nombre : camaras) {
            if (ImGui::Selectable(nombre.c_str(), nombre == d.camara)) d.camara = nombre;
        }
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", Localizacion::tr(Texto::CanvasCamaraAyuda));
    // Un nombre que ya no existe se avisa: el Canvas usa la camara activa.
    if (!d.camara.empty() &&
        std::find(camaras.begin(), camaras.end(), d.camara) == camaras.end() && escena) {
        TemaEditor::texto(TemaEditor::RolColor::Aviso, "%s",
                          Localizacion::tr(Texto::CanvasCamaraNoEncontrada));
    }
}

void SettingsRectTransformUI::dibujar(RectTransformUI& rect) {
    auto& d = rect.datos();
    if (!canvasQueContiene(*gameObject_))
        TemaEditor::texto(TemaEditor::RolColor::Aviso, "%s", Localizacion::tr(Texto::UINecesitaCanvas));

    // Preajustes: anclas y pivote en una de las nueve posiciones, o estirado
    // en los dos ejes.
    const Texto nombres[] = {Texto::ArribaIzquierda, Texto::ArribaCentro, Texto::ArribaDerecha,
                             Texto::MedioIzquierda,  Texto::Centro,       Texto::MedioDerecha,
                             Texto::AbajoIzquierda,  Texto::AbajoCentro,  Texto::AbajoDerecha};
    // La vista previa nombra el preajuste que coincide con las anclas y el
    // pivote actuales; con otros valores queda vacia.
    const char* actual = "";
    if (d.anclaMin[0] == 0.0f && d.anclaMin[1] == 0.0f && d.anclaMax[0] == 1.0f &&
        d.anclaMax[1] == 1.0f) {
        actual = Localizacion::tr(Texto::RectUIEstirar);
    }
    for (int i = 0; i < 9; ++i) {
        const float x = 0.5f * static_cast<float>(i % 3);
        const float y = 0.5f * static_cast<float>(i / 3);
        if (d.anclaMin[0] == x && d.anclaMax[0] == x && d.pivote[0] == x &&
            d.anclaMin[1] == y && d.anclaMax[1] == y && d.pivote[1] == y) {
            actual = Localizacion::tr(nombres[i]);
        }
    }
    if (ImGui::BeginCombo(etiqueta(Texto::RectUIPreajustes).c_str(), actual)) {
        for (int i = 0; i < 9; ++i) {
            if (ImGui::Selectable(Localizacion::tr(nombres[i]))) {
                const float x = 0.5f * static_cast<float>(i % 3);
                const float y = 0.5f * static_cast<float>(i / 3);
                d.anclaMin[0] = d.anclaMax[0] = d.pivote[0] = x;
                d.anclaMin[1] = d.anclaMax[1] = d.pivote[1] = y;
            }
        }
        if (ImGui::Selectable(Localizacion::tr(Texto::RectUIEstirar))) {
            d.anclaMin[0] = d.anclaMin[1] = 0.0f;
            d.anclaMax[0] = d.anclaMax[1] = 1.0f;
            d.pivote[0] = d.pivote[1] = 0.5f;
            d.posicion[0] = d.posicion[1] = 0.0f;
            d.tamano[0] = d.tamano[1] = 0.0f;
        }
        ImGui::EndCombo();
    }

    ImGui::DragFloat2(etiqueta(Texto::Posicion).c_str(), d.posicion, 1.0f, 0.0f, 0.0f, "%.1f");
    ImGui::DragFloat2(etiqueta(Texto::Tamano).c_str(), d.tamano, 1.0f, 0.0f, 0.0f, "%.1f");
    editarFraccion2(etiqueta(Texto::RectUIAnclaMin).c_str(), d.anclaMin);
    editarFraccion2(etiqueta(Texto::RectUIAnclaMax).c_str(), d.anclaMax);
    editarFraccion2(etiqueta(Texto::RectUIPivote).c_str(), d.pivote);
    ayuda(Texto::RectUIAyuda);
}

void SettingsImagenUI::dibujar(ImagenUI& imagen) {
    auto& d = imagen.datos();
    avisosElemento(gameObject_);
    editarTextura(d.rutaTextura);
    if (ImGui::ColorEdit4(etiqueta(Texto::Color).c_str(), d.color)) Widgets::notificarEdicion();
    if (ImGui::Checkbox(etiqueta(Texto::UIBloqueaRaton).c_str(), &d.bloqueaRaton))
        Widgets::notificarEdicion();
}

void SettingsPanelUI::dibujar(PanelUI& panel) {
    auto& d = panel.datos();
    avisosElemento(gameObject_);
    if (ImGui::ColorEdit4(etiqueta(Texto::Color).c_str(), d.color)) Widgets::notificarEdicion();
    if (ImGui::Checkbox(etiqueta(Texto::UIBloqueaRaton).c_str(), &d.bloqueaRaton))
        Widgets::notificarEdicion();
}

void SettingsTextoUI::dibujar(TextoUI& texto) {
    auto& d = texto.datos();
    avisosElemento(gameObject_);
    editarTextoLargo(etiqueta(Texto::TextoDelWidget).c_str(), d.texto);
    if (ImGui::DragFloat(etiqueta(Texto::TamanoDelTexto).c_str(), &d.tamanoFuente, 0.25f, 4.0f,
                         512.0f, "%.1f")) {
        d.tamanoFuente = std::clamp(d.tamanoFuente, 4.0f, 512.0f);
        Widgets::notificarEdicion();
    }
    if (ImGui::ColorEdit4(etiqueta(Texto::ColorDelTexto).c_str(), d.color))
        Widgets::notificarEdicion();
    const Texto alineaciones[] = {Texto::UIIzquierda, Texto::Centro, Texto::UIDerecha};
    comboByte(etiqueta(Texto::UIAlineacion).c_str(), d.alineacion, alineaciones, 3);
    if (ImGui::Checkbox(etiqueta(Texto::UIAjustarLineas).c_str(), &d.ajustarLinea))
        Widgets::notificarEdicion();
}

void SettingsBotonUI::dibujar(BotonUI& boton) {
    auto& d = boton.datos();
    avisosElemento(gameObject_);
    if (ImGui::Checkbox(etiqueta(Texto::UIInteractivo).c_str(), &d.interactivo))
        Widgets::notificarEdicion();
    if (ImGui::ColorEdit4(etiqueta(Texto::UIColorNormal).c_str(), d.colorNormal))
        Widgets::notificarEdicion();
    if (ImGui::ColorEdit4(etiqueta(Texto::UIColorSobre).c_str(), d.colorSobre))
        Widgets::notificarEdicion();
    if (ImGui::ColorEdit4(etiqueta(Texto::UIColorPulsado).c_str(), d.colorPulsado))
        Widgets::notificarEdicion();
    ayuda(Texto::UIBotonAyuda);
}
