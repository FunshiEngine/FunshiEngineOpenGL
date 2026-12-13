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
#include "AjustarPropiedadesEscenaComando.h"

#include "../../Localizacion/Localizacion.h"
#include "../../Objetos/Componentes/Escena/PropiedadesEscena.h"
#include "../../Scenes/Editor/EditorController.h"
#include "../../Scenes/Registro/PropiedadesEscenaRaiz.h"

AjustarPropiedadesEscenaComando::AjustarPropiedadesEscenaComando(
    EditorController* editor, const funshi::escena::PropiedadesEscena& antes,
    const funshi::escena::PropiedadesEscena& despues)
    : editor_(editor), antes_(antes), despues_(despues) {}

void AjustarPropiedadesEscenaComando::aplicar(
    const funshi::escena::PropiedadesEscena& datos) {
    if (!editor_) return;
    if (PropiedadesEscena* props = PropiedadesEscenaRaiz::de(editor_->getScene())) {
        props->fijarDatos(datos);
    }
}

void AjustarPropiedadesEscenaComando::ejecutar() { aplicar(despues_); }

void AjustarPropiedadesEscenaComando::deshacer() { aplicar(antes_); }

std::string AjustarPropiedadesEscenaComando::descripcion() const {
    return Localizacion::tr(Localizacion::Texto::CompPropiedadesEscena);
}
