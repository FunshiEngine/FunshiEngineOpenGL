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

#include "../../../Localizacion/Localizacion.h"
#include "../../../Objetos/Componentes/Escena/CameraComponent.h"
#include "../../../Scenes/Editor/EditorController.h"
#include "../../../Scenes/Registro/SceneRegistry.h"
#include "../../Tema/TemaEditor.h"
#include "../../Widgets/Widgets.h"
#include "../SelectorArchivoProyecto.h"
#include "../Skybox/SelectorArchivoCubemap.h"

using Localizacion::Texto;
using Localizacion::tr;

namespace {

// Aviso comun de los elementos: sin Canvas arriba o sin rectangulo no se
// dibujan.
void avisosElemento(GameObject* objeto) {
    if (!objeto) return;
    if (!canvasQueContiene(*objeto))
        TemaEditor::texto(TemaEditor::RolColor::Aviso, "%s", tr(Texto::UINecesitaCanvas));
    if (!objeto->getComponent<RectTransformUI>())
        TemaEditor::texto(TemaEditor::RolColor::Aviso, "%s", tr(Texto::UINecesitaRect));
}

bool campoComboByte(const char* etiqueta, std::uint8_t& valor, const Texto* opciones,
                    int cantidad) {
    const char* textos[8];
    const int n = std::min(cantidad, 8);
    for (int i = 0; i < n; ++i) textos[i] = tr(opciones[i]);
    int actual = std::min<int>(valor, n - 1);
    if (!Widgets::campoCombo(etiqueta, &actual, textos, n)) return false;
    valor = static_cast<std::uint8_t>(actual);
    return true;
}

void campoFraccion2(const char* etiqueta, float* v) {
    if (Widgets::campoVector2(etiqueta, v, 0.01f, 0.0f, 1.0f, "%.2f")) {
        v[0] = std::clamp(v[0], 0.0f, 1.0f);
        v[1] = std::clamp(v[1], 0.0f, 1.0f);
    }
}

}  // namespace

void SettingsCanvas::dibujar(Canvas& canvas) {
    auto& d = canvas.datos();
    // Origen de arrastre: lleva el nombre del objeto del Canvas para
    // asignarlo a un campo de script de tipo Canvas.
    Widgets::botonAncho(tr(Texto::AsignarInterfazAUnScript));
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", tr(Texto::ArrastraAUnCampoDe));
    if (gameObject_ && ImGui::BeginDragDropSource()) {
        const char* dueno = gameObject_->inputName;
        ImGui::SetDragDropPayload("COMPONENTE_INTERFAZ", dueno, std::strlen(dueno) + 1);
        ImGui::TextUnformatted(gameObject_->inputName);
        ImGui::EndDragDropSource();
    }

    const Texto modos[] = {Texto::CanvasModoPantalla, Texto::CanvasModoCamara,
                           Texto::CanvasModoMundo};
    campoComboByte(tr(Texto::CanvasModoDibujo), d.modo, modos, 3);
    if (d.modo == 1) {
        editarCamara(d);
        if (Widgets::campoFloat(tr(Texto::CanvasDistanciaPlano), &d.distancia, 0.05f, 0.01f,
                                10000.0f, "%.2f"))
            d.distancia = std::clamp(d.distancia, 0.01f, 10000.0f);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", tr(Texto::CanvasDistanciaAyuda));
    } else if (d.modo == 2) {
        if (Widgets::campoFloat(tr(Texto::CanvasPixelesPorUnidad), &d.pixelesPorUnidad, 1.0f,
                                1.0f, 100000.0f, "%.0f"))
            d.pixelesPorUnidad = std::clamp(d.pixelesPorUnidad, 1.0f, 100000.0f);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", tr(Texto::CanvasPixelesPorUnidadAyuda));
    }

    int orden = d.orden;
    if (Widgets::campoEntero(tr(Texto::CanvasOrden), &orden, 0.1f)) d.orden = orden;

    const Texto escalados[] = {Texto::CanvasPixelesConstantes, Texto::CanvasEscalarConPantalla};
    campoComboByte(tr(Texto::CanvasEscalado), d.modoEscalado, escalados, 2);
    if (d.modoEscalado == 0) {
        if (Widgets::campoFloat(tr(Texto::CanvasFactorEscala), &d.factorFijo, 0.01f, 0.05f,
                                20.0f, "%.2f"))
            d.factorFijo = std::clamp(d.factorFijo, 0.05f, 20.0f);
    } else {
        if (Widgets::campoVector2(tr(Texto::CanvasResolucionReferencia), d.referencia, 1.0f,
                                  1.0f, 16384.0f, "%.0f")) {
            d.referencia[0] = std::clamp(d.referencia[0], 1.0f, 16384.0f);
            d.referencia[1] = std::clamp(d.referencia[1], 1.0f, 16384.0f);
        }
        if (Widgets::campoDeslizador(tr(Texto::CanvasMezcla), &d.mezcla, 0.0f, 1.0f, "%.2f"))
            d.mezcla = std::clamp(d.mezcla, 0.0f, 1.0f);
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", tr(Texto::CanvasMezclaAyuda));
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
    const char* actual = d.camara.empty() ? tr(Texto::CanvasCamaraActiva) : d.camara.c_str();
    Widgets::etiqueta(tr(Texto::CanvasCamaraObjeto));
    ImGui::SetNextItemWidth(Widgets::anchoValor());
    if (ImGui::BeginCombo("##camaraCanvas", actual)) {
        if (ImGui::Selectable(tr(Texto::CanvasCamaraActiva), d.camara.empty()) &&
            !d.camara.empty()) {
            d.camara.clear();
            Widgets::notificarEdicion();
        }
        for (const std::string& nombre : camaras) {
            if (ImGui::Selectable(nombre.c_str(), nombre == d.camara) && nombre != d.camara) {
                d.camara = nombre;
                Widgets::notificarEdicion();
            }
        }
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", tr(Texto::CanvasCamaraAyuda));
    if (!d.camara.empty() &&
        std::find(camaras.begin(), camaras.end(), d.camara) == camaras.end() && escena) {
        TemaEditor::texto(TemaEditor::RolColor::Aviso, "%s", tr(Texto::CanvasCamaraNoEncontrada));
    }
}

void SettingsRectTransformUI::dibujar(RectTransformUI& rect) {
    auto& d = rect.datos();
    if (!canvasQueContiene(*gameObject_))
        TemaEditor::texto(TemaEditor::RolColor::Aviso, "%s", tr(Texto::UINecesitaCanvas));

    // Preajustes: anclas y pivote en una de las nueve posiciones, o estirado
    // en los dos ejes.
    const Texto nombres[] = {Texto::ArribaIzquierda, Texto::ArribaCentro, Texto::ArribaDerecha,
                             Texto::MedioIzquierda,  Texto::Centro,       Texto::MedioDerecha,
                             Texto::AbajoIzquierda,  Texto::AbajoCentro,  Texto::AbajoDerecha};
    const char* actual = "";
    if (d.anclaMin[0] == 0.0f && d.anclaMin[1] == 0.0f && d.anclaMax[0] == 1.0f &&
        d.anclaMax[1] == 1.0f) {
        actual = tr(Texto::RectUIEstirar);
    }
    for (int i = 0; i < 9; ++i) {
        const float x = 0.5f * static_cast<float>(i % 3);
        const float y = 0.5f * static_cast<float>(i / 3);
        if (d.anclaMin[0] == x && d.anclaMax[0] == x && d.pivote[0] == x &&
            d.anclaMin[1] == y && d.anclaMax[1] == y && d.pivote[1] == y) {
            actual = tr(nombres[i]);
        }
    }
    Widgets::etiqueta(tr(Texto::RectUIPreajustes));
    ImGui::SetNextItemWidth(Widgets::anchoValor());
    if (ImGui::BeginCombo("##preajustesRect", actual)) {
        for (int i = 0; i < 9; ++i) {
            if (ImGui::Selectable(tr(nombres[i]))) {
                const float x = 0.5f * static_cast<float>(i % 3);
                const float y = 0.5f * static_cast<float>(i / 3);
                d.anclaMin[0] = d.anclaMax[0] = d.pivote[0] = x;
                d.anclaMin[1] = d.anclaMax[1] = d.pivote[1] = y;
                Widgets::notificarEdicion();
            }
        }
        if (ImGui::Selectable(tr(Texto::RectUIEstirar))) {
            d.anclaMin[0] = d.anclaMin[1] = 0.0f;
            d.anclaMax[0] = d.anclaMax[1] = 1.0f;
            d.pivote[0] = d.pivote[1] = 0.5f;
            d.posicion[0] = d.posicion[1] = 0.0f;
            d.tamano[0] = d.tamano[1] = 0.0f;
            Widgets::notificarEdicion();
        }
        ImGui::EndCombo();
    }

    Widgets::campoVector2(tr(Texto::Posicion), d.posicion, 1.0f, 0.0f, 0.0f, "%.1f");
    Widgets::campoVector2(tr(Texto::Tamano), d.tamano, 1.0f, 0.0f, 0.0f, "%.1f");
    campoFraccion2(tr(Texto::RectUIAnclaMin), d.anclaMin);
    campoFraccion2(tr(Texto::RectUIAnclaMax), d.anclaMax);
    campoFraccion2(tr(Texto::RectUIPivote), d.pivote);
    Widgets::nota("%s", tr(Texto::RectUIAyuda));
}

void SettingsImagenUI::dibujar(ImagenUI& imagen) {
    auto& d = imagen.datos();
    avisosElemento(gameObject_);
    CampoArchivo campo;
    campo.etiqueta = tr(Texto::Imagen);
    campo.vacio = tr(Texto::NingunaImagen);
    std::string nueva;
    if (campoArchivo(&contexto_, campo, d.rutaTextura,
                     [](const std::string& r) {
                         return SelectorArchivoCubemap::esImagenCubemap(r);
                     },
                     nueva)) {
        d.rutaTextura = nueva;
        Widgets::notificarEdicion();
    }
    Widgets::campoColor4(tr(Texto::Color), d.color);
    Widgets::casilla(tr(Texto::UIBloqueaRaton), &d.bloqueaRaton);
}

void SettingsPanelUI::dibujar(PanelUI& panel) {
    auto& d = panel.datos();
    avisosElemento(gameObject_);
    Widgets::campoColor4(tr(Texto::Color), d.color);
    Widgets::casilla(tr(Texto::UIBloqueaRaton), &d.bloqueaRaton);
}

void SettingsTextoUI::dibujar(TextoUI& texto) {
    auto& d = texto.datos();
    avisosElemento(gameObject_);
    Widgets::campoTextoMultilinea(tr(Texto::TextoDelWidget), d.texto);
    if (Widgets::campoFloat(tr(Texto::TamanoDelTexto), &d.tamanoFuente, 0.25f, 4.0f, 512.0f,
                            "%.1f")) {
        d.tamanoFuente = std::clamp(d.tamanoFuente, 4.0f, 512.0f);
    }
    Widgets::campoColor4(tr(Texto::ColorDelTexto), d.color);
    const Texto alineaciones[] = {Texto::UIIzquierda, Texto::Centro, Texto::UIDerecha};
    campoComboByte(tr(Texto::UIAlineacion), d.alineacion, alineaciones, 3);
    Widgets::casilla(tr(Texto::UIAjustarLineas), &d.ajustarLinea);
}

void SettingsBotonUI::dibujar(BotonUI& boton) {
    auto& d = boton.datos();
    avisosElemento(gameObject_);
    Widgets::casilla(tr(Texto::UIInteractivo), &d.interactivo);
    Widgets::campoColor4(tr(Texto::UIColorNormal), d.colorNormal);
    Widgets::campoColor4(tr(Texto::UIColorSobre), d.colorSobre);
    Widgets::campoColor4(tr(Texto::UIColorPulsado), d.colorPulsado);
    Widgets::nota("%s", tr(Texto::UIBotonAyuda));
}

void SettingsGrupoUI::dibujar(GrupoUI& grupo) {
    auto& d = grupo.datos();
    if (Widgets::campoDeslizador("Alfa grupo", &d.alfa, 0.0f, 1.0f, "%.2f")) {
        d.alfa = std::clamp(d.alfa, 0.0f, 1.0f);
    }
    Widgets::casilla(tr(Texto::UIInteractivo), &d.interactivo);
    Widgets::casilla(tr(Texto::UIBloqueaRaton), &d.bloqueaRaton);
}

void SettingsDeslizadorUI::dibujar(DeslizadorUI& deslizador) {
    auto& d = deslizador.datos();
    avisosElemento(gameObject_);
    Widgets::casilla(tr(Texto::UIInteractivo), &d.interactivo);
    Widgets::campoFloat("Minimo", &d.valorMin, 0.05f, -10000.0f, 10000.0f, "%.2f");
    Widgets::campoFloat("Maximo", &d.valorMax, 0.05f, -10000.0f, 10000.0f, "%.2f");
    if (d.valorMax < d.valorMin) d.valorMax = d.valorMin;
    if (Widgets::campoDeslizador("Valor", &d.valor, d.valorMin, d.valorMax, "%.2f")) {
        d.valor = std::clamp(d.valor, d.valorMin, d.valorMax);
    }
    if (Widgets::campoFloat("Paso", &d.paso, 0.01f, 0.0f, 1000.0f, "%.2f")) {
        d.paso = std::max(0.0f, d.paso);
    }
    Widgets::campoColor4("Fondo", d.colorFondo);
    Widgets::campoColor4("Relleno", d.colorRelleno);
    Widgets::campoColor4("Perilla", d.colorPerilla);
}

void SettingsCasillaUI::dibujar(CasillaUI& casilla) {
    auto& d = casilla.datos();
    avisosElemento(gameObject_);
    Widgets::casilla("Marcada", &d.marcada);
    Widgets::casilla(tr(Texto::UIInteractivo), &d.interactivo);
    Widgets::campoTextoMultilinea(tr(Texto::TextoDelWidget), d.texto);
    if (Widgets::campoFloat(tr(Texto::TamanoDelTexto), &d.tamanoFuente, 0.25f, 4.0f, 512.0f, "%.1f")) {
        d.tamanoFuente = std::clamp(d.tamanoFuente, 4.0f, 512.0f);
    }
    Widgets::campoColor4("Fondo", d.colorFondo);
    Widgets::campoColor4("Marca", d.colorMarca);
    Widgets::campoColor4(tr(Texto::ColorDelTexto), d.colorTexto);
}

void SettingsDesplegableUI::dibujar(DesplegableUI& desplegable) {
    auto& d = desplegable.datos();
    avisosElemento(gameObject_);
    Widgets::casilla(tr(Texto::UIInteractivo), &d.interactivo);
    std::string unido;
    for (std::size_t i = 0; i < d.opciones.size(); ++i) {
        if (i > 0) unido.push_back('\n');
        unido += d.opciones[i];
    }
    if (Widgets::campoTextoMultilinea("Opciones (1 por linea)", unido)) {
        d.opciones.clear();
        std::size_t ini = 0;
        while (ini <= unido.size()) {
            const std::size_t fin = unido.find('\n', ini);
            std::string linea = (fin == std::string::npos) ? unido.substr(ini)
                                                           : unido.substr(ini, fin - ini);
            if (!linea.empty() && linea.back() == '\r') linea.pop_back();
            if (!linea.empty()) d.opciones.push_back(std::move(linea));
            if (fin == std::string::npos) break;
            ini = fin + 1;
        }
        if (d.indiceSeleccionado >= static_cast<int>(d.opciones.size())) {
            d.indiceSeleccionado = d.opciones.empty() ? 0 : static_cast<int>(d.opciones.size()) - 1;
        }
    }
    int idx = d.indiceSeleccionado;
    if (Widgets::campoEntero("Indice seleccionado", &idx, 0.1f)) {
        const int maxIdx = d.opciones.empty() ? 0 : static_cast<int>(d.opciones.size()) - 1;
        d.indiceSeleccionado = std::clamp(idx, 0, maxIdx);
    }
    if (Widgets::campoFloat(tr(Texto::TamanoDelTexto), &d.tamanoFuente, 0.25f, 4.0f, 512.0f, "%.1f")) {
        d.tamanoFuente = std::clamp(d.tamanoFuente, 4.0f, 512.0f);
    }
    Widgets::campoColor4("Fondo", d.colorFondo);
    Widgets::campoColor4("Lista", d.colorLista);
    Widgets::campoColor4("Resalte", d.colorResalte);
    Widgets::campoColor4(tr(Texto::ColorDelTexto), d.colorTexto);
}
