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
#include "SettingsLight.h"

#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/Escena/Light.h"
#include <imgui.h>
#include "../../Widgets/Widgets.h"
#include "../../../Localizacion/Localizacion.h"

using Localizacion::Texto;

SettingsLight::SettingsLight(GameObject* gameObject)
    : SettingsComponent(demangle(typeid(Light).name())), gameObject(gameObject) {}

void SettingsLight::showDataComponent() {
    Light* light = objetivo<Light>(gameObject);
    if (!light) return;
    using Localizacion::tr;

    const char* tipos[] = {tr(Texto::Direccional), tr(Texto::Puntual), tr(Texto::Spot)};
    int tipoActual = static_cast<int>(light->getType());
    Widgets::etiqueta(tr(Texto::Tipo));
    ImGui::SetNextItemWidth(Widgets::anchoValor());
    if (ImGui::Combo("##tipo", &tipoActual, tipos, IM_ARRAYSIZE(tipos)))
        light->setType(static_cast<LightType>(tipoActual));

    // El difuso es el color de la luz: muestra y valor hexadecimal. Ambiente y
    // especular, solo la muestra (se editan al hacer clic).
    float diff[3] = {light->getDiffuse()[0], light->getDiffuse()[1], light->getDiffuse()[2]};
    if (Widgets::campoColor(tr(Texto::ColorDifuso), diff)) light->setDiffuse(diff[0], diff[1], diff[2]);
    float amb[3] = {light->getAmbient()[0], light->getAmbient()[1], light->getAmbient()[2]};
    if (Widgets::campoColor(tr(Texto::ColorAmbiente), amb, false))
        light->setAmbient(amb[0], amb[1], amb[2]);
    float spec[3] = {light->getSpecular()[0], light->getSpecular()[1], light->getSpecular()[2]};
    if (Widgets::campoColor(tr(Texto::ColorEspecular), spec, false))
        light->setSpecular(spec[0], spec[1], spec[2]);

    if (light->getType() == LightType::SPOT) {
        float cutoff = light->getSpotCutOff();
        if (Widgets::campoFloat(tr(Texto::CorteDelCono), &cutoff, 0.2f, 1.0f, 90.0f, "%.1f°"))
            light->setSpotCutOff(cutoff);
    }

    if (light->getType() != LightType::DIRECTIONAL && Widgets::seccion(tr(Texto::Atenuacion))) {
        float constante = light->getConstant();
        float lineal = light->getLinear();
        float cuadratica = light->getQuadratic();
        bool cambio = false;
        cambio |= Widgets::campoFloat(tr(Texto::AtConstante), &constante, 0.01f, 0.0f, 2.0f, "%.3f").cambio;
        cambio |= Widgets::campoFloat(tr(Texto::AtLineal), &lineal, 0.005f, 0.0f, 1.0f, "%.3f").cambio;
        cambio |= Widgets::campoFloat(tr(Texto::AtCuadratica), &cuadratica, 0.005f, 0.0f, 1.0f, "%.3f").cambio;
        if (cambio) light->setAttenuation(constante, lineal, cuadratica);
        Widgets::terminarSeccion();
    }
}
