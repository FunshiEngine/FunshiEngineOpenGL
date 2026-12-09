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
#include <cmath>
#include <iostream>

#include "../FunshiEngineGL/src/GUI/SimuladorMovil/PerfilDispositivoMovil.h"

namespace {

int fallos = 0;

void check(bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "[FAIL] " << msg << '\n';
        ++fallos;
    }
}

void probarResolucionesYRotacion() {
    const auto& perfiles = SimuladorMovilUtil::perfilesPredefinidos();
    check(perfiles.size() == 5, "catalogo trae 5 perfiles moviles predefinidos");

    const PerfilDispositivoMovil& pixel = perfiles[1];
    const ResolucionMovil rH =
        SimuladorMovilUtil::calcularResolucionEfectiva(pixel, OrientacionMovil::Horizontal);
    const ResolucionMovil rV =
        SimuladorMovilUtil::calcularResolucionEfectiva(pixel, OrientacionMovil::Vertical);
    check(rH.ancho == 1200 && rH.alto == 540,
          "resolucion horizontal de Pixel 8 correcta");
    check(rV.ancho == 540 && rV.alto == 1200,
          "resolucion vertical intercambia ancho y alto");

    const SafeAreaMovil saH =
        SimuladorMovilUtil::calcularSafeAreaEfectiva(pixel, OrientacionMovil::Horizontal);
    const SafeAreaMovil saV =
        SimuladorMovilUtil::calcularSafeAreaEfectiva(pixel, OrientacionMovil::Vertical);
    check(saH.izquierda > 0.0f && saH.arriba == 0.0f,
          "safe area horizontal ubica el notch a la izquierda");
    check(saV.arriba == saH.izquierda && saV.izquierda == 0.0f,
          "safe area vertical rota el notch al borde superior");
}

void probarAjusteYMapeoTactil() {
    // Panel 1000x600 con telefono 1280x720 y margen 20px -> respeta aspecto 16:9 centrado.
    const RectPantallaSimulada rect =
        SimuladorMovilUtil::ajustarEnContenedor(100.0f, 50.0f, 1000.0f, 600.0f,
                                                1280, 720, 20.0f);
    check(rect.valida(), "rectangulo ajustado valido");
    const float aspecto = rect.ancho / rect.alto;
    check(std::fabs(aspecto - (1280.0f / 720.0f)) < 0.01f,
          "ajustarEnContenedor preserva exactamente la relacion de aspecto 16:9");
    check(rect.x >= 120.0f - 0.1f && rect.y >= 70.0f - 0.1f,
          "respeta el margen minimo de bisel");

    // Mapeo tactil: centro de la pantalla simulada -> (640, 360)
    float lx = 0.0f;
    float ly = 0.0f;
    const bool enCentro = SimuladorMovilUtil::mapearPuntoPantalla(
        rect.x + rect.ancho * 0.5f, rect.y + rect.alto * 0.5f,
        rect, 1280, 720, lx, ly);
    check(enCentro && std::fabs(lx - 640.0f) < 0.5f && std::fabs(ly - 360.0f) < 0.5f,
          "centro del telefono mapea exactamente al centro de la resolucion movil");

    // Punto fuera del rectangulo rechazado.
    const bool fuera = SimuladorMovilUtil::mapearPuntoPantalla(
        rect.x - 5.0f, rect.y + 10.0f, rect, 1280, 720, lx, ly);
    check(!fuera, "toque fuera del marco del telefono se ignora");
}

}  // namespace

int main() {
    probarResolucionesYRotacion();
    probarAjusteYMapeoTactil();
    if (fallos > 0) {
        std::cerr << fallos << " pruebas fallaron en simulador-telefono-tests\n";
        return 1;
    }
    std::cout << "[OK] simulador-telefono-tests\n";
    return 0;
}
