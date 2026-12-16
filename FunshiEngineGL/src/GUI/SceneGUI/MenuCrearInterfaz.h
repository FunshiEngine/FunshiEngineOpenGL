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
#ifndef MENU_CREAR_INTERFAZ_H
#define MENU_CREAR_INTERFAZ_H

class EditorController;
class GameObject;
class SceneRegistry;

// Submenu "Interfaz" de los menus contextuales del editor: crea un Canvas o un
// elemento ya armado (con su RectTransformUI y su componente visual).
//
// Un elemento se crea dentro del objeto seleccionado si este ya esta en un
// Canvas; si no, se crea tambien un Canvas nuevo que lo contiene. Todo lo
// creado se deshace de una vez con Ctrl+Z.
namespace MenuCrearInterfaz {

enum class ElementoUI { Canvas, Panel, Imagen, Texto, Boton };

// Dibuja el submenu dentro de un popup ya abierto.
// Si `usarPadreExplicito` es true, el objeto nuevo se anida bajo
// `padreExplicito` (o bajo la raiz de la escena si es nulo/raiz) sin depender
// de la seleccion actual.
void dibujar(EditorController* editor, SceneRegistry* escena,
             GameObject* padreExplicito = nullptr,
             bool usarPadreExplicito = false);

// Dibuja el submenu sin mutar la escena al instante (para menus contextuales
// dentro del recorrido del arbol): devuelve true y rellena `outElemento` si
// el usuario eligio una opcion.
bool dibujarDiferido(ElementoUI& outElemento);

// Crea el elemento y lo deja seleccionado. Devuelve el objeto del elemento
// (nulo si no se pudo).
GameObject* crear(EditorController* editor, SceneRegistry* escena,
                  ElementoUI elemento,
                  GameObject* padreExplicito = nullptr,
                  bool usarPadreExplicito = false);

} // namespace MenuCrearInterfaz

#endif // MENU_CREAR_INTERFAZ_H
