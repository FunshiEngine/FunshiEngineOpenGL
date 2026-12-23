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
        sinEfecto();
    }

    if (ImGui::CollapsingHeader(etiqueta(Texto::RendCalidad).c_str(),
                                ImGuiTreeNodeFlags_DefaultOpen)) {
        auto& q = c.calidad;
        cambio |= ImGui::Checkbox(etiqueta(Texto::RendLod).c_str(), &q.lod);
        sinEfecto();
        ImGui::BeginDisabled(!q.lod);
        cambio |= ImGui::SliderFloat(etiqueta(Texto::RendSesgoLod).c_str(), &q.sesgoLod, 0.25f, 4.0f, "%.2f");
        ImGui::EndDisabled();
        cambio |= ImGui::Checkbox(etiqueta(Texto::RendParticulasDistancia).c_str(),
                                  &q.particulasPorDistancia);
        sinEfecto();
        const char* modos[] = {tr(Texto::RendAnimNormal), tr(Texto::RendAnimReducir),
                               tr(Texto::RendAnimPausar)};
        int modo = static_cast<int>(q.animacionFueraDeCamara);
        if (ImGui::Combo(etiqueta(Texto::RendAnimacionFuera).c_str(), &modo, modos, 3)) {
            q.animacionFueraDeCamara = static_cast<CR::AnimacionFueraDeCamara>(modo);
            cambio = true;
        }
        sinEfecto();
    }

    if (ImGui::CollapsingHeader(etiqueta(Texto::RendSombras).c_str(),
                                ImGuiTreeNodeFlags_DefaultOpen)) {
        auto& s = c.sombras;
        cambio |= ImGui::DragFloat(etiqueta(Texto::RendDistanciaSombras).c_str(), &s.distancia,
                                   1.0f, 0.0f, 5000.0f, "%.0f");
        sinEfecto();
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
        sinEfecto();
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
