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
#include "SettingsEmisorParticulas.h"
#include "../../Tema/TemaEditor.h"
#include "../../Widgets/Widgets.h"
#include "../SelectorArchivoProyecto.h"
#include "../Skybox/SelectorArchivoCubemap.h"

#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/Efectos/EmisorParticulas.h"
#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>

#include "../../../Localizacion/Localizacion.h"

using Localizacion::Texto;
using Localizacion::tr;

namespace {

// Un perfil de efecto es un JSON (el mismo formato que lee cargarPerfilDesdeJson).
// La comparacion es normalizada a minusculas: la extension la pone el usuario.
bool esPerfilJson(const std::string& ruta) {
    std::string extension = std::filesystem::path(ruta).extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return extension == ".json";
}

} // namespace

SettingsEmisorParticulas::SettingsEmisorParticulas(GameObject* gameObject)
    : SettingsComponent(demangle(typeid(EmisorParticulas).name())),
      gameObject(gameObject) {}

void SettingsEmisorParticulas::showDataComponent() {
    EmisorParticulas* emisor = objetivo<EmisorParticulas>(gameObject);
    if (!emisor) return;

    bool activa = emisor->activa();
    if (Widgets::casilla(tr(Texto::Activo), &activa)) emisor->setActiva(activa);

    ParametrosEmisor& parametros = emisor->parametros();

    int cantidad = parametros.cantidadPorSegundo;
    if (Widgets::campoEntero(tr(Texto::ParticulasPorSegundo), &cantidad, 1.0f, 0, 500).cambio)
        parametros.cantidadPorSegundo = cantidad;

    // Minimo y maximo lado a lado; el maximo no baja del minimo.
    Widgets::campoRango(tr(Texto::Vida), &parametros.vidaMinima, &parametros.vidaMaxima, 0.05f, 0.0f,
                        60.0f, "%.2f s");
    Widgets::campoRango(tr(Texto::Velocidad), &parametros.velocidadMinima, &parametros.velocidadMaxima,
                        0.1f, 0.0f, 50.0f);
    Widgets::campoRango(tr(Texto::Tamano), &parametros.tamanoMinimo, &parametros.tamanoMaximo, 0.01f,
                        0.0f, 10.0f);

    Widgets::campoColor4(tr(Texto::Color), parametros.color);

    Widgets::campoVector3(tr(Texto::Direccion), parametros.direccion, 0.05f, -1.0f, 1.0f);
    Widgets::campoFloat(tr(Texto::Dispersion), &parametros.dispersion, 0.01f, 0.0f, 1.0f);
    Widgets::campoVector3(tr(Texto::Gravedad), parametros.gravedad, 0.05f, -20.0f, 20.0f);
    Widgets::campoFloat(tr(Texto::Rozamiento), &parametros.rozamiento, 0.01f, 0.0f, 5.0f);
    Widgets::campoFloat(tr(Texto::Rotacion), &parametros.rotacionInicial, 0.05f, -10.0f, 10.0f,
                        "%.2f rad");
    Widgets::campoFloat(tr(Texto::VelocidadDeRotacion), &parametros.velocidadRotacion, 0.05f, -20.0f,
                        20.0f, "%.2f rad/s");

    // Perfil de efecto: un JSON del proyecto. Manda sobre la vida, la
    // velocidad, la gravedad y el rozamiento, y agrega las curvas de tamano y
    // color. Se elige de la lista o arrastrando el archivo encima.
    ImGui::PushID("PerfilEfecto");
    CampoArchivo campoPerfil;
    campoPerfil.etiqueta = tr(Texto::PerfilDeEfecto);
    campoPerfil.vacio = tr(Texto::NingunPerfil);
    std::string nuevoPerfil;
    if (campoArchivo(&contexto_, campoPerfil, emisor->rutaPerfil(), esPerfilJson, nuevoPerfil))
        emisor->setRutaPerfil(nuevoPerfil);
    ImGui::PopID();
    if (!emisor->errorPerfil().empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, TemaEditor::color(TemaEditor::RolColor::Error));
        ImGui::TextWrapped("%s", emisor->errorPerfil().c_str());
        ImGui::PopStyleColor();
    } else if (emisor->perfil()) {
        Widgets::nota(tr(Texto::Perfil), emisor->perfil()->nombre.c_str());
    }

    // Textura de particula: sobreescribe la textura del perfil.
    ImGui::PushID("TexturaParticula");
    CampoArchivo campoTextura;
    campoTextura.etiqueta = tr(Texto::TexturaDeParticula);
    campoTextura.vacio = tr(Texto::NingunaImagen);
    std::string nuevaTextura;
    if (campoArchivo(&contexto_, campoTextura, emisor->texturaParticula(),
                     [](const std::string& r) { return SelectorArchivoCubemap::esImagenCubemap(r); },
                     nuevaTextura))
        emisor->setTexturaParticula(nuevaTextura);
    ImGui::PopID();
}
