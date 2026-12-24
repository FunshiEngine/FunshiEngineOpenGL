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
// Inspector con varios objetos seleccionados: cabecera, cierre de la
// edicion replicada y alta/baja de componentes en todos.
#include "SettingsObjectInterfaceDetalle.h"
#include "../../Comandos/ComandoAgrupado.h"
#include "../../Localizacion/Localizacion.h"
#include "../../Objetos/ObjetoEscena.h"
#include "../../Scenes/Registro/SceneRegistry.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"
#include "../../Herramientas/IconosGUI/IconosGUI.h"

#include <cstdio>

using Localizacion::Texto;

std::vector<GameObject*> SettingsObjectInterface::otrosSeleccionados() const {
    std::vector<GameObject*> otros;
    if (!editor || !object || dynamic_cast<ObjetoEscena*>(object)) return otros;
    if (!editor->estaSeleccionado(object)) return otros;
    for (GameObject* o : editor->getSeleccion())
        if (o && o != object && !dynamic_cast<ObjetoEscena*>(o)) otros.push_back(o);
    return otros;
}

void SettingsObjectInterface::dibujarCabeceraMultiple(std::size_t cantidad) {
    // El nombre, el ID y la etiqueta son de cada objeto: no se muestran.
    Widgets::bloqueIcono(iconosGUI_ ? iconosGUI_->getIconoGameObject() : ImTextureID_Invalid);
    ImGui::BeginGroup();
    char texto[96];
    std::snprintf(texto, sizeof(texto), Localizacion::tr(Texto::ObjetosSeleccionados),
                  static_cast<int>(cantidad));
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(texto);
    ImGui::TextDisabled("%s", Localizacion::tr(Texto::AyudaObjetosSeleccionados));
    ImGui::EndGroup();
    ImGui::Dummy(ImVec2(0.0f, Ui::px(2.0f)));
}

void SettingsObjectInterface::cerrarEdicionMultiple() {
    EditorController* ed = editor;
    auto localizar = [ed](int id) -> GameObject* {
        return ed && ed->getScene() ? ed->getScene()->getObjectByID(id) : nullptr;
    };
    auto alEscribir = [ed](GameObject& o) {
        o.setDirty(true);
        if (ed && o.getComponent<RigidBody>()) ed->refreshRigidBody(&o);
    };
    std::unique_ptr<IComando> replica = replicador_.cerrar(localizar, alEscribir);
    const std::size_t desde = comandosAlEmpezar_;
    edicionMultipleAbierta_ = false;
    GestorComandos* comandos = ed ? ed->getGestorComandos() : nullptr;
    if (!replica || !comandos) return;
    // Lo que apilo el panel del principal durante la edicion va en el mismo
    // paso: un Ctrl+Z deshace el principal y los demas.
    std::vector<std::unique_ptr<IComando>> delPanel;
    while (comandos->cantidadDeshacer() > desde) delPanel.push_back(comandos->extraerUltimo());
    auto grupo = std::make_unique<ComandoAgrupado>("Editar varios objetos");
    for (auto it = delPanel.rbegin(); it != delPanel.rend(); ++it) grupo->agregar(std::move(*it));
    grupo->agregar(std::move(replica));
    comandos->registrar(std::move(grupo));
}

void SettingsObjectInterface::agregarEnSeleccion(const DescriptorComponente& descriptor,
                                                 const std::vector<GameObject*>& objetos) {
    GestorComandos* comandos = editor ? editor->getGestorComandos() : nullptr;
    if (!comandos || !descriptor.crear) return;
    auto grupo = std::make_unique<ComandoAgrupado>("Agregar componente a varios objetos");
    for (GameObject* o : objetos) {
        if (!o || !CatalogoComponentes::instancia().puedeAgregar(*o, descriptor.nombre)) continue;
        if (std::unique_ptr<Component> nuevo = descriptor.crear(*o))
            grupo->agregar(std::make_unique<AgregarComponenteComando>(editor, o, std::move(nuevo),
                                                                      editor->getScene()));
    }
    if (!grupo->vacio()) comandos->ejecutar(std::move(grupo));
}

void SettingsObjectInterface::quitarEnSeleccion(const std::string& clave,
                                                const std::vector<GameObject*>& objetos) {
    GestorComandos* comandos = editor ? editor->getGestorComandos() : nullptr;
    if (!comandos) return;
    const std::string tipo = EdicionMultiple::tipoDeClave(clave);
    auto grupo = std::make_unique<ComandoAgrupado>("Quitar componente de varios objetos");
    for (GameObject* o : objetos) {
        // El comando quita el primero de su tipo: solo si es el de esta clave
        // (con dos scripts distintos podria ser el otro).
        if (!o) continue;
        Component* componente = EdicionMultiple::buscar(*o, clave);
        if (!componente || componente != o->getComponentByName(tipo)) continue;
        grupo->agregar(
            std::make_unique<QuitarComponenteComando>(editor, o, tipo, editor->getScene()));
    }
    if (!grupo->vacio()) comandos->ejecutar(std::move(grupo));
}
