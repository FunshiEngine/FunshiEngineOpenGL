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

#include "EditorMaterialGUI.h"

#include <cstdint>
#include <cstring>

#include "../../../Herramientas/MaterialPresets.h"
#include "../../../Objetos/Componentes/Render/Material.h"
#include "../../../Rendering/Preview/IPreviewMaterial.h"
#include <imgui.h>
#include "../../../Localizacion/Localizacion.h"
#include "../../../Assets/Imagenes/StbImageLoader.h"
#include "../SelectorArchivoProyecto.h"
#include "../Skybox/SelectorArchivoCubemap.h"
#include "../../Widgets/Widgets.h"

using Localizacion::Texto;

bool dibujarEditorMaterial(Material& material, int& presetAplicado,
                            IPreviewMaterial* preview,
                            const std::string& clave,
                            const EntornoPanel* entorno) {
    using Localizacion::tr;
    bool cambio = false;

    const char* const presets[] = {
        tr(Texto::Personalizado), tr(Texto::Bronce),
        tr(Texto::Cobre),         tr(Texto::Cromo),
        tr(Texto::Laton),         tr(Texto::Jade),
        tr(Texto::Luz)};
    int combo = presetAplicado + 1;
    if (Widgets::campoCombo(tr(Texto::Preajuste), &combo, presets,
                            (int)(sizeof(presets) / sizeof(presets[0])))) {
        switch (combo) {
            case 1: MaterialPresets::bronze(material); break;
            case 2: MaterialPresets::copper(material); break;
            case 3: MaterialPresets::chrome(material); break;
            case 4: MaterialPresets::brass(material); break;
            case 5: MaterialPresets::jade(material); break;
            case 6: MaterialPresets::luz(material); break;
            default: break; // Personalizado
        }
        presetAplicado = combo - 1;
        cambio = true;
    }

    // El difuso es el color principal: muestra y hexadecimal. El resto, solo
    // la muestra (se editan al hacer clic), igual que en la Luz.
    float diff[3] = {material.getDiffuse()[0], material.getDiffuse()[1],
                     material.getDiffuse()[2]};
    if (Widgets::campoColor(tr(Texto::ColorDifuso), diff)) {
        material.setDiffuse(diff[0], diff[1], diff[2]);
        presetAplicado = -1;
        cambio = true;
    }

    float amb[3] = {material.getAmbient()[0], material.getAmbient()[1],
                    material.getAmbient()[2]};
    if (Widgets::campoColor(tr(Texto::ColorAmbiente), amb, false)) {
        material.setAmbient(amb[0], amb[1], amb[2]);
        presetAplicado = -1;
        cambio = true;
    }

    float spec[3] = {material.getSpecular()[0], material.getSpecular()[1],
                     material.getSpecular()[2]};
    if (Widgets::campoColor(tr(Texto::ColorEspecular), spec, false)) {
        material.setSpecular(spec[0], spec[1], spec[2]);
        presetAplicado = -1;
        cambio = true;
    }

    float emiss[3] = {material.getEmission()[0], material.getEmission()[1],
                      material.getEmission()[2]};
    if (Widgets::campoColor(tr(Texto::ColorEmision), emiss, false)) {
        material.setEmission(emiss[0], emiss[1], emiss[2]);
        presetAplicado = -1;
        cambio = true;
    }

    float shin = material.getShininess();
    if (Widgets::campoFloat(tr(Texto::Brillo), &shin, 0.25f, 0.f, 128.f, "%.1f")) {
        material.setShininess(shin);
        presetAplicado = -1;
        cambio = true;
    }

    // Doble cara: sus caras traseras se dibujan aunque el proyecto tenga
    // prendido el descarte de caras traseras (hojas, telas, planos).
    bool dobleCara = material.esDobleCara();
    if (Widgets::casilla(tr(Texto::DobleCara), &dobleCara)) {
        material.setDobleCara(dobleCara);
        cambio = true;
    }

    float opacidad = material.getOpacidad();
    if (Widgets::campoDeslizador("Opacidad", &opacidad, 0.0f, 1.0f, "%.2f").cambio) {
        material.setOpacidad(opacidad);
        presetAplicado = -1;
        cambio = true;
    }

    int modoTransp = static_cast<int>(material.modoTransparencia());
    static const char* const kModosTransp[] = {"Opaco", "Recorte alfa", "Transparente"};
    if (Widgets::campoCombo("Transparencia", &modoTransp, kModosTransp, 3)) {
        material.setModoTransparencia(static_cast<std::uint8_t>(modoTransp));
        cambio = true;
    }
    if (material.modoTransparencia() == IMaterial::ModoTransparencia::RecorteAlfa) {
        float umbral = material.umbralRecorteAlfa();
        if (Widgets::campoDeslizador("Umbral recorte", &umbral, 0.01f, 0.99f, "%.2f").cambio) {
            material.setUmbralRecorteAlfa(umbral);
            cambio = true;
        }
    }

    // Texturas: un campo de imagen por slot (vacio = sin textura), en una
    // seccion plegable.
    auto campoTextura = [&](const char* label, const std::string& actual,
                            void (Material::*setter)(const std::string&)) {
        CampoArchivo campo;
        campo.etiqueta = label;
        campo.vacio = tr(Texto::NingunaImagen);
        std::string nueva;
        if (campoArchivo(entorno, campo, actual,
                         [](const std::string& r) { return SelectorArchivoCubemap::esImagenCubemap(r); },
                         nueva)) {
            (material.*setter)(nueva);
            cambio = true;
        }
    };
    if (Widgets::seccion(tr(Texto::Texturas), true)) {
        campoTextura(tr(Texto::Difusa), material.getDiffuseMapPath(), &Material::setDiffuseMapPath);
        campoTextura(tr(Texto::Especular), material.getSpecularMapPath(), &Material::setSpecularMapPath);
        campoTextura(tr(Texto::Normal), material.getNormalMapPath(), &Material::setNormalMapPath);
        campoTextura(tr(Texto::Emision), material.getEmissionMapPath(), &Material::setEmissionMapPath);
        Widgets::terminarSeccion();
    }

    if (Widgets::seccion("Shader personalizado", false)) {
        auto campoShader = [&](const char* label, const std::string& actual,
                               const char* ext,
                               void (Material::*setter)(const std::string&)) {
            CampoArchivo campo;
            campo.etiqueta = label;
            campo.vacio = "(Shader estandar)";
            std::string nueva;
            if (campoArchivo(entorno, campo, actual,
                             [ext](const std::string& r) {
                                 return SelectorArchivoProyecto::extension(r) == ext;
                             },
                             nueva)) {
                (material.*setter)(nueva);
                cambio = true;
            }
        };
        campoShader("Fragment (.frag)", material.getShaderFragmentPath(), ".frag",
                    &Material::setShaderFragmentPath);
        campoShader("Vertex (.vert)", material.getShaderVertexPath(), ".vert",
                    &Material::setShaderVertexPath);
        Widgets::terminarSeccion();
    }

    if (preview && preview->disponible()) {
        if (cambio) preview->invalidar(clave);
        if (preview->sucia(clave)) preview->renderizar(clave, material);
        const void* textura = preview->descriptorTextura(clave);
        if (textura) {
            // Vista previa centrada en la caja.
            const float lado = static_cast<float>(preview->lado());
            const float libre = ImGui::GetContentRegionAvail().x;
            if (libre > lado) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (libre - lado) * 0.5f);
            ImGui::Image(
                static_cast<ImTextureID>(
                    reinterpret_cast<std::intptr_t>(textura)),
                ImVec2(lado, lado),
                ImVec2(0.f, 1.f), ImVec2(1.f, 0.f));
        }
    }

    return cambio;
}
