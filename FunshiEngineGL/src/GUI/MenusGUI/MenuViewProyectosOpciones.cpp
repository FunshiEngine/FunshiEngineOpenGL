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

#include <string>
#include <vector>

#include "../../Toolchains/GestorToolchains.h"
#include "../Tema/TemaEditor.h"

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
                             bool tareaActiva,
                             std::uint64_t espacioLibreMB,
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
        ImGui::TextDisabled("Ruta: %s", st.rutaBase.c_str());
    }
    if (st.instalableEnMotor && st.espacioRequeridoMB > 0) {
        const std::string reqTxt = formatearTamanoMB(st.espacioRequeridoMB);
        if (espacioConocido && espacioLibreMB < st.espacioRequeridoMB) {
            ImGui::TextColored(
                TemaEditor::color(TemaEditor::RolColor::Error),
                "Espacio insuficiente: requiere ~%s (disponibles %s)",
                reqTxt.c_str(), formatearTamanoMB(espacioLibreMB).c_str());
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

    ImGui::BeginDisabled(tareaActiva);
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
        if (abierto) {
            ImGui::TextDisabled("Archivo: %s", st.rutaLog.c_str());
            if (ImGui::SmallButton("Recargar log")) {
                contenidoLogAbierto = gestor.leerLogDe(st.id);
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("Limpiar log")) {
                gestor.limpiarLogDe(st.id);
                contenidoLogAbierto.clear();
            }
            ImGui::BeginChild("##visorLogOpcion", ImVec2(-1.0f, Ui::px(120.0f)), true);
            if (contenidoLogAbierto.empty()) {
                ImGui::TextDisabled("Aun no hay registros de descarga para esta opcion.");
            } else {
                ImGui::TextWrapped("%s", contenidoLogAbierto.c_str());
            }
            ImGui::EndChild();
        }
    }
    ImGui::PopID();
}

}  // namespace

void MenuView::renderizarPestanaProyectosOpciones() {
    GestorToolchains& gestor = GestorToolchains::global();
    static std::vector<EstadoSistemaToolchain> estados;
    static std::vector<DispositivoAndroid> dispositivos;
    static ResultadoEspacioDisco espacioDisco;
    static bool inicializado = false;
    static bool estabaActiva = false;
    static std::string mensajeAccion;
    static int logAbiertoId = -1;
    static std::string contenidoLogAbierto;

    const GestorToolchains::EstadoTarea tarea = gestor.estadoTarea();
    bool pedirReescaneo = !inicializado || (estabaActiva && !tarea.activa);
    if (estabaActiva && !tarea.activa && logAbiertoId == static_cast<int>(tarea.objetivo)) {
        contenidoLogAbierto = gestor.leerLogDe(tarea.objetivo);
    }
    estabaActiva = tarea.activa;

    if (pedirReescaneo) {
        estados = gestor.escanearTodo();
        dispositivos = gestor.listarDispositivosAdb();
        espacioDisco = GestorToolchains::verificarEspacioEnRuta(gestor.raizToolchains(), 0);
        inicializado = true;
    }

    ImGui::TextDisabled("Carpeta gestionada: %s", gestor.raizToolchains().c_str());
    if (espacioDisco.verificado) {
        const ImVec4 colEspacio =
            (espacioDisco.disponibleMB < 1024)
                ? TemaEditor::color(TemaEditor::RolColor::Error)
                : ((espacioDisco.disponibleMB < 6144)
                       ? ImVec4(1.0f, 0.78f, 0.25f, 1.0f)
                       : TemaEditor::color(TemaEditor::RolColor::Exito));
        ImGui::TextColored(colEspacio, "Espacio libre en disco: %s",
                           formatearTamanoMB(espacioDisco.disponibleMB).c_str());
    }
    if (ImGui::Button("Reescanear todo")) {
        estados = gestor.escanearTodo();
        dispositivos = gestor.listarDispositivosAdb();
        espacioDisco = GestorToolchains::verificarEspacioEnRuta(gestor.raizToolchains(), 0);
    }
    ImGui::Spacing();

    // --- Subseccion 1: Sistemas de Exportacion y Scripting ---
    ImGui::TextUnformatted("Sistemas de exportacion y compilacion");
    for (const auto& st : estados) {
        if (st.categoria == CategoriaToolchain::Exportacion ||
            st.categoria == CategoriaToolchain::Scripting) {
            bool re = false;
            dibujarTarjetaToolchain(st, gestor, tarea.activa,
                                    espacioDisco.disponibleMB, espacioDisco.verificado,
                                    re, logAbiertoId, contenidoLogAbierto);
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
            dibujarTarjetaToolchain(st, gestor, tarea.activa,
                                    espacioDisco.disponibleMB, espacioDisco.verificado,
                                    re, logAbiertoId, contenidoLogAbierto);
            if (re) {
                estados = gestor.escanearTodo();
                dispositivos = gestor.listarDispositivosAdb();
                espacioDisco =
                    GestorToolchains::verificarEspacioEnRuta(gestor.raizToolchains(), 0);
            }
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("Dispositivos Android conectados (adb):");
    if (dispositivos.empty()) {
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
        ImGui::TextWrapped("%s", mensajeAccion.c_str());
    }

    // --- Progreso y log de instalacion / actualizacion en vivo ---
    if (tarea.activa || tarea.terminada) {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Tarea (%s): %s", claveDeToolchain(tarea.objetivo),
                    tarea.etapa.c_str());
        ImGui::ProgressBar(tarea.progreso, ImVec2(-1.0f, 0.0f));
        if (tarea.activa) {
            if (ImGui::Button("Cancelar instalacion")) {
                gestor.cancelarTarea();
            }
        } else if (!tarea.mensajeFinal.empty()) {
            const ImVec4 col = tarea.exito
                                   ? TemaEditor::color(TemaEditor::RolColor::Exito)
                                   : TemaEditor::color(TemaEditor::RolColor::Error);
            ImGui::TextColored(col, "%s", tarea.mensajeFinal.c_str());
        }
        if (!tarea.logLineas.empty()) {
            ImGui::BeginChild("##logToolchains", ImVec2(-1.0f, Ui::px(110.0f)), true);
            for (const auto& l : tarea.logLineas) {
                ImGui::TextUnformatted(l.c_str());
            }
            if (tarea.activa) ImGui::SetScrollHereY(1.0f);
            ImGui::EndChild();
        }
    }
}
