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
#include "MenuViewDetalle.h"

#include <array>
#include <string>
#include <vector>

#include "../../Toolchains/ConsultaDispositivosAdb.h"
#include "../../Toolchains/GestorToolchains.h"
#include "../Tema/TemaEditor.h"
#include "../Widgets/Widgets.h"

namespace {

ImVec4 colorEstadoToolchain(EstadoToolchain e) {
    switch (e) {
        case EstadoToolchain::Listo:
            return TemaEditor::color(TemaEditor::RolColor::Exito);
        case EstadoToolchain::Incompleto:
            return ImVec4(1.0f, 0.78f, 0.25f, 1.0f);
        case EstadoToolchain::NoInstalado:
            return TemaEditor::color(TemaEditor::RolColor::Error);
    }
    return ImVec4(0.8f, 0.8f, 0.8f, 1.0f);
}

void dibujarTarjetaToolchain(const EstadoSistemaToolchain& st,
                             GestorToolchains& gestor,
                             const GestorToolchains::EstadoTarea& tareaPropia,
                             std::uint64_t espacioLibreMB,
                             std::uint64_t espacioReservadoMB,
                             bool espacioConocido,
                             bool& pedirReescaneo,
                             int& logAbiertoId,
                             std::string& contenidoLogAbierto) {
    ImGui::PushID(static_cast<int>(st.id));
    ImGui::Separator();
    ImGui::TextUnformatted(st.titulo.c_str());
    ImGui::SameLine();
    ImGui::TextColored(colorEstadoToolchain(st.estado), "[%s]",
                       textoEstadoToolchain(st.estado));
    ImGui::TextDisabled("%s (%s)", st.descripcion.c_str(), st.licencia.c_str());
    if (!st.rutaBase.empty()) {
        const ImVec4 colTenue = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
        Widgets::textoSeleccionable("##rutaBaseTc", "Ruta: " + st.rutaBase, -1.0f, true, &colTenue);
    }
    if (st.instalableEnMotor && st.espacioRequeridoMB > 0) {
        const std::string reqTxt = formatearTamanoMB(st.espacioRequeridoMB);
        const std::uint64_t disponibleEfectivo =
            (espacioLibreMB > espacioReservadoMB)
                ? (espacioLibreMB - espacioReservadoMB)
                : 0;
        if (espacioConocido && !tareaPropia.activa &&
            disponibleEfectivo < st.espacioRequeridoMB) {
            ImGui::TextColored(
                TemaEditor::color(TemaEditor::RolColor::Error),
                "Espacio insuficiente: requiere ~%s (disponibles %s)",
                reqTxt.c_str(), formatearTamanoMB(disponibleEfectivo).c_str());
        } else {
            ImGui::TextDisabled("Espacio requerido estimado: ~%s", reqTxt.c_str());
        }
    }

    if (ImGui::TreeNode("Dependencias")) {
        for (const auto& sub : st.subdependencias) {
            const ImVec4 col = sub.instalada
                                   ? TemaEditor::color(TemaEditor::RolColor::Exito)
                                   : (sub.requerida
                                          ? TemaEditor::color(TemaEditor::RolColor::Error)
                                          : ImVec4(0.65f, 0.65f, 0.70f, 1.0f));
            ImGui::TextColored(col, "%s %s", sub.instalada ? "[OK]" : "[FALTA]",
                               sub.nombre.c_str());
            if (!sub.ruta.empty()) {
                ImGui::SameLine();
                ImGui::TextDisabled("(%s)", sub.ruta.c_str());
            } else if (!sub.detalle.empty()) {
                ImGui::SameLine();
                ImGui::TextDisabled("- %s", sub.detalle.c_str());
            }
        }
        ImGui::TreePop();
    }

    // Solo deshabilita los botones de ESTA tarjeta mientras su propia descarga
    // corre; las demas opciones pueden descargarse en paralelo.
    ImGui::BeginDisabled(tareaPropia.activa);
    if (st.instalableEnMotor && st.estado != EstadoToolchain::Listo) {
        if (ImGui::Button("Instalar faltantes")) {
            gestor.iniciarInstalacion(st.id, false);
        }
        ImGui::SameLine();
    }
    if (st.actualizableEnMotor && st.estado != EstadoToolchain::NoInstalado) {
        if (ImGui::Button("Actualizar")) {
            gestor.iniciarInstalacion(st.id, true);
        }
        ImGui::SameLine();
    }
    if (ImGui::SmallButton("Verificar")) {
        pedirReescaneo = true;
    }
    ImGui::EndDisabled();

    if (tareaPropia.activa) {
        ImGui::SameLine();
        if (ImGui::SmallButton("Cancelar")) {
            gestor.cancelarTarea(st.id);
        }
    }

    if (st.instalableEnMotor) {
        ImGui::SameLine();
        const int idNum = static_cast<int>(st.id);
        const bool abierto = (logAbiertoId == idNum);
        if (ImGui::SmallButton(abierto ? "Ocultar log" : "Ver log")) {
            if (abierto) {
                logAbiertoId = -1;
                contenidoLogAbierto.clear();
            } else {
                logAbiertoId = idNum;
                contenidoLogAbierto = gestor.leerLogDe(st.id);
            }
        }
        if (tareaPropia.activa) {
            ImGui::ProgressBar(tareaPropia.progreso, ImVec2(-1.0f, 0.0f),
                               tareaPropia.etapa.c_str());
        } else if (tareaPropia.terminada && !tareaPropia.mensajeFinal.empty()) {
            const ImVec4 col = tareaPropia.exito
                                   ? TemaEditor::color(TemaEditor::RolColor::Exito)
                                   : TemaEditor::color(TemaEditor::RolColor::Error);
            Widgets::textoMultilineaSeleccionable("##msgFinalTc", tareaPropia.mensajeFinal,
                                                  ImVec2(-1.0f, 0.0f), true, &col, 110.0f);
        }
        if (abierto) {
            const ImVec4 colTenue = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
            Widgets::textoSeleccionable("##rutaLogTc", "Archivo: " + st.rutaLog, -1.0f, true,
                                        &colTenue);
            if (ImGui::SmallButton("Recargar log")) {
                contenidoLogAbierto = gestor.leerLogDe(st.id);
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("Limpiar log")) {
                gestor.limpiarLogDe(st.id);
                contenidoLogAbierto.clear();
            }
            ImGui::SameLine();
            ImGui::BeginDisabled(contenidoLogAbierto.empty());
            if (ImGui::SmallButton("Copiar log")) {
                ImGui::SetClipboardText(contenidoLogAbierto.c_str());
            }
            ImGui::EndDisabled();
            if (contenidoLogAbierto.empty()) {
                ImGui::BeginChild("##visorLogOpcionVacio", ImVec2(-1.0f, Ui::px(48.0f)), true);
                ImGui::TextDisabled("Aun no hay registros de descarga para esta opcion.");
                ImGui::EndChild();
            } else {
                Widgets::textoMultilineaSeleccionable("##visorLogOpcion", contenidoLogAbierto,
                                                      ImVec2(-1.0f, Ui::px(140.0f)), false);
            }
        }
    }
    ImGui::PopID();
}

}  // namespace

void MenuView::renderizarPestanaProyectosOpciones() {
    GestorToolchains& gestor = GestorToolchains::global();
    static std::vector<EstadoSistemaToolchain> estados;
    static std::vector<DispositivoAndroid> dispositivos;
    // "adb devices" corre en el pool: la pestana no espera al proceso y
    // muestra el resultado en el cuadro en que llega.
    static ConsultaDispositivosAdb consultaAdb(
        [] { return GestorToolchains::global().listarDispositivosAdb(); });
    static ResultadoEspacioDisco espacioDisco;
    static bool inicializado = false;
    static std::array<bool, static_cast<std::size_t>(IdToolchain::Total)> estabaActiva{};
    static std::string mensajeAccion;
    static int logAbiertoId = -1;
    static std::string contenidoLogAbierto;

    bool algunaTermino = false;
    for (std::size_t i = 0; i < estabaActiva.size(); ++i) {
        const IdToolchain id = static_cast<IdToolchain>(i);
        const bool activaAhora = gestor.tieneTareaActiva(id);
        if (estabaActiva[i] && !activaAhora) {
            algunaTermino = true;
            if (logAbiertoId == static_cast<int>(i)) {
                contenidoLogAbierto = gestor.leerLogDe(id);
            }
        }
        estabaActiva[i] = activaAhora;
    }

    const bool pedirReescaneo = !inicializado || algunaTermino;
    if (pedirReescaneo) {
        estados = gestor.escanearTodo();
        consultaAdb.solicitar();
        espacioDisco = GestorToolchains::verificarEspacioEnRuta(gestor.raizToolchains(), 0);
        inicializado = true;
    }
    consultaAdb.recoger(dispositivos);

    const std::size_t activas = gestor.cantidadTareasActivas();
    const std::uint64_t reservadoMB = gestor.espacioReservadoActivoMB();

    {
        const ImVec4 colTenue = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
        Widgets::textoSeleccionable("##carpetaGestionada",
                                    "Carpeta gestionada: " + gestor.raizToolchains(), -1.0f, true,
                                    &colTenue);
    }
    if (espacioDisco.verificado) {
        const ImVec4 colEspacio =
            (espacioDisco.disponibleMB < 1024)
                ? TemaEditor::color(TemaEditor::RolColor::Error)
                : ((espacioDisco.disponibleMB < 6144)
                       ? ImVec4(1.0f, 0.78f, 0.25f, 1.0f)
                       : TemaEditor::color(TemaEditor::RolColor::Exito));
        ImGui::TextColored(colEspacio, "Espacio libre en disco: %s",
                           formatearTamanoMB(espacioDisco.disponibleMB).c_str());
        if (reservadoMB > 0) {
            ImGui::SameLine();
            ImGui::TextDisabled("(reservado por %zu descarga(s) activa(s): ~%s)",
                                activas, formatearTamanoMB(reservadoMB).c_str());
        }
    }
    if (ImGui::Button("Reescanear todo")) {
        estados = gestor.escanearTodo();
        consultaAdb.solicitar();
        espacioDisco = GestorToolchains::verificarEspacioEnRuta(gestor.raizToolchains(), 0);
    }
    if (activas > 0) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.40f, 0.85f, 1.0f, 1.0f),
                           "Descargas activas en paralelo: %zu", activas);
        if (activas > 1) {
            ImGui::SameLine();
            if (ImGui::SmallButton("Cancelar todas")) {
                gestor.cancelarTarea();
            }
        }
    }
    ImGui::Spacing();

    // --- Subseccion 1: Sistemas de Exportacion y Scripting ---
    ImGui::TextUnformatted("Sistemas de exportacion y compilacion");
    for (const auto& st : estados) {
        if (st.categoria == CategoriaToolchain::Exportacion ||
            st.categoria == CategoriaToolchain::Scripting) {
            bool re = false;
            dibujarTarjetaToolchain(st, gestor, gestor.estadoTarea(st.id),
                                    espacioDisco.disponibleMB, reservadoMB,
                                    espacioDisco.verificado, re,
                                    logAbiertoId, contenidoLogAbierto);
            if (re) {
                estados = gestor.escanearTodo();
                espacioDisco =
                    GestorToolchains::verificarEspacioEnRuta(gestor.raizToolchains(), 0);
            }
        }
    }

    ImGui::Spacing();
    ImGui::Spacing();

    // --- Subseccion 2: Pruebas y Entorno (Emulador Android + scrcpy + adb) ---
    ImGui::TextUnformatted("Pruebas y Entorno (Simulacion y dispositivos moviles)");
    ImGui::TextDisabled(
        "Instala herramientas open-source compatibles (Android Emulator + Genymobile/scrcpy Apache-2.0) para probar APK reales.");
    for (const auto& st : estados) {
        if (st.categoria == CategoriaToolchain::PruebasYEntorno) {
            bool re = false;
            dibujarTarjetaToolchain(st, gestor, gestor.estadoTarea(st.id),
                                    espacioDisco.disponibleMB, reservadoMB,
                                    espacioDisco.verificado, re,
                                    logAbiertoId, contenidoLogAbierto);
            if (re) {
                estados = gestor.escanearTodo();
                consultaAdb.solicitar();
                espacioDisco =
                    GestorToolchains::verificarEspacioEnRuta(gestor.raizToolchains(), 0);
            }
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("Dispositivos Android conectados (adb):");
    if (!consultaAdb.huboResultado() && consultaAdb.enCurso()) {
        ImGui::TextDisabled("  Consultando adb...");
    } else if (dispositivos.empty()) {
        ImGui::TextDisabled("  Ningun dispositivo o emulador activo.");
    } else {
        for (const auto& d : dispositivos) {
            ImGui::BulletText("%s (%s) [%s]", d.modelo.c_str(), d.serial.c_str(),
                              d.estadoAdb.c_str());
        }
    }

    if (ImGui::Button("Iniciar Emulador (FunshiPhone_API34)")) {
        std::string err;
        if (!gestor.lanzarEmulador(GestorToolchains::kNombreAvdPorDefecto, &err)) {
            mensajeAccion = err;
        } else {
            mensajeAccion = "Emulador Android iniciado en segundo plano.";
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Abrir scrcpy")) {
        std::string err;
        const std::string serial =
            dispositivos.empty() ? std::string() : dispositivos.front().serial;
        if (!gestor.lanzarScrcpy(serial, &err)) {
            mensajeAccion = err;
        } else {
            mensajeAccion = "scrcpy iniciado para espejar el dispositivo.";
        }
    }
    if (!mensajeAccion.empty()) {
        Widgets::textoMultilineaSeleccionable("##mensajeAccionTc", mensajeAccion,
                                              ImVec2(-1.0f, 0.0f), true, nullptr, 100.0f);
    }

    // --- Progreso y logs en vivo de todas las descargas activas / recientes ---
    const std::vector<GestorToolchains::EstadoTarea> tareas = gestor.estadosTareas();
    if (!tareas.empty()) {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextUnformatted("Actividad de descargas:");
        for (const auto& tarea : tareas) {
            ImGui::PushID(static_cast<int>(tarea.objetivo) + 1000);
            ImGui::Text("Tarea (%s): %s", claveDeToolchain(tarea.objetivo),
                        tarea.etapa.c_str());
            ImGui::ProgressBar(tarea.progreso, ImVec2(-1.0f, 0.0f));
            if (tarea.activa) {
                if (ImGui::SmallButton("Cancelar descarga")) {
                    gestor.cancelarTarea(tarea.objetivo);
                }
            } else if (!tarea.mensajeFinal.empty()) {
                const ImVec4 col = tarea.exito
                                       ? TemaEditor::color(TemaEditor::RolColor::Exito)
                                       : TemaEditor::color(TemaEditor::RolColor::Error);
                Widgets::textoMultilineaSeleccionable("##msgFinalTarea", tarea.mensajeFinal,
                                                      ImVec2(-1.0f, 0.0f), true, &col, 110.0f);
            }
            if (!tarea.logLineas.empty()) {
                std::string logUnido;
                for (std::size_t i = 0; i < tarea.logLineas.size(); ++i) {
                    if (i > 0) logUnido += "\n";
                    logUnido += tarea.logLineas[i];
                }
                if (ImGui::SmallButton("Copiar log")) {
                    ImGui::SetClipboardText(logUnido.c_str());
                }
                Widgets::textoMultilineaSeleccionable("##logToolchains", logUnido,
                                                      ImVec2(-1.0f, Ui::px(100.0f)), false);
            }
            ImGui::PopID();
        }
    }
}
