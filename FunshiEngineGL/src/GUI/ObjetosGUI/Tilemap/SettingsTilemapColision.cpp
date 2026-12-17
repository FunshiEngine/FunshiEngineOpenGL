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
// Editor de colision por tile en el inspector de Tilemap: configura formas
// de colision (caja completa, rectangulo o poligono convexo) sobre la vista
// ampliada del tile y sincroniza TilemapCollider junto con .tileset.json.

#include "SettingsTilemap.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include <imgui.h>

#include "../../../Objetos/Componentes/Colliders/TilemapCollider.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Scenes/Editor/EditorController.h"
#include "../../../Scenes/Editor/HerramientaTilemap.h"
#include "../../Tema/Escala.h"
#include "../../Widgets/Widgets.h"

namespace {

float ajustarSnap(float v, bool snap) {
    v = std::clamp(v, 0.0f, 1.0f);
    if (!snap) return v;
    return std::round(v * 4.0f) * 0.25f;
}

std::vector<PuntoColisionTile> poligonoPorDefecto() {
    return {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};
}

}  // namespace

void SettingsTilemap::dibujarEditorColisionTile(Tilemap* tilemap,
                                                HerramientaTilemap* herramienta) {
    if (!tilemap || !tilemap->tilesetValido()) return;
    const Tileset& ts = tilemap->getTileset();
    std::uint32_t tileId = herramienta ? herramienta->tile() : tileLocal_;
    if (tileId == 0 || tileId > static_cast<std::uint32_t>(ts.tileCount)) tileId = 1;

    ColisionTile col = tilemap->colisionDeTile(tileId);
    bool cambio = false;

    char cabecera[64];
    std::snprintf(cabecera, sizeof(cabecera), "Tile #%u", tileId);
    Widgets::nota("%s", cabecera);

    const char* tipos[] = {"Sin colision", "Caja", "Rectangulo", "Poligono"};
    int tipoActual = static_cast<int>(col.tipo);
    if (Widgets::segmentado(tipos, 4, &tipoActual)) {
        col.tipo = static_cast<TipoColisionTile>(tipoActual);
        if (col.tipo == TipoColisionTile::Rectangulo &&
            (col.maxX <= col.minX + 1e-4f || col.maxY <= col.minY + 1e-4f)) {
            col.minX = 0.0f;
            col.minY = 0.0f;
            col.maxX = 1.0f;
            col.maxY = 1.0f;
        } else if (col.tipo == TipoColisionTile::Poligono && col.vertices.size() < 3) {
            col.vertices = poligonoPorDefecto();
        }
        verticeArrastrado_ = -1;
        arrastrandoRect_ = false;
        cambio = true;
    }

    if (col.tipo == TipoColisionTile::Rectangulo || col.tipo == TipoColisionTile::Poligono) {
        Widgets::casilla("Ajustar a grilla (1/4)", &snapColisionTile_);
    }

    // Vista ampliada interactiva del tile con superposicion de su collider.
    asegurarAtlas(tilemap);
    const void* textura = atlas_ != Rendering::Backend::kInvalidHandle
                              ? Rendering::Backend::activeBackend().imguiTextureId(atlas_)
                              : nullptr;
    const float lado = Ui::px(144.0f);
    const float margenIzq = std::max(0.0f, (ImGui::GetContentRegionAvail().x - lado) * 0.5f);
    if (margenIzq > 0.0f) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + margenIzq);

    const ImVec2 origen = ImGui::GetCursorScreenPos();
    const ImVec2 fin(origen.x + lado, origen.y + lado);
    ImGui::InvisibleButton("##LienzoColisionTile", ImVec2(lado, lado));
    const bool hovered = ImGui::IsItemHovered();
    const bool active = ImGui::IsItemActive();

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(origen, fin, IM_COL32(28, 30, 34, 255), 3.0f);
    if (textura) {
        float uv[4];
        ts.uvDeTile(tileId, uv);
        dl->AddImage(static_cast<ImTextureID>(reinterpret_cast<std::intptr_t>(textura)),
                     origen, fin, ImVec2(uv[0], 1.0f - uv[3]), ImVec2(uv[2], 1.0f - uv[1]));
    }
    // Grilla auxiliar de cuartos (4x4).
    for (int g = 1; g < 4; ++g) {
        const float t = static_cast<float>(g) * 0.25f;
        dl->AddLine(ImVec2(origen.x + lado * t, origen.y),
                    ImVec2(origen.x + lado * t, fin.y), IM_COL32(255, 255, 255, 36));
        dl->AddLine(ImVec2(origen.x, origen.y + lado * t),
                    ImVec2(fin.x, origen.y + lado * t), IM_COL32(255, 255, 255, 36));
    }
    dl->AddRect(origen, fin, IM_COL32(120, 125, 135, 180), 3.0f);

    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const float mx = ajustarSnap((mouse.x - origen.x) / lado, snapColisionTile_);
    const float my = ajustarSnap((mouse.y - origen.y) / lado, snapColisionTile_);

    const ImU32 colRelleno = IM_COL32(60, 210, 120, 95);
    const ImU32 colLinea = IM_COL32(80, 240, 145, 255);

    if (col.tipo == TipoColisionTile::CajaCompleta) {
        dl->AddRectFilled(origen, fin, colRelleno);
        dl->AddRect(origen, fin, colLinea, 0.0f, 0, 2.0f);
    } else if (col.tipo == TipoColisionTile::Rectangulo) {
        if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            arrastrandoRect_ = true;
            rectInicioX_ = mx;
            rectInicioY_ = my;
        }
        if (arrastrandoRect_ && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            const float nx0 = std::min(rectInicioX_, mx);
            const float ny0 = std::min(rectInicioY_, my);
            const float nx1 = std::max(rectInicioX_, mx);
            const float ny1 = std::max(rectInicioY_, my);
            if (nx1 - nx0 >= 0.05f && ny1 - ny0 >= 0.05f) {
                if (col.minX != nx0 || col.minY != ny0 || col.maxX != nx1 || col.maxY != ny1) {
                    col.minX = nx0;
                    col.minY = ny0;
                    col.maxX = nx1;
                    col.maxY = ny1;
                    cambio = true;
                }
            }
        } else if (arrastrandoRect_) {
            arrastrandoRect_ = false;
        }

        const ImVec2 r0(origen.x + col.minX * lado, origen.y + col.minY * lado);
        const ImVec2 r1(origen.x + col.maxX * lado, origen.y + col.maxY * lado);
        dl->AddRectFilled(r0, r1, colRelleno);
        dl->AddRect(r0, r1, colLinea, 0.0f, 0, 2.0f);

        float rMin[2] = {col.minX, col.minY};
        float rMax[2] = {col.maxX, col.maxY};
        if (Widgets::campoVector2("Desde (X,Y)", rMin, 0.02f, 0.0f, 1.0f, "%.2f")) {
            col.minX = std::clamp(rMin[0], 0.0f, std::max(0.0f, col.maxX - 0.05f));
            col.minY = std::clamp(rMin[1], 0.0f, std::max(0.0f, col.maxY - 0.05f));
            cambio = true;
        }
        if (Widgets::campoVector2("Hasta (X,Y)", rMax, 0.02f, 0.0f, 1.0f, "%.2f")) {
            col.maxX = std::clamp(rMax[0], std::min(1.0f, col.minX + 0.05f), 1.0f);
            col.maxY = std::clamp(rMax[1], std::min(1.0f, col.minY + 0.05f), 1.0f);
            cambio = true;
        }
        const char* presetsRect[] = {"Abajo", "Arriba", "Izq", "Der"};
        const int pr = Widgets::filaBotones(presetsRect, 4);
        if (pr == 0) {
            col.minX = 0.0f; col.minY = 0.5f; col.maxX = 1.0f; col.maxY = 1.0f;
            cambio = true;
        } else if (pr == 1) {
            col.minX = 0.0f; col.minY = 0.0f; col.maxX = 1.0f; col.maxY = 0.5f;
            cambio = true;
        } else if (pr == 2) {
            col.minX = 0.0f; col.minY = 0.0f; col.maxX = 0.5f; col.maxY = 1.0f;
            cambio = true;
        } else if (pr == 3) {
            col.minX = 0.5f; col.minY = 0.0f; col.maxX = 1.0f; col.maxY = 1.0f;
            cambio = true;
        }
    } else if (col.tipo == TipoColisionTile::Poligono) {
        if (col.vertices.size() < 3) col.vertices = poligonoPorDefecto();

        auto buscarVerticeCercano = [&]() -> int {
            int mejor = -1;
            float mejorDist2 = 12.0f * 12.0f;
            for (int i = 0; i < static_cast<int>(col.vertices.size()); ++i) {
                const float vx = origen.x + col.vertices[static_cast<std::size_t>(i)].x * lado;
                const float vy = origen.y + col.vertices[static_cast<std::size_t>(i)].y * lado;
                const float dx = mouse.x - vx;
                const float dy = mouse.y - vy;
                const float d2 = dx * dx + dy * dy;
                if (d2 <= mejorDist2) {
                    mejorDist2 = d2;
                    mejor = i;
                }
            }
            return mejor;
        };

        if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            const int cercano = buscarVerticeCercano();
            if (cercano >= 0) {
                verticeArrastrado_ = cercano;
            } else if (col.vertices.size() < 8) {
                col.vertices.push_back({mx, my});
                verticeArrastrado_ = static_cast<int>(col.vertices.size()) - 1;
                cambio = true;
            }
        }
        if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right) && col.vertices.size() > 3) {
            const int cercano = buscarVerticeCercano();
            if (cercano >= 0) {
                col.vertices.erase(col.vertices.begin() + cercano);
                verticeArrastrado_ = -1;
                cambio = true;
            }
        }
        if (verticeArrastrado_ >= 0 &&
            verticeArrastrado_ < static_cast<int>(col.vertices.size())) {
            if (ImGui::IsMouseDown(ImGuiMouseButton_Left) && (active || hovered)) {
                auto& v = col.vertices[static_cast<std::size_t>(verticeArrastrado_)];
                if (v.x != mx || v.y != my) {
                    v.x = mx;
                    v.y = my;
                    cambio = true;
                }
            } else if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                verticeArrastrado_ = -1;
            }
        }

        std::vector<ImVec2> pts;
        pts.reserve(col.vertices.size());
        for (const PuntoColisionTile& p : col.vertices) {
            pts.emplace_back(origen.x + p.x * lado, origen.y + p.y * lado);
        }
        if (pts.size() >= 3) {
            dl->AddConvexPolyFilled(pts.data(), static_cast<int>(pts.size()), colRelleno);
            dl->AddPolyline(pts.data(), static_cast<int>(pts.size()), colLinea,
                            ImDrawFlags_Closed, 2.0f);
        }
        for (int i = 0; i < static_cast<int>(pts.size()); ++i) {
            const bool selV = (i == verticeArrastrado_);
            dl->AddCircleFilled(pts[static_cast<std::size_t>(i)], selV ? 5.5f : 4.5f,
                                selV ? IM_COL32(255, 220, 80, 255) : colLinea);
            dl->AddCircle(pts[static_cast<std::size_t>(i)], selV ? 5.5f : 4.5f,
                          IM_COL32(15, 20, 18, 255), 0, 1.5f);
        }

        Widgets::nota("Clic izq: mover/agregar vertice (max 8) | Clic der: quitar");
        const char* presetsPoly[] = {"Rampa /", "Rampa \\", "Triangulo", "Caja"};
        const int pp = Widgets::filaBotones(presetsPoly, 4);
        if (pp == 0) {
            col.vertices = {{0.0f, 1.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}};
            cambio = true;
        } else if (pp == 1) {
            col.vertices = {{0.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};
            cambio = true;
        } else if (pp == 2) {
            col.vertices = {{0.5f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};
            cambio = true;
        } else if (pp == 3) {
            col.vertices = poligonoPorDefecto();
            cambio = true;
        }
    }

    if (cambio) {
        tilemap->fijarColisionTile(tileId, col, true);
        Widgets::notificarEdicion();
        if (gameObject_) {
            if (editor_)
                editor_->refreshRigidBody(gameObject_);
            else if (auto* tc = gameObject_->getComponent<TilemapCollider>())
                tc->sincronizar();
        }
    }
}
