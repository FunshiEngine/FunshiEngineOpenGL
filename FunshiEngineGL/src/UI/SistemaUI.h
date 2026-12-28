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
#ifndef SISTEMAUI_H
#define SISTEMAUI_H

#include <cstddef>
#include <string>
#include <vector>

#include "EntradaUI.h"
#include "LienzoUI.h"

// Estado de interaccion de los widgets de un lienzo: que widget tiene el
// raton encima, cual esta pulsado y cual se pulso en el frame actual.
//
// Es logica pura (sin OpenGL, glm ni ImGui): el motor le pasa la posicion del
// raton y el lienzo ya colocado, y el sistema responde. El estado de un frame
// (el flanco de pulsacion) se reinicia en cada llamada a `actualizar`.
class SistemaUI {
public:
    // Actualiza el estado de interaccion. `lienzo` debe tener su layout ya
    // calculado (llamar a `LienzoUI::layout` antes).
    void actualizar(const LienzoUI& lienzo, const EntradaUI& entrada);

    // Sincronizacion de controles nativos (Deslizador, Casilla, Desplegable):
    // devuelve true si el valor cambio por interaccion del usuario este frame.
    bool valorCambio(const std::string& id) const;
    float valorActual(const std::string& id, float porDefecto = 0.0f) const;
    bool marcadoActual(const std::string& id, bool porDefecto = false) const;
    int indiceSeleccionadoActual(const std::string& id, int porDefecto = 0) const;
    bool desplegableAbierto(const std::string& id) const;
    bool desplegableAbiertoIndice(std::size_t indice) const;
    int opcionSobreIndice(std::size_t indice) const;
    float valorDeslizadorIndice(std::size_t indice, float respaldo) const;
    bool marcadoCasillaIndice(std::size_t indice, bool respaldo) const;
    int seleccionDesplegableIndice(std::size_t indice, int respaldo) const;

    // Si el raton esta encima del widget con ese identificador.
    bool estaSobre(const std::string& id) const;
    // Si el raton esta encima del widget que ocupa ese indice de la lista.
    bool sobreIndice(std::size_t indice) const;
    // Si el boton izquierdo se mantiene pulsado sobre ese widget.
    bool estaPulsado(const std::string& id) const;
    // Si el boton izquierdo se mantiene pulsado sobre el widget de ese indice.
    bool pulsadoIndice(std::size_t indice) const;
    // Si algun widget del lienzo esta siendo sostenido por algun puntero.
    bool hayAlgunPulsado() const noexcept {
        for (const Estado& e : estados_) {
            if (e.pulsado) return true;
        }
        return false;
    }
    // Si ese widget recibio el clic en el frame actual (flanco de pulsacion).
    bool fuePulsado(const std::string& id) const;

    // Si el raton esta encima de algun widget interactivo. Sirve para que el
    // juego no siga girando la camara con el raton mientras esta sobre un
    // boton del HUD.
    bool hayInteractivoSobre() const { return interactivoSobre_; }

    // Si el raton esta encima de un widget que lo tapa (un panel o una imagen
    // que bloquea el raton) o de uno interactivo. El juego no usa el clic
    // mientras sea asi.
    bool ratonTapado() const { return ratonTapado_; }

    // Identificador del widget interactivo que tiene el raton encima (vacio
    // si no hay ninguno).
    const std::string& interactivoSobre() const { return idInteractivoSobre_; }

    // Identificador del primer widget pulsado en el frame actual (vacio si ninguno).
    std::string idPulsado() const {
        for (std::size_t i = 0; i < estados_.size() && i < ids_.size(); ++i) {
            if (estados_[i].pulsaEsteFrame) return ids_[i];
        }
        return {};
    }

    // Identificadores de todos los widgets pulsados en el frame actual (multi-touch).
    std::vector<std::string> idsPulsados() const {
        std::vector<std::string> salida;
        for (std::size_t i = 0; i < estados_.size() && i < ids_.size(); ++i) {
            if (estados_[i].pulsaEsteFrame) salida.push_back(ids_[i]);
        }
        return salida;
    }

    // Devuelve una copia de `entrada` excluyendo los punteros que fueron
    // tapados por este sistema en la ultima llamada a `actualizar`, para pasar
    // el resto a capas o canvases inferiores sin bloquear dedos independientes.
    EntradaUI filtrarNoTapados(const EntradaUI& entrada) const;

    // Borra los flancos de pulsacion (los "pulsado en este frame").
    void limpiarClics();

private:
    // Estado de un widget: el indice en el vector es el del widget en la
    // lista del lienzo.
    struct Estado {
        bool sobre = false;
        bool pulsado = false;
        bool pulsaEsteFrame = false;
        bool valorCambioEsteFrame = false;
        bool tieneValor = false;
        float valor = 0.0f;
        bool marcada = false;
        int indiceSeleccionado = 0;
        bool abierto = false;
        int opcionSobre = -1;
    };

    // Indice del widget con ese identificador dentro de la lista, o
    // `kNoEncontrado` si no hay ninguno.
    std::size_t indiceDeEstado(const std::string& id) const;

    std::vector<Estado> estados_;
    // Identificador de cada widget, en el mismo orden que los estados: es lo
    // que permite preguntar por un widget concreto ("vida", "botonStart") sin
    // que quien consulta conozca la posicion en la lista.
    std::vector<std::string> ids_;
    std::string idInteractivoSobre_;
    std::string idArrastrando_;
    std::string idDesplegableAbierto_;
    bool interactivoSobre_ = false;
    bool ratonTapado_ = false;
    std::vector<bool> punterosTapados_;
    bool usoVectorPunteros_ = false;
};

#endif // SISTEMAUI_H
