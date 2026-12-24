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
#include "VentanaGitGUI.h"

#include <imgui.h>

#include <cstdio>
#include <string>

#include "../../GUI/WindowNames.h"
#include "../../Localizacion/Localizacion.h"

namespace {

using ControlVersiones::GitProyecto;
using ControlVersiones::InfoGit;
using ControlVersiones::ResultadoGit;
using Localizacion::Texto;
using Localizacion::etiqueta;
using Localizacion::tr;

void ayuda(Texto texto) {
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextDisabled("%s", tr(texto));
    ImGui::PopTextWrapPos();
}

void recortar(std::string& s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
}

}  // namespace

void VentanaGit::fijarProyecto(const std::string& carpeta, const std::string& nombre) {
    if (carpeta == servicio_.carpeta() && nombre == nombre_) return;
    servicio_.fijarCarpeta(carpeta);
    nombre_ = nombre;
    pedidoInicial_ = false;
    vistas_ = 0;
    mensaje_[0] = '\0';
    url_[0] = '\0';
}

void VentanaGit::dibujar(bool& abierta, bool jugando,
                         const std::function<void(const std::string&)>& mostrarMensaje) {
    if (!abierta) return;
    if (!pedidoInicial_ && !servicio_.carpeta().empty()) pedidoInicial_ = servicio_.refrescar();

    // Resultado nuevo de una operacion: se avisa una vez.
    if (servicio_.terminadas() != vistas_) {
        vistas_ = servicio_.terminadas();
        const ResultadoGit r = servicio_.ultimoResultado();
        if (r.codigo != -1 && mostrarMensaje) {
            std::string texto = r.salida;
            recortar(texto);
            mostrarMensaje(r.ok() ? std::string(tr(Texto::GitListo))
                                  : std::string(tr(Texto::GitFallo)) + (texto.empty() ? "" : ": " + texto));
        }
    }

    ImGui::SetNextWindowSize(ImVec2(520.0f, 520.0f), ImGuiCond_FirstUseEver);
    const std::string titulo = WindowNames::titulo(WindowNames::Git);
    if (!ImGui::Begin(titulo.c_str(), &abierta)) {
        ImGui::End();
        return;
    }

    const bool ocupado = servicio_.ocupado();
    const InfoGit info = servicio_.info();
    if (ImGui::Button(etiqueta(Texto::GitActualizar).c_str()) && !ocupado) servicio_.refrescar();
    if (ocupado) {
        ImGui::SameLine();
        ImGui::TextDisabled("%s", tr(Texto::GitTrabajando));
    }
    ImGui::Separator();
    if (jugando) ayuda(Texto::GitJugando);
    ImGui::BeginDisabled(ocupado || jugando);

    if (!pedidoInicial_ || (ocupado && vistas_ == 0)) {
        // Todavia no hay nada leido.
    } else if (!info.gitDisponible) {
        ayuda(Texto::GitSinGit);
    } else if (!info.estado.esRepositorio) {
        ImGui::TextWrapped("%s", tr(Texto::GitSinRepo));
        ayuda(Texto::GitAyudaActivar);
        if (ImGui::Button(etiqueta(Texto::GitActivar).c_str())) {
            if (guardar_) guardar_();
            const std::string mensaje = nombre_;
            const std::string nombre = autorNombre_, correo = autorCorreo_;
            servicio_.pedir([mensaje, nombre, correo](const GitProyecto& git) {
                ResultadoGit r = git.git({"init", "-q"});
                if (!r.ok()) return r;
                if (!git.tieneAutor() && !nombre.empty() && !correo.empty()) {
                    r = git.fijarAutor(nombre, correo);
                    if (!r.ok()) return r;
                }
                if (!git.tieneAutor()) return ResultadoGit{0, std::string()};
                return git.iniciar(mensaje);
            });
        }
    } else {
        const auto& e = info.estado;
        // Autor: sin el, git no puede guardar.
        if (!info.tieneAutor) {
            ImGui::TextUnformatted(tr(Texto::GitAutor));
            ayuda(Texto::GitAyudaAutor);
            ImGui::InputText(etiqueta(Texto::GitAutorNombre).c_str(), autorNombre_, sizeof(autorNombre_));
            ImGui::InputText(etiqueta(Texto::GitAutorCorreo).c_str(), autorCorreo_, sizeof(autorCorreo_));
            const std::string nombre = autorNombre_, correo = autorCorreo_;
            ImGui::BeginDisabled(nombre.empty() || correo.empty());
            if (ImGui::Button(etiqueta(Texto::GitFijarAutor).c_str())) {
                const std::string primero = nombre_;
                servicio_.pedir([nombre, correo, primero](const GitProyecto& git) {
                    ResultadoGit r = git.fijarAutor(nombre, correo);
                    // Un repo recien creado sin autor todavia no tiene su
                    // primera version.
                    if (r.ok() && git.estado().sinCommits) r = git.iniciar(primero);
                    return r;
                });
            }
            ImGui::EndDisabled();
            ImGui::Separator();
        }

        ImGui::Text("%s: %s", tr(Texto::GitRama), e.rama.c_str());
        if (!info.remoto.empty())
            ImGui::Text("%s: %s", tr(Texto::GitRemoto), info.remoto.c_str());
        else
            ayuda(Texto::GitSinRemoto);
        if (!e.ramaRemota.empty() && (e.adelante > 0 || e.atras > 0))
            ImGui::Text("%s: %d   %s: %d", tr(Texto::GitParaSubir), e.adelante,
                        tr(Texto::GitParaTraer), e.atras);

        // Guardar una version.
        ImGui::Separator();
        if (e.cambios() == 0) {
            ImGui::TextDisabled("%s", tr(Texto::GitSinCambios));
        } else {
            const std::string cabecera =
                std::string(tr(Texto::GitCambios)) + " (" + std::to_string(e.cambios()) + ")";
            if (ImGui::TreeNode(cabecera.c_str())) {
                const int maximo = 200;
                for (int i = 0; i < e.cambios() && i < maximo; ++i)
                    ImGui::BulletText("%s", e.archivos[static_cast<std::size_t>(i)].c_str());
                if (e.cambios() > maximo) ImGui::BulletText("…");
                ImGui::TreePop();
            }
        }
        ImGui::InputText(etiqueta(Texto::GitMensaje).c_str(), mensaje_, sizeof(mensaje_));
        ayuda(Texto::GitAyudaGuardar);
        ImGui::BeginDisabled(!info.tieneAutor);
        if (ImGui::Button(etiqueta(Texto::GitGuardarVersion).c_str())) {
            if (guardar_) guardar_();
            const std::string mensaje = mensaje_;
            mensaje_[0] = '\0';
            servicio_.pedir(
                [mensaje](const GitProyecto& git) { return git.guardarVersion(mensaje); });
        }
        ImGui::EndDisabled();

        // Subir y traer.
        if (!info.remoto.empty()) {
            if (ImGui::Button(etiqueta(Texto::GitSubir).c_str()))
                servicio_.pedir([](const GitProyecto& git) { return git.subir(); });
            ImGui::SameLine();
            if (ImGui::Button(etiqueta(Texto::GitTraer).c_str()))
                servicio_.pedir([](const GitProyecto& git) { return git.traer(); });
            ayuda(Texto::GitAyudaTraer);
        }

        // Conectar con GitHub.
        if (ImGui::CollapsingHeader(etiqueta(Texto::GitConectar).c_str(),
                                    info.remoto.empty() ? ImGuiTreeNodeFlags_DefaultOpen : 0)) {
            if (info.ghDisponible && info.remoto.empty()) {
                ImGui::Checkbox(etiqueta(Texto::GitPrivado).c_str(), &privado_);
                ImGui::SameLine();
                if (ImGui::Button(etiqueta(Texto::GitCrearGitHub).c_str())) {
                    const std::string nombre = nombre_;
                    const bool privado = privado_;
                    servicio_.pedir([nombre, privado](const GitProyecto& git) {
                        return git.crearEnGitHub(nombre, privado);
                    });
                }
                ayuda(Texto::GitAyudaGh);
                ImGui::Separator();
            }
            ImGui::InputText(etiqueta(Texto::GitUrl).c_str(), url_, sizeof(url_));
            ayuda(Texto::GitAyudaUrl);
            const std::string url = url_;
            ImGui::BeginDisabled(url.empty());
            if (ImGui::Button(etiqueta(Texto::GitConectarUrl).c_str())) {
                servicio_.pedir(
                    [url](const GitProyecto& git) { return git.conectarRemoto(url); });
            }
            ImGui::EndDisabled();
        }

        // Historial.
        if (!info.historial.empty() &&
            ImGui::CollapsingHeader(etiqueta(Texto::GitHistorial).c_str())) {
            for (const auto& h : info.historial) {
                const std::string fecha = h.fecha.substr(0, 16);
                ImGui::TextDisabled("%s  %s", h.hash.c_str(), fecha.c_str());
                ImGui::SameLine();
                ImGui::TextWrapped("%s (%s)", h.mensaje.c_str(), h.autor.c_str());
            }
        }
    }

    ImGui::EndDisabled();
    ImGui::End();
}
