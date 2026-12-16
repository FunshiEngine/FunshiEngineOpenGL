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
#ifndef TERMINAL_INTERFACE_H
#define TERMINAL_INTERFACE_H

#include "../GeneralUserInterface.h"
#include "../../Terminal/TerminalSession.h"
#include "../../Terminal/TerminalEmulator.h"

#include <functional>
#include <string>
#include <vector>

// Ventana "Consola": junta el registro del editor (herramientas, scripts de
// la escena y diagnosticos) y la terminal del proyecto en dos pestanas.
class TerminalInterface : public GeneralUserInterface {
public:
    explicit TerminalInterface(bool visible);
    ~TerminalInterface() override;

    void setDirectorioProyecto(const std::string& directorio);
    // Dibuja el contenido de la pestana "Registro" (lo aporta la interfaz de
    // estado, que sigue llevando el log y los mensajes temporales).
    void setContenidoRegistro(std::function<void()> dibujar);
    // Controles del registro que van en la barra de la Consola (Limpiar,
    // filtros, buscador).
    void setBarraRegistro(std::function<void()> dibujar);
    // Deja elegida la pestana "Registro" en el proximo frame.
    void mostrarRegistro();
    void contentGUI() override;
    void printGUI() override;

private:
    std::function<void()> contenidoRegistro_;
    std::function<void()> barraRegistro_;
    bool elegirRegistro_ = false;
    int vista_ = 0;  // 0 = Registro, 1 = Terminal
    TerminalSession sesion_;
    std::vector<std::string> shells_;
    std::string shellActual_;
    std::string directorioProyecto_;
    // El area de la terminal aparece recien cuando se inicio una shell (y
    // queda visible al terminar, para leer lo ultimo que escribio).
    bool sesionIniciada_ = false;
    std::string error_;
    TerminalEmulator emulador_;
    unsigned columnas_ = 80;
    unsigned filas_ = 24;
    bool iniciarPendiente_ = false;
    bool panelMostrado_ = false;
    bool enfocada_ = false;
    int desplazamientoHistorial_ = 0;

    // Seleccion de texto con raton (en coordenadas visibles de fila/columna).
    bool seleccionando_ = false;
    bool tieneSeleccion_ = false;
    int selIniCol_ = 0;
    int selIniFila_ = 0;
    int selFinCol_ = 0;
    int selFinFila_ = 0;

    // Seguimiento de raton SGR/X10 para TUIs (p. ej. OpenCode).
    int ratonBotonActivo_ = -1;
    int ratonUltCol_ = -1;
    int ratonUltFila_ = -1;

    void iniciar();
    void limpiarSeleccion();
    void enviarPegadoPortapapeles();
    void copiarSeleccionAlPortapapeles() const;
    void procesarTecladoTerminal();
    void procesarRatonTerminal(const ImVec2& origen, float anchoCaracter,
                               float altoLinea, bool hovered);
    void enviarEventoRaton(int boton, int col1, int fila1, bool presionado,
                           bool movimiento);
    const TerminalEmulator::Celda* celdaVisibleEn(unsigned x, unsigned y) const;
};

#endif
