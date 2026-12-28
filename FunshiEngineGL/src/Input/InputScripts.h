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
#ifndef INPUT_SCRIPTS_H
#define INPUT_SCRIPTS_H

#include <array>
#include <string>
#include <unordered_map>
#include <vector>

#include "Acciones/MapaAccionesJuego.h"

// Consulta de teclado, mouse, gamepad, tactil virtual y acciones semanticas
// (Input Actions) para SCRIPTS (runtime del juego), independiente del
// EditorInput del editor.
//
// Modulo deliberadamente sin GLFW en la interfaz: la traduccion key-code ->
// nombre vive en onKey, y el modulo de scripts no enlaza contra GLFW.
class InputScripts {
public:
    // Recibe el evento de teclado (codigo GLFW + action 0/1/2).
    void onKey(int key, int action);
    void onMouseMove(double x, double y);
    // Suma un movimiento del mouse sin pasar por la posicion del cursor (lo
    // usa el canal de control del editor para mover la vista desde la CLI).
    void inyectarDeltaMouse(float dx, float dy);
    // Recibe el evento de boton de mouse (codigo GLFW 0=LEFT, 1=RIGHT, 2=MIDDLE
    // + action 0=RELEASE, 1=PRESS).
    void onMouseButton(int button, int action);

    // Recibe snapshot del gamepad estandar (15 botones, 6 ejes segun GLFW /
    // Android GameController).
    void actualizarGamepad(const unsigned char* botones, int numBotones,
                           const float* ejes, int numEjes);

    struct ToqueUI {
        int id = 0;
        float x = 0.0f;
        float y = 0.0f;
        bool mantenido = false;
        bool presionadoEsteFrame = false;
        bool soltadoEsteFrame = false;
    };

    // Inyecta un valor para un control tactil virtual (ej. "TOUCH_JUMP" = 1.0,
    // "TOUCH_MOVE_X" = -0.8). Usado por Android y overlays de UI.
    void inyectarTactilVirtual(const std::string& id, float valor);
    void limpiarTactilVirtual();

    // Registra un puntero tactil fisico (accion: 0=Presionar, 1=Mover,
    // 2=Soltar, 3=Cancelar) para alimentar SistemaUI con soporte multi-touch.
    void onToque(int pointerId, int accion, float x, float y);
    const std::vector<ToqueUI>& toquesActivos() const noexcept {
        return toquesActivos_;
    }

    // Inyeccion directa de una accion semantica (util para CLI scene.simulate
    // y pruebas deterministas).
    void inyectarAccionSimulada(const std::string& nombre, bool activa,
                                float valorX = 1.0f, float valorY = 0.0f);
    void limpiarAccionesSimuladas();

    // Descarta el proximo delta acumulado del mouse.
    void descartarDeltaMouse();

    // Rota los edges y actualiza el estado previo de las acciones semanticas.
    // Llamar una vez por frame de juego.
    void avanzarFrame();

    // Consulta directa por tecla / mouse.
    bool sostiene(const std::string& tecla) const;
    bool presionada(const std::string& tecla) const;
    bool soltada(const std::string& tecla) const;
    bool botonMouseSostiene(int boton) const;
    bool botonMousePresionado(int boton) const;
    bool botonMouseSoltado(int boton) const;
    float deltaMouseX() const;
    float deltaMouseY() const;

    // Consulta de gamepad.
    bool gamepadBotonSostiene(const std::string& nombre) const;
    float gamepadEje(const std::string& nombre) const;

    // Consulta de tactil virtual.
    float tactilVirtual(const std::string& id) const;

    // Ultima tecla o boton pulsado en el frame actual (vacio si ninguno).
    const std::string& ultimaTeclaPresionada() const noexcept;

    // Acceso al mapa de acciones del proyecto/jugador.
    MapaAccionesJuego& mapaAcciones() noexcept { return mapaAcciones_; }
    const MapaAccionesJuego& mapaAcciones() const noexcept {
        return mapaAcciones_;
    }

    // Consultas semanticas de Input Actions.
    bool accionActiva(const std::string& nombre) const;
    bool accionPresionada(const std::string& nombre) const;
    bool accionSoltada(const std::string& nombre) const;
    float accionValor(const std::string& nombre) const;
    void accionEje2D(const std::string& nombre, float& outX,
                     float& outY) const;

    // Control de captura del cursor solicitado por los scripts en modo juego.
    void fijarCursorBloqueado(bool bloqueado) noexcept;
    bool cursorBloqueado() const noexcept;

    // Traduce nombre GLFW <-> codigo entero.
    static int codigoDe(const std::string& tecla);
    static std::string nombreDe(int codigo);

    // Limpia todo el estado transitorio al entrar o salir de la simulacion.
    // Conserva las definiciones cargadas en mapaAcciones_.
    void reset();

private:
    struct EstadoBoton {
        bool down = false;
        bool pressEdge = false;
        bool releaseEdge = false;
    };

    struct AccionSimulada {
        bool activa = false;
        float x = 0.0f;
        float y = 0.0f;
    };

    ValorAccionEvaluada evaluarAccionInterna(const std::string& nombre) const;
    static int indiceMouseBoton(const std::string& codigo);
    static int indiceGamepadBoton(const std::string& codigo);
    static int indiceGamepadEje(const std::string& codigo);

    static constexpr int kMaxBotonesMouse = 8;
    static constexpr int kMaxBotonesGamepad = 15;
    static constexpr int kMaxEjesGamepad = 6;

    std::unordered_map<int, EstadoBoton> estadosTeclas_;
    std::array<EstadoBoton, kMaxBotonesMouse> botonesMouse_{};
    std::array<EstadoBoton, kMaxBotonesGamepad> botonesGamepad_{};
    std::array<float, kMaxEjesGamepad> ejesGamepad_{};
    std::unordered_map<std::string, float> tactilVirtual_;
    std::vector<ToqueUI> toquesActivos_;
    std::unordered_map<std::string, AccionSimulada> accionesSimuladas_;
    std::unordered_map<std::string, bool> accionPrevActiva_;
    std::string ultimaTeclaPresionada_;
    MapaAccionesJuego mapaAcciones_;

    bool cursorBloqueado_ = false;
    int framesIgnorarDelta_ = 0;
    double ultimaPosicionMouseX_ = 0.0;
    double ultimaPosicionMouseY_ = 0.0;
    bool posicionMouseInicializada_ = false;
    float deltaMouseX_ = 0.0f;
    float deltaMouseY_ = 0.0f;
};

#endif  // INPUT_SCRIPTS_H
