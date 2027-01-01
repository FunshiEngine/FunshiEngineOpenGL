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
#ifndef NAVEGACION_NAVGRID2D_H
#define NAVEGACION_NAVGRID2D_H

#include <array>
#include <cstdint>
#include <utility>
#include <vector>

class PhysicsEngine;

// Rejilla de navegacion 2.5D con A* y suavizado por linea de vista sobre grid.
// Se hornea desde PhysicsEngine ignorando agentes dinamicos y tratando puertas
// ("Puerta") como pasos transitables con coste extra.
class NavGrid2D {
public:
    enum EstadoCelda : std::uint8_t {
        Bloqueada = 0,
        Libre = 1,
        Puerta = 2,
    };

    void limpiar() noexcept;
    bool valida() const noexcept { return ancho_ > 0 && alto_ > 0 && !celdas_.empty(); }

    bool hornear(PhysicsEngine& fisica,
                 float minX, float minZ, float maxX, float maxZ,
                 float tamCelda = 0.65f, float radioAgente = 0.40f,
                 float alturaReferencia = 0.0f);

    // Permite construir manualmente en pruebas unitarias sin Bullet.
    void configurarManual(float minX, float minZ, float tamCelda,
                          int ancho, int alto,
                          const std::vector<std::uint8_t>& estados,
                          float altura = 0.0f);

    int buscarCamino(float ax, float ay, float az,
                     float bx, float by, float bz,
                     std::vector<std::array<float, 3>>& outPuntos,
                     int maxPuntos = 64) const;

    int ancho() const noexcept { return ancho_; }
    int alto() const noexcept { return alto_; }
    float tamCelda() const noexcept { return tamCelda_; }
    std::uint8_t estadoCelda(int gx, int gz) const noexcept;

private:
    bool enRango(int gx, int gz) const noexcept {
        return gx >= 0 && gz >= 0 && gx < ancho_ && gz < alto_;
    }
    int idx(int gx, int gz) const noexcept { return gz * ancho_ + gx; }
    bool esTransitable(int gx, int gz) const noexcept {
        return enRango(gx, gz) && celdas_[static_cast<std::size_t>(idx(gx, gz))] != Bloqueada;
    }
    void mundoAGrid(float wx, float wz, int& gx, int& gz) const noexcept;
    void gridAMundo(int gx, int gz, float& wx, float& wy, float& wz) const noexcept;
    bool celdaLibreMasCercana(int& gx, int& gz, int radioMax = 6) const noexcept;
    bool lineaLibreEnGrid(int x0, int z0, int x1, int z1) const noexcept;
    void calcularCostesBorde();

    float minX_ = 0.0f;
    float minZ_ = 0.0f;
    float tamCelda_ = 0.65f;
    int ancho_ = 0;
    int alto_ = 0;
    std::vector<std::uint8_t> celdas_;
    std::vector<float> alturas_;
    std::vector<float> costeExtra_;

    // Memoria de trabajo de buscarCamino, reutilizada entre consultas (solo
    // conserva la capacidad; cada consulta la rellena desde cero). Las
    // consultas corren en el hilo principal.
    struct NodoAbierto {
        float f;
        int id;
        bool operator>(const NodoAbierto& o) const noexcept { return f > o.f; }
    };
    mutable std::vector<float> gScoreBusqueda_;
    mutable std::vector<int> padreBusqueda_;
    mutable std::vector<std::uint8_t> cerradoBusqueda_;
    mutable std::vector<NodoAbierto> abiertaBusqueda_;
    mutable std::vector<std::pair<int, int>> rutaCeldasBusqueda_;
    mutable std::vector<std::pair<int, int>> suavizadaBusqueda_;
};

#endif  // NAVEGACION_NAVGRID2D_H
