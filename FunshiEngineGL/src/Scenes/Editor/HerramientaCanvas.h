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
#ifndef HERRAMIENTACANVAS_H
#define HERRAMIENTACANVAS_H

#include <vector>

#include "VistaEscena.h"
#include "../Juego/RecolectorCanvas.h"
#include "../../UI/EdicionRectUI.h"
#include "../../UI/LienzoUI.h"
#include "../../UI/SistemaUI.h"
#include "funshi/escena/Componentes.h"

class EditorController;
class GameObject;
class SceneRegistry;
class UIRenderer;
template <typename T> class ListaDE;
struct ImDrawList;

// Donde se ve la pantalla del Canvas en la vista de la escena. Sin marco
// fijo, la herramienta encuadra la resolucion de referencia del Canvas en la
// vista; con el simulador de telefono, el marco es la pantalla del telefono.
struct PantallaCanvasEditor {
    bool fija = false;
    float x = 0.0f;
    float y = 0.0f;
    float escala = 1.0f;
    float ancho = 0.0f;
    float alto = 0.0f;
};

// Edicion de un Canvas en modo Pantalla dentro de la vista de la escena.
//
// Se activa al seleccionar el Canvas o uno de sus elementos (fuera del modo
// juego). Dibuja la pantalla del Canvas en un marco sobre la escena, con sus
// elementos, el contorno de cada uno y, para el elemento seleccionado, las
// asas para redimensionarlo, el pivote y las anclas.
//
// Con el raton: clic en un elemento lo selecciona y arrastrarlo lo mueve. Se
// elige el elemento del mismo nivel que la seleccion (en un boton con su
// etiqueta, el boton) y el doble clic entra al hijo que esta debajo. Las asas
// cambian el tamano con el borde opuesto quieto; el punto del pivote lo
// cambia sin mover el rectangulo; clic en una zona vacia del marco selecciona
// el Canvas. Cada arrastre queda en el historial de deshacer.
class HerramientaCanvas {
public:
    // Antes de la seleccion por clic de la escena. Devuelve true si el raton
    // de este cuadro es de la herramienta: entonces la escena no selecciona
    // con el.
    bool procesar(EditorController& editor, SceneRegistry* registro,
                  const VistaEscena& vista, const PantallaCanvasEditor& pantalla);

    // Dibuja el marco y los elementos sobre la vista (despues de la GUI).
    // `acento` es el color de la seleccion (RGBA).
    void dibujar(ImDrawList* dibujo, UIRenderer* renderer, GameObject* seleccionado,
                 const VistaEscena& vista, const PantallaCanvasEditor& pantalla,
                 const float acento[4]);

    // Vista compuesta al seleccionar la raiz de la escena (p. ej. "Gameplay"):
    // superpone todos los Canvas en modo Pantalla e InterfazGrafica activos
    // directamente sobre la escena 2D/3D, sin velo ni asas de edicion.
    static bool mostrarTodoEnRaiz(const GameObject* seleccionado,
                                  const GameObject* raiz) noexcept {
        return seleccionado != nullptr && raiz != nullptr && seleccionado == raiz;
    }
    void dibujarEscenaCompleta(ImDrawList* dibujo, UIRenderer* renderer,
                               ListaDE<GameObject*>* objetos,
                               const VistaEscena& vista,
                               const PantallaCanvasEditor& pantalla);

    // Hay un Canvas en edicion: el gizmo 3D no se usa con sus elementos.
    bool activa() const noexcept { return canvas_ != nullptr; }

    // Suelta el arrastre en curso sin guardarlo y olvida el Canvas.
    void reiniciar();

private:
    enum class Arrastre { Nada, Mover, Asa, Pivote };

    // Canvas del objeto seleccionado, marco y rectangulos de sus elementos.
    void preparar(GameObject* seleccionado, const VistaEscena& vista,
                  const PantallaCanvasEditor& pantalla);
    const RecolectorCanvas::ElementoCanvas* elementoDe(const GameObject* objeto) const;
    void terminarArrastre(EditorController& editor, SceneRegistry* registro);

    GameObject* canvas_ = nullptr;
    MarcoPantallaUI marco_;
    float anchoPantalla_ = 0.0f;
    float altoPantalla_ = 0.0f;
    float escalaCanvas_ = 1.0f;
    std::vector<RecolectorCanvas::ElementoCanvas> elementos_;
    LienzoUI lienzo_;
    SistemaUI sistema_;

    Arrastre arrastre_ = Arrastre::Nada;
    int idArrastrado_ = -1;
    LadosAsaUI lados_;
    float inicioX_ = 0.0f;
    float inicioY_ = 0.0f;
    GeometriaUI geometriaInicial_;
    RectUI rectInicial_;
    RectUI padreInicial_;
    funshi::escena::RectTransformUI datosIniciales_;
};

#endif // HERRAMIENTACANVAS_H
