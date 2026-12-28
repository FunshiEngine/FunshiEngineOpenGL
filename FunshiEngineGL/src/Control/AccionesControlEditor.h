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
#ifndef FUNSHI_CONTROL_ACCIONES_CONTROL_EDITOR_H
#define FUNSHI_CONTROL_ACCIONES_CONTROL_EDITOR_H

// Lo que el canal de control puede hacer sobre el editor: estado, Play,
// Depuracion, pausa, avanzar cuadros, teclas, mouse y consola. Todo pasa por
// el orquestador (la misma regla que F5/F6/F7 y los botones) y por el input
// de los scripts de la escena. Corre en el hilo principal.
//
// Comandos (cmd del protocolo):
//   status                              estado, pausa, proyecto, escena, cuadro
//   play | debug                        arranca Juego o Depuracion desde el editor
//   pause | resume | stop | reset       mismas reglas que F6 / F7 / reinicio
//   step   {frames}                     corre N cuadros y vuelve a pausar (diferido)
//   keys   {hold:[], release:[], tap:[]}  teclas de los scripts (nombres de InputScripts)
//   mouse  {dx, dy, button, action}     delta del mouse y botones (press|release|click)
//   console {limit, module, contains}   ultimas lineas del registro de diagnosticos
//   stats                               contadores de rendimiento (ultimo cuadro y promedio)

#include "../Diagnosticos/RegistroDiagnosticos.h"
#include "ProtocoloControl.h"

#include <nlohmann/json.hpp>

#include <cstdint>
#include <deque>
#include <functional>
#include <set>
#include <string>
#include <vector>

class OrquestadorEstadoGUI;
class InputScripts;

namespace ControlEditor {

class AccionesControlEditor {
public:
    struct Destinos {
        OrquestadorEstadoGUI* orquestador = nullptr;
        // Input de los scripts de la escena actual (puede faltar en el menu).
        std::function<InputScripts*()> input;
        std::function<std::string()> proyecto;
        std::function<std::string()> escena;
        // Ultimos eventos del registro de diagnosticos (el mas nuevo al final).
        std::function<std::vector<EventoDiagnostico>(std::size_t)> diagnosticos;
        // Hora UTC con el formato del registro de diagnosticos. Opcional: sin
        // ella se usa el reloj del sistema (las pruebas la fijan).
        std::function<std::string()> ahoraUtc;
        // Posicion absoluta del cursor en coordenadas de ventana (pixeles) y
        // boton sintetico para que el HUD nativo (Canvas/ImGui) reciba el clic.
        std::function<void(float, float)> moverMouseAbsoluto;
        std::function<void(int, bool)> botonMouseVentana;
        // Busca un widget por nombre en los Canvas activos y devuelve su centro
        // en coordenadas de ventana.
        std::function<bool(const std::string&, float&, float&)> resolverCentroWidget;
    };

    enum class Resultado { Listo, Error, Diferido };

    explicit AccionesControlEditor(Destinos destinos);

    // Ejecuta un pedido. Diferido: la respuesta llega al terminar el avance
    // (ver alTerminarCuadro).
    Resultado ejecutar(const Pedido& pedido, nlohmann::json& resultado,
                       std::string& codigo, std::string& mensaje);

    // Inicio del cuadro, antes de actualizar la escena: suelta las teclas y
    // los botones pulsados (tap/click) despues de un cuadro en que la
    // simulacion corrio, para que los scripts los vean presionados una vez.
    void alComenzarCuadro();

    // Fin del cuadro. Si un avance pendiente termino (o se corto), devuelve
    // true con su respuesta en `ok`, `resultado`, `codigo` y `mensaje`.
    bool alTerminarCuadro(bool& ok, nlohmann::json& resultado, std::string& codigo,
                          std::string& mensaje);

    bool avanceEnCurso() const noexcept { return cuadrosRestantes_ > 0; }
    std::uint64_t cuadro() const noexcept { return cuadro_; }
    // Estado legible: menu | editing | debugging | playing.
    std::string estado() const;
    nlohmann::json resumenEstado() const;

private:
    Destinos destinos_;
    std::uint64_t cuadro_ = 0;
    int cuadrosRestantes_ = 0;
    int cuadrosPedidos_ = 0;
    bool repausarAlTerminar_ = false;
    bool cuadroAnteriorCorrio_ = false;
    // Desde cuando mostrar la consola: apertura del editor, fin del ultimo
    // cuadro sin simulacion y comienzo de la ultima simulacion.
    std::string inicioSesion_;
    std::string ultimoSinSimular_;
    std::string inicioUltimaSimulacion_;
    bool simulabaAntes_ = false;
    std::set<int> teclasMantenidas_;
    std::vector<int> teclasPorSoltar_;
    std::deque<int> teclasTapCola_;
    int teclaTapActiva_ = -1;
    std::vector<int> botonesPorSoltar_;

    bool enSimulacion() const;
    std::string ahora() const;
    bool pausada() const;
    InputScripts* input() const;
    void olvidarInput();

    Resultado iniciar(bool juego, nlohmann::json& resultado, std::string& codigo,
                      std::string& mensaje);
    Resultado fijarPausa(bool pausar, nlohmann::json& resultado, std::string& codigo,
                         std::string& mensaje);
    Resultado detener(nlohmann::json& resultado);
    Resultado reiniciar(nlohmann::json& resultado, std::string& codigo, std::string& mensaje);
    Resultado avanzar(const nlohmann::json& args, std::string& codigo, std::string& mensaje);
    Resultado teclas(const nlohmann::json& args, nlohmann::json& resultado,
                     std::string& codigo, std::string& mensaje);
    Resultado mouse(const nlohmann::json& args, nlohmann::json& resultado,
                    std::string& codigo, std::string& mensaje);
    Resultado consola(const nlohmann::json& args, nlohmann::json& resultado,
                      std::string& codigo, std::string& mensaje);
};

}  // namespace ControlEditor

#endif  // FUNSHI_CONTROL_ACCIONES_CONTROL_EDITOR_H
