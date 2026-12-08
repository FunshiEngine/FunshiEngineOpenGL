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

#include <cstdio>
#include <cstring>
#include <string>

#include <imgui.h>

#include "../../../UI/KotlinUI/MotorInterfazKotlin.h"

SettingsInterfazGrafica::SettingsInterfazGrafica(GameObject* gameObject)
    : gameObject(gameObject) {}

void SettingsInterfazGrafica::showDataComponent() {
    auto* comp = objetivo<InterfazGrafica>(gameObject);
    if (!comp) return;

    bool activa = comp->estaActiva();
    if (ImGui::Checkbox("Activa##IGU", &activa)) comp->setActiva(activa);
    ImGui::SameLine();
    float z = comp->getZ();
    ImGui::SetNextItemWidth(100.0f);
    if (ImGui::DragFloat("Orden Z##IGU", &z, 0.1f)) comp->setZ(z);

    ImGui::Separator();
    ImGui::Text("Capas combinables (%zu):", comp->capas().size());

    if (ImGui::SmallButton("+ Capa Nativa")) {
        comp->agregarCapaNativa("", static_cast<float>(comp->capas().size()));
        capaSeleccionada_ = static_cast<int>(comp->capas().size()) - 1;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("+ Capa Web")) {
        comp->agregarCapaWeb("", "", static_cast<float>(comp->capas().size()));
        capaSeleccionada_ = static_cast<int>(comp->capas().size()) - 1;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("+ Capa Kotlin")) {
        comp->agregarCapaKotlin("", "", "",
                                static_cast<float>(comp->capas().size()));
        capaSeleccionada_ = static_cast<int>(comp->capas().size()) - 1;
    }

    auto& capas = comp->capas();
    if (capaSeleccionada_ >= static_cast<int>(capas.size())) {
        capaSeleccionada_ = static_cast<int>(capas.size()) - 1;
    }

    for (std::size_t i = 0; i < capas.size(); ++i) {
        CapaInterfaz& c = capas[i];
        ImGui::PushID(static_cast<int>(i));
        ImGui::Checkbox("##Activa", &c.activa);
        ImGui::SameLine();
        const std::string etiqueta =
            "[" + std::string(nombreTipoCapaInterfaz(c.tipo)) + "] " + c.id +
            " (z=" + std::to_string(static_cast<int>(c.zLocal)) + ")";
        const bool sel = (capaSeleccionada_ == static_cast<int>(i));
        if (ImGui::Selectable(etiqueta.c_str(), sel, 0, ImVec2(210.0f, 0.0f))) {
            capaSeleccionada_ = static_cast<int>(i);
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("^") && i > 0) {
            comp->moverCapa(i, i - 1);
            capaSeleccionada_ = static_cast<int>(i - 1);
            ImGui::PopID();
            break;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("v") && i + 1 < capas.size()) {
            comp->moverCapa(i, i + 1);
            capaSeleccionada_ = static_cast<int>(i + 1);
            ImGui::PopID();
            break;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("X")) {
            comp->quitarCapaIndice(i);
            ImGui::PopID();
            break;
        }
        ImGui::PopID();
    }

    if (capaSeleccionada_ >= 0 &&
        capaSeleccionada_ < static_cast<int>(capas.size())) {
        ImGui::Separator();
        CapaInterfaz& c = capas[static_cast<std::size_t>(capaSeleccionada_)];

        char idBuf[128] = "";
        std::snprintf(idBuf, sizeof(idBuf), "%s", c.id.c_str());
        if (ImGui::InputText("ID capa", idBuf, sizeof(idBuf))) c.id = idBuf;
        ImGui::DragFloat("zLocal", &c.zLocal, 0.5f);

        if (c.tipo == TipoCapaInterfaz::Nativa) {
            ImGui::Text("Widgets nativos: %zu", c.lienzoNativo.widgets().size());
            if (ImGui::SmallButton("+ Etiqueta")) {
                WidgetUI w;
                w.id = "lbl_" + std::to_string(c.lienzoNativo.widgets().size() + 1);
                w.tipo = TipoWidgetUI::Etiqueta;
                w.texto = "Texto";
                c.lienzoNativo.agregar(std::move(w));
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("+ Boton")) {
                WidgetUI w;
                w.id = "btn_" + std::to_string(c.lienzoNativo.widgets().size() + 1);
                w.tipo = TipoWidgetUI::Boton;
                w.texto = "Boton";
                w.tamano = Vec2UI{140.0f, 36.0f};
                c.lienzoNativo.agregar(std::move(w));
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("+ Panel")) {
                WidgetUI w;
                w.id = "pnl_" + std::to_string(c.lienzoNativo.widgets().size() + 1);
                w.tipo = TipoWidgetUI::Panel;
                w.tamano = Vec2UI{240.0f, 120.0f};
                c.lienzoNativo.agregar(std::move(w));
            }
            for (std::size_t wi = 0; wi < c.lienzoNativo.widgets().size(); ++wi) {
                WidgetUI w = c.lienzoNativo.widgets()[wi];
                ImGui::PushID(static_cast<int>(wi));
                if (ImGui::TreeNode(w.id.c_str())) {
                    char txt[256] = "";
                    std::snprintf(txt, sizeof(txt), "%s", w.texto.c_str());
                    bool mod = false;
                    if (ImGui::InputText("Texto", txt, sizeof(txt))) {
                        w.texto = txt;
                        mod = true;
                    }
                    if (ImGui::DragFloat2("Pos", &w.desplazamiento.x, 1.0f)) mod = true;
                    if (ImGui::DragFloat2("Tam", &w.tamano.x, 1.0f, 0.0f, 4096.0f)) mod = true;
                    if (ImGui::Checkbox("Visible", &w.visible)) mod = true;
                    if (mod) c.lienzoNativo.actualizar(wi, w);
                    if (ImGui::SmallButton("Eliminar widget")) {
                        c.lienzoNativo.quitar(wi);
                        ImGui::TreePop();
                        ImGui::PopID();
                        break;
                    }
                    ImGui::TreePop();
                }
                ImGui::PopID();
            }
        } else if (c.tipo == TipoCapaInterfaz::Web) {
            char rutaBuf[512] = "";
            std::snprintf(rutaBuf, sizeof(rutaBuf), "%s", c.web.rutaHtml.c_str());
            if (ImGui::InputText("Archivo HTML", rutaBuf, sizeof(rutaBuf))) {
                c.web.rutaHtml = rutaBuf;
            }
            ImGui::Checkbox("Tamano automatico (CSS)", &c.web.tamanoAuto);
            if (!c.web.tamanoAuto) {
                ImGui::DragFloat2("Tamano Web", &c.web.tamano.x, 1.0f, 0.0f, 4096.0f);
            }
            ImGui::DragFloat2("Desplazamiento Web", &c.web.desplazamiento.x, 1.0f);
        } else if (c.tipo == TipoCapaInterfaz::Kotlin) {
            char rutaKt[512] = "";
            std::snprintf(rutaKt, sizeof(rutaKt), "%s", c.kotlin.rutaScriptKt.c_str());
            if (ImGui::InputText("Script Kotlin (.kt)", rutaKt, sizeof(rutaKt))) {
                c.kotlin.rutaScriptKt = rutaKt;
            }
            char claseBuf[128] = "";
            std::snprintf(claseBuf, sizeof(claseBuf), "%s", c.kotlin.nombreClase.c_str());
            if (ImGui::InputText("Clase InterfazKotlin", claseBuf, sizeof(claseBuf))) {
                c.kotlin.nombreClase = claseBuf;
            }
            if (ImGui::SmallButton("Recargar Kotlin UI")) {
                if (c.handleKotlinRuntime != 0) {
                    MotorInterfazKotlin::destruirInstancia(c.handleKotlinRuntime);
                    c.handleKotlinRuntime = 0;
                }
                c.errorKotlinRuntime.clear();
            }
            if (!c.errorKotlinRuntime.empty()) {
                ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%s",
                                   c.errorKotlinRuntime.c_str());
            }
        }
    }

    // Estado compartido entre las 3 tecnologias (Nativa/Web/Kotlin).
    ImGui::Separator();
    if (ImGui::TreeNode("Estado compartido (KV JSON)")) {
        static char claveNueva[64] = "";
        static char valorNuevo[128] = "";
        ImGui::SetNextItemWidth(110.0f);
        ImGui::InputTextWithHint("##ClaveEst", "clave", claveNueva, sizeof(claveNueva));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(120.0f);
        ImGui::InputTextWithHint("##ValEst", "valor JSON", valorNuevo, sizeof(valorNuevo));
        ImGui::SameLine();
        if (ImGui::SmallButton("Fijar") && claveNueva[0] != '\0') {
            comp->estado().establecer(claveNueva, valorNuevo);
            claveNueva[0] = '\0';
            valorNuevo[0] = '\0';
        }
        for (const auto& par : comp->estado().entradas()) {
            ImGui::BulletText("%s = %s", par.first.c_str(), par.second.c_str());
        }
        ImGui::TreePop();
    }
}
