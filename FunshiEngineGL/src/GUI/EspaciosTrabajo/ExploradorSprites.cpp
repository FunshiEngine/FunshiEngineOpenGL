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
#include "ExploradorSprites.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <system_error>

#include <imgui.h>
#include <stb_image/stb_image.h>

#include "../../Configuracion/EditorConfig.h"
#include "../../Hilos/MotorHilos.h"
#include "../../Localizacion/Localizacion.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"

using Localizacion::Texto;
using Localizacion::tr;

namespace fs = std::filesystem;

ExploradorSprites::~ExploradorSprites() { liberarMiniaturas(); }

void ExploradorSprites::liberarMiniaturas() {
    if (asyncEstado_) {
        asyncEstado_->generacion.fetch_add(1, std::memory_order_release);
        std::lock_guard<std::mutex> lock(asyncEstado_->mtx);
        asyncEstado_->listas.clear();
    }
    miniaturasEnCurso_.clear();
    if (miniaturas_.empty()) return;
    auto& backend = Rendering::Backend::activeBackend();
    for (auto& par : miniaturas_) {
        if (par.second != Rendering::Backend::kInvalidHandle) {
            backend.destroyTexture2D(par.second);
        }
    }
    miniaturas_.clear();
}

void ExploradorSprites::reiniciarProyecto() {
    liberarMiniaturas();
    abrirPendiente_ = false;
    abierto_ = false;
    raizAssets_.clear();
    carpetaActual_.clear();
    filtro_[0] = '\0';
    entradas_.clear();
    seleccion_.clear();
    anclaSeleccion_.clear();
    comoSpritesheet_ = false;
    columnas_ = 1;
    filas_ = 1;
}

void ExploradorSprites::abrir(const std::string& raizAssets,
                              const std::string& rutaRelativaInicial,
                              int columnasActual,
                              int filasActual) {
    raizAssets_ = raizAssets;
    seleccion_.clear();
    anclaSeleccion_.clear();
    filtro_[0] = '\0';
    columnas_ = std::max(1, columnasActual);
    filas_ = std::max(1, filasActual);
    comoSpritesheet_ = (columnas_ > 1 || filas_ > 1);

    if (!rutaRelativaInicial.empty()) {
        const std::string abs = EditorConfig::absolutizarRuta(rutaRelativaInicial);
        std::error_code ec;
        const fs::path padre = fs::path(abs).parent_path();
        if (!padre.empty() && fs::is_directory(padre, ec)) {
            carpetaActual_ =
                ExploradorSpritesDatos::acotarACarpetaRaiz(raizAssets_, padre.string())
                    .string();
        }
        seleccion_.push_back(rutaRelativaInicial);
        anclaSeleccion_ = rutaRelativaInicial;
    }
    if (carpetaActual_.empty()) {
        carpetaActual_ =
            ExploradorSpritesDatos::acotarACarpetaRaiz(raizAssets_, raizAssets_).string();
    } else {
        carpetaActual_ =
            ExploradorSpritesDatos::acotarACarpetaRaiz(raizAssets_, carpetaActual_)
                .string();
    }

    recargarEntradas();
    abrirPendiente_ = true;
    abierto_ = true;
}

void ExploradorSprites::recargarEntradas() {
    entradas_ = ExploradorSpritesDatos::listarCarpeta(
        raizAssets_, carpetaActual_, std::string(filtro_));
}

void ExploradorSprites::drenarMiniaturasListas() {
    if (!asyncEstado_) return;
    const std::uint64_t genActual =
        asyncEstado_->generacion.load(std::memory_order_acquire);
    constexpr int kMaxUploadsPorFrame = 6;
    int subidas = 0;
    auto& backend = Rendering::Backend::activeBackend();
    while (subidas < kMaxUploadsPorFrame) {
        MiniaturaDecodificada item;
        {
            std::lock_guard<std::mutex> lock(asyncEstado_->mtx);
            if (asyncEstado_->listas.empty()) break;
            item = std::move(asyncEstado_->listas.front());
            asyncEstado_->listas.pop_front();
        }
        miniaturasEnCurso_.erase(item.ruta);
        if (item.generacion != genActual) continue;
        if (miniaturas_.find(item.ruta) != miniaturas_.end()) continue;

        Rendering::Backend::Handle handle = Rendering::Backend::kInvalidHandle;
        if (!item.pixeles.empty() && item.ancho > 0 && item.alto > 0) {
            Rendering::Backend::Image2D img;
            img.width = item.ancho;
            img.height = item.alto;
            img.pixels = item.pixeles.data();
            img.format = Rendering::Backend::TextureFormat::RGBA8;
            img.filter = Rendering::Backend::TextureFilter::Nearest;
            img.clampToEdge = true;
            handle = backend.createTexture2D(img);
        }
        miniaturas_.emplace(item.ruta, handle);
        ++subidas;
    }
}

Rendering::Backend::Handle ExploradorSprites::obtenerMiniatura(
    const std::string& rutaAbsoluta) {
    auto it = miniaturas_.find(rutaAbsoluta);
    if (it != miniaturas_.end()) return it->second;

    if (!miniaturasEnCurso_.insert(rutaAbsoluta).second) {
        return Rendering::Backend::kInvalidHandle;
    }

    auto estado = asyncEstado_;
    const std::uint64_t gen =
        estado->generacion.load(std::memory_order_acquire);
    const std::string rutaCopia = rutaAbsoluta;
    const bool encolada = MotorHilos::compartido().encolar(
        [estado, gen, rutaCopia]() {
            if (estado->generacion.load(std::memory_order_acquire) != gen) return;
            int w = 0, h = 0, ch = 0;
            unsigned char* data = stbi_load(rutaCopia.c_str(), &w, &h, &ch, 4);
            MiniaturaDecodificada out;
            out.ruta = rutaCopia;
            out.generacion = gen;
            if (data && w > 0 && h > 0) {
                constexpr int kMaxLado = 128;
                if (w > kMaxLado || h > kMaxLado) {
                    const float escala =
                        std::min(static_cast<float>(kMaxLado) / static_cast<float>(w),
                                 static_cast<float>(kMaxLado) / static_cast<float>(h));
                    const int nw = std::max(1, static_cast<int>(w * escala));
                    const int nh = std::max(1, static_cast<int>(h * escala));
                    out.ancho = nw;
                    out.alto = nh;
                    out.pixeles.resize(static_cast<std::size_t>(nw) *
                                       static_cast<std::size_t>(nh) * 4u);
                    for (int y = 0; y < nh; ++y) {
                        const int sy = std::min(h - 1, (y * h) / nh);
                        for (int x = 0; x < nw; ++x) {
                            const int sx = std::min(w - 1, (x * w) / nw);
                            const std::size_t srcOff =
                                (static_cast<std::size_t>(sy) * static_cast<std::size_t>(w) +
                                 static_cast<std::size_t>(sx)) * 4u;
                            const std::size_t dstOff =
                                (static_cast<std::size_t>(y) * static_cast<std::size_t>(nw) +
                                 static_cast<std::size_t>(x)) * 4u;
                            for (std::size_t c = 0; c < 4; ++c) {
                                out.pixeles[dstOff + c] = data[srcOff + c];
                            }
                        }
                    }
                } else {
                    out.ancho = w;
                    out.alto = h;
                    const std::size_t bytes =
                        static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4u;
                    out.pixeles.assign(data, data + bytes);
                }
            }
            if (data) stbi_image_free(data);
            if (estado->generacion.load(std::memory_order_acquire) != gen) return;
            std::lock_guard<std::mutex> lock(estado->mtx);
            estado->listas.push_back(std::move(out));
        });
    if (!encolada) {
        miniaturasEnCurso_.erase(rutaAbsoluta);
    }
    return Rendering::Backend::kInvalidHandle;
}

bool ExploradorSprites::dibujar(ExploradorSpritesDatos::Resultado& out) {
    out = {};
    drenarMiniaturasListas();
    const std::string titulo =
        std::string(tr(Texto::ExplorarSprites)) + "###ExploradorSprites";
    if (abrirPendiente_) {
        ImGui::OpenPopup(titulo.c_str());
        abrirPendiente_ = false;
    }

    const ImVec2 centro = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(centro, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(Ui::px(820.0f), Ui::px(560.0f)), ImGuiCond_Appearing);

    bool confirmado = false;
    ImGui::PushStyleColor(ImGuiCol_PopupBg, Widgets::paleta().ventana);
    if (!ImGui::BeginPopupModal(titulo.c_str(), &abierto_, ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::PopStyleColor();
        if (!abierto_) liberarMiniaturas();
        return false;
    }

    // Franja superior: migas de carpeta + buscador + refrescar.
    const std::vector<std::string> partes =
        ExploradorSpritesDatos::partesMigas(raizAssets_, carpetaActual_);
    std::vector<const char*> ptrs;
    ptrs.reserve(partes.size());
    for (const std::string& p : partes) ptrs.push_back(p.c_str());

    const float anchoTotal = ImGui::GetContentRegionAvail().x;
    const float anchoBuscar = Ui::px(210.0f);
    const float anchoMigas = std::max(Ui::px(180.0f), anchoTotal - anchoBuscar - Ui::px(90.0f));
    const int migaPulsada = Widgets::migas("##migasSprites", ptrs.data(),
                                           static_cast<int>(ptrs.size()),
                                           ImTextureID_Invalid, anchoMigas);
    if (migaPulsada >= 0) {
        carpetaActual_ =
            ExploradorSpritesDatos::rutaDesdeMiga(raizAssets_, partes, migaPulsada);
        recargarEntradas();
    }
    ImGui::SameLine();
    if (Widgets::campoBuscar("##buscarSprites", filtro_, sizeof(filtro_),
                             anchoBuscar, tr(Texto::BuscarArchivo))) {
        recargarEntradas();
    }
    ImGui::SameLine();
    if (ImGui::Button(tr(Texto::Recargar))) {
        liberarMiniaturas();
        recargarEntradas();
    }

    ImGui::Spacing();

    // Zona principal: subcarpetas a la izquierda, grilla de miniaturas a la derecha.
    const float altoPie = Ui::px(92.0f);
    const float altoCuerpo =
        std::max(Ui::px(180.0f), ImGui::GetContentRegionAvail().y - altoPie);
    const float anchoCarpetas = Ui::px(200.0f);

    std::string carpetaDestino;
    std::vector<std::string> ordenImagenes;
    for (const auto& e : entradas_) {
        if (!e.esCarpeta) ordenImagenes.push_back(e.rutaRelativa);
    }

    if (ImGui::BeginChild("##CarpetasSprites", ImVec2(anchoCarpetas, altoCuerpo),
                          ImGuiChildFlags_Borders)) {
        if (partes.size() > 1) {
            const float alto = Widgets::altoFila();
            const ImVec2 ini = ImGui::GetCursorScreenPos();
            const float der = ini.x + ImGui::GetContentRegionAvail().x;
            const ImVec2 fin(der, ini.y + alto);
            ImGui::InvisibleButton("##subirCarpeta", ImVec2(der - ini.x, alto));
            Widgets::fondoFila(ini, fin, false, ImGui::IsItemHovered());
            Widgets::contenidoFila(ImVec2(ini.x + Ui::px(6.0f), ini.y), alto,
                                   ImTextureID_Invalid, "..", nullptr, der);
            if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                carpetaDestino = ExploradorSpritesDatos::rutaDesdeMiga(
                    raizAssets_, partes, static_cast<int>(partes.size()) - 2);
            }
        }
        int idxCarpeta = 0;
        for (const auto& e : entradas_) {
            if (!e.esCarpeta) continue;
            ImGui::PushID(idxCarpeta++);
            const float alto = Widgets::altoFila();
            const ImVec2 ini = ImGui::GetCursorScreenPos();
            const float der = ini.x + ImGui::GetContentRegionAvail().x;
            const ImVec2 fin(der, ini.y + alto);
            ImGui::InvisibleButton("##dir", ImVec2(der - ini.x, alto));
            Widgets::fondoFila(ini, fin, false, ImGui::IsItemHovered());
            Widgets::contenidoFila(ImVec2(ini.x + Ui::px(6.0f), ini.y), alto,
                                   ImTextureID_Invalid, e.nombre.c_str(), "DIR", der);
            if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                carpetaDestino = e.rutaAbsoluta;
            }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();

    ImGui::SameLine();

    bool dobleClicConfirmar = false;
    if (ImGui::BeginChild("##GrillaSprites", ImVec2(0.0f, altoCuerpo),
                          ImGuiChildFlags_Borders)) {
        const float lado = Ui::px(108.0f);
        const float altoTarjeta = Ui::px(124.0f);
        const float espacio = Ui::px(8.0f);
        const float disp = ImGui::GetContentRegionAvail().x;
        const int columnasGrilla =
            std::max(1, static_cast<int>((disp + espacio) / (lado + espacio)));

        if (ordenImagenes.empty()) {
            ImGui::TextDisabled("%s", tr(Texto::SinArchivosEnProyecto));
        }

        int colActual = 0;
        int idxImg = 0;
        for (const auto& e : entradas_) {
            if (e.esCarpeta) continue;
            if (colActual > 0) ImGui::SameLine(0.0f, espacio);
            ImGui::PushID(idxImg++);
            const ImVec2 ini = ImGui::GetCursorScreenPos();
            const ImVec2 fin(ini.x + lado, ini.y + altoTarjeta);
            ImGui::InvisibleButton("##spriteCard", ImVec2(lado, altoTarjeta));
            const bool encima = ImGui::IsItemHovered();
            const bool sel = SeleccionMultiple::contiene(seleccion_, e.rutaRelativa);

            const auto handle = obtenerMiniatura(e.rutaAbsoluta);
            const ImTextureID tex =
                handle != Rendering::Backend::kInvalidHandle
                    ? reinterpret_cast<ImTextureID>(
                          Rendering::Backend::activeBackend().imguiTextureId(handle))
                    : ImTextureID_Invalid;
            Widgets::tarjeta(ini, fin, tex, e.nombre.c_str(), "Sprite", sel, encima);
            if (encima) ImGui::SetTooltip("%s", e.rutaRelativa.c_str());

            if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                const ImGuiIO& io = ImGui::GetIO();
                ExploradorSpritesDatos::aplicarSeleccionClick(
                    seleccion_, anclaSeleccion_, ordenImagenes, e.rutaRelativa,
                    io.KeyCtrl, io.KeyShift);
            }
            if (encima && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                seleccion_ = {e.rutaRelativa};
                anclaSeleccion_ = e.rutaRelativa;
                dobleClicConfirmar = true;
            }
            ImGui::PopID();

            ++colActual;
            if (colActual >= columnasGrilla) colActual = 0;
        }
    }
    ImGui::EndChild();

    if (!carpetaDestino.empty()) {
        carpetaActual_ = carpetaDestino;
        recargarEntradas();
    }

    ImGui::Separator();

    // Pie: opciones de spritesheet (1 imagen) o resumen multi-seleccion (>1).
    const std::size_t nSel = seleccion_.size();
    if (nSel == 1) {
        ImGui::Checkbox(tr(Texto::UsarComoSpritesheet), &comoSpritesheet_);
        if (comoSpritesheet_) {
            ImGui::SameLine(0.0f, Ui::px(14.0f));
            ImGui::SetNextItemWidth(Ui::px(80.0f));
            if (ImGui::DragInt(tr(Texto::Columnas), &columnas_, 0.1f, 1, 256))
                columnas_ = std::max(1, columnas_);
            ImGui::SameLine(0.0f, Ui::px(14.0f));
            ImGui::SetNextItemWidth(Ui::px(80.0f));
            if (ImGui::DragInt(tr(Texto::Filas), &filas_, 0.1f, 1, 256))
                filas_ = std::max(1, filas_);
        }
    } else if (nSel > 1) {
        ImGui::Text("%zu sprites (Ctrl/Shift para multi-seleccionar)", nSel);
    } else {
        ImGui::TextDisabled("Clic: elegir | Ctrl/Shift+clic: multi-seleccion");
    }

    ImGui::Spacing();
    ImGui::BeginDisabled(nSel == 0);
    if (Widgets::botonPrincipal(tr(Texto::AplicarSeleccion), ImVec2(Ui::px(160.0f), 0.0f)) ||
        (dobleClicConfirmar && nSel > 0)) {
        out.confirmado = true;
        out.rutasRelativas = seleccion_;
        out.comoSpritesheet = (nSel == 1) && comoSpritesheet_;
        out.columnas = out.comoSpritesheet ? std::max(1, columnas_) : 1;
        out.filas = out.comoSpritesheet ? std::max(1, filas_) : 1;
        confirmado = true;
        abierto_ = false;
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button(tr(Texto::Cancelar), ImVec2(Ui::px(120.0f), 0.0f)) ||
        ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        abierto_ = false;
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
    ImGui::PopStyleColor();
    if (!abierto_) liberarMiniaturas();
    return confirmado;
}
