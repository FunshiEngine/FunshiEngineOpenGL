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
// Pruebas headless de los controles del Inspector (GUI/Widgets). Solo
// necesitan el contexto de ImGui, sin backends: se dibujan cuadros enteros y
// se mira la geometria y el estado que dejan.

#include <imgui.h>
#include <imgui_internal.h>

#include <cmath>
#include <iostream>

#include "../FunshiEngineGL/src/GUI/Widgets/Widgets.h"

namespace {
int total = 0;
int fallos = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        ++total;                                                              \
        if (!(cond)) {                                                        \
            ++fallos;                                                         \
            std::cout << "FALLO: " << msg << " (linea " << __LINE__ << ")"    \
                      << std::endl;                                           \
        }                                                                     \
    } while (0)

bool cerca(float a, float b, float tol = 0.51f) { return std::fabs(a - b) <= tol; }

void crearContexto() {
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    // Mismo contrato que el backend del motor: el atlas lo arma ImGui.
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    io.DisplaySize = ImVec2(1280.0f, 720.0f);
    io.DeltaTime = 1.0f / 60.0f;
    io.IniFilename = nullptr;
}

// Corre un cuadro con una ventana fija de 400 px y el cuerpo dado.
template <typename F>
void cuadro(F&& cuerpo) {
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f));
    ImGui::SetNextWindowSize(ImVec2(400.0f, 600.0f));
    ImGui::Begin("Inspector de prueba", nullptr, ImGuiWindowFlags_NoSavedSettings);
    cuerpo();
    ImGui::End();
    ImGui::Render();
}

void laCajaDevuelveLaCabeceraComoUltimoItem() {
    crearContexto();
    bool ok = false;
    cuadro([&] {
        ImGui::PushID("caja");
        const ImGuiID cabecera = ImGui::GetID("##cabecera");
        ImGui::PopID();
        const Widgets::ResultadoCaja r = Widgets::comenzarCaja("Transformacion", "caja");
        ok = ImGui::GetItemID() == cabecera;
        if (r.abierta) ImGui::TextUnformatted("contenido");
        Widgets::terminarCaja();
    });
    CHECK(ok, "despues de comenzarCaja el ultimo item es la cabecera (menu contextual y arrastre)");
    ImGui::DestroyContext();
}

void laCajaRespetaElEstadoInicialYForzado() {
    crearContexto();
    bool abiertaPorDefecto = false, cerradaPorDefecto = true, forzada = false;
    cuadro([&] {
        abiertaPorDefecto = Widgets::comenzarCaja("A", "a").abierta;
        Widgets::terminarCaja();
        Widgets::OpcionesCaja cerrada;
        cerrada.abiertaPorDefecto = false;
        cerradaPorDefecto = Widgets::comenzarCaja("B", "b", cerrada).abierta;
        Widgets::terminarCaja();
        Widgets::OpcionesCaja forzar;
        forzar.abiertaPorDefecto = false;
        forzar.forzarAbierta = true;
        forzada = Widgets::comenzarCaja("C", "c", forzar).abierta;
        Widgets::terminarCaja();
    });
    CHECK(abiertaPorDefecto, "una caja nueva arranca abierta");
    CHECK(!cerradaPorDefecto, "abiertaPorDefecto = false la deja cerrada");
    CHECK(forzada, "forzarAbierta la abre aunque estuviera cerrada");
    ImGui::DestroyContext();
}

void elContenidoDeLaCajaTerminaAntesDelBorde() {
    crearContexto();
    float bordeVentana = 0.0f, bordeDentro = 0.0f, bordeAnidado = 0.0f, bordeDespues = 0.0f;
    cuadro([&] {
        bordeVentana = Widgets::bordeDerecho();
        if (Widgets::comenzarCaja("Afuera", "afuera").abierta) {
            bordeDentro = Widgets::bordeDerecho();
            if (Widgets::comenzarCaja("Adentro", "adentro").abierta)
                bordeAnidado = Widgets::bordeDerecho();
            Widgets::terminarCaja();
        }
        Widgets::terminarCaja();
        bordeDespues = Widgets::bordeDerecho();
    });
    CHECK(bordeDentro < bordeVentana, "el contenido de la caja deja un margen a la derecha");
    CHECK(bordeAnidado < bordeDentro, "una caja anidada deja su propio margen");
    CHECK(cerca(bordeDespues, bordeVentana), "al cerrar la caja el borde vuelve al de la ventana");
    ImGui::DestroyContext();
}

void lasCajasAnidadasNoDejanCanalesAbiertos() {
    crearContexto();
    int canales = -1;
    cuadro([&] {
        for (int i = 0; i < 3; ++i) {
            ImGui::PushID(i);
            if (Widgets::comenzarCaja("Externa", "e").abierta) {
                Widgets::comenzarCaja("Interna", "i");
                Widgets::terminarCaja();
            }
            Widgets::terminarCaja();
            ImGui::PopID();
        }
        canales = ImGui::GetWindowDrawList()->_Splitter._Count;
    });
    CHECK(canales <= 1, "despues de las cajas la lista de dibujo queda sin dividir");
    ImGui::DestroyContext();
}

void laEtiquetaOcupaElTreintaYOchoPorCiento() {
    crearContexto();
    float inicio = 0.0f, valor = 0.0f, borde = 0.0f;
    cuadro([&] {
        inicio = ImGui::GetCursorScreenPos().x;
        borde = Widgets::bordeDerecho();
        Widgets::etiqueta("Posicion");
        valor = ImGui::GetCursorScreenPos().x;
        ImGui::NewLine();
    });
    const float esperado = std::floor(inicio + (borde - inicio) * Widgets::kProporcionEtiqueta);
    CHECK(cerca(valor, esperado), "la columna del valor empieza al 38% del ancho");
    ImGui::DestroyContext();
}

void elVectorLlenaLaFilaHastaElBorde() {
    crearContexto();
    float borde = 0.0f, fin = 0.0f, finOtraFila = 0.0f;
    float pos[3] = {1.0f, 2.0f, 3.0f};
    float esc[3] = {1.0f, 1.0f, 1.0f};
    cuadro([&] {
        borde = Widgets::bordeDerecho();
        Widgets::campoVector3("Posicion", pos);
        fin = ImGui::GetItemRectMax().x;
        Widgets::campoVector3("Escala con nombre largo", esc);
        finOtraFila = ImGui::GetItemRectMax().x;
    });
    CHECK(cerca(fin, borde), "el campo Z termina en el borde derecho");
    CHECK(cerca(fin, finOtraFila), "dos filas de vectores terminan alineadas");
    ImGui::DestroyContext();
}

void losEjesTienenColorYEnGrisesSiguenDistinguiendose() {
    crearContexto();
    ImGui::StyleColorsDark();
    const ImU32 x = Widgets::colorEje(0), y = Widgets::colorEje(1), z = Widgets::colorEje(2);
    CHECK(x != y && y != z && x != z, "X, Y y Z tienen colores distintos");
    const ImVec4 rojo = ImGui::ColorConvertU32ToFloat4(x);
    CHECK(rojo.x > rojo.y && rojo.x > rojo.z, "X es rojizo");
    ImGui::GetStyle().Colors[ImGuiCol_CheckMark] = ImVec4(0.8f, 0.8f, 0.8f, 1.0f);
    const ImVec4 gx = ImGui::ColorConvertU32ToFloat4(Widgets::colorEje(0));
    const ImVec4 gz = ImGui::ColorConvertU32ToFloat4(Widgets::colorEje(2));
    CHECK(cerca(gx.x, gx.y, 0.01f) && cerca(gx.y, gx.z, 0.01f), "en blanco y negro X es gris");
    CHECK(!cerca(gx.x, gz.x, 0.1f), "en blanco y negro X y Z se distinguen por el tono");
    ImGui::DestroyContext();
}

void elRangoNoDejaElMaximoDebajoDelMinimo() {
    crearContexto();
    float minimo = 5.0f, maximo = 2.0f;
    float borde = 0.0f, fin = 0.0f;
    cuadro([&] {
        borde = Widgets::bordeDerecho();
        Widgets::campoRango("Vida", &minimo, &maximo);
        fin = ImGui::GetItemRectMax().x;
    });
    CHECK(maximo >= minimo, "el maximo del rango no queda debajo del minimo");
    CHECK(cerca(fin, borde), "el campo del maximo termina en el borde derecho");
    ImGui::DestroyContext();
}

void elSegmentadoLlenaLaFilaYNoCambiaSinClic() {
    crearContexto();
    const char* modos[] = {"Pincel", "Borrador", "Relleno", "Rectangulo"};
    int elegido = 2;
    bool cambio = true;
    float inicio = 0.0f, primero = 0.0f, borde = 0.0f, fin = 0.0f, y1 = 0.0f, y2 = 0.0f;
    cuadro([&] {
        inicio = ImGui::GetCursorScreenPos().x;
        borde = Widgets::bordeDerecho();
        cambio = Widgets::segmentado(modos, 4, &elegido, 2);
        fin = ImGui::GetItemRectMax().x;
        y2 = ImGui::GetItemRectMin().y;
    });
    cuadro([&] {
        primero = ImGui::GetCursorScreenPos().x;
        y1 = ImGui::GetCursorScreenPos().y;
        Widgets::segmentado(modos, 4, &elegido, 2);
    });
    CHECK(!cambio, "sin clic el segmentado no informa cambios");
    CHECK(elegido == 2, "sin clic la opcion elegida queda igual");
    CHECK(cerca(primero, inicio), "el primer boton empieza en el borde izquierdo");
    CHECK(cerca(fin, borde), "el ultimo boton termina en el borde derecho");
    CHECK(y2 > y1, "con dos columnas, los botones siguen en una segunda fila");
    ImGui::DestroyContext();
}

void elVectorSinEtiquetaUsaTodoElAncho() {
    crearContexto();
    float pos[3] = {0.0f, 0.0f, 0.0f};
    float borde = 0.0f, finSin = 0.0f, zSin = 0.0f, zCon = 0.0f;
    cuadro([&] {
        borde = Widgets::bordeDerecho();
        Widgets::campoVector(nullptr, pos, 3);
        finSin = ImGui::GetItemRectMax().x;
        zSin = ImGui::GetItemRectMin().x;
        Widgets::campoVector3("Posicion", pos);
        zCon = ImGui::GetItemRectMin().x;
    });
    CHECK(cerca(finSin, borde), "sin etiqueta el vector igual termina en el borde");
    CHECK(zSin < zCon - 20.0f, "sin etiqueta los ejes ocupan tambien la columna de etiquetas");
    ImGui::DestroyContext();
}

void elDeslizadorDejaElNumeroAparteYNoCambiaSinTocar() {
    crearContexto();
    float valor = 0.5f;
    float borde = 0.0f, finBarra = 0.0f, inicioNumero = 0.0f, finNumero = 0.0f;
    bool cambio = true;
    cuadro([&] {
        borde = Widgets::bordeDerecho();
        cambio = Widgets::campoDeslizador("Fuerza", &valor, 0.0f, 1.0f).cambio;
        finNumero = ImGui::GetItemRectMax().x;
        inicioNumero = ImGui::GetItemRectMin().x;
    });
    cuadro([&] {
        Widgets::etiqueta("Fuerza");
        finBarra = ImGui::GetCursorScreenPos().x;
    });
    CHECK(!cambio, "sin tocarlo el deslizador no informa cambios");
    CHECK(cerca(valor, 0.5f), "sin tocarlo el valor queda igual");
    CHECK(cerca(finNumero, borde), "el numero termina en el borde derecho");
    CHECK(inicioNumero > finBarra + 20.0f, "el numero va aparte, a la derecha de la barra");
    ImGui::DestroyContext();
}

void elSegmentadoConAnchoNoLlenaLaFila() {
    crearContexto();
    const char* modos[] = {"Mover", "Rotar", "Escalar"};
    int elegido = 0;
    float inicio = 0.0f, fin = 0.0f, borde = 0.0f;
    cuadro([&] {
        inicio = ImGui::GetCursorScreenPos().x;
        borde = Widgets::bordeDerecho();
        Widgets::segmentado(modos, 3, &elegido, 0, 150.0f);
        fin = ImGui::GetItemRectMax().x;
    });
    CHECK(cerca(fin, inicio + 150.0f), "con ancho, el grupo termina donde se pidio");
    CHECK(fin < borde - 20.0f, "con ancho, el grupo deja lugar a la derecha");
    ImGui::DestroyContext();
}

}  // namespace

int main() {
    laCajaDevuelveLaCabeceraComoUltimoItem();
    laCajaRespetaElEstadoInicialYForzado();
    elContenidoDeLaCajaTerminaAntesDelBorde();
    lasCajasAnidadasNoDejanCanalesAbiertos();
    laEtiquetaOcupaElTreintaYOchoPorCiento();
    elVectorLlenaLaFilaHastaElBorde();
    losEjesTienenColorYEnGrisesSiguenDistinguiendose();
    elRangoNoDejaElMaximoDebajoDelMinimo();
    elSegmentadoLlenaLaFilaYNoCambiaSinClic();
    elVectorSinEtiquetaUsaTodoElAncho();
    elDeslizadorDejaElNumeroAparteYNoCambiaSinTocar();
    elSegmentadoConAnchoNoLlenaLaFila();
    std::cout << (total - fallos) << "/" << total << " pruebas de widgets OK" << std::endl;
    return fallos == 0 ? 0 : 1;
}
