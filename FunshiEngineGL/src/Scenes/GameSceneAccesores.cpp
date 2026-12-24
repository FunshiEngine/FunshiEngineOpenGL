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
#include "GameSceneDetalle.h"
#include "Editor/TransicionViewport.h"

void GameScene::mostrarMensaje(const std::string& mensaje) {
    if (!managerGUI) return;
    if (StatusBarInterface* barra = managerGUI->getStatusBarGUI())
        barra->mostrarMensaje(mensaje);
}

void GameScene::setGizmoOperation(OperacionGizmo operation) {
    if (gizmoController_) gizmoController_->setGizmoOperation(operation);
}

OperacionGizmo GameScene::getGizmoOperation() const {
    if (!gizmoController_) return OperacionGizmo::Trasladar;
    return gizmoController_->getGizmoOperation();
}

bool GameScene::isGizmoGlobal() const noexcept {
    return gizmoController_ && gizmoController_->isGizmoGlobal();
}

void GameScene::setGizmoGlobal(bool global) noexcept {
    if (gizmoController_) gizmoController_->setGizmoGlobal(global);
}

bool GameScene::isGizmoCapturingInput() const {
    return gizmoController_ && gizmoController_->isCapturingInput();
}

bool GameScene::gizmoInUse() const {
    return gizmoController_ && gizmoController_->gizmoInUse();
}

void GameScene::alternarGuiaEje(int eje) {
    if (!editorController) return;
    if (!editorController->getSelectedObject()) {
        editorController->clearGuiaEje();
        return;
    }
    editorController->alternarGuiaEje(eje);
}

int GameScene::getGuiaEje() const noexcept {
    return editorController ? editorController->getGuiaEje() : -1;
}

bool GameScene::hayGuiaEje() const noexcept {
    return editorController && editorController->hayGuiaEje();
}

void GameScene::clearGuiaEje() {
    if (editorController) editorController->clearGuiaEje();
}

void GameScene::toggleEditorInterfaces() { menuActivo = !menuActivo; }

float GameScene::getSensibilidadCamara() const noexcept {
    return camaras_ ? camaras_->getSensibilidadCamara() : 0.15f;
}

void GameScene::setSensibilidadCamara(float sensibilidad) noexcept {
    if (camaras_) camaras_->setSensibilidadCamara(sensibilidad);
}

float GameScene::getSensibilidadMovimientoCamara() const noexcept {
    return camaras_ ? camaras_->getSensibilidadMovimientoCamara() : 1.0f;
}

void GameScene::setSensibilidadMovimientoCamara(float sensibilidad) noexcept {
    if (camaras_) camaras_->setSensibilidadMovimientoCamara(sensibilidad);
}

const Apariencia& GameScene::getApariencia() const noexcept {
    return apariencia;
}

void GameScene::setApariencia(const Apariencia& valor) noexcept {
    apariencia = valor;
}

bool GameScene::getVentanaCamarasAbierta() const noexcept {
    return ventanaCamarasAbierta;
}

void GameScene::setVentanaCamarasAbierta(bool abierta) noexcept {
    ventanaCamarasAbierta = abierta;
}

void GameScene::setMenuActivo(bool activo) noexcept { menuActivo = activo; }

void GameScene::setProveedorAtajos(
    std::function<const MapaAtajosEditor*()> proveedor) {
    if (gizmoController_) gizmoController_->setProveedorAtajos(std::move(proveedor));
}

void GameScene::habilitarEditorInmediato() noexcept {
    menuActivo = true;
    transicionViewport_ = 0.0f;
    transicionViewportInicializada_ = true;
}

bool GameScene::isEditorActivo() const { return menuActivo; }

ModoViewport GameScene::getModoViewport() const noexcept {
    return editorController ? editorController->getModoViewport()
                            : ModoViewport::Seleccion;
}

void GameScene::setModoViewport(ModoViewport modo) noexcept {
    if (editorController) editorController->setModoViewport(modo);
}

bool GameScene::viewportPanBloqueado() const noexcept {
    if (isGizmoCapturingInput() || canvasUsaRatonUltimoFrame_) return true;
    if (editorController) {
        if (editorController->getHerramientaTerreno().activa()) return true;
        GameObject* sel = editorController->getSelectedObject();
        if (editorController->getHerramientaTilemap().activa() && sel &&
            sel->getComponent<Tilemap>() != nullptr) {
            return true;
        }
    }
    return false;
}

float GameScene::alphaEditorGUI() const noexcept {
    if (!managerGUI || modoJuego) return 0.0f;
    if (TransicionViewport::enCurso(transicionViewport_)) {
        return 1.0f - TransicionViewport::smoothstep(transicionViewport_);
    }
    return menuActivo ? 1.0f : 0.0f;
}

void GameScene::clearSelection() {
    if (selecteableGUI) selecteableGUI->setReturnableEntity(nullptr);
}

std::vector<GameObject*> GameScene::objetosVisiblesArbol() const {
    std::vector<GameObject*> out;
    if (!sceneRegistry) return out;
    GameObject* raiz = sceneRegistry->getRoot();
    if (selecteableGUI) {
        const auto& visibles = selecteableGUI->arbolObjetos().ordenVisible();
        for (GameObject* obj : visibles) {
            if (obj && obj != raiz && sceneRegistry->contains(obj))
                out.push_back(obj);
        }
        if (!out.empty()) return out;
    }
    auto* lista = sceneRegistry->getGameObjects();
    if (!lista || lista->isEmpty()) return out;
    for (auto* p = lista->first(); p != nullptr;
         p = (p != lista->last()) ? lista->next(p) : nullptr) {
        GameObject* obj = p->getElement();
        if (obj && obj != raiz) out.push_back(obj);
    }
    return out;
}

VistaEscena GameScene::vistaEscenaEditor(bool usarPanelSceneView) const {
    const ImGuiIO& io = ImGui::GetIO();
    VistaEscena vista;
    if (usarPanelSceneView) {
        vista.x = sceneViewX_;
        vista.y = sceneViewY_;
        vista.ancho = sceneViewW_;
        vista.alto = sceneViewH_;
        vista.mouseEncima = sceneViewHovered_;
    } else {
        vista.ancho = io.DisplaySize.x;
        vista.alto = io.DisplaySize.y;
        vista.mouseEncima = !io.WantCaptureMouse;
    }
    return vista;
}

PantallaCanvasEditor GameScene::pantallaCanvasEditor() const {
    PantallaCanvasEditor pantalla;
    if (managerGUI != nullptr && simuladorTelefono_.activo() &&
        simuladorTelefono_.rectPantalla().valida()) {
        const ResolucionMovil res = simuladorTelefono_.resolucionActual();
        const RectPantallaSimulada& rp = simuladorTelefono_.rectPantalla();
        pantalla.fija = true;
        pantalla.x = rp.x;
        pantalla.y = rp.y;
        pantalla.escala = rp.escala;
        pantalla.ancho = static_cast<float>(res.ancho);
        pantalla.alto = static_cast<float>(res.alto);
    }
    return pantalla;
}
