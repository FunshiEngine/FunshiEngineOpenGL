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
#include "EstadisticasCuadro.h"

#include <chrono>

namespace Rendering {

std::uint32_t EstadisticasCuadro::totalDescartados() const noexcept {
    std::uint32_t total = 0;
    for (std::uint32_t d : descartados) total += d;
    return total;
}

Estadisticas& Estadisticas::global() noexcept {
    static Estadisticas instancia;
    return instancia;
}

void Estadisticas::cerrarCuadro(float msCuadro) noexcept {
    actual_.msCuadro = msCuadro;
    ultimo_ = actual_;
    historial_[static_cast<std::size_t>(siguiente_)] = actual_;
    siguiente_ = (siguiente_ + 1) % kVentana;
    if (cantidad_ < kVentana) ++cantidad_;
    ++totales_;
    actual_ = EstadisticasCuadro();
    // La fisica no corre en todos los cuadros: se conserva el ultimo estado.
    actual_.fisica = ultimo_.fisica;
    pasadaEscena_ = 0;
}

void Estadisticas::registrarDibujo(std::uint64_t triangulos) noexcept {
    if (pasadaEscena_ > 0) {
        ++actual_.llamadasDibujo;
        actual_.triangulos += triangulos;
    } else {
        ++actual_.llamadasDibujoOtros;
        actual_.triangulosOtros += triangulos;
    }
}

void Estadisticas::registrarDescarte(MotivoDescarte motivo) noexcept {
    const int i = static_cast<int>(motivo);
    if (i >= 0 && i < static_cast<int>(MotivoDescarte::Cantidad))
        ++actual_.descartados[static_cast<std::size_t>(i)];
}

EstadisticasCuadro Estadisticas::promedio() const noexcept {
    EstadisticasCuadro p;
    if (cantidad_ == 0) return p;
    double clDib = 0, clDesc = 0;
    double lotesEst = 0, objsLoteEst = 0;
    double impDib = 0, impHorn = 0;
    double llamadas = 0, tris = 0, objetos = 0, inst = 0, mapas = 0, reutilizados = 0,
           estReutilizados = 0, enSombra = 0, otros = 0, trisOtros = 0, msD = 0, msF = 0,
           msC = 0;
    std::array<double, static_cast<int>(MotivoDescarte::Cantidad)> desc{};
    for (int i = 0; i < cantidad_; ++i) {
        const EstadisticasCuadro& c = historial_[static_cast<std::size_t>(i)];
        llamadas += c.llamadasDibujo;
        tris += static_cast<double>(c.triangulos);
        objetos += c.objetosDibujados;
        inst += c.instancias;
        lotesEst += c.lotesEstaticos;
        objsLoteEst += c.objetosEnLoteEstatico;
        impDib += c.impostoresDibujados;
        impHorn += c.impostoresHorneados;
        clDib += c.clusteresDibujados;
        clDesc += c.clusteresDescartados;
        mapas += c.mapasSombra;
        reutilizados += c.mapasSombraReutilizados;
        estReutilizados += c.mapasSombraEstaticosReutilizados;
        enSombra += c.mallasEnSombra;
        otros += c.llamadasDibujoOtros;
        trisOtros += static_cast<double>(c.triangulosOtros);
        msD += c.msDibujo;
        msF += c.msFisica;
        msC += c.msCuadro;
        for (std::size_t m = 0; m < desc.size(); ++m) desc[m] += c.descartados[m];
    }
    const double n = cantidad_;
    const auto entero = [n](double v) { return static_cast<std::uint32_t>(v / n + 0.5); };
    p.llamadasDibujo = entero(llamadas);
    p.triangulos = static_cast<std::uint64_t>(tris / n + 0.5);
    p.objetosDibujados = entero(objetos);
    p.instancias = entero(inst);
    p.lotesEstaticos = entero(lotesEst);
    p.objetosEnLoteEstatico = entero(objsLoteEst);
    p.impostoresDibujados = entero(impDib);
    p.impostoresHorneados = entero(impHorn);
    p.clusteresDibujados = entero(clDib);
    p.clusteresDescartados = entero(clDesc);
    p.mapasSombra = entero(mapas);
    p.mapasSombraReutilizados = entero(reutilizados);
    p.mapasSombraEstaticosReutilizados = entero(estReutilizados);
    p.mallasEnSombra = entero(enSombra);
    p.llamadasDibujoOtros = entero(otros);
    p.triangulosOtros = static_cast<std::uint64_t>(trisOtros / n + 0.5);
    for (std::size_t m = 0; m < desc.size(); ++m) p.descartados[m] = entero(desc[m]);
    p.msDibujo = static_cast<float>(msD / n);
    p.msFisica = static_cast<float>(msF / n);
    p.msCuadro = static_cast<float>(msC / n);
    p.fisica = ultimo_.fisica;
    return p;
}

void Estadisticas::reiniciar() noexcept {
    const CapacidadesGrafico capacidades = capacidades_;
    *this = Estadisticas();
    capacidades_ = capacidades;
}

namespace {
std::int64_t ahoraNs() noexcept {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}
}  // namespace

CronometroEstadisticas::CronometroEstadisticas(Destino destino) noexcept
    : destino_(destino), inicio_(ahoraNs()) {}

CronometroEstadisticas::~CronometroEstadisticas() {
    const float ms = static_cast<float>(ahoraNs() - inicio_) / 1.0e6f;
    if (destino_ == Destino::Dibujo) Estadisticas::global().sumarMsDibujo(ms);
    else Estadisticas::global().sumarMsFisica(ms);
}

}  // namespace Rendering
