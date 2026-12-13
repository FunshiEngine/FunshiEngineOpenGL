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
#ifndef HERRAMIENTA_CANVAS_3D_H
#define HERRAMIENTA_CANVAS_3D_H

#include <glm/glm.hpp>

#include "VistaEscena.h"
#include "../../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../../UI/EdicionRectUI.h"
#include "funshi/escena/Componentes.h"

class CameraComponent;
class EditorController;
class GameObject;
class SceneRegistry;

// Edicion de los Canvas en modo Camara y Mundo sobre la vista de la escena.
//
// Un clic sobre uno de estos Canvas selecciona el elemento que esta debajo
// (con la misma regla que en Pantalla: el del nivel de la seleccion) o el
// Canvas si el clic cae en una zona vacia. Arrastrar el elemento seleccionado
// lo mueve en el plano del Canvas, y el arrastre queda en el historial de
// deshacer. El Canvas en modo Mundo se mueve con el gizmo, como cualquier
// objeto.
class HerramientaCanvas3D {
public:
    // Antes de la seleccion por clic de la escena. Devuelve true si el raton
    // de este cuadro es de la herramienta.
    bool procesar(EditorController& editor, SceneRegistry* registro,
                  const VistaEscena& vista, CameraComponent* camaraEditor,
                  ListaDE<GameObject*>* objetos, GameObject* camaraJuego);

    // Suelta el arrastre en curso sin guardarlo.
    void reiniciar() noexcept { idArrastrado_ = -1; }

private:
    bool rayo(const VistaEscena& vista, CameraComponent* camara, glm::vec3& origen,
              glm::vec3& direccion) const;
    void terminarArrastre(EditorController& editor, SceneRegistry* registro);

    int idArrastrado_ = -1;
    int idCanvas_ = -1;
    float inicioX_ = 0.0f;
    float inicioY_ = 0.0f;
    float escala_ = 1.0f;
    GeometriaUI geometriaInicial_;
    funshi::escena::RectTransformUI datosIniciales_;
};

#endif // HERRAMIENTA_CANVAS_3D_H
