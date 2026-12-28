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
#ifndef NUCLEO_RUNTIME_JUEGO_H
#define NUCLEO_RUNTIME_JUEGO_H

#include <memory>
#include <string>

class GameScene;

// Nucleo de ejecucion del juego exportado, agnostico de plataforma (Desktop
// GLFW y Android GameActivity/EGL). Encapsula la carga de escena, InputActions,
// ciclo de actualizacion/render, pausa/reanudacion movil y entrada tactil.
class NucleoRuntimeJuego {
public:
    enum class AccionToque {
        Presionar = 0,
        Mover = 1,
        Soltar = 2,
        Cancelar = 3,
    };

    NucleoRuntimeJuego();
    ~NucleoRuntimeJuego();

    // Inicializa la escena desde `directorioDatos` (contiene scenes/Scene.db,
    // Assets/, Data/InputActions.json y JuegoExportado.json).
    bool iniciar(const std::string& directorioDatos);

    // Avanza un frame completo de simulacion y renderiza la escena.
    void pasoFrame(float deltaTime, int ancho, int alto);

    // Ciclo de vida movil (onPause / onResume en Android).
    void pausar();
    void reanudar();
    bool pausado() const noexcept { return pausado_; }

    // Margenes seguros de pantalla (notch, barra de estado, botones de navegacion).
    void fijarMargenesSegurosUI(float izquierda, float derecha,
                                float arriba, float abajo);

    // Entrada de teclado / tactil multi-touch -> InputScripts & InterfazGrafica.
    void inyectarTecla(int codigoGlfw, int accion);
    void inyectarToque(int pointerId, AccionToque accion, float x, float y);
    void inyectarTactilVirtual(const std::string& id, float valor);

    // Apagado ordenado (onStop, descarga scripts y libera recursos).
    void apagar();
    bool cierreSolicitado() const noexcept;

    GameScene* escena() noexcept { return escena_.get(); }
    const GameScene* escena() const noexcept { return escena_.get(); }

private:
    std::unique_ptr<GameScene> escena_;
    std::string directorioDatos_;
    bool iniciado_ = false;
    bool pausado_ = false;
};

#endif  // NUCLEO_RUNTIME_JUEGO_H
