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
#ifndef LIMPIAR_ESCENA_COMANDO_H
#define LIMPIAR_ESCENA_COMANDO_H

#include "../IComando.h"
#include <memory>
#include <string>
#include <vector>

class EditorController;
class SceneRegistry;
class GameObject;

class LimpiarEscenaComando : public IComando {
private:
    EditorController* editorController;
    SceneRegistry* sceneRegistry;
    // Un subarbol por cada hijo directo de la raiz, en el orden en que
    // estaban, para devolverlos igual al deshacer.
    std::vector<std::vector<std::unique_ptr<GameObject>>> subarboles;
    // Cuantos de esos hijos iban antes del objeto que se queda (la camara):
    // al deshacer vuelve a su lugar entre ellos. -1 si no habia camara.
    int indiceConservado = -1;

public:
    LimpiarEscenaComando(EditorController* ec, SceneRegistry* sr);
    ~LimpiarEscenaComando() override = default;

    void ejecutar() override;
    void deshacer() override;
    std::string descripcion() const override;
};

#endif
