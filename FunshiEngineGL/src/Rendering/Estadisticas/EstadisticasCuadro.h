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
#ifndef ESTADISTICASCUADRO_H
#define ESTADISTICASCUADRO_H

#include "../Backend/CapacidadesGrafico.h"
#include <array>
#include <cstdint>

// Contadores de rendimiento por cuadro: cuanto se dibuja, cuanto se descarta
// y cuanto tarda el dibujo y la fisica. Se llenan desde el hilo principal
// (backend, SceneRenderer, fisica) y se leen en el overlay del viewport y en
// el comando `stats` del canal de control.
namespace Rendering {

enum class MotivoDescarte : int { Frustum = 0, Distancia, Tamano, Oclusion, Cantidad };

struct EstadisticasFisica {
    int cuerposActivos = 0;
    int cuerposDormidos = 0;
    int paresFaseAncha = 0;
    bool alTopeSubpasos = false;
};

struct EstadisticasCuadro {
    // Dibujo de la escena (las vistas previas del editor van en "otros").
    std::uint32_t llamadasDibujo = 0;
    std::uint64_t triangulos = 0;
    std::uint32_t objetosDibujados = 0;
    std::array<std::uint32_t, static_cast<int>(MotivoDescarte::Cantidad)> descartados{};
    std::uint32_t instancias = 0;
    // Lotes estaticos combinados (dibujado.loteEstatico) y objetos agrupados en ellos.
    std::uint32_t lotesEstaticos = 0;
    std::uint32_t objetosEnLoteEstatico = 0;
    // Impostores 3D (carteles ortograficos con mapa de normales) dibujados y horneados.
    std::uint32_t impostoresDibujados = 0;
    std::uint32_t impostoresHorneados = 0;
    // Pedazos de mallas grandes (dibujado.clusteres) dibujados y descartados.
    std::uint32_t clusteresDibujados = 0;
    std::uint32_t clusteresDescartados = 0;
    std::uint32_t mapasSombra = 0;
    // Pasadas que no hizo falta dibujar: el mapa del cuadro anterior servia.
    std::uint32_t mapasSombraReutilizados = 0;
    // Pasadas donde el mapa estatico se copio por blit y solo se redibujaron
    // los objetos dinamicos encima.
    std::uint32_t mapasSombraEstaticosReutilizados = 0;
    std::uint32_t mallasEnSombra = 0;
    // Lo que se dibuja fuera de la escena (vistas previas, taller de efectos).
    std::uint32_t llamadasDibujoOtros = 0;
    std::uint64_t triangulosOtros = 0;
    // Tiempos de CPU en milisegundos.
    float msDibujo = 0.0f;
    float msFisica = 0.0f;
    float msCuadro = 0.0f;
    EstadisticasFisica fisica;

    std::uint32_t totalDescartados() const noexcept;
};

class Estadisticas {
public:
    static Estadisticas& global() noexcept;

    // Empieza un cuadro nuevo: lo acumulado pasa a ser el ultimo cuadro y se
    // suma al promedio. msCuadro es la duracion del cuadro que termina.
    void cerrarCuadro(float msCuadro) noexcept;

    // Dibujos: cuentan para la escena mientras haya una pasada de escena
    // abierta, y para "otros" fuera de ella.
    void registrarDibujo(std::uint64_t triangulos) noexcept;
    void abrirPasadaEscena() noexcept { ++pasadaEscena_; }
    void cerrarPasadaEscena() noexcept {
        if (pasadaEscena_ > 0) --pasadaEscena_;
    }
    bool enPasadaEscena() const noexcept { return pasadaEscena_ > 0; }

    void registrarObjetoDibujado(std::uint32_t n = 1) noexcept { actual_.objetosDibujados += n; }
    void registrarDescarte(MotivoDescarte motivo) noexcept;
    void registrarInstancias(std::uint32_t n) noexcept { actual_.instancias += n; }
    void registrarLoteEstatico(std::uint32_t objetosAgrupados) noexcept {
        ++actual_.lotesEstaticos;
        actual_.objetosEnLoteEstatico += objetosAgrupados;
    }
    void registrarImpostores(std::uint32_t dibujados,
                             std::uint32_t horneados = 0) noexcept {
        actual_.impostoresDibujados += dibujados;
        actual_.impostoresHorneados += horneados;
    }
    void registrarClusteres(std::uint32_t dibujados, std::uint32_t descartados) noexcept {
        actual_.clusteresDibujados += dibujados;
        actual_.clusteresDescartados += descartados;
    }
    // Una pasada de profundidad (un mapa, o una cara de un cubemap).
    void registrarMapaSombra() noexcept { ++actual_.mapasSombra; }
    void registrarMapaSombraReutilizado(std::uint32_t pasadas = 1) noexcept {
        actual_.mapasSombraReutilizados += pasadas;
    }
    void registrarMapaSombraEstaticoReutilizado(std::uint32_t pasadas = 1) noexcept {
        actual_.mapasSombraEstaticosReutilizados += pasadas;
    }
    void sumarMallasEnSombra(std::uint32_t n) noexcept { actual_.mallasEnSombra += n; }
    void sumarMsDibujo(float ms) noexcept { actual_.msDibujo += ms; }
    void sumarMsFisica(float ms) noexcept { actual_.msFisica += ms; }
    void fijarFisica(const EstadisticasFisica& f) noexcept { actual_.fisica = f; }
    // Lo que ofrece el contexto grafico (se fija al crearlo; reiniciar no lo borra).
    void fijarCapacidades(const CapacidadesGrafico& c) noexcept { capacidades_ = c; }
    const CapacidadesGrafico& capacidades() const noexcept { return capacidades_; }

    const EstadisticasCuadro& ultimo() const noexcept { return ultimo_; }
    // Promedio de los ultimos kVentana cuadros (o de los que haya).
    EstadisticasCuadro promedio() const noexcept;
    int cuadrosEnPromedio() const noexcept { return cantidad_; }
    std::uint64_t cuadrosTotales() const noexcept { return totales_; }

    void reiniciar() noexcept;

    static constexpr int kVentana = 60;

private:
    EstadisticasCuadro actual_;
    EstadisticasCuadro ultimo_;
    std::array<EstadisticasCuadro, kVentana> historial_{};
    int siguiente_ = 0;
    int cantidad_ = 0;
    int pasadaEscena_ = 0;
    std::uint64_t totales_ = 0;
    CapacidadesGrafico capacidades_;
};

// Mide el tiempo de un bloque y lo suma al dibujo o a la fisica.
class CronometroEstadisticas {
public:
    enum class Destino { Dibujo, Fisica };
    explicit CronometroEstadisticas(Destino destino) noexcept;
    ~CronometroEstadisticas();
    CronometroEstadisticas(const CronometroEstadisticas&) = delete;
    CronometroEstadisticas& operator=(const CronometroEstadisticas&) = delete;

private:
    Destino destino_;
    std::int64_t inicio_;
};

}  // namespace Rendering

#endif  // ESTADISTICASCUADRO_H
