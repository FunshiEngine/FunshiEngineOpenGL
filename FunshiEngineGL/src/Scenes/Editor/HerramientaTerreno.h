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
#ifndef HERRAMIENTATERRENO_H
#define HERRAMIENTATERRENO_H

#include "VistaEscena.h"
#include "../../Objetos/Componentes/Terreno/PincelTerreno.h"

class CameraComponent;
class GameObject;
class GestorComandos;
class SceneRegistry;
namespace Rendering {
class TerrenoRenderer;
}

// Pinceles del terreno en la escena.
//
// El pincel esta activo mientras el panel del Terreno del objeto
// seleccionado esta desplegado en el inspector (el panel llama
// marcarPanelAbierto cada frame) y hay un pincel elegido. Activo, el clic
// izquierdo pinta y no cambia la seleccion. Shift invierte el pincel (subir
// <-> bajar, hueco <-> tapar); con Fijar, Ctrl + clic toma la altura del
// punto; [ y ] achican y agrandan el radio; Esc suelta el pincel.
//
// El rayo del mouse se lleva al espacio local del objeto, asi el pincel
// respeta la posicion, rotacion y escala del terreno. Cada trazo (mouse abajo
// -> arriba) es un comando: Ctrl+Z lo deshace entero.
class HerramientaTerreno {
public:
    bool activa() const noexcept { return activa_; }
    void marcarPanelAbierto() noexcept { panelAbierto_ = true; }

    // Pincel elegido en el panel; sin pincel la escena selecciona como siempre.
    bool hayPincel() const noexcept { return hayPincel_; }
    void elegir(ModoPincelTerreno modo) noexcept;
    void soltar() noexcept;

    OpcionesPincelTerreno& opciones() noexcept { return opciones_; }
    const OpcionesPincelTerreno& opciones() const noexcept { return opciones_; }

    // Un frame de la herramienta. Devuelve true si consumio el mouse: la
    // escena no debe hacer picking ni mover el gizmo con ese clic.
    // vista: donde se ve la escena (panel Scene view o pantalla completa).
    bool procesar(CameraComponent* camara, GameObject* seleccionado, SceneRegistry* escena,
                  GestorComandos* comandos, Rendering::TerrenoRenderer* renderer,
                  const VistaEscena& vista);

private:
    void terminarTrazo(GameObject* objeto, SceneRegistry* escena, GestorComandos* comandos);

    bool activa_ = false;
    bool panelAbierto_ = false;
    bool hayPincel_ = false;
    OpcionesPincelTerreno opciones_;
    TrazoTerreno trazo_;
    int idObjetoTrazo_ = -1;
};

#endif  // HERRAMIENTATERRENO_H
