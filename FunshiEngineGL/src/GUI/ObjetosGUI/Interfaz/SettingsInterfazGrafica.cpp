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
#include "SettingsInterfazGrafica.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <typeinfo>

#include <imgui.h>

#include "../../Tema/Escala.h"
#include "../../Tema/TemaEditor.h"
#include "../../Widgets/Widgets.h"
#include "../SelectorArchivoProyecto.h"
#include "../../../Herramientas/TypeUtils.h"
#include "../../../Localizacion/Localizacion.h"
#include "../../../UI/KotlinUI/MotorInterfazKotlin.h"

using Localizacion::Texto;
using Localizacion::tr;

namespace {

bool terminaEn(const std::string& ruta, const char* extension) {
    return SelectorArchivoProyecto::extension(ruta) == extension;
}

// Fila con un campo de texto sobre un std::string.
bool editarTexto(const char* etiqueta, std::string& valor, char* buffer, std::size_t tamano) {
    std::snprintf(buffer, tamano, "%s", valor.c_str());
    if (!Widgets::campoTexto(etiqueta, buffer, tamano)) return false;
    valor = buffer;
    return true;
}

// Fila de una capa en la lista: casilla de activa, nombre seleccionable y
// botones para subirla, bajarla o quitarla. Devuelve 0 si se eligio, 1 subir,
// 2 bajar, 3 quitar o -1.
int filaCapa(CapaInterfaz& capa, bool seleccionada, bool primera, bool ultima) {
    if (ImGui::Checkbox("##activa", &capa.activa)) Widgets::notificarEdicion();
    ImGui::SameLine();
    const float alto = ImGui::GetFrameHeight();
    const float separacion = ImGui::GetStyle().ItemSpacing.x;
    const float botones = alto * 3.0f + separacion * 3.0f;
    const std::string texto = "[" + std::string(nombreTipoCapaInterfaz(capa.tipo)) + "] " + capa.id +
                              "  z " + std::to_string(static_cast<int>(capa.zLocal));
    int accion = -1;
    if (ImGui::Selectable(texto.c_str(), seleccionada, 0,
                          ImVec2(std::max(1.0f, Widgets::anchoValor() - botones), alto)))
        accion = 0;
    ImGui::SameLine();
    ImGui::BeginDisabled(primera);
    if (ImGui::ArrowButton("##subir", ImGuiDir_Up)) accion = 1;
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(ultima);
    if (ImGui::ArrowButton("##bajar", ImGuiDir_Down)) accion = 2;
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("x##quitar", ImVec2(alto, alto))) accion = 3;
    return accion;
}

}  // namespace

SettingsInterfazGrafica::SettingsInterfazGrafica(GameObject* gameObject)
    : SettingsComponent(demangle(typeid(InterfazGrafica).name())),
      gameObject(gameObject) {}

bool SettingsInterfazGrafica::tieneActivoEnCabecera() {
    return objetivo<InterfazGrafica>(gameObject) != nullptr;
}
bool SettingsInterfazGrafica::activoEnCabecera() {
    auto* comp = objetivo<InterfazGrafica>(gameObject);
    return comp && comp->estaActiva();
}
void SettingsInterfazGrafica::fijarActivoEnCabecera(bool activo) {
    if (auto* comp = objetivo<InterfazGrafica>(gameObject)) comp->setActiva(activo);
}

void SettingsInterfazGrafica::showDataComponent() {
    auto* comp = objetivo<InterfazGrafica>(gameObject);
    if (!comp) return;

    float z = comp->getZ();
    if (Widgets::campoFloat("Orden Z", &z, 0.1f)) comp->setZ(z);

    auto& capas = comp->capas();
    if (capaSeleccionada_ >= static_cast<int>(capas.size()))
        capaSeleccionada_ = static_cast<int>(capas.size()) - 1;

    // Lista de capas combinables: el orden es el de apilado.
    char tituloCapas[64];
    std::snprintf(tituloCapas, sizeof(tituloCapas), "Capas (%zu)###capas", capas.size());
    if (Widgets::seccion(tituloCapas, true)) {
        for (std::size_t i = 0; i < capas.size(); ++i) {
            ImGui::PushID(static_cast<int>(i));
            const int accion = filaCapa(capas[i], capaSeleccionada_ == static_cast<int>(i), i == 0,
                                        i + 1 >= capas.size());
            ImGui::PopID();
            if (accion == 0) capaSeleccionada_ = static_cast<int>(i);
            if (accion == 1) {
                comp->moverCapa(i, i - 1);
                capaSeleccionada_ = static_cast<int>(i - 1);
                break;
            }
            if (accion == 2) {
                comp->moverCapa(i, i + 1);
                capaSeleccionada_ = static_cast<int>(i + 1);
                break;
            }
            if (accion == 3) {
                comp->quitarCapaIndice(i);
                break;
            }
        }
        const char* agregar[] = {"+ Nativa", "+ Web", "+ Kotlin"};
        const float orden = static_cast<float>(capas.size());
        switch (Widgets::filaBotones(agregar, 3)) {
        case 0: comp->agregarCapaNativa("", orden); break;
        case 1: comp->agregarCapaWeb("", "", orden); break;
        case 2: comp->agregarCapaKotlin("", "", "", orden); break;
        default: break;
        }
        if (static_cast<float>(capas.size()) > orden) capaSeleccionada_ = static_cast<int>(capas.size()) - 1;
        Widgets::terminarSeccion();
    }

    if (capaSeleccionada_ >= 0 && capaSeleccionada_ < static_cast<int>(capas.size())) {
        CapaInterfaz& c = capas[static_cast<std::size_t>(capaSeleccionada_)];
        const std::string tituloCapa = "Capa " + (c.id.empty() ? std::to_string(capaSeleccionada_) : c.id) +
                                       "###capaSeleccionada";
        if (Widgets::seccion(tituloCapa.c_str(), true)) {
            char idBuf[128];
            editarTexto("ID", c.id, idBuf, sizeof(idBuf));
            Widgets::campoFloat("Z local", &c.zLocal, 0.5f);

            if (c.tipo == TipoCapaInterfaz::Nativa) {
                const char* agregar[] = {"+ Etiqueta", "+ Boton", "+ Panel"};
                const int nuevo = Widgets::filaBotones(agregar, 3);
                const std::string numero = std::to_string(c.lienzoNativo.widgets().size() + 1);
                if (nuevo == 0) {
                    WidgetUI w;
                    w.id = "lbl_" + numero;
                    w.tipo = TipoWidgetUI::Etiqueta;
                    w.texto = "Texto";
                    c.lienzoNativo.agregar(std::move(w));
                } else if (nuevo == 1) {
                    WidgetUI w;
                    w.id = "btn_" + numero;
                    w.tipo = TipoWidgetUI::Boton;
                    w.texto = "Boton";
                    w.tamano = Vec2UI{140.0f, 36.0f};
                    c.lienzoNativo.agregar(std::move(w));
                } else if (nuevo == 2) {
                    WidgetUI w;
                    w.id = "pnl_" + numero;
                    w.tipo = TipoWidgetUI::Panel;
                    w.tamano = Vec2UI{240.0f, 120.0f};
                    c.lienzoNativo.agregar(std::move(w));
                }
                for (std::size_t wi = 0; wi < c.lienzoNativo.widgets().size(); ++wi) {
                    WidgetUI w = c.lienzoNativo.widgets()[wi];
                    ImGui::PushID(static_cast<int>(wi));
                    bool quitar = false;
                    if (Widgets::seccion((w.id + "###widget").c_str())) {
                        char txt[256];
                        bool mod = editarTexto(tr(Texto::TextoDelWidget), w.texto, txt, sizeof(txt));
                        if (Widgets::campoVector2(tr(Texto::Posicion), &w.desplazamiento.x, 1.0f, 0.0f, 0.0f,
                                                  "%.0f"))
                            mod = true;
                        if (Widgets::campoVector2(tr(Texto::Tamano), &w.tamano.x, 1.0f, 0.0f, 4096.0f, "%.0f"))
                            mod = true;
                        if (Widgets::casilla(tr(Texto::Visible), &w.visible)) mod = true;
                        if (mod) c.lienzoNativo.actualizar(wi, w);
                        quitar = Widgets::botonAncho("Eliminar widget");
                        Widgets::terminarSeccion();
                    }
                    ImGui::PopID();
                    if (quitar) {
                        c.lienzoNativo.quitar(wi);
                        break;
                    }
                }
            } else if (c.tipo == TipoCapaInterfaz::Web) {
                CampoArchivo campoHtml;
                campoHtml.etiqueta = tr(Texto::ArchivoHtml);
                campoHtml.vacio = tr(Texto::NingunHtml);
                std::string nueva;
                if (campoArchivo(&contexto_, campoHtml, c.web.rutaHtml,
                                 [](const std::string& r) { return terminaEn(r, ".html"); }, nueva))
                    c.web.rutaHtml = nueva;
                Widgets::casilla(tr(Texto::TamanoAutomaticoCSS), &c.web.tamanoAuto);
                if (!c.web.tamanoAuto)
                    Widgets::campoVector2(tr(Texto::Tamano), &c.web.tamano.x, 1.0f, 0.0f, 4096.0f, "%.0f");
                Widgets::campoVector2(tr(Texto::Desplazamiento), &c.web.desplazamiento.x, 1.0f, 0.0f, 0.0f,
                                      "%.0f");
            } else if (c.tipo == TipoCapaInterfaz::Kotlin) {
                CampoArchivo campoKt;
                campoKt.etiqueta = "Script Kotlin";
                campoKt.vacio = tr(Texto::NingunScript);
                std::string nueva;
                if (campoArchivo(&contexto_, campoKt, c.kotlin.rutaScriptKt,
                                 [](const std::string& r) { return terminaEn(r, ".kt"); }, nueva))
                    c.kotlin.rutaScriptKt = nueva;
                char claseBuf[128];
                editarTexto("Clase", c.kotlin.nombreClase, claseBuf, sizeof(claseBuf));
                if (Widgets::botonAncho("Recargar Kotlin UI")) {
                    if (c.handleKotlinRuntime != 0) {
                        MotorInterfazKotlin::destruirInstancia(c.handleKotlinRuntime);
                        c.handleKotlinRuntime = 0;
                    }
                    c.errorKotlinRuntime.clear();
                }
                if (!c.errorKotlinRuntime.empty()) {
                    ImGui::PushStyleColor(ImGuiCol_Text, TemaEditor::color(TemaEditor::RolColor::Error));
                    ImGui::TextWrapped("%s", c.errorKotlinRuntime.c_str());
                    ImGui::PopStyleColor();
                }
            }
            Widgets::terminarSeccion();
        }
    }

    // Estado compartido entre las 3 tecnologias (Nativa/Web/Kotlin).
    if (Widgets::seccion("Estado compartido (KV JSON)")) {
        static char claveNueva[64] = "";
        static char valorNuevo[128] = "";
        // Clave, valor y boton en una sola fila.
        const float separacion = ImGui::GetStyle().ItemSpacing.x;
        const float boton = ImGui::CalcTextSize("Fijar").x + ImGui::GetStyle().FramePadding.x * 2.0f;
        const float campos = std::max(2.0f, Widgets::anchoValor() - boton - separacion * 2.0f);
        ImGui::SetNextItemWidth(std::floor(campos * 0.4f));
        ImGui::InputTextWithHint("##ClaveEst", "clave", claveNueva, sizeof(claveNueva));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(campos - std::floor(campos * 0.4f));
        ImGui::InputTextWithHint("##ValEst", "valor JSON", valorNuevo, sizeof(valorNuevo));
        ImGui::SameLine();
        if (ImGui::Button("Fijar") && claveNueva[0] != '\0') {
            comp->estado().establecer(claveNueva, valorNuevo);
            claveNueva[0] = '\0';
            valorNuevo[0] = '\0';
        }
        for (const auto& par : comp->estado().entradas()) {
            Widgets::etiqueta(par.first.c_str());
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(par.second.c_str());
        }
        Widgets::terminarSeccion();
    }
}
