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
#ifndef ATLAS_FUENTE_H
#define ATLAS_FUENTE_H

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

// Atlas de glifos de una fuente TTF con campo de distancia (SDF). Lo usa el
// texto del Canvas en modo Camara y Mundo: un SDF se ve nitido a cualquier
// distancia, cosa que un mapa de bits del tamano de la pantalla no logra.
//
// Es CPU puro: arma los pixeles (un byte por pixel) y las medidas de cada
// glifo. Quien dibuja sube la imagen a la GPU una sola vez.
class AtlasFuente {
public:
    // Medidas de un glifo en pixeles del tamano base. La caja va relativa al
    // punto de la linea base donde esta la pluma, con la Y hacia abajo, e
    // incluye el margen del SDF.
    struct Glifo {
        float avance = 0.0f;
        float x0 = 0.0f, y0 = 0.0f, x1 = 0.0f, y1 = 0.0f;
        // Coordenadas de textura (0..1) de la caja; v crece hacia abajo en
        // la imagen.
        float u0 = 0.0f, v0 = 0.0f, u1 = 0.0f, v1 = 0.0f;
        bool visible = false;  // false: espacio (no tiene pixeles)
    };

    // Carga la fuente y arma el atlas con ASCII imprimible, Latin-1 y unos
    // signos de uso comun. `tamanoBase` es la altura de la linea en pixeles y
    // `margen` lo que se extiende el SDF fuera del contorno. Devuelve false si
    // el archivo no se puede leer o no es una fuente.
    bool cargar(const std::string& rutaTtf, float tamanoBase = 48.0f, int margen = 8);
    bool cargarDesdeMemoria(const std::vector<unsigned char>& ttf,
                            float tamanoBase = 48.0f, int margen = 8);

    bool valido() const { return !pixeles_.empty(); }

    // Glifo de un codigo Unicode. Si la fuente no lo tiene, el de '?'.
    const Glifo* glifo(std::uint32_t codigo) const;

    float tamanoBase() const { return tamanoBase_; }
    // Distancia de la parte de arriba de la linea a la linea base.
    float ascenso() const { return ascenso_; }
    int ancho() const { return ancho_; }
    int alto() const { return alto_; }
    const std::vector<unsigned char>& pixeles() const { return pixeles_; }
    // Codigos que tiene el atlas.
    std::vector<std::uint32_t> codigos() const;

    // Ancho en pixeles del texto en una linea con ese tamano.
    float anchoTexto(const std::string& textoUtf8, float tamano) const;

    // Siguiente codigo Unicode de un texto UTF-8 desde `i` (avanza `i`). Un
    // byte invalido se devuelve como U+FFFD.
    static std::uint32_t siguienteCodigo(const std::string& texto, std::size_t& i);

private:
    float tamanoBase_ = 48.0f;
    float ascenso_ = 0.0f;
    int ancho_ = 0;
    int alto_ = 0;
    std::vector<unsigned char> pixeles_;
    std::unordered_map<std::uint32_t, Glifo> glifos_;
};

#endif // ATLAS_FUENTE_H
