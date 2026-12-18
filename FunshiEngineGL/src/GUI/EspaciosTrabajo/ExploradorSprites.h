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
#ifndef GUI_ESPACIOS_TRABAJO_EXPLORADOR_SPRITES_H
#define GUI_ESPACIOS_TRABAJO_EXPLORADOR_SPRITES_H

#include <string>
#include <unordered_map>
#include <vector>

#include "ExploradorSpritesDatos.h"
#include "../../Rendering/Backend/IRenderBackend.h"

// Widget modal reutilizable para navegar visualmente las carpetas de assets del
// proyecto, ver miniaturas de sprites y elegir una imagen (opcionalmente como
// spritesheet con columnas/filas) o multi-seleccionar varias imagenes sueltas.
class ExploradorSprites {
public:
    ExploradorSprites() = default;
    ~ExploradorSprites();

    ExploradorSprites(const ExploradorSprites&) = delete;
    ExploradorSprites& operator=(const ExploradorSprites&) = delete;

    // Abre el explorador bajo `raizAssets`, recordando la ultima carpeta
    // visitada salvo que se indique una ruta inicial valida.
    void abrir(const std::string& raizAssets,
               const std::string& rutaRelativaInicial = "",
               int columnasActual = 1,
               int filasActual = 1);

    // Dibuja el popup si esta abierto. Devuelve true en el cuadro en que el
    // usuario confirma su eleccion (dejando los datos en `out`).
    bool dibujar(ExploradorSpritesDatos::Resultado& out);

    void liberarMiniaturas();
    void reiniciarProyecto();

private:
    void recargarEntradas();
    Rendering::Backend::Handle obtenerMiniatura(const std::string& rutaAbsoluta);

    bool abrirPendiente_ = false;
    bool abierto_ = false;
    std::string raizAssets_;
    std::string carpetaActual_;
    char filtro_[128] = "";

    std::vector<ExploradorSpritesDatos::Entrada> entradas_;
    std::vector<std::string> seleccion_;
    std::string anclaSeleccion_;

    bool comoSpritesheet_ = false;
    int columnas_ = 1;
    int filas_ = 1;

    std::unordered_map<std::string, Rendering::Backend::Handle> miniaturas_;
};

#endif  // GUI_ESPACIOS_TRABAJO_EXPLORADOR_SPRITES_H
