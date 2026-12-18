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
#include "EditorAnimaciones.h"

#include <filesystem>
#include <imgui.h>

#include "../../Localizacion/Localizacion.h"
#include "../../Objetos/GameObject.h"
#include "../../Scenes/Registro/SceneRegistry.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"

namespace fs = std::filesystem;

namespace {

bool rutasMismoArchivo(const std::string& a, const std::string& b) {
    if (a.empty() || b.empty()) return false;
    if (a == b) return true;
    std::error_code ec;
    return fs::weakly_canonical(a, ec) == fs::weakly_canonical(b, ec);
}

} // namespace

EditorAnimaciones::ModoConfirmacionGrafo
EditorAnimaciones::evaluarConfirmacion(bool sucio, bool vacioPorDefecto,
                                       AccionPendienteGrafo accion) noexcept {
    if (accion == AccionPendienteGrafo::Ninguna) {
        return ModoConfirmacionGrafo::EjecutarDirecto;
    }
    if (sucio) {
        return ModoConfirmacionGrafo::GuardarODescartar;
    }
    if (accion == AccionPendienteGrafo::NuevoGrafo && !vacioPorDefecto) {
        return ModoConfirmacionGrafo::ConfirmarNuevo;
    }
    return ModoConfirmacionGrafo::EjecutarDirecto;
}

bool EditorAnimaciones::grafoEsVacioPorDefecto() const noexcept {
    return rutaAbierta_.empty() && !sucio_ && grafo_.estados.size() <= 1 &&
           grafo_.transiciones.empty() && grafo_.parametros.empty();
}

void EditorAnimaciones::limpiarEstadoInteraccion() noexcept {
    arrastrandoNodo_ = false;
    nodoArrastradoId_ = 0;
    creandoTransicion_ = false;
    creandoTransicionPorClick_ = false;
    transicionDesdeId_ = 0;
    arrastrandoControlTransicion_ = false;
    transicionControlArrastradaId_ = 0;
    menuContextoNodoId_ = 0;
    menuContextoTransicionId_ = 0;
}

void EditorAnimaciones::solicitarNuevoGrafo() {
    const ModoConfirmacionGrafo modo = evaluarConfirmacion(
        sucio_, grafoEsVacioPorDefecto(), AccionPendienteGrafo::NuevoGrafo);
    if (modo == ModoConfirmacionGrafo::EjecutarDirecto) {
        nuevoGrafo();
        return;
    }
    accionPendiente_ = AccionPendienteGrafo::NuevoGrafo;
    rutaPendiente_.clear();
    objetoPendienteId_ = -1;
    modalSoloConfirmarNuevo_ = (modo == ModoConfirmacionGrafo::ConfirmarNuevo);
    abrirModalConfirmar_ = true;
}

void EditorAnimaciones::solicitarAbrirArchivo(const std::string& rutaAbsoluta) {
    if (rutaAbsoluta.empty()) return;
    if (!sucio_ && rutasMismoArchivo(rutaAbsoluta, rutaAbierta_)) return;

    const ModoConfirmacionGrafo modo = evaluarConfirmacion(
        sucio_, grafoEsVacioPorDefecto(), AccionPendienteGrafo::AbrirArchivo);
    if (modo == ModoConfirmacionGrafo::EjecutarDirecto) {
        abrirArchivo(rutaAbsoluta);
        return;
    }
    accionPendiente_ = AccionPendienteGrafo::AbrirArchivo;
    rutaPendiente_ = rutaAbsoluta;
    objetoPendienteId_ = -1;
    modalSoloConfirmarNuevo_ = false;
    abrirModalConfirmar_ = true;
}

void EditorAnimaciones::solicitarAbrirParaObjeto(GameObject* objeto) {
    if (!objeto) return;
    const ModoConfirmacionGrafo modo = evaluarConfirmacion(
        sucio_, grafoEsVacioPorDefecto(), AccionPendienteGrafo::AbrirObjeto);
    if (modo == ModoConfirmacionGrafo::EjecutarDirecto) {
        abrirParaObjeto(objeto);
        return;
    }
    accionPendiente_ = AccionPendienteGrafo::AbrirObjeto;
    rutaPendiente_.clear();
    objetoPendienteId_ = objeto->getId();
    modalSoloConfirmarNuevo_ = false;
    abrirModalConfirmar_ = true;
}

void EditorAnimaciones::ejecutarAccionPendiente() {
    const AccionPendienteGrafo accion = accionPendiente_;
    const std::string ruta = rutaPendiente_;
    const int objId = objetoPendienteId_;
    accionPendiente_ = AccionPendienteGrafo::Ninguna;
    rutaPendiente_.clear();
    objetoPendienteId_ = -1;
    modalSoloConfirmarNuevo_ = false;

    if (accion == AccionPendienteGrafo::NuevoGrafo) {
        nuevoGrafo();
    } else if (accion == AccionPendienteGrafo::AbrirArchivo) {
        abrirArchivo(ruta);
    } else if (accion == AccionPendienteGrafo::AbrirObjeto && scene_ &&
               objId >= 0) {
        if (GameObject* go = scene_->getObjectByID(objId)) {
            abrirParaObjeto(go);
        }
    }
}

void EditorAnimaciones::dibujarModales() {
    const char* popupId = modalSoloConfirmarNuevo_
                              ? "Confirmar nuevo diagrama###AnimConfirmNuevo"
                              : "Cambios sin guardar###AnimCambiosSinGuardar";
    if (abrirModalConfirmar_) {
        ImGui::OpenPopup(popupId);
        abrirModalConfirmar_ = false;
    }

    const Widgets::Paleta pal = Widgets::paleta();
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),
                            ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, pal.ventana);
    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings;
    if (ImGui::BeginPopupModal(popupId, nullptr, flags)) {
        using Localizacion::Texto;
        ImGui::PushTextWrapPos(Ui::px(380.0f));
        if (modalSoloConfirmarNuevo_) {
            ImGui::TextUnformatted(
                "Se reemplazara el diagrama abierto por uno nuevo en blanco. "
                "Deseas continuar?");
        } else {
            ImGui::TextUnformatted(
                "El diagrama actual tiene cambios sin guardar. "
                "Que deseas hacer antes de continuar?");
        }
        ImGui::PopTextWrapPos();
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        const float anchoBtn = Ui::px(110.0f);
        if (modalSoloConfirmarNuevo_) {
            if (Widgets::botonPrincipal("Crear nuevo", ImVec2(anchoBtn, 0.0f))) {
                ImGui::CloseCurrentPopup();
                ejecutarAccionPendiente();
            }
            ImGui::SameLine();
            if (ImGui::Button(Localizacion::tr(Texto::Cancelar),
                              ImVec2(anchoBtn, 0.0f)) ||
                ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                accionPendiente_ = AccionPendienteGrafo::Ninguna;
                rutaPendiente_.clear();
                objetoPendienteId_ = -1;
                modalSoloConfirmarNuevo_ = false;
                ImGui::CloseCurrentPopup();
            }
        } else {
            if (Widgets::botonPrincipal(Localizacion::tr(Texto::Guardar),
                                        ImVec2(anchoBtn, 0.0f))) {
                if (guardarActual()) {
                    ImGui::CloseCurrentPopup();
                    ejecutarAccionPendiente();
                } else {
                    ImGui::CloseCurrentPopup();
                    accionPendiente_ = AccionPendienteGrafo::Ninguna;
                    rutaPendiente_.clear();
                    objetoPendienteId_ = -1;
                }
            }
            ImGui::SameLine();
            if (ImGui::Button(Localizacion::tr(Texto::Descartar),
                              ImVec2(anchoBtn, 0.0f))) {
                ImGui::CloseCurrentPopup();
                ejecutarAccionPendiente();
            }
            ImGui::SameLine();
            if (ImGui::Button(Localizacion::tr(Texto::Cancelar),
                              ImVec2(anchoBtn, 0.0f)) ||
                ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                accionPendiente_ = AccionPendienteGrafo::Ninguna;
                rutaPendiente_.clear();
                objetoPendienteId_ = -1;
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor();
}
