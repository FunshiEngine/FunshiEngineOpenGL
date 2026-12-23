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
#include "SettingsEfectoPantalla.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <typeinfo>

#include <imgui.h>

#include "../CambioPanel.h"
#include "../SelectorArchivoProyecto.h"
#include "../../../Herramientas/TypeUtils.h"
#include "../../../Localizacion/Localizacion.h"
#include "../../../Objetos/Componentes/Efectos/EfectoPantalla.h"
#include "../../../Objetos/Componentes/Escena/CameraComponent.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Rendering/Efectos/EfectosPantalla.h"
#include "../../../Scenes/Editor/EditorController.h"
#include "../../../Scenes/Registro/SceneRegistry.h"
#include "../../Tema/TemaEditor.h"
#include "../../Widgets/Widgets.h"

using Localizacion::Texto;
using Localizacion::tr;
using funshi::escena::ParametroEfecto;
namespace fs = std::filesystem;

namespace {

bool esImagen(const std::string& ruta) {
    std::string ext = SelectorArchivoProyecto::extension(ruta);
    return ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp" || ext == ".tga";
}

}  // namespace

SettingsEfectoPantalla::SettingsEfectoPantalla(GameObject* objeto, EditorController* editor)
    : SettingsComponent(demangle(typeid(EfectoPantalla).name())), objeto_(objeto) {
    editor_ = editor;
}

Component* SettingsEfectoPantalla::getComponent() { return objetivo<EfectoPantalla>(objeto_); }

void SettingsEfectoPantalla::releerUniforms(const std::string& ruta) {
    std::error_code ec;
    const auto fecha = fs::last_write_time(ruta, ec);
    if (ruta == rutaLeida_ && !ec && fecha == fechaLeida_) return;
    rutaLeida_ = ruta;
    fechaLeida_ = ec ? fs::file_time_type{} : fecha;
    uniforms_.clear();
    leido_ = false;
    if (ruta.empty() || ec) return;
    std::ifstream entrada(ruta, std::ios::binary);
    if (!entrada) return;
    std::stringstream contenido;
    contenido << entrada.rdbuf();
    uniforms_ = Rendering::reflejarUniforms(contenido.str());
    leido_ = true;
}

void SettingsEfectoPantalla::registrarCambio(EfectoPantalla& efecto) {
    const funshi::escena::EfectoPantalla despues = efecto.datos();
    auto localizar = CambioPanel::localizador(
        editor_, objeto_, &efecto,
        [](GameObject* o) -> Component* { return o ? o->getComponent<EfectoPantalla>() : nullptr; });
    const funshi::escena::EfectoPantalla antes = antes_;
    CambioPanel::ejecutar(
        editor_, "Efecto de pantalla",
        [localizar, despues] {
            if (auto* e = dynamic_cast<EfectoPantalla*>(localizar())) e->fijarDatos(despues);
        },
        [localizar, antes] {
            if (auto* e = dynamic_cast<EfectoPantalla*>(localizar())) e->fijarDatos(antes);
        });
}

bool SettingsEfectoPantalla::editarCamara(funshi::escena::EfectoPantalla& d) {
    std::vector<std::string> camaras;
    SceneRegistry* escena = editor_ ? editor_->getScene() : nullptr;
    if (ListaDE<GameObject*>* objetos = escena ? escena->getGameObjects() : nullptr;
        objetos && !objetos->isEmpty()) {
        Position<GameObject*>* pos = objetos->first();
        while (pos) {
            GameObject* o = pos->getElement();
            if (o && o->getComponent<CameraComponent>()) camaras.emplace_back(o->inputName);
            pos = (pos != objetos->last()) ? objetos->next(pos) : nullptr;
        }
    }
    bool cambio = false;
    Widgets::etiqueta(tr(Texto::CanvasCamaraObjeto));
    ImGui::SetNextItemWidth(Widgets::anchoValor());
    const char* actual = d.camara.empty() ? tr(Texto::CanvasCamaraActiva) : d.camara.c_str();
    if (ImGui::BeginCombo("##camaraEfecto", actual)) {
        if (ImGui::Selectable(tr(Texto::CanvasCamaraActiva), d.camara.empty()) && !d.camara.empty()) {
            d.camara.clear();
            cambio = true;
        }
        for (const std::string& nombre : camaras) {
            if (ImGui::Selectable(nombre.c_str(), nombre == d.camara) && nombre != d.camara) {
                d.camara = nombre;
                cambio = true;
            }
        }
        ImGui::EndCombo();
    }
    if (!d.camara.empty() && escena &&
        std::find(camaras.begin(), camaras.end(), d.camara) == camaras.end())
        TemaEditor::texto(TemaEditor::RolColor::Aviso, "%s", tr(Texto::EfectoCamaraNoEncontrada));
    return cambio;
}

bool SettingsEfectoPantalla::editarParametros(funshi::escena::EfectoPantalla& d) {
    bool cambio = false;
    if (!d.shader.empty()) {
        releerUniforms(d.shader);
        // Lo que declara el fragment manda: se agregan y quitan parametros
        // al editar el shader, conservando los valores que siguen.
        if (leido_) cambio |= Rendering::sincronizarParametros(uniforms_, d.parametros);
        else TemaEditor::texto(TemaEditor::RolColor::Error, "%s", tr(Texto::EfectoNoSeLee));
    }
    if (!Widgets::seccion(tr(Texto::EfectoParametros), true)) return cambio;
    if (d.parametros.empty()) {
        ImGui::TextDisabled("%s", tr(Texto::EfectoSinParametros));
        Widgets::terminarSeccion();
        return cambio;
    }
    for (std::size_t i = 0; i < d.parametros.size(); ++i) {
        ParametroEfecto& p = d.parametros[i];
        ImGui::PushID(static_cast<int>(i));
        const char* n = p.nombre.c_str();
        switch (p.tipo) {
        case ParametroEfecto::Flotante:
            cambio |= Widgets::campoFloat(n, &p.valor[0], 0.01f).cambio;
            break;
        case ParametroEfecto::Vec2: cambio |= Widgets::campoVector(n, p.valor, 2, 0.01f).cambio; break;
        case ParametroEfecto::Vec3: cambio |= Widgets::campoVector(n, p.valor, 3, 0.01f).cambio; break;
        case ParametroEfecto::Vec4: cambio |= Widgets::campoVector(n, p.valor, 4, 0.01f).cambio; break;
        case ParametroEfecto::ColorRGBA: cambio |= Widgets::campoColor4(n, p.valor).cambio; break;
        case ParametroEfecto::Textura: {
            CampoArchivo campo;
            campo.etiqueta = n;
            campo.vacio = tr(Texto::NingunaImagen);
            std::string nueva;
            if (campoArchivo(&contexto_, campo, p.ruta, esImagen, nueva)) {
                p.ruta = nueva;
                cambio = true;
            }
            break;
        }
        default: break;
        }
        ImGui::PopID();
    }
    Widgets::terminarSeccion();
    return cambio;
}

void SettingsEfectoPantalla::showDataComponent() {
    EfectoPantalla* efecto = objetivo<EfectoPantalla>(objeto_);
    if (!efecto) return;

    // El cambio pendiente se registra cuando ya no queda ningun control
    // activo: un arrastre o una sesion en el selector de color es un solo
    // paso de deshacer.
    if (pendiente_ && !ImGui::IsAnyItemActive()) {
        pendiente_ = false;
        registrarCambio(*efecto);
    }

    const funshi::escena::EfectoPantalla previo = efecto->datos();
    funshi::escena::EfectoPantalla& d = efecto->datos();
    bool cambio = false;

    ImGui::PushID("shaderEfecto");
    CampoArchivo campoShader;
    campoShader.etiqueta = tr(Texto::EfectoShader);
    campoShader.vacio = tr(Texto::EfectoNingunShader);
    std::string nuevo;
    if (campoArchivo(&contexto_, campoShader, d.shader,
                     [](const std::string& r) { return Rendering::EfectosPantalla::esArchivo(r); },
                     nuevo)) {
        d.shader = nuevo;
        cambio = true;
    }
    ImGui::PopID();

    const char* modos[] = {tr(Texto::CanvasModoCamara), tr(Texto::EfectoModoZona)};
    int modo = d.modo == funshi::escena::EfectoPantalla::Zona ? 1 : 0;
    if (Widgets::campoCombo(tr(Texto::EfectoModo), &modo, modos, 2)) {
        d.modo = static_cast<std::uint8_t>(modo);
        cambio = true;
    }
    if (d.modo == funshi::escena::EfectoPantalla::Zona) {
        const char* formas[] = {tr(Texto::EfectoFormaCaja), tr(Texto::EfectoFormaEsfera)};
        int forma = d.forma == funshi::escena::EfectoPantalla::Esfera ? 1 : 0;
        if (Widgets::campoCombo(tr(Texto::EfectoForma), &forma, formas, 2)) {
            d.forma = static_cast<std::uint8_t>(forma);
            cambio = true;
        }
        if (d.forma == funshi::escena::EfectoPantalla::Esfera) {
            cambio |= Widgets::campoFloat(tr(Texto::Tamano), &d.tamano[0], 0.1f, 0.0f, 100000.0f).cambio;
        } else {
            cambio |= Widgets::campoVector3(tr(Texto::Tamano), d.tamano, 0.1f, 0.0f, 100000.0f).cambio;
        }
        cambio |= Widgets::campoFloat(tr(Texto::EfectoMezcla), &d.distanciaMezcla, 0.1f, 0.0f,
                                      100000.0f).cambio;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tr(Texto::EfectoAyudaZona));
    } else {
        cambio |= editarCamara(d);
    }

    cambio |= Widgets::campoDeslizador(tr(Texto::EfectoIntensidad), &d.intensidad, 0.0f, 1.0f).cambio;
    cambio |= Widgets::campoEntero(tr(Texto::EfectoOrden), &d.orden, 0.1f, -1000, 1000).cambio;
    cambio |= Widgets::campoEntero(tr(Texto::EfectoPrioridad), &d.prioridad, 0.1f, -1000, 1000).cambio;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tr(Texto::EfectoAyudaPrioridad));
    cambio |= Widgets::campoFloat(tr(Texto::EfectoFundidoEntrada), &d.fundidoEntrada, 0.05f, 0.0f,
                                  60.0f).cambio;
    cambio |= Widgets::campoFloat(tr(Texto::EfectoFundidoSalida), &d.fundidoSalida, 0.05f, 0.0f,
                                  60.0f).cambio;
    cambio |= Widgets::casilla(tr(Texto::EfectoPrevisualizar), &d.previsualizarEnEditor);

    cambio |= editarParametros(d);

    if (cambio) {
        Widgets::notificarEdicion();
        if (!pendiente_) {
            antes_ = previo;
            pendiente_ = true;
        }
    }
}
