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
#include "HerramientaTilemap.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <optional>

#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>

#include "RayoPantalla.h"
#include "../Registro/SceneRegistry.h"
#include "../../Comandos/GestorComandos.h"
#include "../../Comandos/Tilemap/PintarTilesComando.h"
#include "../../Objetos/GameObject.h"
#include "../../Objetos/Componentes/Escena/CameraComponent.h"
#include "../../Objetos/Componentes/Escena/Transform.h"
#include "../../Objetos/Componentes/Juego2D/Tilemap.h"

namespace {

struct Matrices {
    glm::mat4 vistaProyeccion{1.f};
    glm::mat4 modelo{1.f};
    Rayo rayoLocal;
    bool rayoValido = false;
    VistaEscena vista;
};

// El mouse se cuenta desde la esquina de la vista de la escena y la proyeccion
// usa su proporcion.
bool calcular(CameraComponent* camara, GameObject* objeto, const Tilemap* tilemap,
              int indiceCapa, const VistaEscena& vistaEscena, Matrices& m) {
    Transform* global = objeto->getGlobalTransform();
    if (!camara || !global || !vistaEscena.valida()) return false;
    const ImGuiIO& io = ImGui::GetIO();
    m.vista = vistaEscena;
    float vista[16], proyeccion[16], modelo[16];
    camara->getViewMatrix(vista);
    camara->getProjectionMatrix(proyeccion, vistaEscena.aspecto());
    buildMatrixFromTransform(global, modelo);
    m.modelo = glm::make_mat4(modelo);
    if (tilemap && tilemap->capa(indiceCapa)) {
        float localCapa[16];
        tilemap->matrizLocalCapa(indiceCapa, localCapa);
        m.modelo = m.modelo * glm::make_mat4(localCapa);
    }
    m.vistaProyeccion = glm::make_mat4(proyeccion) * glm::make_mat4(vista);

    Rayo rayo;
    if (!RayoPantalla::desdePixel(io.MousePos.x - vistaEscena.x, io.MousePos.y - vistaEscena.y,
                                  vistaEscena.ancho, vistaEscena.alto, glm::make_mat4(vista),
                                  glm::make_mat4(proyeccion), rayo))
        return true;
    const glm::mat4 inversa = glm::inverse(m.modelo);
    m.rayoLocal.origen = glm::vec3(inversa * glm::vec4(rayo.origen, 1.f));
    const glm::vec3 dir = glm::vec3(inversa * glm::vec4(rayo.direccion, 0.f));
    if (glm::length(dir) < 1e-6f) return true;
    m.rayoLocal.direccion = glm::normalize(dir);
    m.rayoValido = true;
    return true;
}

bool aPantalla(const Matrices& m, glm::vec3 local, ImVec2& salida) {
    const glm::vec4 clip = m.vistaProyeccion * m.modelo * glm::vec4(local, 1.f);
    if (clip.w <= 1e-6f) return false;
    salida.x = m.vista.x + (clip.x / clip.w * 0.5f + 0.5f) * m.vista.ancho;
    salida.y = m.vista.y + (1.f - (clip.y / clip.w * 0.5f + 0.5f)) * m.vista.alto;
    return true;
}

// Contorno del rectangulo de celdas [x0, x1] x [y0, y1] en local.
void dibujarCeldas(const Matrices& m, ImDrawList* lista, int x0, int y0, int x1, int y1,
                   ImU32 color, float grosor) {
    if (!lista) return;
    const float ax = static_cast<float>(x0), bx = static_cast<float>(x1 + 1);
    const float ay = -static_cast<float>(y0), by = -static_cast<float>(y1 + 1);
    ImVec2 p[4];
    if (!aPantalla(m, {ax, ay, 0.f}, p[0]) || !aPantalla(m, {bx, ay, 0.f}, p[1]) ||
        !aPantalla(m, {bx, by, 0.f}, p[2]) || !aPantalla(m, {ax, by, 0.f}, p[3]))
        return;
    // Recortado a la vista: las celdas fuera del panel no se dibujan encima
    // del resto del editor.
    lista->PushClipRect(ImVec2(m.vista.x, m.vista.y),
                        ImVec2(m.vista.x + m.vista.ancho, m.vista.y + m.vista.alto), true);
    lista->AddPolyline(p, 4, color, ImDrawFlags_Closed, grosor);
    lista->PopClipRect();
}

// Resalta todo el rectangulo de la capa activa (fondo suave, grilla con LOD,
// borde destacado y etiqueta de esquina) para que quede claro donde pintar.
void dibujarAreaCapa(const Matrices& m, ImDrawList* lista, const CapaTilemap& capa,
                     bool gizmoActivo) {
    if (!lista || capa.ancho <= 0 || capa.alto <= 0) return;
    const float w = static_cast<float>(capa.ancho);
    const float h = static_cast<float>(capa.alto);
    ImVec2 p[4];
    if (!aPantalla(m, {0.f, 0.f, 0.f}, p[0]) || !aPantalla(m, {w, 0.f, 0.f}, p[1]) ||
        !aPantalla(m, {w, -h, 0.f}, p[2]) || !aPantalla(m, {0.f, -h, 0.f}, p[3]))
        return;

    const ImVec4 acento = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    lista->PushClipRect(ImVec2(m.vista.x, m.vista.y),
                        ImVec2(m.vista.x + m.vista.ancho, m.vista.y + m.vista.alto), true);

    if (capa.visible) {
        const ImU32 colorRelleno = ImGui::ColorConvertFloat4ToU32(
            ImVec4(acento.x, acento.y, acento.z, gizmoActivo ? 0.16f : 0.11f));
        const ImU32 colorBorde = ImGui::ColorConvertFloat4ToU32(
            ImVec4(acento.x, acento.y, acento.z, 0.90f));
        const ImU32 colorGrilla = ImGui::ColorConvertFloat4ToU32(
            ImVec4(acento.x, acento.y, acento.z, 0.24f));

        lista->AddQuadFilled(p[0], p[1], p[2], p[3], colorRelleno);

        // Paso adaptativo (LOD) para no saturar cuando la grilla es muy grande o lejana.
        const float pxAncho = std::hypot(p[1].x - p[0].x, p[1].y - p[0].y);
        const float pxAlto = std::hypot(p[3].x - p[0].x, p[3].y - p[0].y);
        const float pxPorCeldaX = pxAncho / (std::max)(1.0f, w);
        const float pxPorCeldaY = pxAlto / (std::max)(1.0f, h);

        int pasoX = 1;
        while (pxPorCeldaX * static_cast<float>(pasoX) < 10.0f && pasoX < capa.ancho) pasoX *= 2;
        if (capa.ancho / pasoX > 128) pasoX = (std::max)(pasoX, (capa.ancho + 127) / 128);

        int pasoY = 1;
        while (pxPorCeldaY * static_cast<float>(pasoY) < 10.0f && pasoY < capa.alto) pasoY *= 2;
        if (capa.alto / pasoY > 128) pasoY = (std::max)(pasoY, (capa.alto + 127) / 128);

        for (int x = pasoX; x < capa.ancho; x += pasoX) {
            ImVec2 a, b;
            if (aPantalla(m, {static_cast<float>(x), 0.f, 0.f}, a) &&
                aPantalla(m, {static_cast<float>(x), -h, 0.f}, b)) {
                lista->AddLine(a, b, colorGrilla, 1.0f);
            }
        }
        for (int y = pasoY; y < capa.alto; y += pasoY) {
            ImVec2 a, b;
            if (aPantalla(m, {0.f, -static_cast<float>(y), 0.f}, a) &&
                aPantalla(m, {w, -static_cast<float>(y), 0.f}, b)) {
                lista->AddLine(a, b, colorGrilla, 1.0f);
            }
        }
        lista->AddPolyline(p, 4, colorBorde, ImDrawFlags_Closed, 2.0f);
    } else {
        const ImU32 colorOculta = ImGui::ColorConvertFloat4ToU32(ImVec4(0.65f, 0.65f, 0.68f, 0.45f));
        lista->AddPolyline(p, 4, colorOculta, ImDrawFlags_Closed, 1.25f);
    }

    // Etiqueta compacta en la esquina superior izquierda del area de la capa.
    char etiqueta[160];
    if (!capa.visible) {
        std::snprintf(etiqueta, sizeof(etiqueta), "%s (%dx%d - oculta)", capa.nombre.c_str(),
                      capa.ancho, capa.alto);
    } else if (gizmoActivo) {
        std::snprintf(etiqueta, sizeof(etiqueta), "%s (%dx%d - gizmo)", capa.nombre.c_str(),
                      capa.ancho, capa.alto);
    } else {
        std::snprintf(etiqueta, sizeof(etiqueta), "%s (%dx%d)", capa.nombre.c_str(), capa.ancho,
                      capa.alto);
    }
    const ImVec2 tam = ImGui::CalcTextSize(etiqueta);
    const ImVec2 origen(p[0].x + 4.0f, p[0].y - tam.y - 6.0f);
    const ImVec2 fin(origen.x + tam.x + 8.0f, origen.y + tam.y + 4.0f);
    lista->AddRectFilled(origen, fin, IM_COL32(20, 22, 26, 200), 3.0f);
    lista->AddText(ImVec2(origen.x + 4.0f, origen.y + 2.0f),
                   capa.visible ? IM_COL32(240, 244, 248, 255) : IM_COL32(180, 184, 190, 220),
                   etiqueta);

    lista->PopClipRect();
}

}  // namespace

void HerramientaTilemap::cortarTrazo() noexcept {
    trazando_ = false;
    seleccionando_ = false;
    trazo_.clear();
}

void HerramientaTilemap::pausar() noexcept {
    pausado_ = true;
    activa_ = false;
    haySeleccion_ = false;
    cortarTrazo();
}

void HerramientaTilemap::setSeleccion(CeldaTilemap a, CeldaTilemap b) noexcept {
    selA_ = a;
    selB_ = b;
    haySeleccion_ = true;
}

bool HerramientaTilemap::borrarSeleccion(GameObject* objeto, SceneRegistry* escena,
                                         GestorComandos* comandos) {
    Tilemap* tilemap = objeto ? objeto->getComponent<Tilemap>() : nullptr;
    if (!haySeleccion_ || !tilemap || !comandos) return false;
    std::vector<CambioTile> cambios = PincelTilemap::rectangulo(*tilemap, capa_, selA_, selB_, 0u);
    haySeleccion_ = false;
    if (cambios.empty()) return false;
    comandos->ejecutar(
        std::make_unique<PintarTilesComando>(escena, objeto->getId(), std::move(cambios)));
    return true;
}

void HerramientaTilemap::terminarTrazo(GameObject* objeto, SceneRegistry* escena,
                                       GestorComandos* comandos) {
    trazando_ = false;
    if (!trazo_.empty() && objeto && comandos) {
        comandos->ejecutar(std::make_unique<PintarTilesComando>(escena, objeto->getId(),
                                                                std::move(trazo_)));
    }
    trazo_.clear();
}

bool HerramientaTilemap::procesar(CameraComponent* camara, GameObject* seleccionado,
                                  SceneRegistry* escena, GestorComandos* comandos,
                                  const VistaEscena& vista, ImDrawList* drawList) {
    Tilemap* tilemap = seleccionado ? seleccionado->getComponent<Tilemap>() : nullptr;
    const bool mostrarArea = panelAbierto_ && tilemap != nullptr;
    const bool gizmoCapaActivo = tilemap && tilemap->capaConGizmoActivo() >= 0;
    // Activo si el panel del Tilemap estuvo desplegado (lo marca el inspector
    // en cada frame que lo dibuja), no se pauso y no hay un gizmo de capa activo.
    activa_ = mostrarArea && !pausado_ && !gizmoCapaActivo;
    panelAbierto_ = false;

    ImDrawList* lista = drawList ? drawList : ImGui::GetBackgroundDrawList();
    Matrices m;
    const bool matricesOk =
        mostrarArea && calcular(camara, seleccionado, tilemap, capa_, vista, m);
    const CapaTilemap* capaActiva = tilemap ? tilemap->capa(capa_) : nullptr;
    if (matricesOk && capaActiva) {
        dibujarAreaCapa(m, lista, *capaActiva, gizmoCapaActivo);
    }

    if (!activa_) {
        if (trazando_) terminarTrazo(nullptr, escena, comandos);
        seleccionando_ = false;
        return false;
    }
    // Si se cambio de objeto a mitad de un trazo, el trazo queda en el anterior.
    if (trazando_ && seleccionado->getId() != idObjetoTrazo_) {
        GameObject* anterior = escena ? escena->getObjectByID(idObjetoTrazo_) : nullptr;
        terminarTrazo(anterior, escena, comandos);
    }

    // Escape (fuera de un campo de texto): primero suelta la seleccion de
    // celdas; si no habia, sale del pincel.
    if (!ImGui::GetIO().WantCaptureKeyboard && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
        if (trazando_) terminarTrazo(seleccionado, escena, comandos);
        if (haySeleccion_ || seleccionando_) {
            haySeleccion_ = false;
            seleccionando_ = false;
            return false;
        }
        pausar();
        return false;
    }

    if (!matricesOk || !capaActiva || !capaActiva->visible) {
        if (trazando_) terminarTrazo(seleccionado, escena, comandos);
        seleccionando_ = false;
        return false;
    }

    const ImGuiIO& io = ImGui::GetIO();
    // Sobre una ventana del editor manda la ventana (salvo que el trazo ya
    // haya empezado en la escena).
    if (!vista.mouseEncima && !trazando_) return false;

    std::optional<CeldaTilemap> celda;
    glm::vec3 punto;
    if (m.rayoValido &&
        RayoPantalla::cortarPlano(m.rayoLocal, glm::vec3(0.f, 0.f, 1.f), 0.f, punto))
        celda = PincelTilemap::celdaDesdeLocal(*tilemap, capa_, punto.x, punto.y);

    // Seleccion vigente (Shift + arrastre), resaltada mientras exista.
    const ImU32 colorSeleccion = ImGui::GetColorU32(ImGuiCol_DragDropTarget);
    if (seleccionando_ && celda) {
        selB_ = *celda;
        dibujarCeldas(m, lista, (std::min)(selA_.x, selB_.x), (std::min)(selA_.y, selB_.y),
                      (std::max)(selA_.x, selB_.x), (std::max)(selA_.y, selB_.y), colorSeleccion,
                      2.f);
    } else if (haySeleccion_) {
        dibujarCeldas(m, lista, (std::min)(selA_.x, selB_.x), (std::min)(selA_.y, selB_.y),
                      (std::max)(selA_.x, selB_.x), (std::max)(selA_.y, selB_.y), colorSeleccion,
                      2.f);
    }
    if (seleccionando_) {
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            seleccionando_ = false;
            haySeleccion_ = true;
        }
        return true;
    }
    // Shift + clic empieza una seleccion (no pinta).
    if (io.KeyShift && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && celda && !trazando_) {
        seleccionando_ = true;
        haySeleccion_ = false;
        selA_ = *celda;
        selB_ = *celda;
        return true;
    }

    const bool borrar = modo_ == Modo::Borrador;
    const std::uint32_t id = borrar ? 0u : tile_;
    const ImU32 colorCursor = ImGui::GetColorU32(borrar ? ImGuiCol_PlotHistogram
                                                        : ImGuiCol_CheckMark);

    if (celda && modo_ == Modo::Rectangulo && trazando_)
        dibujarCeldas(m, lista, inicioRect_.x, inicioRect_.y, celda->x, celda->y, colorCursor, 2.f);
    else if (celda)
        dibujarCeldas(m, lista, celda->x, celda->y, celda->x, celda->y, colorCursor, 2.f);

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && celda) {
        haySeleccion_ = false;  // pintar suelta la seleccion
        trazando_ = true;
        idObjetoTrazo_ = seleccionado->getId();
        trazo_.clear();
        inicioRect_ = *celda;
        if (modo_ == Modo::Relleno) {
            trazo_ = PincelTilemap::rellenar(*tilemap, capa_, *celda, id);
            terminarTrazo(seleccionado, escena, comandos);
            return true;
        }
    }

    if (trazando_ && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        if (celda && modo_ != Modo::Rectangulo) {
            std::vector<CambioTile> cambios =
                PincelTilemap::pintar(*tilemap, capa_, *celda, id);
            trazo_.insert(trazo_.end(), cambios.begin(), cambios.end());
        }
        return true;
    }

    if (trazando_) {
        // Se solto el boton: el rectangulo se aplica al soltar.
        if (modo_ == Modo::Rectangulo && celda) {
            std::vector<CambioTile> cambios =
                PincelTilemap::rectangulo(*tilemap, capa_, inicioRect_, *celda, id);
            trazo_.insert(trazo_.end(), cambios.begin(), cambios.end());
        }
        terminarTrazo(seleccionado, escena, comandos);
        return true;
    }
    // Sin trazo: el clic sobre la escena fuera del tilemap tampoco selecciona
    // (mientras se pinta no se quiere perder la seleccion por un clic errado).
    return ImGui::IsMouseClicked(ImGuiMouseButton_Left);
}
