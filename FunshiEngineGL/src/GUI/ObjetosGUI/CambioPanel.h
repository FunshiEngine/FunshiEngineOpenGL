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
#ifndef CAMBIOPANEL_H
#define CAMBIOPANEL_H

#include <functional>
#include <string>

class Component;
class EditorController;
class GameObject;

// Cambios de los paneles del Inspector que se pueden deshacer. Cada panel dice
// como aplicar el valor nuevo y como volver al anterior; el cambio se ejecuta
// por el gestor de comandos del editor, asi Ctrl+Z lo revierte. Sin editor (un
// panel creado fuera del Inspector) solo se aplica.
namespace CambioPanel {

void ejecutar(EditorController* editor, std::string descripcion, std::function<void()> hacer,
              std::function<void()> deshacer);

// Devuelve una funcion que vuelve a buscar el componente al momento de usarlo:
// si se quito y se repuso con Ctrl+Z, el puntero viejo ya no sirve. Busca el
// objeto por su ID en la escena del editor y, dentro, el mismo componente o,
// si ya no esta, el primero de su tipo (que da "tipoDe").
std::function<Component*()> localizador(EditorController* editor, GameObject* objeto,
                                        Component* componente,
                                        std::function<Component*(GameObject*)> tipoDe);

}  // namespace CambioPanel

#endif
