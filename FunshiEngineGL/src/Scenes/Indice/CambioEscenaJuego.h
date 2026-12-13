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
#ifndef CAMBIO_ESCENA_JUEGO_H
#define CAMBIO_ESCENA_JUEGO_H

#include <functional>
#include <string>

#include "CatalogoEscenasJuego.h"

// ============================================================================
// Las escenas de un juego en marcha y el cambio que piden los scripts: cual
// esta abierta, cual era la del inicio y cual se pidio para el final del
// frame. Solo vale el primer pedido de cada frame: el segundo devuelve false
// y queda avisado en el log, asi dos scripts no se pisan sin enterarse.
// Modulo puro: sin GL ni editor (GameScene carga los archivos).
// ============================================================================
class CambioEscenaJuego {
public:
    // Dice si se puede abrir esa escena (por ejemplo, si tiene archivos).
    using Disponible = std::function<bool(const CatalogoEscenasJuego::Escena&)>;

    void fijarDisponible(Disponible disponible) { disponible_ = std::move(disponible); }

    // Empieza un juego con esas escenas; la abierta es catalogo.actual.
    void iniciar(CatalogoEscenasJuego::Catalogo catalogo);
    // Termina el juego: sin escenas ni pedidos.
    void terminar();
    bool enJuego() const noexcept { return enJuego_; }

    // Pide pasar a esa escena (nombre sin distinguir mayusculas, o id) al
    // terminar el frame. Tambien sirve la escena abierta: se vuelve a cargar.
    bool solicitar(const std::string& nombreOId);
    bool solicitarIndice(int indice);
    // Vuelve a cargar la escena abierta desde el principio.
    bool recargar();

    bool hayPendiente() const noexcept { return !pendiente_.empty(); }
    // El id pedido (vacio si no hay) y se olvida el pedido.
    std::string tomarPendiente();
    // GameScene la llama cuando la escena pedida quedo abierta.
    void fijarActual(const std::string& id) { actual_ = id; }

    const CatalogoEscenasJuego::Catalogo& catalogo() const noexcept { return catalogo_; }
    const std::string& inicioId() const noexcept { return inicio_; }
    const std::string& actualId() const noexcept { return actual_; }
    // "" si no hay escena abierta. Los textos valen hasta el proximo iniciar.
    const std::string& actualNombre() const;
    // -1 si no hay escena abierta.
    int actualIndice() const;
    int cantidad() const noexcept { return static_cast<int>(catalogo_.escenas.size()); }
    // "" fuera de rango.
    const std::string& nombre(int indice) const;
    // Nombre del id ("" si no existe).
    const std::string& nombreDe(const std::string& id) const;
    bool existe(const std::string& nombreOId) const;

private:
    CatalogoEscenasJuego::Catalogo catalogo_;
    std::string inicio_;
    std::string actual_;
    std::string pendiente_;
    bool enJuego_ = false;
    Disponible disponible_;
};

#endif
