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
#ifndef SIMULADOR_TELEFONO_GUI_H
#define SIMULADOR_TELEFONO_GUI_H

#include <imgui.h>
#include <string>

#include "PerfilDispositivoMovil.h"

struct OpcionesVistaEscena;

// Controlador de interfaz del Simulador de Telefono integrado en SceneView y Play.
// Dibuja la barra compacta de dispositivos/orientacion, el marco realista con
// notch/safe-area/barra de gestos, y el indicador tactil del puntero.
class SimuladorTelefonoGUI {
public:
    bool activo() const noexcept { return activo_; }
    void establecerActivo(bool a) noexcept { activo_ = a; }
    void alternar() noexcept { activo_ = !activo_; }

    OrientacionMovil orientacion() const noexcept { return orientacion_; }
    void alternarOrientacion() noexcept {
        orientacion_ = (orientacion_ == OrientacionMovil::Horizontal)
                           ? OrientacionMovil::Vertical
                           : OrientacionMovil::Horizontal;
    }

    PerfilDispositivoMovil perfilActual() const noexcept;
    ResolucionMovil resolucionActual() const noexcept {
        return SimuladorMovilUtil::calcularResolucionEfectiva(perfilActual(), orientacion_);
    }
    SafeAreaMovil safeAreaActual() const noexcept {
        return SimuladorMovilUtil::calcularSafeAreaEfectiva(perfilActual(), orientacion_);
    }

    bool mostrarSafeArea() const noexcept { return mostrarSafeArea_; }
    bool simularTactil() const noexcept { return simularTactil_; }
    const RectPantallaSimulada& rectPantalla() const noexcept { return rectPantalla_; }
    void limpiarRectPantalla() noexcept { rectPantalla_ = RectPantallaSimulada{}; }

    // Dibuja la barra de controles del simulador (dispositivo, rotar, safe-area,
    // acceso a Emulador / scrcpy). Devuelve la altura consumida.
    // Barra superpuesta de la vista de escena: Escritorio|Telefono como grupo
    // segmentado gris y, con el telefono, sus controles. Los iconos son
    // opcionales (sin ellos el grupo muestra solo el texto).
    // Con opcionesVista, la barra suma Sombreado|Malla (solo si el backend
    // puede dibujar aristas) y los interruptores Grilla|Gizmos.
    float renderBarraControles(ImTextureID iconoEscritorio = ImTextureID_Invalid,
                               ImTextureID iconoTelefono = ImTextureID_Invalid,
                               OpcionesVistaEscena* opcionesVista = nullptr,
                               bool mallaDisponible = true);

    // Dibuja el fondo oscuro, el chasis del telefono, la textura de escena,
    // notch, barra de gestos, safe-area opcional e indicador tactil.
    // Guarda en rectPantalla() el rectangulo exacto de la pantalla simulada.
    RectPantallaSimulada dibujarMarcoYTextura(ImDrawList* drawList,
                                              ImTextureID texturaEscena,
                                              float areaX, float areaY,
                                              float areaW, float areaH);

    // Dibuja el indicador tactil circular sobre la pantalla simulada si el
    // cursor esta dentro de ella (llamar despues de dibujar el HUD encima).
    void dibujarIndicadorTactil(ImDrawList* drawList) const;

private:
    bool activo_ = false;
    int indicePerfil_ = 0;  // 0..4 predefinidos, 5 = personalizado
    OrientacionMovil orientacion_ = OrientacionMovil::Horizontal;
    bool mostrarSafeArea_ = true;
    bool simularTactil_ = true;
    int anchoPersonalizado_ = 1280;
    int altoPersonalizado_ = 720;
    RectPantallaSimulada rectPantalla_;
    std::string mensajeDispositivo_;
};

#endif  // SIMULADOR_TELEFONO_GUI_H
