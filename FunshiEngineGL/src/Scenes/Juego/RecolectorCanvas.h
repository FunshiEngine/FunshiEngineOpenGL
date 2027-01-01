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
#ifndef RECOLECTOR_CANVAS_H
#define RECOLECTOR_CANVAS_H

#include <string>
#include <vector>

#include "../../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../../UI/LienzoUI.h"
#include "../../UI/SistemaUI.h"

class GameObject;
class SceneRegistry;

// Pasa los Canvas de la escena a widgets que el UIRenderer sabe dibujar.
//
// Cada elemento del Canvas es un objeto hijo (a cualquier profundidad) con
// RectTransformUI. Su rectangulo se resuelve dentro del de su padre y se
// convierte en uno o mas widgets con anclaje arriba a la izquierda, asi el
// layout del LienzoUI deja el rectangulo tal cual. El orden en la jerarquia es
// el de dibujo: el padre antes que sus hijos y los hermanos en su orden.
//
// Un objeto inactivo no aporta nada, ni el ni sus hijos. Un objeto sin
// RectTransformUI no se dibuja, pero sus hijos se colocan dentro del
// rectangulo de su padre.
namespace RecolectorCanvas {

// Objetos con Canvas activos en la jerarquia y que no estan dentro de otro
// Canvas (uno anidado se dibuja como parte del de fuera). Ordenados por el
// orden del Canvas; con el mismo orden se conserva el de la escena. Si
// `registro` es el dueno de `objetos` (su vista plana) recorre su vista de
// Canvas en lugar de la lista entera, con el mismo resultado.
std::vector<GameObject*> recolectar(ListaDE<GameObject*>* objetos,
                                    SceneRegistry* registro = nullptr);

// Widgets de los elementos del Canvas de `canvas` para una pantalla de
// `ancho` x `alto` pixeles. Reemplaza los widgets de `salida`. El id de cada
// widget es el nombre del objeto del elemento.
void construir(GameObject& canvas, float ancho, float alto, LienzoUI& salida);

// Elemento del Canvas con su rectangulo ya resuelto en pixeles de pantalla y
// el rectangulo dentro del que se coloco (el de su padre).
struct ElementoCanvas {
    GameObject* objeto = nullptr;
    RectUI rect;
    RectUI padre;
    float alfa = 1.0f;
    bool interactivo = true;
};

// Sincroniza de vuelta los cambios interactivos de controles nativos
// (DeslizadorUI, CasillaUI, DesplegableUI) desde SistemaUI hacia los
// componentes del Canvas para que persistan entre frames.
void sincronizarDesdeSistema(GameObject& canvas, const SistemaUI& sistema);

// Factor de escala del Canvas de `canvas` para una pantalla de `ancho` x
// `alto` pixeles (1 si el objeto no tiene Canvas).
float escalaDe(GameObject& canvas, float ancho, float alto);

// Elementos que dibuja el Canvas de `canvas` en una pantalla de `ancho` x
// `alto`, en el orden de dibujo (el ultimo queda encima).
std::vector<ElementoCanvas> resolver(GameObject& canvas, float ancho, float alto);

// Canvas de mas afuera que contiene al objeto (el mismo si es uno), o nulo.
// Es el que se dibuja: uno anidado forma parte de el.
GameObject* canvasRaiz(GameObject& objeto);

// Verdadero si el objeto es un Canvas en modo Pantalla o esta dentro de uno.
// Su posicion la da el rectangulo de la interfaz, no la transformacion 3D.
bool enCanvasDePantalla(GameObject& objeto);

// Si la transformacion 3D del objeto no tiene efecto porque lo ubica un
// Canvas: los elementos de cualquier Canvas y el Canvas mismo, salvo el de
// modo Mundo (que se coloca en la escena con su transformacion).
bool sinTransformacion(GameObject& objeto);

// Elemento del Canvas (descendiente de `canvas` con RectTransformUI) con ese
// nombre, o nulo. Si hay varios con el mismo nombre, el primero en la
// jerarquia.
GameObject* elementoPorNombre(GameObject& canvas, const std::string& nombre);

// Nombres de los elementos del Canvas, en el orden de la jerarquia.
std::vector<std::string> nombresDeElementos(GameObject& canvas);

} // namespace RecolectorCanvas

#endif // RECOLECTOR_CANVAS_H
