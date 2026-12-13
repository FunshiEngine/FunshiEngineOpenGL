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
#include "SettingsSkybox.h"

#include "../../../Assets/Imagenes/StbImageLoader.h"
#include "../../../Objetos/Componentes/Render/Skybox.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Herramientas/IconosGUI/IconosGUI.h"

#include <cstring>
#include <filesystem>

#include <imgui.h>
#include "../../../Localizacion/Localizacion.h"
#include "../../../Scenes/Editor/EditorController.h"
#include "../../../Scenes/Registro/SceneRegistry.h"
#include "../../Widgets/Widgets.h"

using Localizacion::Texto;

SettingsSkybox::SettingsSkybox(GameObject* gameObject, EditorController* editor)
    : SettingsComponent(demangle(typeid(Skybox).name())), gameObject(gameObject),
      editor_(editor) {}

void SettingsSkybox::sondearDimensiones(
    const std::string rutas[SelectorArchivoCubemap::kCaras]) {
    for (int i = 0; i < SelectorArchivoCubemap::kCaras; ++i) {
        if (rutas[i] == rutasMedidas_[i]) continue;
        // Una cara que pasa a estar sin ruta debe quedarse sin dimensiones: si
        // se conservaran las de la ruta anterior, al reasignarla se compararia
        // contra la imagen de antes.
        if (rutas[i].empty()) {
            dims_[i] = SelectorArchivoCubemap::Dimensiones{};
        } else {
            SelectorArchivoCubemap::Dimensiones d;
            if (!StbImageLoader::dimensiones(rutas[i], d.ancho, d.alto)) {
                d = SelectorArchivoCubemap::Dimensiones{};
            }
            dims_[i] = d;
        }
        rutasMedidas_[i] = rutas[i];
    }
}

void SettingsSkybox::showDataComponent() {
    Skybox* skybox = objetivo<Skybox>(gameObject);
    if (!skybox) return;

    bool visible = skybox->getVisible();
    if (Widgets::casilla(Localizacion::tr(Texto::Visible), &visible)) skybox->setVisible(visible);

    // Seis caras en el orden que espera la pasada del cubemap (+X, -X, +Y,
    // -Y, +Z, -Z). El par getter/setter se pasa por puntero a miembro para no
    // repetir el switch seis veces por lectura y otras seis por escritura.
    using Getter = const std::string& (Skybox::*)() const;
    using Setter = void (Skybox::*)(const std::string&);
    struct Cara {
        Texto texto; // nombre visible de la cara (traducible)
        Getter getter;
        Setter setter;
    };
    const Cara caras[SelectorArchivoCubemap::kCaras] = {
        {Texto::CaraMasX, &Skybox::getCaraMasX, &Skybox::setCaraMasX},
        {Texto::CaraMenosX, &Skybox::getCaraMenosX, &Skybox::setCaraMenosX},
        {Texto::CaraMasY, &Skybox::getCaraMasY, &Skybox::setCaraMasY},
        {Texto::CaraMenosY, &Skybox::getCaraMenosY, &Skybox::setCaraMenosY},
        {Texto::CaraMasZ, &Skybox::getCaraMasZ, &Skybox::setCaraMasZ},
        {Texto::CaraMenosZ, &Skybox::getCaraMenosZ, &Skybox::setCaraMenosZ},
    };

    // Ruta actual de cada cara, releida antes de los campos para tener a mano el
    // valor de partida del InputText y el destino de cada boton.
    std::string rutas[SelectorArchivoCubemap::kCaras];
    for (int i = 0; i < SelectorArchivoCubemap::kCaras; ++i) {
        rutas[i] = (skybox->*caras[i].getter)();
    }

    // Cada cara es un campo de imagen: nombre del archivo con su icono, se le
    // suelta una imagen del explorador y el boton redondo abre el selector.
    for (int i = 0; i < SelectorArchivoCubemap::kCaras; ++i) {
        ImGui::PushID(i);
        const std::filesystem::path ruta(rutas[i]);
        const std::string nombre = ruta.filename().string();
        Widgets::CampoObjeto campo;
        campo.nombre = nombre.c_str();
        campo.nombreVacio = Localizacion::tr(Texto::NingunaImagen);
        campo.detalle = rutas[i].c_str();
        if (contexto_.iconos && !rutas[i].empty())
            campo.icono = contexto_.iconos->getIconoPorExtension(ruta.extension().string());
        const Widgets::AccionCampoObjeto accion =
            Widgets::campoObjeto(Localizacion::tr(caras[i].texto), campo);
        // Arrastrar y soltar desde el explorador, igual que la malla y el
        // script: el payload lleva la ruta ya absoluta. Esta version de ImGui
        // no admite predicado en AcceptDragDropPayload (devuelve el payload
        // directo), asi que el formato se filtra despues: lo que no sea una
        // imagen decodificable se ignora en vez de dejar una cara rota.
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload =
                    ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
                const std::string soltada =
                    static_cast<const char*>(payload->Data);
                if (SelectorArchivoCubemap::esImagenCubemap(soltada)) {
                    (skybox->*caras[i].setter)(soltada);
                }
            }
            ImGui::EndDragDropTarget();
        }
        if (accion.elegir) selector_.solicitar(rutas[i], i);
        ImGui::PopID();
    }

    Widgets::nota("%s", Localizacion::tr(Texto::FormatosPNGJPGTGABMP));

    // Avisos de las dos condiciones que hacen que el motor caiga al degradado:
    // una cara sin asignar, o una cara que no mide lo mismo que la +X.
    const int sinAsignar = SelectorArchivoCubemap::carasSinAsignar(rutas);
    if (sinAsignar > 0) {
        Widgets::nota(Localizacion::tr(Texto::FaltanDe6CarasHasta), sinAsignar);
    } else {
        sondearDimensiones(rutas);
        const int distinta = SelectorArchivoCubemap::caraConDimensionDistinta(
            dims_);
        if (distinta >= 0) {
            Widgets::nota(
                Localizacion::tr(Texto::MideXYLaX),
                Localizacion::tr(caras[distinta].texto), dims_[distinta].ancho,
                dims_[distinta].alto, dims_[0].ancho, dims_[0].alto);
        }
    }

    // El modal se dibuja una vez, despues de los campos (los popups se anidan
    // al ultimo widget activo) y su resultado se aplica en el frame de
    // confirmacion.
    const SelectorArchivoCubemap::Resultado resultado = selector_.dibujar();
    if (resultado.confirmado) {
        // La cara destino la fijo el boton ... que abrio el modal.
        (skybox->*caras[selector_.caraDestino()].setter)(resultado.ruta);
    }

    // La niebla es de la escena, no del cielo.
    ImGui::Separator();
    ImGui::TextDisabled("%s", Localizacion::tr(Texto::NieblaEnLaEscena));
    if (editor_ && editor_->getScene()) {
        if (ImGui::Button(Localizacion::etiqueta(Texto::VerPropiedadesEscena).c_str())) {
            if (GameObject* raiz = editor_->getScene()->getRoot())
                editor_->selectObject(raiz);
        }
    }
}