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
#ifndef ADAPTADOR_FLUJO_H
#define ADAPTADOR_FLUJO_H

// Puente entre los flujos de Component::serializeComponent /
// deserializeComponent y los codecs de FunshiEngineSceneSerialization.
// Los componentes que ya usan la biblioteca escriben con un Escritor y leen
// con un Lector; la firma de Component no cambia.

#include <cstddef>
#include <istream>
#include <ostream>
#include <ios>
#include <iterator>

#include "funshi/escena/Bytes.h"

namespace AdaptadorFlujo {

namespace detalle {

// Fin del payload que acota las lecturas de `leer` sobre un flujo. `flujo`
// nulo significa sin limite: se lee hasta el final, como en v1.
struct LimiteLectura {
    const std::istream* flujo = nullptr;
    std::streampos fin = std::streampos(-1);
};

inline LimiteLectura& limiteActual() {
    thread_local LimiteLectura limite;
    return limite;
}

}  // namespace detalle

// Mientras vive, `leer` sobre `flujo` copia solo hasta la posicion absoluta
// `fin` (el final del payload del componente en FOB2 v2) en lugar de hasta el
// final del flujo. Con `flujo` nulo no hay limite. Al destruirse restaura el
// limite anterior, asi que se puede anidar.
class LimitePayload {
public:
    LimitePayload(const std::istream* flujo, std::streampos fin) noexcept
        : previo_(detalle::limiteActual()) {
        detalle::limiteActual() = detalle::LimiteLectura{flujo, fin};
    }
    ~LimitePayload() { detalle::limiteActual() = previo_; }
    LimitePayload(const LimitePayload&) = delete;
    LimitePayload& operator=(const LimitePayload&) = delete;

private:
    detalle::LimiteLectura previo_;
};

// Vuelca lo escrito al flujo del .db.
inline void escribir(std::ostream* archivo, const funshi::escena::Escritor& out) {
    if (!archivo || out.tamano() == 0) return;
    archivo->write(reinterpret_cast<const char*>(out.datos().data()),
                   static_cast<std::streamsize>(out.tamano()));
}

// Lee desde la posicion actual del flujo hasta el final (o hasta el fin del
// payload si hay un LimitePayload activo para este flujo), decodifica con
// `decodificar(Lector&)` y deja el cursor justo despues de lo consumido, como
// si el componente hubiera leido directo del flujo. Si el bloque esta
// truncado o es invalido, el flujo queda en fallo (igual que una lectura corta
// del istream) y devuelve false.
template <class Decodificar>
bool leer(std::istream* archivo, Decodificar&& decodificar) {
    if (!archivo || !*archivo) return false;
    const std::streampos inicio = archivo->tellg();
    if (inicio == std::streampos(-1)) return false;
    funshi::escena::Bytes resto;
    const detalle::LimiteLectura& limite = detalle::limiteActual();
    if (limite.flujo == archivo && limite.fin != std::streampos(-1)) {
        const std::streamoff disponible = limite.fin - inicio;
        if (disponible > 0) {
            resto.resize(static_cast<std::size_t>(disponible));
            archivo->read(reinterpret_cast<char*>(resto.data()), disponible);
            resto.resize(static_cast<std::size_t>(archivo->gcount()));
        }
    } else {
        resto.assign(std::istreambuf_iterator<char>(*archivo),
                     std::istreambuf_iterator<char>());
    }
    archivo->clear();
    funshi::escena::Lector in(resto);
    decodificar(in);
    if (!in.ok()) {
        archivo->seekg(0, std::ios::end);
        archivo->setstate(std::ios::failbit);
        return false;
    }
    archivo->seekg(inicio + static_cast<std::streamoff>(in.posicion()));
    return true;
}

}  // namespace AdaptadorFlujo

#endif
