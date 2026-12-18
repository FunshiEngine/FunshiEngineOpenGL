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
#include "DockSpaceInterface.h"
#include "../WindowNames.h"
#include "../Widgets/Widgets.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <array>
#include <cstring>
#include <vector>

DockSpaceInterface::DockSpaceInterface(bool state)
    : GeneralUserInterface(WindowNames::EditorDockSpace, state,
                           ImGuiWindowFlags_NoDocking) {}

void DockSpaceInterface::initGUI() {
    // Setup del layout inicial (solo la primera vez; luego se persiste en imgui.ini)
    // La barra de menu ya no es una ventana acoplada: en un layout guardado
    // antes, su nodo queda vacio e ImGui lo quita solo, sin tocar el resto.
    dockspaceId = ImGui::GetID(WindowNames::EditorDockSpace);
    if (ImGui::DockBuilderGetNode(dockspaceId) == nullptr) {
        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspaceId, viewport->Size);

        ImGuiID central = dockspaceId;
        ImGuiID left    = ImGui::DockBuilderSplitNode(central, ImGuiDir_Left,  0.20f, nullptr, &central);
        ImGuiID right   = ImGui::DockBuilderSplitNode(central, ImGuiDir_Right, 0.25f, nullptr, &central);
        ImGuiID bottom  = ImGui::DockBuilderSplitNode(central, ImGuiDir_Down,  0.25f, nullptr, &central);

        // La columna izquierda se divide: arbol de objetos arriba, archivos abajo
        ImGuiID leftBottom = ImGui::DockBuilderSplitNode(left, ImGuiDir_Up, 0.5f, nullptr, &left);

        // Los nombres vienen de WindowNames para no divergir con los paneles:
        // antes el contenido era "Show Folder " (con espacio) escrito a
        // mano en dos sitios y un rename rompia el anclaje del dock.
        ImGui::DockBuilderDockWindow(WindowNames::idImGui(WindowNames::SelectedObjects).c_str(), left);
        ImGui::DockBuilderDockWindow(WindowNames::idImGui(WindowNames::Escenas).c_str(),        left);
        ImGui::DockBuilderDockWindow(WindowNames::idImGui(WindowNames::BrowseFile).c_str(),     leftBottom);
        ImGui::DockBuilderDockWindow(WindowNames::idImGui(WindowNames::Settings).c_str(),       right);
        ImGui::DockBuilderDockWindow(WindowNames::idImGui(WindowNames::SceneView).c_str(),      central);
        ImGui::DockBuilderDockWindow(WindowNames::idImGui(WindowNames::ShowFolder).c_str(),     bottom);
        ImGui::DockBuilderDockWindow(WindowNames::idImGui(WindowNames::Terminal).c_str(),       bottom);
        ImGui::DockBuilderDockWindow(WindowNames::idImGui(WindowNames::CameraList).c_str(),   right);

        ultimoDockValido_[WindowNames::SelectedObjects] = left;
        ultimoDockValido_[WindowNames::Escenas] = left;
        ultimoDockValido_[WindowNames::BrowseFile] = leftBottom;
        ultimoDockValido_[WindowNames::Settings] = right;
        ultimoDockValido_[WindowNames::SceneView] = central;
        ultimoDockValido_[WindowNames::ShowFolder] = bottom;
        ultimoDockValido_[WindowNames::Terminal] = bottom;
        ultimoDockValido_[WindowNames::CameraList] = right;

        ImGui::DockBuilderFinish(dockspaceId);
    }
}

void DockSpaceInterface::contentGUI() {
    // PassthruCentralNode: el nodo central queda transparente y deja ver la escena 3D.
    // Las pestanas de los paneles se dibujan aca, por eso el estilo gris de
    // las pestanas va alrededor del DockSpace y no en el tema global.
    Widgets::comenzarEstiloPestanas();
    ImGui::DockSpaceOverViewport(dockspaceId,
                                 ImGui::GetMainViewport(),
                                 ImGuiDockNodeFlags_PassthruCentralNode |
                                     Widgets::banderasNodosDock());
    Widgets::terminarEstiloPestanas();
}

void DockSpaceInterface::endGUI() {}

void DockSpaceInterface::printGUI() {
    initGUI();
    contentGUI();
    endGUI();
}

void DockSpaceInterface::repararVentanasFlotantes() {
    ImGuiContext& g = *GImGui;
    ImGuiDockNode* root = ImGui::DockBuilderGetNode(dockspaceId);
    if (!root) return;

    const auto esHojaDelDockspace = [root](ImGuiID id) {
        ImGuiDockNode* node = ImGui::DockBuilderGetNode(id);
        if (!node || !node->IsLeafNode()) return false;
        while (node->ParentNode) node = node->ParentNode;
        return node == root;
    };

    const auto primeraHoja = [](ImGuiDockNode* nodo) {
        while (nodo && !nodo->IsLeafNode())
            nodo = nodo->ChildNodes[0] ? nodo->ChildNodes[0]
                                       : nodo->ChildNodes[1];
        return nodo;
    };
    ImGuiDockNode* hojaAlternativa =
        root->CentralNode && root->CentralNode->IsLeafNode()
            ? root->CentralNode
            : primeraHoja(root);
    if (!hojaAlternativa) return;

    const std::array<const char*, 8> nombres = {
        WindowNames::SelectedObjects, WindowNames::BrowseFile,
        WindowNames::Settings, WindowNames::SceneView,
        WindowNames::ShowFolder, WindowNames::Terminal,
        WindowNames::CameraList, WindowNames::Escenas};
    std::vector<ImGuiWindow*> ventanas;
    for (const char* nombre : nombres) {
        if (ImGuiWindow* window =
                ImGui::FindWindowByName(WindowNames::idImGui(nombre).c_str()))
            ventanas.push_back(window);
    }
    for (ImGuiWindow* window : g.Windows) {
        if (std::strstr(window->Name, "###vistaPrevia") != nullptr)
            ventanas.push_back(window);
    }

    for (ImGuiWindow* window : ventanas) {
        if (window->Flags & ImGuiWindowFlags_NoDocking) continue;
        // Clave estable: la parte de ID del nombre (el titulo visible cambia
        // con el idioma; el ID no).
        const std::string nombre = WindowNames::parteId(window->Name);

        ImGuiDockNode* node = window->DockNode;
        if (node && node->IsLeafNode()) {
            ImGuiDockNode* ancestor = node;
            while (ancestor->ParentNode) ancestor = ancestor->ParentNode;
            if (ancestor == root) {
                ultimoDockValido_[nombre] = node->ID;
                continue;
            }
        }

        if (ImGui::IsMouseDown(ImGuiMouseButton_Left) ||
            g.MovingWindow == window)
            continue;

        ImGuiID destino = hojaAlternativa->ID;
        const auto ultimo = ultimoDockValido_.find(nombre);
        if (ultimo != ultimoDockValido_.end() &&
            esHojaDelDockspace(ultimo->second)) {
            destino = ultimo->second;
        } else if (nombre == WindowNames::Escenas) {
            // Una ventana nueva en un layout guardado de antes: va como
            // pestana junto al arbol de objetos y no tapa la vista de escena.
            const auto objetos = ultimoDockValido_.find(WindowNames::SelectedObjects);
            if (objetos != ultimoDockValido_.end() && esHojaDelDockspace(objetos->second))
                destino = objetos->second;
        }
        ImGui::DockBuilderDockWindow(window->Name, destino);
        ultimoDockValido_[nombre] = destino;
    }
}

void DockSpaceInterface::capturarEstadoTabs() {
    tabsGuardadasPorNodo_.clear();
    ventanaConFocoId_ = 0;
    if (!GImGui) return;
    ImGuiContext& g = *GImGui;
    ImGuiDockNode* root = ImGui::DockBuilderGetNode(dockspaceId);
    if (root) {
        for (int n = 0; n < g.DockContext.Nodes.Data.Size; ++n) {
            auto* node =
                static_cast<ImGuiDockNode*>(g.DockContext.Nodes.Data[n].val_p);
            if (!node || !node->IsLeafNode() || node->SelectedTabId == 0) {
                continue;
            }
            ImGuiDockNode* ancestor = node;
            while (ancestor->ParentNode) ancestor = ancestor->ParentNode;
            if (ancestor == root) {
                tabsGuardadasPorNodo_[node->ID] = node->SelectedTabId;
            }
        }
    }
    if (g.NavWindow && !(g.NavWindow->Flags & ImGuiWindowFlags_Popup) &&
        !(g.NavWindow->Flags & ImGuiWindowFlags_Modal)) {
        ventanaConFocoId_ = g.NavWindow->ID;
    }
}

void DockSpaceInterface::solicitarRestaurarEstadoTabs() noexcept {
    if (!tabsGuardadasPorNodo_.empty() || ventanaConFocoId_ != 0) {
        framesRestaurarTabs_ = 2;
    }
}

void DockSpaceInterface::cancelarRestauracionTabs() noexcept {
    framesRestaurarTabs_ = 0;
}

void DockSpaceInterface::aplicarRestauracionTabsSiPendiente() {
    if (framesRestaurarTabs_ <= 0 || !GImGui) return;
    if (ImGui::GetTopMostAndVisiblePopupModal() != nullptr) return;

    for (const auto& par : tabsGuardadasPorNodo_) {
        ImGuiDockNode* node = ImGui::DockBuilderGetNode(par.first);
        if (!node || !node->IsLeafNode()) continue;
        bool tabPresente = false;
        for (int i = 0; i < node->Windows.Size; ++i) {
            if (node->Windows[i] && node->Windows[i]->TabId == par.second) {
                tabPresente = true;
                break;
            }
        }
        if (!tabPresente) continue;
        node->SelectedTabId = par.second;
        if (node->TabBar != nullptr) {
            node->TabBar->SelectedTabId = par.second;
            node->TabBar->NextSelectedTabId = par.second;
        }
    }

    if (ventanaConFocoId_ != 0) {
        if (ImGuiWindow* win = ImGui::FindWindowByID(ventanaConFocoId_)) {
            if (win->WasActive) ImGui::FocusWindow(win);
        }
    }

    --framesRestaurarTabs_;
}
