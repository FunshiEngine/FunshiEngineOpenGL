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
#include "StatusBarInterface.h"
#include "../Tema/TemaEditor.h"

#include "BarraProgresoTexto.h"
#include "../WindowNames.h"
#include "../../Events/EditorEventBus.h"
#include "../../Objetos/GameObject.h"
#include "../../Objetos/Componentes/Scripting/Script.h"
#include "../../Scenes/Registro/SceneRegistry.h"
#include "../../EngineTime.h"
#include "../../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../../Diagnosticos/RegistroDiagnosticos.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <imgui.h>
#include <nlohmann/json.hpp>
#include "../../Localizacion/Localizacion.h"

using Localizacion::Texto;

StatusBarInterface::StatusBarInterface(bool stateGUI)
    : GeneralUserInterface(WindowNames::Status, stateGUI,
                           ImGuiWindowFlags_MenuBar),
      estadoPublicado_(stateGUI) {}

void StatusBarInterface::bindScene(SceneRegistry* scene) { scene_ = scene; }

void StatusBarInterface::setEditorEventBus(EditorEventBus* bus) {
    busEditor = bus;
}

void StatusBarInterface::setEstadoCompilacion(
    bool enCurso, const std::string& actual, std::size_t hecha,
    std::size_t total,
    const std::vector<ScriptRuntime::ResultadoCarga>& resultados,
    bool /*overlayProgreso*/, bool /*overlayResultado*/) {
    // Convertir a log simple: "cargando scripts: #######42%". El formato acota
    // hecha a total, asi que un productor desincronizado no puede construir una
    // longitud negativa (length_error).
    if (enCurso && total > 0) {
        const std::string barra = BarraProgresoTexto::formatear(hecha, total);
        const int pct = BarraProgresoTexto::porcentaje(hecha, total);
        mensajeTemporal_ = "cargando scripts: " + barra + std::to_string(pct) + "%";
        temporizadorMensaje_ = 0.5f; // visible medio segundo por frame
    }
    // Guardar estado para mostrar en contentGUI. Con total 0 no hay progreso
    // valido: se apaga el indicador para que la lista no divida por cero.
    compilando_ = enCurso && total > 0;
    actual_ = actual;
    hecha_ = hecha;
    total_ = total;
    resultados_ = resultados;
}

void StatusBarInterface::mostrarMensaje(const std::string& mensaje) {
    mensajeTemporal_ = mensaje;
    temporizadorMensaje_ = 4.0f;
}

void StatusBarInterface::dibujarToolchain() {
    if (!toolchainListo_) {
        toolchain_ = ScriptRuntime::estadoHerramientas();
        toolchainListo_ = true;
    }

    ImGui::SeparatorText(Localizacion::tr(Texto::HerramientasExternas));
    ImGui::BulletText(Localizacion::tr(Texto::CompiladorC),
                      toolchain_.compiladorCpp.empty()
                          ? Localizacion::tr(Texto::CompiladorNoDetectado)
                          : toolchain_.compiladorCpp.c_str());
    ImGui::BulletText(Localizacion::tr(Texto::CacheDeArtefactos),
                      toolchain_.cache.empty() ? "-" : toolchain_.cache.c_str());
    if (toolchain_.soporteJava) {
        ImGui::BulletText(Localizacion::tr(Texto::Javac),
                          toolchain_.javac.empty()
                              ? Localizacion::tr(Texto::JavacNoEncontrado)
                              : toolchain_.javac.c_str());
        ImGui::BulletText(Localizacion::tr(Texto::Libjvm),
                          toolchain_.libjvm.empty()
                              ? Localizacion::tr(Texto::LibjvmNoEncontrada)
                              : toolchain_.libjvm.c_str());
        ImGui::BulletText(Localizacion::tr(Texto::JVM),
                          toolchain_.jvmArrancada
                              ? Localizacion::tr(Texto::JvmArrancada)
                              : Localizacion::tr(Texto::JvmPendiente));
    } else {
        ImGui::BulletText("%s", Localizacion::tr(Texto::ScriptsJavaBackendNoCompilado));
    }
}

void StatusBarInterface::contentGUI() {
    dibujarToolchain();

    // Estado de scripts como log simple
    ImGui::SeparatorText(Localizacion::tr(Texto::ScriptsDeLaEscena));

    if (!scene_) {
        ImGui::TextDisabled("%s", Localizacion::tr(Texto::SinEscena));
    } else {
        ListaDE<GameObject*>* objs = scene_->getGameObjects();
        if (!objs || objs->isEmpty()) {
            ImGui::TextDisabled("%s", Localizacion::tr(Texto::NoHayObjetos));
        } else {
            bool alguno = false;
            Position<GameObject*>* pos = objs->first();
            while (pos && pos->getElement()) {
                GameObject* objeto = pos->getElement();
                ListaDE<Component*>* componentes = objeto->getComponents();
                if (componentes && !componentes->isEmpty()) {
                    Position<Component*>* posicion = componentes->first();
                    while (posicion) {
                        if (Script* s =
                                dynamic_cast<Script*>(posicion->getElement())) {
                            alguno = true;
                            std::string fuente = s->rutaFuente();
                            std::string estado;
                            if (compilando_ && fuente == actual_)
                                estado = "cargando " +
                                         std::to_string(
                                             BarraProgresoTexto::porcentaje(
                                                 hecha_, total_)) +
                                         "%";
                            else if (s->estaCargado())
                                estado = "cargado";
                            else if (!s->ultimoError().empty())
                                estado = "error";
                            else
                                estado = "esperando";
                            ImGui::BulletText(
                                "%s  [%s]",
                                fuente.empty() ? Localizacion::tr(Texto::SinFuente)
                                               : fuente.c_str(),
                                estado.c_str());
                            if (!s->ultimoError().empty())
                                ImGui::TextWrapped("-> %s",
                                                   s->ultimoError().c_str());
                        }
                        posicion = posicion != componentes->last()
                                       ? componentes->next(posicion)
                                       : nullptr;
                    }
                }
                pos = (pos != objs->last()) ? objs->next(pos) : nullptr;
            }
            if (!alguno) ImGui::TextDisabled("%s", Localizacion::tr(Texto::NoHayScriptsEnLa));
        }
    }

    dibujarDiagnosticos();

    // Mensaje temporal (progreso de compilacion o exportacion)
    if (!mensajeTemporal_.empty()) {
        ImGui::Separator();
        ImGui::TextColored(TemaEditor::color(TemaEditor::RolColor::Exito), "%s",
                           mensajeTemporal_.c_str());
    }
}

void StatusBarInterface::dibujarDiagnosticos() {
    ImGui::SeparatorText(Localizacion::tr(Texto::ConsolaDeEstadoLog));

    // Botones de gestion del log: limpiar (con respaldo) y recuperar.
    auto& registro = RegistroDiagnosticos::global();
    // El log es del proyecto activo: si el registro cambio de archivo (se
    // entro a otro proyecto), el respaldo tambien es el de ese proyecto.
    if (registro.archivo() != archivoLogVisto_) {
        archivoLogVisto_ = registro.archivo();
        rutaRespaldo_ = archivoLogVisto_;
        rutaRespaldo_.replace_extension(".respaldo.jsonl");
        std::error_code ec;
        hayRespaldo_ = std::filesystem::file_size(rutaRespaldo_, ec) > 0 && !ec;
    }
    bool hayEventos = !registro.ultimos(1).empty();
    // Fila de botones propia, arriba del recuadro: siempre en el mismo lugar
    // (Limpiar deshabilitado si no hay nada) para que ni la fila ni el recuadro
    // se aplasten.
    if (!hayEventos) ImGui::BeginDisabled();
    const bool limpiar = ImGui::Button(Localizacion::etiqueta(Texto::LimpiarLog).c_str());
    if (!hayEventos) ImGui::EndDisabled();
    if (hayEventos && limpiar) {
        // Leer el contenido actual del archivo de log.
        std::ifstream entrada(registro.archivo(),
                              std::ios::in | std::ios::binary);
        std::string contenidoActual(
            (std::istreambuf_iterator<char>(entrada)),
            std::istreambuf_iterator<char>());

        std::ofstream salida(rutaRespaldo_,
                             std::ios::out | std::ios::binary | std::ios::trunc);
        if (salida) {
            salida << contenidoActual;
            salida.flush();
            hayRespaldo_ = true;
        }
        // Vaciar el log principal (memoria + archivo).
        registro.limpiarTodo();
    }
    if (hayRespaldo_) ImGui::SameLine();
    if (hayRespaldo_ && ImGui::Button(Localizacion::etiqueta(Texto::Recuperar).c_str())) {
        // Insertar el contenido del respaldo ANTES del contenido actual,
        // para que se muestre en orden cronologico correcto.
        auto eventosRespaldo =
            RegistroDiagnosticos::leerArchivo(rutaRespaldo_, 10000);
        if (!eventosRespaldo.empty()) {
            registro.insertarAntes(std::move(eventosRespaldo));
        }
        // Vaciar el respaldo tras recuperar.
        std::ofstream salida(rutaRespaldo_,
                             std::ios::out | std::ios::binary | std::ios::trunc);
        hayRespaldo_ = false;
    }
    if (hayRespaldo_) {
        ImGui::SameLine();
        ImGui::TextDisabled("%s", Localizacion::tr(Texto::HayRespaldoDeLog));
    }

    const auto eventos = registro.ultimos(100);
    if (eventos.empty()) {
        ImGui::TextDisabled("%s", Localizacion::tr(Texto::NoHayDiagnosticosRegistrados));
        return;
    }

    const bool mostrarContenido =
        ImGui::BeginChild("DiagnosticosRecientes",
                          ImVec2(0.0f, std::max(ImGui::GetContentRegionAvail().y,
                                                ImGui::GetTextLineHeightWithSpacing() * 6.0f)),
                          true);
    if (mostrarContenido) {
        for (std::size_t i = 0; i < eventos.size(); ++i) {
            const EventoDiagnostico& evento = eventos[i];
            ImGui::PushID(static_cast<int>(i));
            const std::string nivel =
                RegistroDiagnosticos::nombreNivel(evento.nivel);
            ImVec4 color(0.82f, 0.84f, 0.88f, 1.0f);
            if (evento.nivel == NivelDiagnostico::Advertencia)
                color = TemaEditor::color(TemaEditor::RolColor::Aviso);
            else if (evento.nivel == NivelDiagnostico::Error ||
                     evento.nivel == NivelDiagnostico::Critico)
                color = TemaEditor::color(TemaEditor::RolColor::Error);
            ImGui::TextColored(color, "[%s] [%s] %s", evento.fechaUtc.c_str(),
                               nivel.c_str(), evento.modulo.c_str());
            ImGui::TextWrapped("%s", evento.mensaje.c_str());
            if (!evento.proyecto.empty())
                ImGui::TextDisabled(Localizacion::tr(Texto::Proyecto), evento.proyecto.c_str());
            if (!evento.traza.empty() && ImGui::TreeNode(Localizacion::etiqueta(Texto::Traza).c_str())) {
                ImGui::TextWrapped("%s", evento.traza.c_str());
                ImGui::TreePop();
            }
            ImGui::Separator();
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
}

void StatusBarInterface::printGUI() {
    if (stateGUI) {
        initGUI();
        contentGUI();
        endGUI();
    }

    // Temporizador para mensaje temporal
    if (temporizadorMensaje_ > 0.0f) {
        temporizadorMensaje_ -= Time::getDeltaTime();
        if (temporizadorMensaje_ <= 0.0f) {
            mensajeTemporal_.clear();
            temporizadorMensaje_ = 0.0f;
        }
    }

    // Notificar cambios de visibilidad al bus de GUI
    if (busEditor && stateGUI != estadoPublicado_) {
        EditorEvent ev;
        ev.type = EditorEventType::VentanaEstadoCambio;
        ev.nombreVentana = WindowNames::Status;
        ev.abierta = stateGUI;
        busEditor->publish(ev);
        estadoPublicado_ = stateGUI;
    }
}
