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
#include "CanvasUI.h"

#include "../../GameObject.h"
#include "../../../Configuracion/EditorConfig.h"

#include <algorithm>
#include <fstream>

namespace {

constexpr std::uint32_t kMagicGrupoUI = 0x31475546u;       // "FUG1"
constexpr std::uint32_t kMagicDeslizadorUI = 0x31445546u;  // "FUD1"
constexpr std::uint32_t kMagicCasillaUI = 0x31435546u;     // "FUC1"
constexpr std::uint32_t kMagicDesplegableUI = 0x314C5546u; // "FUL1"
constexpr std::uint32_t kVersionControlUI = 1u;

void escribirStr(std::ofstream* f, const std::string& s) {
    const std::uint32_t len = static_cast<std::uint32_t>(s.size());
    f->write(reinterpret_cast<const char*>(&len), sizeof(len));
    if (len > 0) f->write(s.data(), static_cast<std::streamsize>(len));
}

bool leerStr(std::ifstream* f, std::string& out, std::uint32_t limite = 65536u) {
    std::uint32_t len = 0u;
    f->read(reinterpret_cast<char*>(&len), sizeof(len));
    if (!*f || len > limite) return false;
    out.assign(len, '\0');
    if (len > 0) f->read(out.data(), static_cast<std::streamsize>(len));
    return static_cast<bool>(*f);
}

}  // namespace

void GrupoUI::serializeComponent(std::ofstream* file) {
    if (!file || !file->is_open()) return;
    file->write(reinterpret_cast<const char*>(&kMagicGrupoUI), sizeof(kMagicGrupoUI));
    file->write(reinterpret_cast<const char*>(&kVersionControlUI), sizeof(kVersionControlUI));
    file->write(reinterpret_cast<const char*>(&datos_.alfa), sizeof(datos_.alfa));
    const std::uint8_t inter = datos_.interactivo ? 1u : 0u;
    const std::uint8_t bloq = datos_.bloqueaRaton ? 1u : 0u;
    file->write(reinterpret_cast<const char*>(&inter), sizeof(inter));
    file->write(reinterpret_cast<const char*>(&bloq), sizeof(bloq));
}

void GrupoUI::deserializeComponent(std::ifstream* file) {
    datos_ = DatosGrupoUI{};
    if (!file || !file->is_open()) return;
    std::uint32_t magic = 0u, version = 0u;
    file->read(reinterpret_cast<char*>(&magic), sizeof(magic));
    file->read(reinterpret_cast<char*>(&version), sizeof(version));
    if (!*file || magic != kMagicGrupoUI || version < 1u) return;
    file->read(reinterpret_cast<char*>(&datos_.alfa), sizeof(datos_.alfa));
    std::uint8_t inter = 1u, bloq = 0u;
    file->read(reinterpret_cast<char*>(&inter), sizeof(inter));
    file->read(reinterpret_cast<char*>(&bloq), sizeof(bloq));
    if (*file) {
        datos_.alfa = std::clamp(datos_.alfa, 0.0f, 1.0f);
        datos_.interactivo = inter != 0u;
        datos_.bloqueaRaton = bloq != 0u;
    }
}

void DeslizadorUI::serializeComponent(std::ofstream* file) {
    if (!file || !file->is_open()) return;
    file->write(reinterpret_cast<const char*>(&kMagicDeslizadorUI), sizeof(kMagicDeslizadorUI));
    file->write(reinterpret_cast<const char*>(&kVersionControlUI), sizeof(kVersionControlUI));
    file->write(reinterpret_cast<const char*>(&datos_.valorMin), sizeof(datos_.valorMin));
    file->write(reinterpret_cast<const char*>(&datos_.valorMax), sizeof(datos_.valorMax));
    file->write(reinterpret_cast<const char*>(&datos_.valor), sizeof(datos_.valor));
    file->write(reinterpret_cast<const char*>(&datos_.paso), sizeof(datos_.paso));
    const std::uint8_t inter = datos_.interactivo ? 1u : 0u;
    file->write(reinterpret_cast<const char*>(&inter), sizeof(inter));
    file->write(reinterpret_cast<const char*>(datos_.colorFondo), sizeof(datos_.colorFondo));
    file->write(reinterpret_cast<const char*>(datos_.colorRelleno), sizeof(datos_.colorRelleno));
    file->write(reinterpret_cast<const char*>(datos_.colorPerilla), sizeof(datos_.colorPerilla));
}

void DeslizadorUI::deserializeComponent(std::ifstream* file) {
    datos_ = DatosDeslizadorUI{};
    if (!file || !file->is_open()) return;
    std::uint32_t magic = 0u, version = 0u;
    file->read(reinterpret_cast<char*>(&magic), sizeof(magic));
    file->read(reinterpret_cast<char*>(&version), sizeof(version));
    if (!*file || magic != kMagicDeslizadorUI || version < 1u) return;
    file->read(reinterpret_cast<char*>(&datos_.valorMin), sizeof(datos_.valorMin));
    file->read(reinterpret_cast<char*>(&datos_.valorMax), sizeof(datos_.valorMax));
    file->read(reinterpret_cast<char*>(&datos_.valor), sizeof(datos_.valor));
    file->read(reinterpret_cast<char*>(&datos_.paso), sizeof(datos_.paso));
    std::uint8_t inter = 1u;
    file->read(reinterpret_cast<char*>(&inter), sizeof(inter));
    datos_.interactivo = inter != 0u;
    file->read(reinterpret_cast<char*>(datos_.colorFondo), sizeof(datos_.colorFondo));
    file->read(reinterpret_cast<char*>(datos_.colorRelleno), sizeof(datos_.colorRelleno));
    file->read(reinterpret_cast<char*>(datos_.colorPerilla), sizeof(datos_.colorPerilla));
}

void CasillaUI::serializeComponent(std::ofstream* file) {
    if (!file || !file->is_open()) return;
    file->write(reinterpret_cast<const char*>(&kMagicCasillaUI), sizeof(kMagicCasillaUI));
    file->write(reinterpret_cast<const char*>(&kVersionControlUI), sizeof(kVersionControlUI));
    const std::uint8_t marc = datos_.marcada ? 1u : 0u;
    const std::uint8_t inter = datos_.interactivo ? 1u : 0u;
    file->write(reinterpret_cast<const char*>(&marc), sizeof(marc));
    file->write(reinterpret_cast<const char*>(&inter), sizeof(inter));
    escribirStr(file, datos_.texto);
    file->write(reinterpret_cast<const char*>(&datos_.tamanoFuente), sizeof(datos_.tamanoFuente));
    file->write(reinterpret_cast<const char*>(datos_.colorFondo), sizeof(datos_.colorFondo));
    file->write(reinterpret_cast<const char*>(datos_.colorMarca), sizeof(datos_.colorMarca));
    file->write(reinterpret_cast<const char*>(datos_.colorTexto), sizeof(datos_.colorTexto));
}

void CasillaUI::deserializeComponent(std::ifstream* file) {
    datos_ = DatosCasillaUI{};
    if (!file || !file->is_open()) return;
    std::uint32_t magic = 0u, version = 0u;
    file->read(reinterpret_cast<char*>(&magic), sizeof(magic));
    file->read(reinterpret_cast<char*>(&version), sizeof(version));
    if (!*file || magic != kMagicCasillaUI || version < 1u) return;
    std::uint8_t marc = 0u, inter = 1u;
    file->read(reinterpret_cast<char*>(&marc), sizeof(marc));
    file->read(reinterpret_cast<char*>(&inter), sizeof(inter));
    datos_.marcada = marc != 0u;
    datos_.interactivo = inter != 0u;
    if (!leerStr(file, datos_.texto)) return;
    file->read(reinterpret_cast<char*>(&datos_.tamanoFuente), sizeof(datos_.tamanoFuente));
    file->read(reinterpret_cast<char*>(datos_.colorFondo), sizeof(datos_.colorFondo));
    file->read(reinterpret_cast<char*>(datos_.colorMarca), sizeof(datos_.colorMarca));
    file->read(reinterpret_cast<char*>(datos_.colorTexto), sizeof(datos_.colorTexto));
}

void DesplegableUI::serializeComponent(std::ofstream* file) {
    if (!file || !file->is_open()) return;
    file->write(reinterpret_cast<const char*>(&kMagicDesplegableUI), sizeof(kMagicDesplegableUI));
    file->write(reinterpret_cast<const char*>(&kVersionControlUI), sizeof(kVersionControlUI));
    const std::uint32_t n = static_cast<std::uint32_t>(datos_.opciones.size());
    file->write(reinterpret_cast<const char*>(&n), sizeof(n));
    for (const std::string& op : datos_.opciones) escribirStr(file, op);
    const std::int32_t sel = datos_.indiceSeleccionado;
    file->write(reinterpret_cast<const char*>(&sel), sizeof(sel));
    const std::uint8_t inter = datos_.interactivo ? 1u : 0u;
    file->write(reinterpret_cast<const char*>(&inter), sizeof(inter));
    file->write(reinterpret_cast<const char*>(&datos_.tamanoFuente), sizeof(datos_.tamanoFuente));
    file->write(reinterpret_cast<const char*>(datos_.colorFondo), sizeof(datos_.colorFondo));
    file->write(reinterpret_cast<const char*>(datos_.colorLista), sizeof(datos_.colorLista));
    file->write(reinterpret_cast<const char*>(datos_.colorResalte), sizeof(datos_.colorResalte));
    file->write(reinterpret_cast<const char*>(datos_.colorTexto), sizeof(datos_.colorTexto));
}

void DesplegableUI::deserializeComponent(std::ifstream* file) {
    datos_ = DatosDesplegableUI{};
    if (!file || !file->is_open()) return;
    std::uint32_t magic = 0u, version = 0u;
    file->read(reinterpret_cast<char*>(&magic), sizeof(magic));
    file->read(reinterpret_cast<char*>(&version), sizeof(version));
    if (!*file || magic != kMagicDesplegableUI || version < 1u) return;
    std::uint32_t n = 0u;
    file->read(reinterpret_cast<char*>(&n), sizeof(n));
    if (!*file || n > 1024u) return;
    datos_.opciones.clear();
    datos_.opciones.reserve(n);
    for (std::uint32_t i = 0; i < n; ++i) {
        std::string op;
        if (!leerStr(file, op)) return;
        datos_.opciones.push_back(std::move(op));
    }
    std::int32_t sel = 0;
    file->read(reinterpret_cast<char*>(&sel), sizeof(sel));
    datos_.indiceSeleccionado = sel;
    std::uint8_t inter = 1u;
    file->read(reinterpret_cast<char*>(&inter), sizeof(inter));
    datos_.interactivo = inter != 0u;
    file->read(reinterpret_cast<char*>(&datos_.tamanoFuente), sizeof(datos_.tamanoFuente));
    file->read(reinterpret_cast<char*>(datos_.colorFondo), sizeof(datos_.colorFondo));
    file->read(reinterpret_cast<char*>(datos_.colorLista), sizeof(datos_.colorLista));
    file->read(reinterpret_cast<char*>(datos_.colorResalte), sizeof(datos_.colorResalte));
    file->read(reinterpret_cast<char*>(datos_.colorTexto), sizeof(datos_.colorTexto));
}

void rutasParaGuardar(funshi::escena::ImagenUI& datos) {
    datos.rutaTextura = EditorConfig::relativizarRuta(datos.rutaTextura);
}

void rutasAlCargar(funshi::escena::ImagenUI& datos) {
    if (!datos.rutaTextura.empty())
        datos.rutaTextura = EditorConfig::absolutizarRuta(datos.rutaTextura);
}

GameObject* canvasQueContiene(GameObject& objeto) {
    for (Entity* e = &objeto; e; e = e->getParentEntity()) {
        auto* go = dynamic_cast<GameObject*>(e);
        if (go && go->getComponent<Canvas>()) return go;
    }
    return nullptr;
}
