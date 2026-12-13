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
#ifndef PROPIEDADES_ESCENA_RAIZ_H
#define PROPIEDADES_ESCENA_RAIZ_H

class GameObject;
class PropiedadesEscena;
class SceneRegistry;

// Acceso a las propiedades de la escena, que viven en la raiz ("Scene").
namespace PropiedadesEscenaRaiz {

// Las propiedades de la raiz, o nullptr si no hay raiz o no las tiene.
PropiedadesEscena* de(SceneRegistry* escena);
PropiedadesEscena* de(GameObject* raiz);

// Garantiza que la raiz tenga sus propiedades. Una escena guardada antes de
// que existieran no las trae: se crean con los valores que regian entonces,
// con la niebla del primer Skybox visible. Devuelve las propiedades, o
// nullptr si no hay raiz.
PropiedadesEscena* garantizar(SceneRegistry& escena);

} // namespace PropiedadesEscenaRaiz

#endif
