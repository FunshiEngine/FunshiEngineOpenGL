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
#ifndef CANVAS_3D_H
#define CANVAS_3D_H

#include <vector>

#include "PlanoCanvas.h"
#include "../../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"

class GameObject;
class SceneRegistry;

// Canvas en modo Camara y Mundo: cuales hay, que tamano tienen en pixeles y
// donde caen en el mundo.
//
// - Camara: el Canvas se coloca como en Pantalla, con el tamano de la vista
//   de la camara, y se dibuja en un plano delante de ella a la distancia del
//   componente. Los objetos mas cerca que ese plano lo tapan.
// - Mundo: el Canvas tiene el tamano de su resolucion de referencia y se
//   dibuja en el plano XY local de su objeto, como cualquier otro objeto.
namespace Canvas3D {

enum Modo : int { Pantalla = 0, Camara = 1, Mundo = 2 };

// Modo del Canvas de ese objeto (Pantalla si no tiene Canvas).
int modoDe(GameObject& canvas);

// Canvas en modo Pantalla, sin los anidados, en el orden del Canvas.
// Con `registro` (el dueno de `objetos`) la recoleccion recorre su vista de
// Canvas, como RecolectorCanvas::recolectar.
std::vector<GameObject*> recolectarPantalla(ListaDE<GameObject*>* objetos,
                                            SceneRegistry* registro = nullptr);

// Canvas que se dibujan en la escena 3D (Camara y Mundo), sin los anidados,
// en el orden del Canvas.
std::vector<GameObject*> recolectar(ListaDE<GameObject*>* objetos,
                                    SceneRegistry* registro = nullptr);

// Las dos listas anteriores con una sola recoleccion: `pantalla` recibe los
// de Pantalla y `escena` los de Camara y Mundo, cada una en el orden del
// Canvas. Reemplaza el contenido de ambas y conserva su capacidad.
void recolectarPorModo(ListaDE<GameObject*>* objetos, std::vector<GameObject*>& pantalla,
                       std::vector<GameObject*>& escena, SceneRegistry* registro = nullptr);

// Objeto con la camara de un Canvas en modo Camara: el que nombra el
// componente o, si no nombra ninguno (o no existe), `camaraJuego`.
GameObject* camaraDe(GameObject& canvas, ListaDE<GameObject*>* objetos,
                     GameObject* camaraJuego);

// Tamano en pixeles de la superficie del Canvas: la vista en Camara (y en
// Pantalla) y la resolucion de referencia en Mundo.
void tamano(GameObject& canvas, float anchoVista, float altoVista, float& ancho,
            float& alto);

// Plano del Canvas en el mundo. `camara` es el objeto de la camara (solo para
// el modo Camara) y la vista mide `anchoVista` x `altoVista`. Devuelve false
// si no se puede ubicar (sin camara, sin transformacion o tamano vacio).
bool plano(GameObject& canvas, GameObject* camara, float anchoVista, float altoVista,
           PlanoCanvas& salida);

// Donde cae el raton sobre un Canvas: el punto en pixeles de su superficie y
// la distancia por el rayo.
struct Impacto {
    GameObject* canvas = nullptr;
    float x = 0.0f;
    float y = 0.0f;
    float t = 0.0f;
};

// Orden en que los Canvas reciben el raton: primero los de Camara, despues
// los de Mundo, y dentro de cada grupo el mas cercano primero. Pura, para
// poder probarla sin escena.
void ordenarImpactos(std::vector<Impacto>& impactos);

// Canvas de `canvases` que corta el rayo, en el orden de ordenarImpactos.
// Los de Camara sin camara propia usan `camaraJuego`. Con `soloCamara`, de los
// de Camara solo cuentan los de esa camara (en el juego, los de otra camara no
// se ven); sin ella cuentan todos (en la vista del editor se ven delante de su
// camara). Se descartan los que quedan detras de un colisionador mas cercano.
std::vector<Impacto> impactos(const std::vector<GameObject*>& canvases,
                              ListaDE<GameObject*>* objetos, GameObject* camaraJuego,
                              const GameObject* soloCamara,
                              const glm::vec3& origen, const glm::vec3& direccion,
                              float anchoVista, float altoVista);

// Distancia por el rayo al colisionador mas cercano de la escena (esfera o
// cubo, como caja alineada a sus ejes). Los objetos que son parte de un
// Canvas no cuentan. Un valor enorme si no corta ninguno.
float distanciaColisionador(ListaDE<GameObject*>* objetos, const glm::vec3& origen,
                            const glm::vec3& direccion);

} // namespace Canvas3D

#endif // CANVAS_3D_H
