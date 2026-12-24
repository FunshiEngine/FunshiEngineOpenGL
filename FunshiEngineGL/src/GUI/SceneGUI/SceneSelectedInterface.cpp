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
#include "SceneSelectedInterface.h"

#include <iostream>
#include <memory>

#include "../../Objetos/GameObject.h"
#include "../../Objetos/GameObjectFactory.h"
#include "../../Comandos/Objetos/CrearObjetoComando.h"
#include "../../Scenes/Editor/EditorController.h"
#include "../../Scenes/Registro/SceneRegistry.h"
#include "../../Events/EventBus.h"
#include "../../Herramientas/IconosGUI/IconosGUI.h"
#include "../../Localizacion/Localizacion.h"
#include "../WindowNames.h"
#include "MenuCrearInterfaz.h"
#include "../Widgets/Widgets.h"
#include "../Tema/Escala.h"

using Localizacion::Texto;

SceneSelectedInterface::SceneSelectedInterface(bool state)
    : GeneralUserInterface("SelectedObjects", state, ImGuiWindowFlags_None) {}

void SceneSelectedInterface::bindScene(SceneRegistry* value,
                                       EditorController* controller,
                                       EventBus* bus,
                                       bool preservarEstado) {
    scene = value;
    editor = controller;
    sceneTree.bindScene(value, controller, bus, preservarEstado);
    // Al cambiar de escena la seleccion anterior queda fuera de contexto.
    if (editor && !preservarEstado) editor->clearSelection();
}

ArbolEnlazado<GameObject*>* SceneSelectedInterface::getEntitysTree() {
    return scene ? scene->getEntitysTree() : nullptr;
}
GameObject* SceneSelectedInterface::getReturnableEntity() {
    // La seleccion vive en el EditorController: unica fuente de verdad.
    return editor ? editor->getSelectedObject() : nullptr;
}
void SceneSelectedInterface::setReturnableEntity(GameObject* object) {
    if (editor) editor->selectObject(object);
}

void SceneSelectedInterface::initGUI() {
    // Mismos grises y medidas que el Inspector.
    Widgets::comenzarEstilo();
    ImGui::Begin(WindowNames::titulo(getNameGui()).c_str(), &stateGUI, getFlagGui());
    ImGui::PushID(this);
}

void SceneSelectedInterface::dibujarMenuCrear() {
    Widgets::comenzarEstiloMenus();
    if (!ImGui::BeginPopup("##crearEnEscena")) {
        Widgets::terminarEstiloMenus();
        return;
    }
    const ImTextureID icObj =
        iconosGUI ? iconosGUI->getIconoComponente("GUI-Image/Inspector/cubo.png")
                  : ImTextureID_Invalid;
    const ImTextureID icCam =
        iconosGUI ? iconosGUI->getIconoComponente("GUI-Image/Component-Image/Camara/camera-white.png")
                  : ImTextureID_Invalid;
    ImGui::TextDisabled("%s", Localizacion::tr(Texto::CrearEnEscena));
    ImGui::Separator();
    if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::NuevoObjetoSimple).c_str(), icObj,
                            nullptr, false, static_cast<bool>(crearObjeto_)))
        crearObjeto_();
    if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::AgregarCamara).c_str(), icCam,
                            nullptr, false, static_cast<bool>(crearCamara_)))
        crearCamara_();
    ImGui::EndPopup();
    Widgets::terminarEstiloMenus();
}

void SceneSelectedInterface::contentGUI() {
    // Barra del panel: "+" para crear y buscador por nombre.
    Widgets::comenzarBarraPanel();
    if (Widgets::botonMas("##crear", Localizacion::tr(Texto::CrearEnEscena)))
        ImGui::OpenPopup("##crearEnEscena");
    ImGui::SameLine(0.0f, Ui::px(6.0f));
    Widgets::campoBuscar("##buscarJerarquia", filtro_, sizeof(filtro_), 0.0f,
                         Localizacion::tr(Texto::Buscar));
    Widgets::terminarBarraPanel();
    dibujarMenuCrear();

    // La lista va en una ventana hija: la barra queda fija al desplazarse.
    ImGui::BeginChild("##listaJerarquia", ImVec2(0.0f, 0.0f));
    auto* entitys = getEntitysTree();
    if (entitys) {
        // Toda la escena en una caja, como los componentes del Inspector,
        // estirada hasta abajo del panel. El icono de escena va solo en la
        // fila de cada escena (SceneObjectTree) para no repetirlo arriba.
        Widgets::OpcionesCaja opciones;
        opciones.hastaAbajo = true;
        const Widgets::ResultadoCaja caja = Widgets::comenzarCaja(
            Localizacion::tr(Texto::EscenaPrincipal), "escena", opciones);
        if (caja.abrirMenu) ImGui::OpenPopup("##crearEnEscena");
        if (caja.abierta) {
            sceneTree.setFiltro(filtro_);
            // Sin deseleccion por clic en area vacia: la interface se conserva al
            // navegar con clics (mismo comportamiento que el explorador de archivos).
            if (!entitys->isEmpty()) sceneTree.draw();
        }
        Widgets::terminarCaja();
        dibujarMenuCrear();
    }

    Widgets::comenzarEstiloMenus();
    if (ImGui::BeginPopupContextWindow(
            "SelectedEntitysPopup",
            ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {
        const ImTextureID icObj =
            iconosGUI ? iconosGUI->getIconoComponente("GUI-Image/Inspector/cubo.png")
                      : ImTextureID_Invalid;
        if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::NuevoObjetoSimple).c_str(), icObj)) {
            if (editor) {
                // El raiz se pasa a la factoria para que el nombre por defecto
                // no repita el de ningun objeto del arbol (H-6).
                //
                // La creacion pasa por el comando (y no por una llamada
                // directa al editor): asi el objeto nuevo se puede deshacer
                // con Ctrl+Z, como las demas acciones del editor.
                auto comando = std::make_unique<CrearObjetoComando>(
                    editor, scene,
                    GameObjectFactory::createSimpleObject(
                        scene ? scene->getRoot() : nullptr),
                    scene ? scene->getRoot() : nullptr);
                // El comando pasa al historial del gestor y sigue vivo
                // mientras el historial lo tenga: su id se lee de inmediato.
                CrearObjetoComando* creado = comando.get();
                editor->getGestorComandos()->ejecutar(std::move(comando));
                GameObject* objeto =
                    scene ? scene->getObjectByID(creado->idCreado()) : nullptr;
                if (objeto) setReturnableEntity(objeto);
            }
        }
        // Click derecho en espacio vacio crea siempre como hijo directo de la
        // escena, sin anidar en lo que estuviera seleccionado.
        MenuCrearInterfaz::dibujar(editor, scene,
                                   scene ? scene->getRoot() : nullptr, true);
        ImGui::EndPopup();
    }
    Widgets::terminarEstiloMenus();
    ImGui::EndChild();
}

void SceneSelectedInterface::createGameObject(GameObject* object) {
    if (!object) return;
    std::unique_ptr<GameObject> owned(object);
    createGameObject(std::move(owned));
}

void SceneSelectedInterface::createGameObject(
    std::unique_ptr<GameObject> object) {
    if (!object) return;
    if (!editor) return;
    editor->createGameObject(std::move(object),
                             scene ? scene->getRoot() : nullptr);
}

void SceneSelectedInterface::addChildGameObject(GameObject* parent, GameObject* object) {
    if (!object) return;
    std::unique_ptr<GameObject> owned(object);
    if (!parent || !editor) return;
    editor->createGameObject(std::move(owned), parent);
}

void SceneSelectedInterface::replaceRootGameObject(GameObject* newRoot) {
    if (!newRoot) return;
    std::unique_ptr<GameObject> owned(newRoot);
    if (!scene) return;
    if (editor) editor->clearScene();
    scene->replaceRoot(std::move(owned));
}

void SceneSelectedInterface::clearGameObjects() {
    if (editor) editor->clearScene();
    else if (scene) scene->clear();
}

void SceneSelectedInterface::refreshGameObjectView() {
    if (scene) scene->refreshGameObjectView();
}

bool SceneSelectedInterface::deleteObjectByID(int id) {
    const bool deleted = editor && editor->deleteObjectByID(id);
    return deleted;
}

ListaDE<GameObject*>* SceneSelectedInterface::getGameObjects() {
    return scene ? scene->getGameObjects() : nullptr;
}
void SceneSelectedInterface::endGUI() {
    ImGui::PopID();
    ImGui::End();
    Widgets::terminarEstilo();
}
void SceneSelectedInterface::printGUI() {
    if (stateGUI) { initGUI(); contentGUI(); endGUI(); }
}