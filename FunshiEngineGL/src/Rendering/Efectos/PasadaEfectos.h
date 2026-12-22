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
#ifndef PASADAEFECTOS_H
#define PASADAEFECTOS_H

#include <chrono>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "../Backend/IRenderBackend.h"
#include "EfectosPantalla.h"

class RenderTarget;

namespace Rendering {
class GestorShaders;

// Pasada de efectos de pantalla: la escena se dibuja en una imagen aparte y
// cada efecto prendido la pasa por su fragment, uno detras de otro (dos
// imagenes que se turnan). El ultimo escribe en el destino real: el panel
// del editor en Play, el simulador de telefono o la ventana del juego.
//
// Se usa asi en la pasada principal:
//     pasada.revisarArchivos(estado);
//     if (pasada.preparar(ancho, alto)) { ...dibujar escena...;
//                                         pasada.aplicar(estado, ...); }
class PasadaEfectos {
public:
    explicit PasadaEfectos(Backend::IRenderBackend& backend);
    ~PasadaEfectos();

    void setGestorShaders(GestorShaders* gestor) noexcept { gestor_ = gestor; }

    // Si un fragment cambio en disco (o aparecio), lo vuelve a leer y sus
    // efectos se vuelven a intentar. Mira los archivos cada medio segundo.
    void revisarArchivos(EfectosPantalla& estado);

    // Liga la imagen donde dibujar la escena (con profundidad), del tamano
    // pedido. Devuelve false si el backend no puede crearla: el llamador
    // dibuja directo, sin efectos.
    bool preparar(int ancho, int alto);

    // Pasa la escena por los efectos de `estado` y deja el resultado en
    // `destino` (nullptr: framebuffer de la ventana) con su viewport.
    void aplicar(EfectosPantalla& estado, RenderTarget* destino, int ancho,
                 int alto);

    // Libera las imagenes y los programas de los efectos (con el contexto GL
    // vivo).
    void destruir();

    // Imagen donde se dibujo la escena (despues de preparar): el resaltado
    // de seleccion lee su profundidad y dibuja el borde en ella.
    RenderTarget* imagenEscena() const noexcept { return escena_.get(); }

private:
    struct Archivo {
        std::string ruta;
        std::string programa;
        std::filesystem::file_time_type modificado{};
        bool existe = false;
    };

    Backend::IRenderBackend& backend_;
    GestorShaders* gestor_ = nullptr;
    std::unique_ptr<RenderTarget> escena_;
    std::unique_ptr<RenderTarget> intermedia_[2];
    // Fragments ya leidos (o buscados sin exito), por ruta.
    std::vector<Archivo> archivos_;
    std::chrono::steady_clock::time_point ultimaRevision_{};

    // Nombre del programa de este efecto en el gestor ("" si no se puede).
    std::string programa(const EfectosPantalla::Efecto& efecto);
    // Lee el fragment y lo registra en el gestor. false si no se pudo leer.
    bool cargar(Archivo& archivo);
};

}  // namespace Rendering

#endif  // PASADAEFECTOS_H
