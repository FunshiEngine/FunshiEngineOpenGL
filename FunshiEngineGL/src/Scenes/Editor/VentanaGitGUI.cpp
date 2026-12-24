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

#include <algorithm>
#include <cstdio>
#include <string>

#include "../../GUI/Tema/Escala.h"
#include "../../GUI/Tema/TemaEditor.h"
#include "../../GUI/Widgets/Widgets.h"
#include "../../GUI/WindowNames.h"
#include "../../Localizacion/Localizacion.h"

namespace {

using ControlVersiones::GitProyecto;
using ControlVersiones::InfoGit;
using ControlVersiones::ResultadoGit;
using Localizacion::Texto;
using Localizacion::etiqueta;
using Localizacion::tr;

void recortar(std::string& s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
}

void filaDato(const char* label, const char* valor) {
    Widgets::etiqueta(label);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(valor);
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
                                  : std::string(tr(Texto::GitFallo)) +
                                        (texto.empty() ? "" : ": " + texto));
        }
    }

    Widgets::comenzarEstilo();
    ImGui::SetNextWindowSize(Ui::px(540.0f, 540.0f), ImGuiCond_FirstUseEver);
    const std::string titulo = WindowNames::titulo(WindowNames::Git);
    if (!ImGui::Begin(titulo.c_str(), &abierta)) {
        ImGui::End();
        Widgets::terminarEstilo();
        return;
    }

    const bool ocupado = servicio_.ocupado();
    const InfoGit info = servicio_.info();

    Widgets::comenzarBarraPanel();
    ImGui::BeginDisabled(ocupado);
    if (ImGui::Button(etiqueta(Texto::GitActualizar).c_str())) servicio_.refrescar();
    ImGui::EndDisabled();
    if (ocupado) {
        ImGui::SameLine(0.0f, Ui::px(10.0f));
        ImGui::AlignTextToFramePadding();
        TemaEditor::texto(TemaEditor::RolColor::Aviso, "%s", tr(Texto::GitTrabajando));
    } else if (info.gitDisponible && info.estado.esRepositorio && !info.estado.rama.empty()) {
        ImGui::SameLine(0.0f, Ui::px(12.0f));
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s: %s", tr(Texto::GitRama), info.estado.rama.c_str());
    }
    Widgets::terminarBarraPanel();

    ImGui::BeginChild("##cuerpoGit", ImVec2(0.0f, 0.0f));
    if (jugando) {
        TemaEditor::texto(TemaEditor::RolColor::Aviso, "%s", tr(Texto::GitJugando));
        ImGui::Spacing();
    }
    ImGui::BeginDisabled(ocupado || jugando);

    Widgets::OpcionesCaja opCaja;
    opCaja.sinMenu = true;
    opCaja.abiertaPorDefecto = true;

    if (!pedidoInicial_ || (ocupado && vistas_ == 0)) {
        Widgets::nota("%s", tr(Texto::GitTrabajando));
    } else if (!info.gitDisponible) {
        if (Widgets::comenzarCaja(tr(Texto::GitVentana), "##cajaGitSinGit", opCaja).abierta) {
            Widgets::nota("%s", tr(Texto::GitSinGit));
        }
        Widgets::terminarCaja();
    } else if (!info.estado.esRepositorio) {
        if (Widgets::comenzarCaja(tr(Texto::GitVentana), "##cajaGitSinRepo", opCaja).abierta) {
            ImGui::TextWrapped("%s", tr(Texto::GitSinRepo));
            Widgets::nota("%s", tr(Texto::GitAyudaActivar));
            ImGui::Spacing();
            if (Widgets::botonPrincipal(etiqueta(Texto::GitActivar).c_str(),
                                        ImVec2(0.0f, 0.0f))) {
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
        }
        Widgets::terminarCaja();
    } else {
        const auto& e = info.estado;
        if (!info.tieneAutor) {
            if (Widgets::comenzarCaja(tr(Texto::GitAutor), "##cajaGitAutor", opCaja).abierta) {
                Widgets::nota("%s", tr(Texto::GitAyudaAutor));
                Widgets::campoTexto(tr(Texto::GitAutorNombre), autorNombre_, sizeof(autorNombre_));
                Widgets::campoTexto(tr(Texto::GitAutorCorreo), autorCorreo_, sizeof(autorCorreo_));
                const std::string nombre = autorNombre_, correo = autorCorreo_;
                ImGui::BeginDisabled(nombre.empty() || correo.empty());
                if (Widgets::botonPrincipal(etiqueta(Texto::GitFijarAutor).c_str(),
                                            ImVec2(0.0f, 0.0f))) {
                    const std::string primero = nombre_;
                    servicio_.pedir([nombre, correo, primero](const GitProyecto& git) {
                        ResultadoGit r = git.fijarAutor(nombre, correo);
                        if (r.ok() && git.estado().sinCommits) r = git.iniciar(primero);
                        return r;
                    });
                }
                ImGui::EndDisabled();
            }
            Widgets::terminarCaja();
        }

        if (Widgets::comenzarCaja(tr(Texto::GitGuardarVersion), "##cajaGitEstado", opCaja)
                .abierta) {
            filaDato(tr(Texto::GitRama), e.rama.c_str());
            if (!info.remoto.empty()) {
                filaDato(tr(Texto::GitRemoto), info.remoto.c_str());
            } else {
                Widgets::nota("%s", tr(Texto::GitSinRemoto));
            }
            if (!e.ramaRemota.empty() && (e.adelante > 0 || e.atras > 0)) {
                char syncBuf[128];
                std::snprintf(syncBuf, sizeof(syncBuf), "%s: %d   |   %s: %d",
                              tr(Texto::GitParaSubir), e.adelante, tr(Texto::GitParaTraer),
                              e.atras);
                Widgets::nota("%s", syncBuf);
            }

            ImGui::Spacing();
            if (e.cambios() == 0) {
                Widgets::nota("%s", tr(Texto::GitSinCambios));
            } else {
                const std::string cabecera = std::string(tr(Texto::GitCambios)) + " (" +
                                             std::to_string(e.cambios()) + ")###gitCambios";
                if (Widgets::seccion(cabecera.c_str(), false)) {
                    const Widgets::Paleta pal = Widgets::paleta();
                    const float altoFila = Widgets::altoFila();
                    const int maximo = 200;
                    for (int i = 0; i < e.cambios() && i < maximo; ++i) {
                        const ImVec2 p = ImGui::GetCursorScreenPos();
                        const float ancho = std::max(1.0f, Widgets::anchoValor());
                        const ImVec2 fin(p.x + ancho, p.y + altoFila);
                        ImGui::GetWindowDrawList()->AddRectFilled(
                            p, fin, ImGui::GetColorU32(i % 2 ? pal.caja : pal.cabecera));
                        Widgets::contenidoFila(ImVec2(p.x + Ui::px(6.0f), p.y), altoFila,
                                               ImTextureID_Invalid,
                                               e.archivos[static_cast<std::size_t>(i)].c_str(),
                                               nullptr, fin.x);
                        ImGui::Dummy(ImVec2(ancho, altoFila));
                    }
                    if (e.cambios() > maximo) Widgets::nota("...");
                    Widgets::terminarSeccion();
                }
            }

            Widgets::campoTexto(tr(Texto::GitMensaje), mensaje_, sizeof(mensaje_));
            Widgets::notaValor(tr(Texto::GitAyudaGuardar));
            ImGui::Spacing();
            ImGui::BeginDisabled(!info.tieneAutor);
            if (Widgets::botonPrincipal(etiqueta(Texto::GitGuardarVersion).c_str(),
                                        ImVec2(0.0f, 0.0f))) {
                if (guardar_) guardar_();
                const std::string mensaje = mensaje_;
                mensaje_[0] = '\0';
                servicio_.pedir(
                    [mensaje](const GitProyecto& git) { return git.guardarVersion(mensaje); });
            }
            ImGui::EndDisabled();

            if (!info.remoto.empty()) {
                ImGui::Spacing();
                const char* syncBtns[] = {tr(Texto::GitSubir), tr(Texto::GitTraer)};
                const int acc = Widgets::filaBotones(syncBtns, 2);
                if (acc == 0)
                    servicio_.pedir([](const GitProyecto& git) { return git.subir(); });
                else if (acc == 1)
                    servicio_.pedir([](const GitProyecto& git) { return git.traer(); });
                Widgets::nota("%s", tr(Texto::GitAyudaTraer));
            }
        }
        Widgets::terminarCaja();

        Widgets::OpcionesCaja opConectar;
        opConectar.sinMenu = true;
        opConectar.abiertaPorDefecto = info.remoto.empty();
        if (Widgets::comenzarCaja(tr(Texto::GitConectar), "##cajaGitConectar", opConectar)
                .abierta) {
            if (info.ghDisponible && info.remoto.empty()) {
                Widgets::casilla(tr(Texto::GitPrivado), &privado_);
                if (Widgets::botonPrincipal(etiqueta(Texto::GitCrearGitHub).c_str(),
                                            ImVec2(0.0f, 0.0f))) {
                    const std::string nombre = nombre_;
                    const bool privado = privado_;
                    servicio_.pedir([nombre, privado](const GitProyecto& git) {
                        return git.crearEnGitHub(nombre, privado);
                    });
                }
                Widgets::nota("%s", tr(Texto::GitAyudaGh));
                ImGui::Spacing();
            }
            Widgets::campoTexto(tr(Texto::GitUrl), url_, sizeof(url_));
            Widgets::notaValor(tr(Texto::GitAyudaUrl));
            const std::string url = url_;
            ImGui::BeginDisabled(url.empty());
            if (Widgets::botonAncho(tr(Texto::GitConectarUrl))) {
                servicio_.pedir(
                    [url](const GitProyecto& git) { return git.conectarRemoto(url); });
            }
            ImGui::EndDisabled();
        }
        Widgets::terminarCaja();

        if (!info.historial.empty()) {
            Widgets::OpcionesCaja opHist;
            opHist.sinMenu = true;
            opHist.abiertaPorDefecto = false;
            if (Widgets::comenzarCaja(tr(Texto::GitHistorial), "##cajaGitHistorial", opHist)
                    .abierta) {
                const Widgets::Paleta pal = Widgets::paleta();
                int fila = 0;
                for (const auto& h : info.historial) {
                    const std::string fecha = h.fecha.substr(0, 16);
                    const std::string linea = h.mensaje + " (" + h.autor + ")";
                    const std::string meta = h.hash + "  " + fecha;
                    const ImVec2 p = ImGui::GetCursorScreenPos();
                    const float ancho = std::max(1.0f, Widgets::anchoValor());
                    const float altoFila = Widgets::altoFila();
                    const ImVec2 fin(p.x + ancho, p.y + altoFila);
                    ImGui::GetWindowDrawList()->AddRectFilled(
                        p, fin, ImGui::GetColorU32(fila % 2 ? pal.caja : pal.cabecera));
                    Widgets::contenidoFila(ImVec2(p.x + Ui::px(6.0f), p.y), altoFila,
                                           ImTextureID_Invalid, linea.c_str(), meta.c_str(),
                                           fin.x);
                    ImGui::Dummy(ImVec2(ancho, altoFila));
                    ++fila;
                }
            }
            Widgets::terminarCaja();
        }
    }

    ImGui::EndDisabled();
    ImGui::EndChild();
    ImGui::End();
    Widgets::terminarEstilo();
}
