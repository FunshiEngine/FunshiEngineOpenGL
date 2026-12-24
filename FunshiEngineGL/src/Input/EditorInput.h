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
#ifndef EDITOR_INPUT_H
#define EDITOR_INPUT_H
#include <functional>
#include <string>

#include "../Configuracion/AtajosTecladoEditor.h"
#include "EstadoOrbita.h"
#include "IEstadoInterfaz.h"

struct GLFWwindow;

class GameScene;
class ApplicationStateMachine;
class OrquestadorEstadoGUI;

// Callbacks del editor (teclado/mouse de GLFW) + navegacion de la camara,
// extraidas de main.cpp a su propio modulo para que el bucle principal quede
// solo con el orquestado (estados, ImGui, render). Vive una sola instancia
// creada por main; las callbacks estaticas redireccionan via instancia.
//
// Tres responsabilidades, todas sobre la entrada:
//  1. Traduccion de eventos GLFW a acciones del editor (E, C, G, gizmo,
//     Escape, clic derecho = navegar, cursor capturado).
//  2. Maquina de estado de movimiento: onKey() SOLO registra las teclas
//     WASD/Espacio/Shift (PRESS/RELEASE) y main llama aplicarMovimiento(dt)
//     por frame; el desplazamiento se computa con un vector de direccion
//     combinado y normalizado, de modo que las diagonales se permiten y se
//     mueven a la misma velocidad que un eje solo (antes cada tecla era una
//     callback separada: la diagonal salia a sqrt(2) y con reinicios de
//     transform por cada eje).
//  3. Consulta a la interfaz (IEstadoInterfaz) para saber si el teclado o el
//     mouse pertenecen a un widget. El modulo no dibuja: el dibujo de ImGui
//     vive en la capa de GUI.
class EditorInput {
public:
    EditorInput(GameScene* escena, ApplicationStateMachine* maquina,
                OrquestadorEstadoGUI* orquestador,
                IEstadoInterfaz* estadoInterfaz = nullptr);
    ~EditorInput();

    // Registra las callbacks de GLFW. OJO: se debe llamar ANTES de
    // ImGui_ImplGlfw_InitForOpenGL(window, true): el backend de ImGui guarda
    // estas como "previas" y las encadena, manteniendo el orden actual.
    void registrarCallbacks(GLFWwindow* window);

    // Movimiento continuo por frame (maquina de estado de teclas): combina las
    // direcciones activas, normaliza (diagonal == eje solo) y traslada la
    // camara activa multiplicando por la sensibilidad de movimiento.
    void aplicarMovimiento(float deltaTime);

    // Aplica el estado de cursor del modo actual. main la llama al arrancar y
    // al sincronizar estados.
    void aplicarModoCursor(GLFWwindow* window);

    // Descarta el delta de look acumulado (transicion Iniciar Estudio): sin
    // esto el primer movimiento del mouse "teletransporta" la mirada.
    void descartarDeltaLook();

    // Accion que se dispara con Ctrl+S (guardado en caliente del proyecto).
    // Se inyecta desde main (patron del EditorEventBus): EditorInput no
    // conoce proyectos ni configuracion.
    void setAccionGuardar(std::function<void()> accion);
    // Consulta si el editor esta en el espacio Escena (evita que rueda/atajos
    // del viewport actuen mientras el usuario trabaja en Animaciones/Sprites).
    void setEnEspacioEscena(std::function<bool()> consulta) {
        enEspacioEscena_ = std::move(consulta);
    }
    // En runtime exportado (main_juego / --juego), bloquea todos los atajos del
    // editor (incluido Escape -> Editing) y solo reenvia las teclas a scripts.
    void setModoSoloJuego(bool activo) noexcept { modoSoloJuego_ = activo; }
    bool esModoSoloJuego() const noexcept { return modoSoloJuego_; }

    // Mapa configurable de teclas y atajos del editor (en vivo desde Opciones).
    void setMapaAtajos(const MapaAtajosEditor& mapa) noexcept {
        mapaAtajos_ = mapa;
        limpiarMovimientoCamara();
    }
    const MapaAtajosEditor& getMapaAtajos() const noexcept { return mapaAtajos_; }

    // Acciones de edicion que comparten los atajos y el menu Editar. Cada una
    // avisa en la barra de estado que paso. No corren en modo Juego.
    void deshacer();
    void rehacer();
    void eliminarSeleccion();
    void seleccionarAnterior();
    void seleccionarTodo();

    // Estado de la orbita para que la GUI dibuje la barra lateral del radio.
    // El input no dibuja: entrega los datos y la GUI los presenta.
    EstadoOrbita estadoOrbita() const;

    static void teclado_callback(GLFWwindow* window, int key, int scancode,
                                 int action, int mods);
    static void mouse_callback(GLFWwindow* window, double xpos, double ypos);
    static void mouse_button_callback(GLFWwindow* window, int button,
                                      int action, int mods);
    static void scroll_callback(GLFWwindow* window, double xoffset,
                                double yoffset);

private:
    void onKey(GLFWwindow* window, int key, int scancode, int action, int mods);
    void onMouseButton(GLFWwindow* window, int button, int action, int mods);
    void onMouse(GLFWwindow* window, double xpos, double ypos);
    void onScroll(GLFWwindow* window, double xoffset, double yoffset);

    // Condicion unica de las teclas del editor: editor o simulacion (la regla
    // vive en el orquestador). Sin orquestador inyectado cae al estado de
    // edicion de la maquina.
    bool dentroDelEditor() const noexcept;
    bool modoJuegoActivo() const noexcept;
    bool enEspacioEscena() const noexcept {
        return !enEspacioEscena_ || enEspacioEscena_();
    }
    void limpiarMovimientoCamara() noexcept;
    void limpiarNavegacionTransitoria() noexcept;

    // Estado de la interfaz: si el teclado o el mouse pertenecen a un widget.
    // Sin interfaz inyectada no hay captura (el juego exportado puede no
    // tenerla) y las teclas del editor funcionan siempre.
    bool capturaTeclado() const noexcept;
    bool capturaMouse() const noexcept;
    std::string motivoCaptura() const;

    // Traza del estado de captura del teclado (solo del lado del log).
    void trazarCapturaDeTeclado() const;

    GameScene* scene;
    ApplicationStateMachine* appState;
    OrquestadorEstadoGUI* orquestador;
    // Estado de la interfaz (la dueña de la captura de teclado y mouse).
    IEstadoInterfaz* interfaz = nullptr;
    // Guardado en caliente (Ctrl+S): inyectado por main con la misma rutina
    // que el guardado al salir.
    std::function<void()> accionGuardar;
    std::function<bool()> enEspacioEscena_;
    MapaAtajosEditor mapaAtajos_;
    bool modoSoloJuego_ = false;

    // Maquina de estado del movimiento: que teclas estan APRETADAS ahora
    // (onKey solo las setea con PRESS/RELEASE; aplicarMovimiento las combina).
    bool teclaAdelante = false;   // W
    bool teclaAtras = false;      // S
    bool teclaIzquierda = false;  // A
    bool teclaDerecha = false;    // D
    bool teclaArriba = false;     // Space
    bool teclaAbajo = false;      // Left Shift

    // Clic derecho sostenido desde cursor visible: captura temporal para mirar.
    // Si se suelta sin arrastrar ni mover la camara con WASD, se interpreta
    // como clic contextual sobre el viewport (para restaurar paneles, etc.).
    bool mouseDerechoParaNavegar = false;
    bool clicDerechoEnViewport_ = false;
    float arrastreDerechoAcumulado_ = 0.0f;
    double clicDerechoX_ = 0.0;
    double clicDerechoY_ = 0.0;
    // Pan con boton izquierdo cuando el modo de viewport es ModoViewport::Pan.
    bool panIzquierdoActivo_ = false;
    float arrastreIzquierdoAcumulado_ = 0.0f;
    bool panIzquierdoConShift_ = false;
    bool cursorOcultoPorC = false;
    // En Juego, Ctrl + clic derecho suelta el cursor que el juego atrapo, para
    // llegar a los botones de simulacion. Un clic sobre el juego lo devuelve.
    bool cursorLiberadoDelJuego_ = false;

    // Orbita con clic derecho y cursor capturado por C, solo con GUI oculta.
    // La rueda del mouse ajusta el radio durante la orbita.
    bool orbitando = false;
    float origenOrbita[3] = {0.f, 0.f, 0.f};
    float radioOrbita = 10.0f;

    double lastMousePosX = 0.0;
    double lastMousePosY = 0.0;
    // Primero evento de mouse tras atrapar/soltar el cursor: se descarta el
    // delta para que el look no se "teletransporte".
    bool firstTimeMouseX = true;
    bool firstTimeMouseY = true;

    static EditorInput* instancia;
};

#endif // EDITOR_INPUT_H