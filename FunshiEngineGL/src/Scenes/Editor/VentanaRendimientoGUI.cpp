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
#include "VentanaRendimientoGUI.h"

#include <imgui.h>

#include <algorithm>
#include <cstdio>
#include <string>

#include "../../Configuracion/ConfigRendimiento.h"
#include "../../GUI/Tema/Escala.h"
#include "../../GUI/Tema/TemaEditor.h"
#include "../../GUI/Widgets/Widgets.h"
#include "../../GUI/WindowNames.h"
#include "../../Localizacion/Localizacion.h"

namespace VentanaRendimientoGUI {
namespace {

using Localizacion::Texto;
using Localizacion::etiqueta;
using Localizacion::tr;

// Las opciones que el motor todavia no aplica llevan esta marca. Cada una se
// la saca cuando su optimizacion se implementa.
void sinEfecto() {
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("(%s)", tr(Texto::RendSinEfecto));
}

// Capas de colision: nombres y, debajo, la matriz triangular de quien choca
// con quien (fila i, columna j <= i). Devuelve si algo cambio.
bool editarCapas(ConfigRendimiento::Fisica& f) {
    bool modificado = false;
    if (!Widgets::seccion(tr(Texto::RendCapas))) return false;
    Widgets::nota("%s", tr(Texto::RendAyudaCapas));
    const int n = std::max(1, static_cast<int>(f.capas.size()));
    auto nombreDe = [&f](int i) -> std::string {
        if (i < static_cast<int>(f.capas.size())) return f.capas[static_cast<std::size_t>(i)];
        return i == 0 ? std::string(tr(Texto::RendCapaPorDefecto)) : std::to_string(i);
    };
    auto asegurarNombres = [&f, &nombreDe](int hasta) {
        while (static_cast<int>(f.capas.size()) < hasta)
            f.capas.push_back(nombreDe(static_cast<int>(f.capas.size())));
    };
    for (int i = 0; i < n; ++i) {
        char nombre[64] = {};
        std::snprintf(nombre, sizeof(nombre), "%s", nombreDe(i).c_str());
        ImGui::PushID(i);
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%2d", i);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(Ui::px(180.0f));
        if (ImGui::InputText("##nombre", nombre, sizeof(nombre))) {
            asegurarNombres(i + 1);
            f.capas[static_cast<std::size_t>(i)] = nombre;
            modificado = true;
        }
        // Matriz triangular: una casilla por cada capa hasta esta.
        for (int j = 0; j <= i; ++j) {
            ImGui::SameLine();
            ImGui::PushID(j);
            bool chocan = f.chocan(i, j);
            if (ImGui::Checkbox("##choca", &chocan)) {
                f.fijarChocan(i, j, chocan);
                modificado = true;
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s / %s", nombreDe(i).c_str(), nombreDe(j).c_str());
            ImGui::PopID();
        }
        ImGui::PopID();
    }

    ImGui::Spacing();
    const bool puedeAgregar = n < ConfigRendimiento::Fisica::kMaxCapas;
    const bool puedeQuitar = n > 1;
    if (puedeAgregar && puedeQuitar) {
        const char* botones[] = {tr(Texto::RendAgregarCapa), tr(Texto::RendQuitarCapa)};
        const int acc = Widgets::filaBotones(botones, 2);
        if (acc == 0) {
            asegurarNombres(n);
            f.capas.push_back(std::to_string(n));
            modificado = true;
        } else if (acc == 1) {
            const int ultima = n - 1;
            f.capas.pop_back();
            f.noChocan.erase(std::remove_if(f.noChocan.begin(), f.noChocan.end(),
                                            [ultima](const std::pair<int, int>& par) {
                                                return par.first == ultima || par.second == ultima;
                                            }),
                             f.noChocan.end());
            modificado = true;
        }
    } else if (puedeAgregar && Widgets::botonAncho(tr(Texto::RendAgregarCapa))) {
        asegurarNombres(n);
        f.capas.push_back(std::to_string(n));
        modificado = true;
    } else if (puedeQuitar && Widgets::botonAncho(tr(Texto::RendQuitarCapa))) {
        const int ultima = n - 1;
        f.capas.pop_back();
        f.noChocan.erase(std::remove_if(f.noChocan.begin(), f.noChocan.end(),
                                        [ultima](const std::pair<int, int>& par) {
                                            return par.first == ultima || par.second == ultima;
                                        }),
                         f.noChocan.end());
        modificado = true;
    }
    Widgets::terminarSeccion();
    return modificado;
}

}  // namespace

void dibujar(bool& abierta, ConfigRendimiento& c,
             const std::function<bool()>& guardar,
             const std::function<void(const std::string&)>& mostrarMensaje) {
    if (!abierta) return;
    using CR = ConfigRendimiento;

    Widgets::comenzarEstilo();
    ImGui::SetNextWindowSize(Ui::px(560.0f, 600.0f), ImGuiCond_FirstUseEver);
    const std::string titulo = WindowNames::titulo(WindowNames::Rendimiento);
    if (!ImGui::Begin(titulo.c_str(), &abierta)) {
        ImGui::End();
        Widgets::terminarEstilo();
        return;
    }

    static bool modificado = false;
    bool cambio = false;

    // Franja superior fija: selector de perfil + Guardar / Valores por defecto.
    Widgets::comenzarBarraPanel();
    {
        const char* perfiles[] = {tr(Texto::RendPerfilBajo), tr(Texto::RendPerfilMedio),
                                  tr(Texto::RendPerfilAlto), tr(Texto::RendPerfilPersonalizado)};
        int actual = static_cast<int>(c.perfil);
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", tr(Texto::RendPerfil));
        ImGui::SameLine(0.0f, Ui::px(6.0f));
        ImGui::SetNextItemWidth(Ui::px(150.0f));
        if (ImGui::Combo("##perfilRend", &actual, perfiles, 4)) {
            c.aplicarPerfil(static_cast<CR::Perfil>(actual));
            modificado = true;
        }
        ImGui::SameLine(0.0f, Ui::px(10.0f));
        const std::string lblGuardar = etiqueta(Texto::RendGuardar);
        const float anchoGuardar =
            ImGui::CalcTextSize(lblGuardar.c_str(), nullptr, true).x +
            ImGui::GetStyle().FramePadding.x * 2.0f + Ui::px(10.0f);
        if (Widgets::botonPrincipal(lblGuardar.c_str(), ImVec2(anchoGuardar, 0.0f))) {
            c.validar();
            if (guardar()) {
                modificado = false;
                mostrarMensaje(tr(Texto::RendGuardado));
            } else {
                mostrarMensaje(tr(Texto::RendErrorGuardar));
            }
        }
        ImGui::SameLine();
        if (ImGui::Button(etiqueta(Texto::RendRestaurar).c_str())) {
            nlohmann::json original = c.original;
            c = ConfigRendimiento();
            c.original = original;
            modificado = true;
        }
        if (modificado) {
            ImGui::SameLine(0.0f, Ui::px(8.0f));
            ImGui::AlignTextToFramePadding();
            TemaEditor::texto(TemaEditor::RolColor::Aviso, "%s", tr(Texto::RendSinGuardar));
        }
    }
    Widgets::terminarBarraPanel();

    ImGui::BeginChild("##cuerpoRendimiento", ImVec2(0.0f, 0.0f));
    Widgets::nota("%s", tr(Texto::RendAyudaPerfil));
    ImGui::Spacing();

    Widgets::OpcionesCaja opAbierta;
    opAbierta.sinMenu = true;
    opAbierta.abiertaPorDefecto = true;

    if (Widgets::comenzarCaja(tr(Texto::RendDibujado), "##cajaRendDibujado", opAbierta).abierta) {
        auto& d = c.dibujado;
        cambio |= Widgets::casilla(tr(Texto::RendDescarteFrustum), &d.descarteFrustum);
        cambio |= Widgets::casilla(tr(Texto::RendDescarteDistancia), &d.descarteDistancia);
        ImGui::BeginDisabled(!d.descarteDistancia);
        cambio |= Widgets::campoFloat(tr(Texto::RendDistanciaDescarte), &d.distanciaDescarte,
                                      1.0f, 0.0f, 100000.0f, "%.0f")
                      .cambio;
        ImGui::EndDisabled();
        cambio |= Widgets::campoDeslizadorEntero(tr(Texto::RendTamanoMinimo),
                                                 &d.tamanoMinimoPx, 0, 64)
                      .cambio;
        cambio |= Widgets::casilla(tr(Texto::RendCarasTraseras), &d.descarteCarasTraseras);
        Widgets::notaValor(tr(Texto::RendAyudaCarasTraseras));
        cambio |= Widgets::casilla(tr(Texto::RendOrdenarObjetos), &d.ordenarObjetos);
        Widgets::notaValor(tr(Texto::RendAyudaOrdenarObjetos));
        cambio |= Widgets::casilla(tr(Texto::RendInstanciado), &d.instanciado);
        cambio |= Widgets::casilla(tr(Texto::RendLoteEstatico), &d.loteEstatico);
        sinEfecto();
        cambio |= Widgets::casilla(tr(Texto::RendOclusion), &d.oclusion);
        Widgets::notaValor(tr(Texto::RendAyudaOclusion));
        cambio |= Widgets::casilla(tr(Texto::RendClusteres), &d.clusteres);
        Widgets::notaValor(tr(Texto::RendAyudaClusteres));
        ImGui::BeginDisabled(!d.clusteres);
        cambio |= Widgets::campoDeslizadorEntero("Min. triangulos (clusteres)",
                                                 &d.clusteresMinTriangulos, 64, 16384)
                      .cambio;
        cambio |= Widgets::campoDeslizador("Margen frustum (precarga)",
                                           &d.clusteresMargenFrustum, 0.0f, 0.5f, "%.2f")
                      .cambio;
        cambio |= Widgets::campoDeslizador("Radio cercano (m)",
                                           &d.clusteresRadioCercano, 0.0f, 15.0f, "%.1f")
                      .cambio;
        ImGui::EndDisabled();
    }
    Widgets::terminarCaja();

    if (Widgets::comenzarCaja(tr(Texto::RendCalidad), "##cajaRendCalidad", opAbierta).abierta) {
        auto& q = c.calidad;
        cambio |= Widgets::casilla(tr(Texto::RendLod), &q.lod);
        ImGui::BeginDisabled(!q.lod);
        cambio |= Widgets::casilla(tr(Texto::RendLodAutomatico), &q.lodAutomatico);
        Widgets::notaValor(tr(Texto::RendAyudaLodAutomatico));
        cambio |= Widgets::campoDeslizador(tr(Texto::RendSesgoLod), &q.sesgoLod, 0.25f, 4.0f,
                                           "%.2f")
                      .cambio;
        ImGui::EndDisabled();
        cambio |= Widgets::casilla(tr(Texto::RendImpostores), &q.impostores);
        Widgets::notaValor(tr(Texto::RendAyudaImpostores));
        ImGui::BeginDisabled(!q.impostores);
        cambio |= Widgets::campoDeslizador(tr(Texto::RendFraccionImpostor),
                                           &q.fraccionImpostor, 0.01f, 1.0f, "%.2f")
                      .cambio;
        ImGui::EndDisabled();
        {
            const int resOpciones[] = {64, 128, 256, 512};
            const char* resNombres[] = {"64", "128", "256", "512"};
            int idxRes = 2;
            for (int i = 0; i < 4; ++i)
                if (resOpciones[i] == q.resolucionImpostor) idxRes = i;
            if (Widgets::campoCombo(tr(Texto::RendResolucionImpostor), &idxRes, resNombres, 4)) {
                q.resolucionImpostor = resOpciones[idxRes];
                cambio = true;
            }
        }
        {
            const int vistaOpciones[] = {1, 4, 8, 16};
            const char* vistaNombres[] = {"1", "4", "8", "16"};
            int idxVista = 2;
            for (int i = 0; i < 4; ++i)
                if (vistaOpciones[i] == q.vistasImpostor) idxVista = i;
            if (Widgets::campoCombo(tr(Texto::RendVistasImpostor), &idxVista, vistaNombres, 4)) {
                q.vistasImpostor = vistaOpciones[idxVista];
                cambio = true;
            }
        }
        cambio |= Widgets::casilla(tr(Texto::RendParticulasDistancia), &q.particulasPorDistancia);
        Widgets::notaValor(tr(Texto::RendAyudaParticulasDistancia));
        const char* modos[] = {tr(Texto::RendAnimNormal), tr(Texto::RendAnimReducir),
                               tr(Texto::RendAnimPausar)};
        int modo = static_cast<int>(q.animacionFueraDeCamara);
        if (Widgets::campoCombo(tr(Texto::RendAnimacionFuera), &modo, modos, 3)) {
            q.animacionFueraDeCamara = static_cast<CR::AnimacionFueraDeCamara>(modo);
            cambio = true;
        }
        Widgets::notaValor(tr(Texto::RendAyudaAnimacionFuera));
    }
    Widgets::terminarCaja();

    if (Widgets::comenzarCaja(tr(Texto::RendSombras), "##cajaRendSombras", opAbierta).abierta) {
        auto& s = c.sombras;
        cambio |= Widgets::campoFloat(tr(Texto::RendDistanciaSombras), &s.distancia, 1.0f, 0.0f,
                                      5000.0f, "%.0f")
                      .cambio;
        Widgets::notaValor(tr(Texto::RendAyudaDistanciaSombras));
        cambio |= Widgets::casilla(tr(Texto::RendSombrasCacheadas), &s.estaticasCacheadas);
        Widgets::notaValor(tr(Texto::RendAyudaSombrasCacheadas));
        const int resoluciones[] = {512, 1024, 2048, 4096, 8192};
        const char* nombres[] = {"512", "1024", "2048", "4096", "8192"};
        int indice = 3;
        for (int i = 0; i < 5; ++i)
            if (resoluciones[i] == s.resolucionMaxima) indice = i;
        if (Widgets::campoCombo(tr(Texto::RendResolucionMaxima), &indice, nombres, 5)) {
            s.resolucionMaxima = resoluciones[indice];
            cambio = true;
        }
        Widgets::notaValor(tr(Texto::RendAyudaResolucionMaxima));
    }
    Widgets::terminarCaja();

    Widgets::OpcionesCaja opFisica;
    opFisica.sinMenu = true;
    opFisica.abiertaPorDefecto = false;
    if (Widgets::comenzarCaja(tr(Texto::RendFisica), "##cajaRendFisica", opFisica).abierta) {
        auto& f = c.fisica;
        Widgets::nota("%s", tr(Texto::RendAyudaFisica));
        // La fisica no es parte de los perfiles: cambiarla no pasa a personalizado.
        modificado |= Widgets::campoDeslizadorEntero(tr(Texto::RendHz), &f.hz, 15, 240).cambio;
        modificado |=
            Widgets::campoDeslizadorEntero(tr(Texto::RendSubpasos), &f.subpasosMaximos, 1, 16)
                .cambio;
        modificado |= Widgets::casilla(tr(Texto::RendInterpolar), &f.interpolar);
        sinEfecto();
        modificado |= Widgets::casilla(tr(Texto::RendDormir), &f.dormir);
        modificado |= Widgets::casilla(tr(Texto::RendPisoInvisible), &f.pisoInvisible);
        Widgets::notaValor(tr(Texto::RendAyudaPisoInvisible));
        modificado |= Widgets::casilla(tr(Texto::RendCascoSimplificado), &f.cascoSimplificado);
        Widgets::notaValor(tr(Texto::RendAyudaCascoSimplificado));
        modificado |= editarCapas(f);
    }
    Widgets::terminarCaja();

    if (cambio) {
        c.perfil = CR::Perfil::Personalizado;
        modificado = true;
    }

    ImGui::EndChild();
    ImGui::End();
    Widgets::terminarEstilo();
}

}  // namespace VentanaRendimientoGUI
