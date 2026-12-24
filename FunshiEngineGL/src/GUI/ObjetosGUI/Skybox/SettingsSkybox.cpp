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

#include <string>

#include <imgui.h>

#include "../../../Assets/Imagenes/StbImageLoader.h"
#include "../../../Localizacion/Localizacion.h"
#include "../../../Objetos/Componentes/Render/Skybox.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Scenes/Editor/EditorController.h"
#include "../../../Scenes/Registro/SceneRegistry.h"
#include "../../Widgets/Widgets.h"
#include "../SelectorArchivoProyecto.h"

using Localizacion::Texto;
using Localizacion::tr;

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
    if (Widgets::casilla(tr(Texto::Visible), &visible)) skybox->setVisible(visible);

    // Seis caras en el orden que espera la pasada del cubemap (+X, -X, +Y,
    // -Y, +Z, -Z).
    using Getter = const std::string& (Skybox::*)() const;
    using Setter = void (Skybox::*)(const std::string&);
    struct Cara {
        Texto texto;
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

    std::string rutas[SelectorArchivoCubemap::kCaras];
    for (int i = 0; i < SelectorArchivoCubemap::kCaras; ++i) {
        rutas[i] = (skybox->*caras[i].getter)();
    }

    // Cada cara usa el selector estandar del Inspector (campoArchivo): arrastre
    // desde Contenido o desplegable con buscador del proyecto.
    for (int i = 0; i < SelectorArchivoCubemap::kCaras; ++i) {
        ImGui::PushID(i);
        CampoArchivo campo;
        campo.etiqueta = tr(caras[i].texto);
        campo.vacio = tr(Texto::NingunaImagen);
        std::string nueva;
        if (campoArchivo(&contexto_, campo, rutas[i],
                         [](const std::string& r) {
                             return SelectorArchivoCubemap::esImagenCubemap(r);
                         },
                         nueva)) {
            (skybox->*caras[i].setter)(nueva);
            rutas[i] = nueva;
            Widgets::notificarEdicion();
        }
        ImGui::PopID();
    }

    Widgets::nota("%s", tr(Texto::FormatosPNGJPGTGABMP));

    // Avisos de las dos condiciones que hacen que el motor caiga al degradado:
    // una cara sin asignar, o una cara que no mide lo mismo que la +X.
    const int sinAsignar = SelectorArchivoCubemap::carasSinAsignar(rutas);
    if (sinAsignar > 0) {
        Widgets::nota(tr(Texto::FaltanDe6CarasHasta), sinAsignar);
    } else {
        sondearDimensiones(rutas);
        const int distinta = SelectorArchivoCubemap::caraConDimensionDistinta(dims_);
        if (distinta >= 0) {
            Widgets::nota(tr(Texto::MideXYLaX), tr(caras[distinta].texto),
                          dims_[distinta].ancho, dims_[distinta].alto,
                          dims_[0].ancho, dims_[0].alto);
        }
    }

    // La niebla es de la escena, no del cielo.
    Widgets::nota("%s", tr(Texto::NieblaEnLaEscena));
    if (editor_ && editor_->getScene()) {
        if (Widgets::botonAncho(tr(Texto::VerPropiedadesEscena))) {
            if (GameObject* raiz = editor_->getScene()->getRoot())
                editor_->selectObject(raiz);
        }
    }
}
