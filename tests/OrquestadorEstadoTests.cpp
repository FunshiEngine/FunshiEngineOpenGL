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
// Pruebas headless del orquestador de estados de GUI (la "funcion de marco"
// que fija el comportamiento del editor ante F5/F6/F7, el boton
// Activar/Detener y las teclas). Cubre las reglas por estado de la simulacion
// (Depuracion/Juego/Pausa/Reset/Stop), la condicion compartida por las teclas
// del editor, Escape por estado y "Iniciar Estudio" -> editor. Sin pila grafica:
// solo ApplicationStateMachine + OrquestadorEstadoGUI, que son pura logica de
// estados.

#include <iostream>

#include "../FunshiEngineGL/src/Input/AtajosEditor.h"
#include "../FunshiEngineGL/src/Scenes/Editor/ReglasSimulacion.h"
#include "../FunshiEngineGL/src/States/ApplicationStateMachine.h"
#include "../FunshiEngineGL/src/States/OrquestadorEstadoGUI.h"

namespace {
int total = 0;
int fallos = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        ++total;                                                              \
        if (!(cond)) {                                                        \
            ++fallos;                                                         \
            std::cout << "FALLO: " << msg << " (linea " << __LINE__ << ")"  \
                      << std::endl;                                           \
        }                                                                     \
    } while (0)

using Tecla = OrquestadorEstadoGUI::TeclaSimulacion;

void estadoInicial() {
    ApplicationStateMachine maquina;
    OrquestadorEstadoGUI orquestador(&maquina);
    CHECK(orquestador.getEstado() == ApplicationState::MainMenu,
          "arranca en MainMenu");
    CHECK(orquestador.menuDebeEstarVisible(), "menu visible al iniciar");
    CHECK(!orquestador.escenaDebeCorrer(), "escena parada en el menu");
    CHECK(!orquestador.enSimulacion(), "sin simulacion al iniciar");
    CHECK(!orquestador.simulacionPausada(), "sin pausa al iniciar");
}

void iniciarEstudio() {
    ApplicationStateMachine maquina;
    OrquestadorEstadoGUI orquestador(&maquina);
    CHECK(orquestador.iniciarEstudio(), "Iniciar Estudio desde el menu transiciona");
    CHECK(orquestador.getEstado() == ApplicationState::Editing,
          "Iniciar Estudio -> Editing");
    CHECK(orquestador.menuDebeEstarVisible() == false,
          "tras Iniciar Estudio el menu no se muestra");
    CHECK(orquestador.escenaDebeCorrer(), "la escena corre en Editing");
    CHECK(!orquestador.iniciarEstudio(),
          "Iniciar Estudio desde Editing no repite la transicion");
}

void escapePorEstado() {
    ApplicationStateMachine maquina;
    OrquestadorEstadoGUI orquestador(&maquina);
    // En el menu, Escape es inofensivo.
    orquestador.manejarTeclaEscape();
    CHECK(orquestador.getEstado() == ApplicationState::MainMenu,
          "Escape en el menu no cambia nada");
    // En el editor, Escape vuelve al menu.
    orquestador.iniciarEstudio();
    orquestador.manejarTeclaEscape();
    CHECK(orquestador.getEstado() == ApplicationState::MainMenu,
          "Escape en el editor vuelve al menu");
    // Durante Depuracion, Escape es del juego: no corta la simulacion.
    orquestador.iniciarEstudio();
    orquestador.manejarTeclaSimulacion(Tecla::Depuracion);
    orquestador.manejarTeclaEscape();
    CHECK(orquestador.getEstado() == ApplicationState::Debugging,
          "Escape en Depuracion no corta la simulacion");
    CHECK(!orquestador.consumirSolicitudMostrarEditor(),
          "Escape en Depuracion no pide mostrar el editor");
    // Con la simulacion pausada tampoco, y la pausa sigue como estaba.
    orquestador.manejarTeclaSimulacion(Tecla::Pausa);
    orquestador.manejarTeclaEscape();
    CHECK(orquestador.getEstado() == ApplicationState::Debugging &&
              orquestador.simulacionPausada(),
          "Escape con la simulacion pausada no la toca");
    // Se termina con Stop; despues, ya en el editor, Escape va al menu.
    orquestador.manejarTeclaSimulacion(Tecla::Stop);
    CHECK(orquestador.getEstado() == ApplicationState::Editing,
          "Stop termina la simulacion");
    orquestador.manejarTeclaEscape();
    CHECK(orquestador.getEstado() == ApplicationState::MainMenu,
          "Escape, en el editor, vuelve al menu");
}

// Depuracion y Juego conservan la escena del editor; solo Juego bloquea
// operaciones de edicion.
void dentroDelEditorSegunEstado() {
    ApplicationStateMachine maquina;
    OrquestadorEstadoGUI orquestador(&maquina);
    CHECK(!orquestador.dentroDelEditor(), "en el menu no es el editor");
    orquestador.iniciarEstudio();
    CHECK(orquestador.dentroDelEditor(), "en edicion es el editor");
    orquestador.manejarTeclaSimulacion(Tecla::Depuracion);
    CHECK(orquestador.dentroDelEditor(),
          "Depuracion conserva el acceso a las teclas del editor");
    orquestador.manejarTeclaSimulacion(Tecla::Stop);
    CHECK(orquestador.dentroDelEditor(),
          "al volver a edicion sigue siendo el editor");
}

// El boton Activar/Detener del menu de escena no decide por su cuenta: pide el
// mismo cambio que F5/F7, asi que el play tiene un solo dueno y el boton no
// puede dejar la maquina desfasada respecto de lo que se ve.
void elBotonAlternaLaSimulacion() {
    ApplicationStateMachine maquina;
    OrquestadorEstadoGUI orquestador(&maquina);
    orquestador.alternarSimulacion();
    CHECK(orquestador.getEstado() == ApplicationState::MainMenu,
          "el boton en el menu de inicio no arranca la simulacion");
    orquestador.iniciarEstudio();
    orquestador.alternarSimulacion();
    CHECK(orquestador.getEstado() == ApplicationState::Debugging,
          "el boton en el editor arranca Depuracion");
    CHECK(orquestador.enSimulacion(), "el boton deja la simulacion corriendo");
    orquestador.alternarSimulacion();
    CHECK(orquestador.getEstado() == ApplicationState::Editing,
          "el boton en play la detiene y vuelve al editor");
    CHECK(!orquestador.enSimulacion() && !orquestador.simulacionPausada(),
          "el boton deja la simulacion cortada y sin pausa heredada");
    // Cortar una simulacion pausada tambien limpia la pausa.
    orquestador.alternarSimulacion();
    orquestador.manejarTeclaSimulacion(Tecla::Pausa);
    orquestador.alternarSimulacion();
    CHECK(orquestador.getEstado() == ApplicationState::Editing &&
              !orquestador.simulacionPausada(),
          "el boton corta una simulacion pausada y limpia la pausa");
    // Y arrancar de nuevo no hereda esa pausa.
    orquestador.alternarSimulacion();
    CHECK(orquestador.enSimulacion() && !orquestador.simulacionPausada(),
          "arrancar con el boton no hereda la pausa");
}

void f5NoOpFueraDelEditor() {
    ApplicationStateMachine maquina;
    OrquestadorEstadoGUI orquestador(&maquina);
    orquestador.manejarTeclaSimulacion(Tecla::Play);
    CHECK(orquestador.getEstado() == ApplicationState::MainMenu,
          "F5 en el menu de inicio no activa la simulacion");
    CHECK(orquestador.enSimulacion() == false, "F5 en el menu no simula");
}

void f5ArrancaDesdeEditor() {
    ApplicationStateMachine maquina;
    OrquestadorEstadoGUI orquestador(&maquina);
    orquestador.iniciarEstudio();
    orquestador.manejarTeclaSimulacion(Tecla::Play);
    CHECK(orquestador.getEstado() == ApplicationState::Debugging,
          "F5 en el editor entra a Depuracion");
    CHECK(orquestador.enSimulacion(), "F5 pide que la simulacion corra");
    CHECK(!orquestador.simulacionPausada(),
          "F5 arranca sin pausa heredada del play anterior");
    // F5 repetido ya en play no reinicia nada.
    orquestador.manejarTeclaSimulacion(Tecla::Play);
    CHECK(orquestador.getEstado() == ApplicationState::Debugging,
          "F5 repetido en Depuracion es inofensivo");
}

void f6SoloEnPlay() {
    ApplicationStateMachine maquina;
    OrquestadorEstadoGUI orquestador(&maquina);
    orquestador.manejarTeclaSimulacion(Tecla::Pausa);
    CHECK(!orquestador.simulacionPausada(),
          "F6 en el menu no pausa nada");
    orquestador.iniciarEstudio();
    orquestador.manejarTeclaSimulacion(Tecla::Pausa);
    CHECK(!orquestador.simulacionPausada(),
          "F6 en el editor (sin play) no pausa nada");
    orquestador.manejarTeclaSimulacion(Tecla::Play);
    orquestador.manejarTeclaSimulacion(Tecla::Pausa);
    CHECK(orquestador.simulacionPausada(), "F6 pausa la simulacion en play");
    orquestador.manejarTeclaSimulacion(Tecla::Pausa);
    CHECK(!orquestador.simulacionPausada(), "F6 reanuda la simulacion en play");
}

void f7ParaElPlay() {
    ApplicationStateMachine maquina;
    OrquestadorEstadoGUI orquestador(&maquina);
    orquestador.iniciarEstudio();
    orquestador.manejarTeclaSimulacion(Tecla::Play);
    orquestador.manejarTeclaSimulacion(Tecla::Pausa);
    orquestador.manejarTeclaSimulacion(Tecla::Stop);
    CHECK(orquestador.getEstado() == ApplicationState::Editing,
          "F7 desde play vuelve a editar");
    CHECK(!orquestador.enSimulacion(), "F7 corta la simulacion");
    CHECK(!orquestador.simulacionPausada(),
          "F7 deja la pausa limpia para el proximo play");
    // F7 fuera del play: inofensivo.
    orquestador.manejarTeclaSimulacion(Tecla::Stop);
    CHECK(orquestador.getEstado() == ApplicationState::Editing,
          "F7 en el editor no hace nada");
    orquestador.manejarTeclaSimulacion(Tecla::Play);
    CHECK(orquestador.enSimulacion(),
          "F7 no quedo 'pegada' despues de volver a editar");
    orquestador.manejarTeclaSimulacion(Tecla::Stop);
    orquestador.manejarTeclaSimulacion(Tecla::Ninguna);
    CHECK(orquestador.enSimulacion() == false, "tecla Ninguna no hace nada");
}

void reflejosPorEstado() {
    ApplicationStateMachine maquina;
    OrquestadorEstadoGUI orquestador(&maquina);
    CHECK(orquestador.escenaDebeCorrer() == false, "menu: escena no corre");
    orquestador.iniciarEstudio();
    CHECK(orquestador.escenaDebeCorrer(), "editor: escena corre");
    orquestador.manejarTeclaSimulacion(Tecla::Play);
    CHECK(orquestador.escenaDebeCorrer(), "play: escena corre (y simula)");
    orquestador.manejarTeclaSimulacion(Tecla::Pausa);
    CHECK(orquestador.escenaDebeCorrer() && orquestador.simulacionPausada(),
          "pausa: la escena sigue pero la simulacion congelada");
    orquestador.manejarTeclaSimulacion(Tecla::Stop);
    orquestador.manejarTeclaEscape();
    CHECK(orquestador.menuDebeEstarVisible(), "stop + Escape vuelven al menu");
}

void juegoBloqueadoYReset() {
    ApplicationStateMachine maquina;
    OrquestadorEstadoGUI orquestador(&maquina);
    orquestador.iniciarEstudio();
    orquestador.iniciarJuego();
    CHECK(orquestador.getEstado() == ApplicationState::Playing,
          "Juego entra a Playing");
    CHECK(orquestador.enModoJuego() && !orquestador.enDepuracion(),
          "el modo Juego se distingue de Depuracion");
    CHECK(orquestador.dentroDelEditor() && orquestador.escenaDebeCorrer(),
          "Juego mantiene la escena activa dentro del editor");
    orquestador.manejarTeclaSimulacion(Tecla::Pausa);
    CHECK(orquestador.simulacionPausada(),
          "Pausa funciona en Juego");
    orquestador.solicitarReset();
    CHECK(orquestador.consumirSolicitudReset(),
          "Reset genera una solicitud consumible");
    CHECK(!orquestador.consumirSolicitudReset(),
          "la solicitud de Reset se consume una sola vez");
    CHECK(orquestador.getEstado() == ApplicationState::Playing &&
              orquestador.simulacionPausada(),
          "Reset no detiene ni reanuda la simulacion");
    orquestador.manejarTeclaEscape();
    CHECK(orquestador.getEstado() == ApplicationState::Playing,
          "Escape no termina Juego: la tecla es del juego");
    orquestador.manejarTeclaSimulacion(Tecla::Stop);
    CHECK(orquestador.getEstado() == ApplicationState::Editing,
          "Stop termina Juego y vuelve al editor");
    CHECK(!orquestador.simulacionPausada(),
          "Terminar limpia el estado de pausa");

    orquestador.manejarTeclaSimulacion(Tecla::Depuracion);
    orquestador.manejarTeclaSimulacion(Tecla::Pausa);
    orquestador.solicitarReset();
    CHECK(orquestador.consumirSolicitudReset(),
          "Reset tambien se solicita en Depuracion");
    CHECK(orquestador.getEstado() == ApplicationState::Debugging &&
              orquestador.simulacionPausada(),
          "Reset en Depuracion conserva el modo y la pausa");
}

void resetNoSolicitadoFueraDeSimulacion() {
    ApplicationStateMachine maquina;
    OrquestadorEstadoGUI orquestador(&maquina);
    orquestador.solicitarReset();
    CHECK(!orquestador.consumirSolicitudReset(),
          "Reset fuera de simulacion no genera una solicitud");
    orquestador.iniciarEstudio();
    orquestador.solicitarReset();
    CHECK(!orquestador.consumirSolicitudReset(),
          "Reset en edicion no genera una solicitud");
}

// --- Atajos del editor frente al teclado de ImGui ----------------------------
// Ctrl+S guarda SIEMPRE: un InputText enfocado no hace nada con esa combinacion,
// y con el guard viejo (el mismo que Escape) renombrar un objeto y guardar sin
// salir del campo perdia el nombre en silencio. Ctrl+Z y Ctrl+Y si significan
// otra cosa dentro de un campo de texto (su propio deshacer/rehacer), asi que
// ahi el editor cede la tecla.
void atajosFrenteAlCampoDeTexto() {
    CHECK(AtajosEditor::debeGuardar(true),
          "Ctrl+S guarda aunque haya un campo de texto enfocado");
    CHECK(AtajosEditor::debeGuardar(false),
          "Ctrl+S guarda cuando no hay campo de texto enfocado");
    CHECK(AtajosEditor::cedeAlCampoDeTexto(true),
          "Ctrl+Z/Ctrl+Y le dejan el deshacer al campo de texto");
    CHECK(!AtajosEditor::cedeAlCampoDeTexto(false),
          "Ctrl+Z/Ctrl+Y son del editor cuando no hay campo enfocado");
}

// --- #10: Auto-ocultar el editor al iniciar Depuracion o Juego ---------------
void autoOcultarEditorAlSimular() {
    ApplicationStateMachine maquina;
    OrquestadorEstadoGUI orquestador(&maquina);
    CHECK(!orquestador.consumirSolicitudOcultarEditor(),
          "sin simulacion no se solicita ocultar el editor");

    orquestador.iniciarEstudio();
    CHECK(!orquestador.consumirSolicitudOcultarEditor(),
          "entrar al editor no pide ocultarlo");

    // Depuracion: marca una sola vez.
    orquestador.manejarTeclaSimulacion(Tecla::Depuracion);
    CHECK(orquestador.consumirSolicitudOcultarEditor(),
          "iniciar Depuracion solicita ocultar el editor");
    CHECK(!orquestador.consumirSolicitudOcultarEditor(),
          "la solicitud de ocultar se consume una sola vez");

    // Pausa, reanudar, reset NO vuelven a ocultar ni piden mostrar; Stop si pide mostrar el editor.
    orquestador.manejarTeclaSimulacion(Tecla::Pausa);
    CHECK(!orquestador.consumirSolicitudOcultarEditor(),
          "pausar no vuelve a ocultar el editor");
    CHECK(!orquestador.consumirSolicitudMostrarEditor(),
          "pausar no solicita mostrar el editor");
    orquestador.manejarTeclaSimulacion(Tecla::Pausa);
    CHECK(!orquestador.consumirSolicitudOcultarEditor(),
          "reanudar no vuelve a ocultar el editor");
    orquestador.manejarTeclaSimulacion(Tecla::Reset);
    CHECK(!orquestador.consumirSolicitudOcultarEditor(),
          "reset no oculta el editor");
    CHECK(!orquestador.consumirSolicitudMostrarEditor(),
          "reset no solicita mostrar el editor");
    orquestador.manejarTeclaSimulacion(Tecla::Stop);
    CHECK(!orquestador.consumirSolicitudOcultarEditor(),
          "detener no oculta el editor");
    CHECK(orquestador.consumirSolicitudMostrarEditor(),
          "detener Depuracion solicita mostrar el editor inmediatamente");
    CHECK(!orquestador.consumirSolicitudMostrarEditor(),
          "la solicitud de mostrar se consume una sola vez");

    // Juego: ocultar al iniciar y mostrar inmediatamente al terminar. Escape
    // no termina (es del juego).
    orquestador.manejarTeclaSimulacion(Tecla::Juego);
    CHECK(orquestador.consumirSolicitudOcultarEditor(),
          "iniciar Juego solicita ocultar el editor");
    CHECK(!orquestador.consumirSolicitudOcultarEditor(),
          "en Juego tambien se consume una sola vez");
    orquestador.manejarTeclaEscape();
    CHECK(!orquestador.consumirSolicitudMostrarEditor(),
          "Escape en Juego no pide mostrar el editor");
    orquestador.manejarTeclaSimulacion(Tecla::Stop);
    CHECK(orquestador.consumirSolicitudMostrarEditor(),
          "terminar Juego solicita mostrar el editor inmediatamente");
    CHECK(!orquestador.consumirSolicitudMostrarEditor(),
          "la solicitud de mostrar al terminar se consume una sola vez");

    // Escape desde Editing hacia MainMenu no pide mostrar el editor.
    orquestador.manejarTeclaEscape();
    CHECK(!orquestador.consumirSolicitudMostrarEditor(),
          "Escape hacia MainMenu no solicita mostrar el editor");
}

// --- Regla de restauracion del snapshot al detener simulacion ----------------
void reglasDeSimulacionAlDetener() {
    CHECK(ReglasSimulacion::debeRestaurarSnapshotAlDetener(false, false),
          "en Depuracion sobre la misma escena se restaura el snapshot inicial");
    CHECK(ReglasSimulacion::debeRestaurarSnapshotAlDetener(false, true),
          "en Depuracion con cambio de escena se restaura el snapshot inicial");
    CHECK(ReglasSimulacion::debeRestaurarSnapshotAlDetener(true, false),
          "en Juego sobre la misma escena siempre se restaura el snapshot");
    CHECK(ReglasSimulacion::debeRestaurarSnapshotAlDetener(true, true),
          "en Juego con cambio de escena siempre se restaura el snapshot");
}

} // namespace

int main() {
    estadoInicial();
    iniciarEstudio();
    escapePorEstado();
    dentroDelEditorSegunEstado();
    elBotonAlternaLaSimulacion();
    f5NoOpFueraDelEditor();
    f5ArrancaDesdeEditor();
    f6SoloEnPlay();
    f7ParaElPlay();
    reflejosPorEstado();
    juegoBloqueadoYReset();
    resetNoSolicitadoFueraDeSimulacion();
    atajosFrenteAlCampoDeTexto();
    autoOcultarEditorAlSimular();
    reglasDeSimulacionAlDetener();

    std::cout << "orquestador-estado-tests: " << total << " comprobaciones, "
              << fallos << " fallos." << std::endl;
    return fallos == 0 ? 0 : 1;
}