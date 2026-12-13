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
#include "SettingsModel.h"

#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/Render/Model.h"
#include "../../../Assets/Mallas/AssimpMeshLoader.h"
#include "../../../Localizacion/Localizacion.h"

using Localizacion::Texto;
#include <imgui.h>
#include <filesystem>
#include <iostream>
#include <string>

#include "../CambioPanel.h"
#include "../../Widgets/Widgets.h"
#include "../../../Herramientas/IconosGUI/IconosGUI.h"

SettingsModel::SettingsModel(GameObject* objeto)
    : SettingsComponent(demangle(typeid(Model).name())),
      myModel(objeto ? objeto->getComponent<Model>() : nullptr) {}

void SettingsModel::asignarRuta(const std::string& ruta) {
    if (!myModel || ruta == myModel->getPath()) return;
    // Se filtra aqui y no en Model::setPath: el componente guarda cualquier
    // cadena porque todas las rutas se serializan, y el formato solo importa
    // al elegir el archivo que se va a cargar.
    if (!AssimpMeshLoader::puedeLeerFormato(ruta)) {
        std::cerr << "[Model] archivo no es un formato 3D que Assimp "
                     "pueda importar; ruta sin asignar: "
                  << ruta << std::endl;
        return;
    }
    auto buscar = CambioPanel::localizador(
        contexto_.editor, contexto_.objeto, myModel,
        [](GameObject* o) -> Component* { return o->getComponent<Model>(); });
    const std::string anterior = myModel->getPath();
    auto fijar = [buscar](const std::string& valor) {
        if (Model* m = dynamic_cast<Model*>(buscar())) m->setPath(valor);
    };
    CambioPanel::ejecutar(contexto_.editor, "Cambiar la malla",
                          [fijar, ruta]() { fijar(ruta); },
                          [fijar, anterior]() { fijar(anterior); });
}

void SettingsModel::showDataComponent() {
    if (!myModel) return;
    using Localizacion::tr;
    const std::string& ruta = myModel->getPath();
    const std::string nombre = std::filesystem::path(ruta).filename().string();

    Widgets::CampoObjeto campo;
    campo.nombre = nombre.c_str();
    campo.nombreVacio = tr(Texto::NingunModelo);
    campo.detalle = ruta.c_str();
    if (contexto_.iconos && !ruta.empty())
        campo.icono = contexto_.iconos->getIconoPorExtension(SelectorArchivoProyecto::extension(ruta));
    const Widgets::AccionCampoObjeto accion = Widgets::campoObjeto(tr(Texto::Malla), campo);

    // Se puede soltar un archivo del explorador sobre el campo.
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
            if (payload->Data) asignarRuta(static_cast<const char*>(payload->Data));
        }
        ImGui::EndDragDropTarget();
    }

    // El boton de la derecha abre la lista de modelos del proyecto.
    if (accion.elegir)
        selector_.abrir(contexto_, [](const std::string& r) {
            return AssimpMeshLoader::puedeLeerFormato(r);
        });
    SelectorArchivoProyecto::Textos textos;
    textos.pista = tr(Texto::BuscarModelo);
    textos.vacia = tr(Texto::SinModelosEnProyecto);
    std::string elegida;
    if (selector_.dibujar(contexto_, ruta, textos, elegida)) asignarRuta(elegida);
}
