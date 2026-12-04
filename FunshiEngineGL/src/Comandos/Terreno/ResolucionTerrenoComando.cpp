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
#include "ResolucionTerrenoComando.h"

#include <funshi_assets/TerrenoAsset.h>

#include "../../Objetos/Componentes/Terreno/Terreno.h"
#include "../../Objetos/GameObject.h"
#include "../../Scenes/Registro/SceneRegistry.h"

ResolucionTerrenoComando::ResolucionTerrenoComando(SceneRegistry* escena, int idObjeto,
                                                   Datos antes, Datos despues,
                                                   std::string descripcion)
    : escena_(escena),
      idObjeto_(idObjeto),
      antes_(std::move(antes)),
      despues_(std::move(despues)),
      descripcion_(std::move(descripcion)) {}

Terreno* ResolucionTerrenoComando::terreno() const {
    GameObject* objeto = escena_ ? escena_->getObjectByID(idObjeto_) : nullptr;
    return objeto ? objeto->getComponent<Terreno>() : nullptr;
}

void ResolucionTerrenoComando::ejecutar() {
    if (yaAplicado_) {
        yaAplicado_ = false;
        return;
    }
    Terreno* t = terreno();
    if (t && despues_) t->restaurarDatos(*despues_);
}

void ResolucionTerrenoComando::deshacer() {
    Terreno* t = terreno();
    if (t && antes_) t->restaurarDatos(*antes_);
}
