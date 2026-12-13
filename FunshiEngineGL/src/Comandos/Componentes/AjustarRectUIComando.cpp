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
#include "AjustarRectUIComando.h"

#include "Objetos/Componentes/Interfaz/CanvasUI.h"
#include "Objetos/GameObject.h"
#include "Scenes/Registro/SceneRegistry.h"

AjustarRectUIComando::AjustarRectUIComando(
    SceneRegistry* registro, int idObjeto,
    const funshi::escena::RectTransformUI& antes,
    const funshi::escena::RectTransformUI& despues)
    : registro_(registro), idObjeto_(idObjeto), antes_(antes), despues_(despues) {}

void AjustarRectUIComando::ejecutar() { poner(despues_); }

void AjustarRectUIComando::deshacer() { poner(antes_); }

void AjustarRectUIComando::poner(const funshi::escena::RectTransformUI& valor) {
    if (!registro_ || idObjeto_ < 0) return;
    GameObject* objeto = registro_->getObjectByID(idObjeto_);
    if (!objeto) return;
    if (auto* rect = objeto->getComponent<RectTransformUI>()) rect->fijarDatos(valor);
}

std::string AjustarRectUIComando::descripcion() const {
    return "Ajustar el rectangulo de interfaz del objeto " + std::to_string(idObjeto_);
}
