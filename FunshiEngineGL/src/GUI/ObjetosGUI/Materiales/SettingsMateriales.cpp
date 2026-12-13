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

#include "SettingsMateriales.h"

#include <algorithm>
#include <cstring>
#include <exception>
#include <memory>
#include <string>
#include <vector>

#include "../../../Assets/Mallas/AssetManager.h"
#include "../../../Assets/Mallas/Mesh.h"
#include "../../../Objetos/Componentes/Render/Materiales.h"
#include "../../../Objetos/Componentes/Render/Model.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Rendering/Preview/IPreviewMaterial.h"
#include "../../../Scenes/Editor/EditorController.h"
#include "../Material/EditorMaterialGUI.h"
#include <imgui.h>
#include "../../../Localizacion/Localizacion.h"
#include "../../Widgets/Widgets.h"

#include <cstdio>

using Localizacion::Texto;

SettingsMateriales::SettingsMateriales(GameObject* gameObject,
                                         EditorController* editor,
                                         IPreviewMaterial* preview)
    : SettingsComponent(demangle(typeid(Materiales).name())),
      gameObject(gameObject),
      editor(editor),
      preview(preview) {}

SettingsMateriales::~SettingsMateriales() {}

Component* SettingsMateriales::getComponent() {
    return objetivo<Materiales>(gameObject);
}

void SettingsMateriales::showDataComponent() {
    Materiales* materiales = objetivo<Materiales>(gameObject);
    if (!materiales) return;

    using Localizacion::tr;
    Widgets::nota("%s", tr(Texto::CadaRegionDeLaMalla));

    if (Widgets::botonAncho(tr(Texto::SincronizarConElModelo))) {
        // Nombres de material que declara la malla del Model hermano, en el
        // orden de sus submallas.
        std::vector<std::string> nombres;
        Model* model = gameObject->getComponent<Model>();
        if (model && editor && editor->getAssetManager()) {
            try {
                std::shared_ptr<const Mesh> malla =
                    editor->getAssetManager()->getMesh(model->getPath());
                if (malla) {
                    for (const SubMalla& region : malla->subMallas) {
                        nombres.push_back(region.nombreMaterial);
                    }
                }
            } catch (const std::exception&) {
            }
        }
        const int anadidas = materiales->sincronizarCon(nombres);
        if (nombres.empty()) {
            mensaje_ = tr(Texto::ElModeloNoDeclaraRegiones);
        } else {
            char texto[128];
            std::snprintf(texto, sizeof(texto), tr(Texto::RegionesAnadidas), anadidas);
            mensaje_ = texto;
        }
    }

    // Nueva region: nombre a la izquierda del valor y Anadir al final de la
    // fila (tambien con Enter).
    char buffer[256] = {0};
    std::strncpy(buffer, nombreNuevaRegion_.c_str(), sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';
    Widgets::etiqueta(tr(Texto::NuevaRegion));
    const char* anadir = tr(Texto::Anadir);
    const float anchoBoton = ImGui::CalcTextSize(anadir).x + ImGui::GetStyle().FramePadding.x * 2.0f;
    ImGui::SetNextItemWidth(std::max(1.0f, Widgets::anchoValor() - anchoBoton - ImGui::GetStyle().ItemSpacing.x));
    const bool enter = ImGui::InputText("##nuevaRegion", buffer, sizeof(buffer),
                                        ImGuiInputTextFlags_EnterReturnsTrue);
    nombreNuevaRegion_ = buffer;
    ImGui::SameLine();
    if ((ImGui::Button(anadir) || enter) && !nombreNuevaRegion_.empty()) {
        mensaje_ = materiales->agregarRegion(nombreNuevaRegion_) ? std::string()
                                                                 : tr(Texto::YaExisteUnaRegionCon);
        nombreNuevaRegion_.clear();
    }
    if (!mensaje_.empty()) Widgets::nota("%s", mensaje_.c_str());

    // Cada region es una seccion plegable con su editor de material y, al
    // pie, Quitar region.
    const std::size_t cantidad = materiales->cantidadRegiones();
    if (presetsAplicados_.size() < cantidad) {
        presetsAplicados_.resize(cantidad, -1);
    }
    for (std::size_t i = 0; i < cantidad; ++i) {
        const Materiales::Region& region = materiales->regiones()[i];
        ImGui::PushID(static_cast<int>(i));
        if (Widgets::seccion(region.nombre.c_str(), true)) {
            if (region.material) {
                const std::string clave = "region:" +
                                          std::to_string(gameObject->getId()) +
                                          ":" + region.nombre;
                dibujarEditorMaterial(*region.material, presetsAplicados_[i],
                                      preview, clave, &contexto_);
            }
            const bool quitar = Widgets::botonAncho(tr(Texto::QuitarRegion));
            Widgets::terminarSeccion();
            if (quitar) {
                materiales->quitarRegion(region.nombre);
                ImGui::PopID();
                break; // la lista cambio: se vuelve a dibujar en el proximo frame
            }
        }
        ImGui::PopID();
    }
}
