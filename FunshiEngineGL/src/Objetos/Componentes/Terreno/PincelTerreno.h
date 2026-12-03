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
#ifndef OBJETOS_PINCELTERRENO_H
#define OBJETOS_PINCELTERRENO_H

#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

#include "Terreno.h"

// Pinceles del terreno, sin editor ni GPU: modifican los datos del Terreno y
// marcan la region que cambiaron (el renderer y el collider la rehacen solos).
//
// Todo va en el espacio local del terreno: x en [0, ancho], z en [0, largo].
// El radio esta en unidades locales y la fuerza es "por segundo": cada pasada
// recibe el tiempo del frame, asi el pincel se comporta igual con cualquier
// cantidad de cuadros por segundo.

enum class ModoPincelTerreno {
    Subir,      // levanta el suelo
    Bajar,      // lo hunde
    Fijar,      // lleva el suelo a una altura (aplanar)
    Suavizar,   // promedia con los vecinos
    Pintar,     // aumenta el peso de una capa
    Hueco,      // perfora el terreno
    Tapar,      // cierra los huecos
};

struct OpcionesPincelTerreno {
    ModoPincelTerreno modo = ModoPincelTerreno::Subir;
    float radio = 8.0f;     // unidades locales
    float fuerza = 0.5f;    // 0..1
    float dureza = 0.5f;    // 0 = borde suave, 1 = disco parejo
    float altura = 0.0f;    // destino de Fijar, en unidades locales
    int capa = 0;           // capa de Pintar (indice en la lista de capas)
};

// Rectangulo inclusivo en las coordenadas propias de un mapa: vertices para
// las alturas, texels para el splatmap y celdas para los huecos.
using RectMapa = RegionTerreno;

// Lo que toco una pasada del pincel, por mapa.
struct ToquePincelTerreno {
    RectMapa alturas;
    RectMapa splat;
    RectMapa huecos;
    bool vacio() const { return alturas.vacia() && splat.vacia() && huecos.vacia(); }
};

namespace PincelTerreno {

// Peso del pincel a una distancia normalizada t = d / radio (1 en el centro,
// 0 desde el borde). La dureza es la parte del radio con peso pleno.
float peso(float t, float dureza);

// Una pasada del pincel centrada en (x, z), de dt segundos.
ToquePincelTerreno aplicar(Terreno& terreno, const OpcionesPincelTerreno& opciones, float x,
                           float z, float dt);

// Corta un rayo (espacio local) con la superficie del terreno, sin mirar los
// huecos. false si no lo toca. Con `alturas` (un heightmap de la misma
// resolucion, p. ej. el del terreno al empezar el trazo) corta esa superficie
// en lugar de la actual.
bool cortarRayo(const Terreno& terreno, const glm::vec3& origen, const glm::vec3& direccion,
                glm::vec3& punto, const std::vector<std::uint16_t>* alturas = nullptr);

}  // namespace PincelTerreno

// Parte de un mapa antes y despues de un trazo (para deshacer).
template <typename T>
struct ParcheMapa {
    RectMapa rect;
    int lado = 0;         // ancho de fila del mapa completo
    int canales = 1;
    std::vector<T> antes;
    std::vector<T> despues;
    bool vacio() const { return rect.vacia(); }
};

struct ParcheTerreno {
    int resolucion = 0;   // el parche solo vale para esta resolucion
    ParcheMapa<std::uint16_t> alturas;
    ParcheMapa<std::uint8_t> splat;
    ParcheMapa<std::uint8_t> huecos;
    bool vacio() const { return alturas.vacio() && splat.vacio() && huecos.vacio(); }
    std::size_t bytes() const;
};

// Un trazo del pincel (mouse abajo -> arriba). Antes de la primera pasada
// sobre un mapa guarda una copia de ese mapa; al terminar deja solo el
// rectangulo que cambio, antes y despues, y suelta la copia.
class TrazoTerreno {
public:
    bool activo() const { return activo_; }
    void empezar(const Terreno& terreno);
    // Pasada del pincel dentro del trazo.
    ToquePincelTerreno aplicar(Terreno& terreno, const OpcionesPincelTerreno& opciones, float x,
                               float z, float dt);
    ParcheTerreno terminar(const Terreno& terreno);
    void cancelar();
    // Alturas del terreno al empezar el trazo; nullptr si el trazo todavia no
    // las cambio (las del terreno son las de antes).
    const std::vector<std::uint16_t>* alturasIniciales() const {
        return activo_ && copiaAlturas_ ? &alturas_ : nullptr;
    }

private:
    bool activo_ = false;
    int resolucion_ = 0;
    std::vector<std::uint16_t> alturas_;
    std::vector<std::uint8_t> splat_;
    std::vector<std::uint8_t> huecos_;
    bool copiaAlturas_ = false;
    bool copiaSplat_ = false;
    bool copiaHuecos_ = false;
    ToquePincelTerreno tocado_;
};

// Escribe el parche (el estado de antes o el de despues) y marca la region.
// false si el terreno ya no tiene la resolucion del parche.
bool aplicarParche(Terreno& terreno, const ParcheTerreno& parche, bool antes);

#endif  // OBJETOS_PINCELTERRENO_H
