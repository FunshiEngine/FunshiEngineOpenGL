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
    ImGui::TextDisabled("(%s)", tr(Texto::RendSinEfecto));
}

void ayuda(Texto texto) {
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextDisabled("%s", tr(texto));
    ImGui::PopTextWrapPos();
}

// Capas de colision: nombres y, debajo, la matriz triangular de quien choca
// con quien (fila i, columna j <= i). Devuelve si algo cambio.
bool editarCapas(ConfigRendimiento::Fisica& f) {
    bool modificado = false;
    if (!ImGui::TreeNode(etiqueta(Texto::RendCapas).c_str())) return false;
    ayuda(Texto::RendAyudaCapas);
    // Sin nombres hay una sola capa (la 0); se nombra al editarla o al
    // agregar otra, asi abrir la seccion no cambia la configuracion.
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
        ImGui::Text("%2d", i);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(180.0f);
        if (ImGui::InputText("##nombre", nombre, sizeof(nombre))) {
            asegurarNombres(i + 1);
            f.capas[static_cast<std::size_t>(i)] = nombre;
            modificado = true;
        }
        // Matriz: una casilla por cada capa hasta esta.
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
    if (n < ConfigRendimiento::Fisica::kMaxCapas &&
        ImGui::Button(etiqueta(Texto::RendAgregarCapa).c_str())) {
        asegurarNombres(n);
        f.capas.push_back(std::to_string(n));
        modificado = true;
    }
    if (n > 1) {
        ImGui::SameLine();
        if (ImGui::Button(etiqueta(Texto::RendQuitarCapa).c_str())) {
            // La ultima capa se va con sus pares: sus cuerpos vuelven a
            // chocar con todo.
            const int ultima = n - 1;
            f.capas.pop_back();
            f.noChocan.erase(std::remove_if(f.noChocan.begin(), f.noChocan.end(),
                                            [ultima](const std::pair<int, int>& par) {
                                                return par.first == ultima || par.second == ultima;
                                            }),
                             f.noChocan.end());
            modificado = true;
        }
    }
    ImGui::TreePop();
    return modificado;
}

} // namespace

void dibujar(bool& abierta, ConfigRendimiento& c,
             const std::function<bool()>& guardar,
             const std::function<void(const std::string&)>& mostrarMensaje) {
    if (!abierta) return;
    using CR = ConfigRendimiento;
    ImGui::SetNextWindowSize(ImVec2(520.0f, 560.0f), ImGuiCond_FirstUseEver);
    const std::string titulo = WindowNames::titulo(WindowNames::Rendimiento);
    if (!ImGui::Begin(titulo.c_str(), &abierta)) {
        ImGui::End();
        return;
    }

    static bool modificado = false;
    bool cambio = false;

    // Perfil.
    {
        const char* perfiles[] = {tr(Texto::RendPerfilBajo), tr(Texto::RendPerfilMedio),
                                  tr(Texto::RendPerfilAlto), tr(Texto::RendPerfilPersonalizado)};
        int actual = static_cast<int>(c.perfil);
        if (ImGui::Combo(etiqueta(Texto::RendPerfil).c_str(), &actual, perfiles, 4)) {
            c.aplicarPerfil(static_cast<CR::Perfil>(actual));
            modificado = true;
        }
        ayuda(Texto::RendAyudaPerfil);
    }

    if (ImGui::CollapsingHeader(etiqueta(Texto::RendDibujado).c_str(),
                                ImGuiTreeNodeFlags_DefaultOpen)) {
        auto& d = c.dibujado;
        cambio |= ImGui::Checkbox(etiqueta(Texto::RendDescarteFrustum).c_str(), &d.descarteFrustum);
        cambio |= ImGui::Checkbox(etiqueta(Texto::RendDescarteDistancia).c_str(), &d.descarteDistancia);
        ImGui::BeginDisabled(!d.descarteDistancia);
        cambio |= ImGui::DragFloat(etiqueta(Texto::RendDistanciaDescarte).c_str(),
                                   &d.distanciaDescarte, 1.0f, 0.0f, 100000.0f, "%.0f");
        ImGui::EndDisabled();
        cambio |= ImGui::SliderInt(etiqueta(Texto::RendTamanoMinimo).c_str(), &d.tamanoMinimoPx, 0, 64);
        cambio |= ImGui::Checkbox(etiqueta(Texto::RendCarasTraseras).c_str(), &d.descarteCarasTraseras);
        ayuda(Texto::RendAyudaCarasTraseras);
        cambio |= ImGui::Checkbox(etiqueta(Texto::RendOrdenarObjetos).c_str(), &d.ordenarObjetos);
        ayuda(Texto::RendAyudaOrdenarObjetos);
        cambio |= ImGui::Checkbox(etiqueta(Texto::RendInstanciado).c_str(), &d.instanciado);
        cambio |= ImGui::Checkbox(etiqueta(Texto::RendLoteEstatico).c_str(), &d.loteEstatico);
        sinEfecto();
        cambio |= ImGui::Checkbox(etiqueta(Texto::RendOclusion).c_str(), &d.oclusion);
        ayuda(Texto::RendAyudaOclusion);
        cambio |= ImGui::Checkbox(etiqueta(Texto::RendClusteres).c_str(), &d.clusteres);
        ayuda(Texto::RendAyudaClusteres);
    }

    if (ImGui::CollapsingHeader(etiqueta(Texto::RendCalidad).c_str(),
                                ImGuiTreeNodeFlags_DefaultOpen)) {
        auto& q = c.calidad;
        cambio |= ImGui::Checkbox(etiqueta(Texto::RendLod).c_str(), &q.lod);
        ImGui::BeginDisabled(!q.lod);
        cambio |= ImGui::Checkbox(etiqueta(Texto::RendLodAutomatico).c_str(), &q.lodAutomatico);
        ayuda(Texto::RendAyudaLodAutomatico);
        cambio |= ImGui::SliderFloat(etiqueta(Texto::RendSesgoLod).c_str(), &q.sesgoLod, 0.25f, 4.0f, "%.2f");
        ImGui::EndDisabled();
        cambio |= ImGui::Checkbox(etiqueta(Texto::RendParticulasDistancia).c_str(),
                                  &q.particulasPorDistancia);
        ayuda(Texto::RendAyudaParticulasDistancia);
        const char* modos[] = {tr(Texto::RendAnimNormal), tr(Texto::RendAnimReducir),
                               tr(Texto::RendAnimPausar)};
        int modo = static_cast<int>(q.animacionFueraDeCamara);
        if (ImGui::Combo(etiqueta(Texto::RendAnimacionFuera).c_str(), &modo, modos, 3)) {
            q.animacionFueraDeCamara = static_cast<CR::AnimacionFueraDeCamara>(modo);
            cambio = true;
        }
        ayuda(Texto::RendAyudaAnimacionFuera);
    }

    if (ImGui::CollapsingHeader(etiqueta(Texto::RendSombras).c_str(),
                                ImGuiTreeNodeFlags_DefaultOpen)) {
        auto& s = c.sombras;
        cambio |= ImGui::DragFloat(etiqueta(Texto::RendDistanciaSombras).c_str(), &s.distancia,
                                   1.0f, 0.0f, 5000.0f, "%.0f");
        ayuda(Texto::RendAyudaDistanciaSombras);
        cambio |= ImGui::Checkbox(etiqueta(Texto::RendSombrasCacheadas).c_str(),
                                  &s.estaticasCacheadas);
        ayuda(Texto::RendAyudaSombrasCacheadas);
        const int resoluciones[] = {512, 1024, 2048, 4096, 8192};
        const char* nombres[] = {"512", "1024", "2048", "4096", "8192"};
        int indice = 3;
        for (int i = 0; i < 5; ++i)
            if (resoluciones[i] == s.resolucionMaxima) indice = i;
        if (ImGui::Combo(etiqueta(Texto::RendResolucionMaxima).c_str(), &indice, nombres, 5)) {
            s.resolucionMaxima = resoluciones[indice];
            cambio = true;
        }
        ayuda(Texto::RendAyudaResolucionMaxima);
    }

    if (ImGui::CollapsingHeader(etiqueta(Texto::RendFisica).c_str())) {
        auto& f = c.fisica;
        ayuda(Texto::RendAyudaFisica);
        // La fisica no es parte de los perfiles: cambiarla no pasa a personalizado.
        modificado |= ImGui::SliderInt(etiqueta(Texto::RendHz).c_str(), &f.hz, 15, 240);
        modificado |= ImGui::SliderInt(etiqueta(Texto::RendSubpasos).c_str(), &f.subpasosMaximos, 1, 16);
        modificado |= ImGui::Checkbox(etiqueta(Texto::RendInterpolar).c_str(), &f.interpolar);
        sinEfecto();
        modificado |= ImGui::Checkbox(etiqueta(Texto::RendDormir).c_str(), &f.dormir);
        modificado |= ImGui::Checkbox(etiqueta(Texto::RendPisoInvisible).c_str(), &f.pisoInvisible);
        ayuda(Texto::RendAyudaPisoInvisible);
        modificado |= ImGui::Checkbox(etiqueta(Texto::RendCascoSimplificado).c_str(),
                                      &f.cascoSimplificado);
        ayuda(Texto::RendAyudaCascoSimplificado);
        modificado |= editarCapas(f);
    }

    if (cambio) {
        c.perfil = CR::Perfil::Personalizado;
        modificado = true;
    }

    ImGui::Separator();
    if (ImGui::Button(etiqueta(Texto::RendGuardar).c_str())) {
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
        ImGui::SameLine();
        ImGui::TextDisabled("%s", tr(Texto::RendSinGuardar));
    }

    ImGui::End();
}

} // namespace VentanaRendimientoGUI
