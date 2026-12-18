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
#include "FuentesEditor.h"

#include <fstream>
#include <iostream>
#include <vector>

#include <imgui.h>

#include "../../Herramientas/IconosGUI/RutasIconos.h"

namespace FuentesEditor {

namespace {
ImFont* fuenteNegrita = nullptr;
ImFont* fuenteMono = nullptr;
std::vector<unsigned char> bufferJapones;

void cargarBufferJapones(const std::string& ruta) {
    bufferJapones.clear();
    if (ruta.empty()) return;
    std::ifstream archivo(ruta, std::ios::binary | std::ios::ate);
    if (!archivo) return;
    const std::streamsize tam = archivo.tellg();
    if (tam <= 0) return;
    bufferJapones.resize(static_cast<std::size_t>(tam));
    archivo.seekg(0, std::ios::beg);
    if (!archivo.read(reinterpret_cast<char*>(bufferJapones.data()), tam)) {
        bufferJapones.clear();
    }
}

// Agrega el japones a la ultima fuente cargada reutilizando el buffer unico en
// RAM para no reabrir ni releer NotoSansJP-Regular.otf tres veces.
void fusionarJapones() {
    if (bufferJapones.empty()) return;
    ImFontConfig fusion;
    fusion.MergeMode = true;
    fusion.FontDataOwnedByAtlas = false;
    ImGui::GetIO().Fonts->AddFontFromMemoryTTF(
        bufferJapones.data(), static_cast<int>(bufferJapones.size()),
        kTamanoBase, &fusion);
}
}  // namespace

ImFont* negrita() {
    return fuenteNegrita ? fuenteNegrita : ImGui::GetFont();
}

ImFont* monoespaciada() {
    return fuenteMono ? fuenteMono : ImGui::GetFont();
}

bool cargar() {
    fuenteNegrita = nullptr;
    fuenteMono = nullptr;
    ImGuiIO& io = ImGui::GetIO();
    const std::string latina = RutasIconos::resolverRecurso("Fuentes", "NotoSans-Regular.ttf");
    const std::string japonesa = RutasIconos::resolverRecurso("Fuentes", "NotoSansJP-Regular.otf");
    cargarBufferJapones(japonesa);
    if (latina.empty()) {
        std::cerr << "[fuentes] no se encontro Fuentes/NotoSans-Regular.ttf: se usa la fuente "
                     "por defecto (solo latin)\n";
        io.Fonts->AddFontDefault();
        return false;
    }
    io.Fonts->AddFontFromFileTTF(latina.c_str(), kTamanoBase);
    fusionarJapones();
    if (bufferJapones.empty()) {
        std::cerr << "[fuentes] no se encontro Fuentes/NotoSansJP-Regular.otf: el japones no "
                     "se va a ver\n";
    }
    // La negrita va despues: la primera fuente del atlas es la de toda la
    // interfaz.
    const std::string negritaRuta = RutasIconos::resolverRecurso("Fuentes", "NotoSans-Bold.ttf");
    if (!negritaRuta.empty()) {
        fuenteNegrita = io.Fonts->AddFontFromFileTTF(negritaRuta.c_str(), kTamanoBase);
        fusionarJapones();
    } else {
        std::cerr << "[fuentes] no se encontro Fuentes/NotoSans-Bold.ttf: los titulos usan la "
                     "fuente regular\n";
    }
    const std::string monoRuta =
        RutasIconos::resolverRecurso("Fuentes", "NotoSansMono-Regular.ttf");
    if (!monoRuta.empty()) {
        fuenteMono = io.Fonts->AddFontFromFileTTF(monoRuta.c_str(), kTamanoBase);
        fusionarJapones();
    } else {
        std::cerr << "[fuentes] no se encontro Fuentes/NotoSansMono-Regular.ttf: la terminal "
                     "usara la fuente regular\n";
    }
    ImGui::GetStyle().FontSizeBase = kTamanoBase;
    return true;
}

}  // namespace FuentesEditor
