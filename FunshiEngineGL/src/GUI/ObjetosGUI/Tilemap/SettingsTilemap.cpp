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
#include "SettingsTilemap.h"

#include <cstdio>
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <typeinfo>

#include <imgui.h>
#include <stb_image/stb_image.h>

#include "../../../Assets/Tiles/Tileset.h"
#include "../../../Assets/Tiles/TilesetDesdeImagen.h"
#include "../../../Assets/Tipos/TiposArchivo.h"
#include "../../../Herramientas/TypeUtils.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Scenes/Editor/EditorController.h"
#include "../../../Scenes/Editor/HerramientaTilemap.h"
#include "../../../Localizacion/Localizacion.h"
#include "../../Tema/Escala.h"
#include "../../Tema/TemaEditor.h"
#include "../../Widgets/Widgets.h"
#include "../SelectorArchivoProyecto.h"
#include "../Transform/SettingsTransform.h"

using Localizacion::Texto;
using Localizacion::tr;

namespace {

// Texto en el color de error, seleccionable y copiable.
void textoError(const char* texto) {
    const ImVec4 col = TemaEditor::color(TemaEditor::RolColor::Error);
    Widgets::textoMultilineaSeleccionable("##errorTilemap", texto ? std::string(texto) : std::string(),
                                          ImVec2(-1.0f, 0.0f), true, &col, 100.0f);
}

// Un tileset es un .json o una imagen (que se convierte al soltarla).
bool esTilesetOImagen(const std::string& ruta) {
    return SelectorArchivoProyecto::extension(ruta) == ".json" ||
           TiposArchivo::clasificar(ruta) == TipoArchivo::Imagen;
}

}  // namespace

SettingsTilemap::SettingsTilemap(GameObject* objeto, EditorController* editor)
    : SettingsComponent(demangle(typeid(Tilemap).name())),
      gameObject_(objeto), editor_(editor) {}

SettingsTilemap::~SettingsTilemap() { liberarAtlas(); }

Component* SettingsTilemap::getComponent() {
    return objetivo<Tilemap>(gameObject_);
}

void SettingsTilemap::showDataComponent() {
    Tilemap* tilemap = objetivo<Tilemap>(gameObject_);
    if (!tilemap) return;

    dibujarTileset(tilemap);
    dibujarImagenPendiente(tilemap);

    if (!tilemap->tilesetValido()) {
        if (tilemap->getRutaTileset().empty()) {
            Widgets::nota("%s", tr(Texto::AsignaUnTilesetJSONDe));
        } else {
            char texto[512];
            std::snprintf(texto, sizeof(texto), tr(Texto::Tileset), tilemap->getUltimoErrorTileset().c_str());
            textoError(texto);
        }
        return;
    }

    HerramientaTilemap* herramienta = editor_ ? &editor_->getHerramientaTilemap() : nullptr;
    // Panel desplegado: el pincel queda activo en la escena (salvo que se lo
    // haya pausado). Este metodo solo corre con el panel desplegado.
    if (herramienta) herramienta->marcarPanelAbierto();
    if (Widgets::seccion(tr(Texto::Capas), true)) {
        dibujarCapas(tilemap, herramienta);
        Widgets::terminarSeccion();
    }
    if (herramienta && Widgets::seccion(tr(Texto::Pintar), true)) {
        dibujarHerramienta(tilemap, *herramienta);
        Widgets::terminarSeccion();
    }
    if (Widgets::seccion(tr(Texto::Paleta), true)) {
        dibujarPaleta(tilemap, herramienta);
        Widgets::terminarSeccion();
    }
    if (Widgets::seccion("Colision por bloque (tile)", false)) {
        dibujarEditorColisionTile(tilemap, herramienta);
        Widgets::terminarSeccion();
    }
}

void SettingsTilemap::dibujarTileset(Tilemap* tilemap) {
    // Campo del tileset: un .json de la lista del proyecto o arrastrado. Una
    // imagen se usa directo como tileset: se pide el tamano del tile
    // (dibujarImagenPendiente) y se genera el .json al lado.
    CampoArchivo campo;
    campo.etiqueta = "Tileset";
    campo.vacio = tr(Texto::NingunTileset);
    std::string rutaNueva;
    if (campoArchivo(&contexto_, campo, tilemap->getRutaTileset(), esTilesetOImagen, rutaNueva)) {
        if (rutaNueva.empty()) {
            tilemap->setRutaTileset(std::string());
        } else if (TiposArchivo::clasificar(rutaNueva) == TipoArchivo::Imagen) {
            int ancho = 0, alto = 0, canales = 0;
            errorImagen_.clear();
            if (stbi_info(rutaNueva.c_str(), &ancho, &alto, &canales)) {
                imagenPendiente_ = rutaNueva;
                anchoImagenPendiente_ = ancho;
                altoImagenPendiente_ = alto;
                // Si la imagen es mas chica que el tamano de tile actual,
                // ajustamos al tamano de la imagen para que pueda crearse de una.
                if (ancho > 0 && anchoTile_ > ancho) anchoTile_ = ancho;
                if (alto > 0 && altoTile_ > alto) altoTile_ = alto;
            }
        } else {
            Tileset validacion;
            std::string error;
            if (cargarTilesetDesdeJson(rutaNueva, validacion, error)) tilemap->setRutaTileset(rutaNueva);
            else errorImagen_ = error;
        }
    }

    if (tilemap->tilesetValido()) {
        const Tileset& ts = tilemap->getTileset();
        Widgets::nota(tr(Texto::TilesetXTilesXPx), ts.columns, ts.rows, ts.tileWidth, ts.tileHeight,
                      ts.tileCount);
    }
    if (!tilemap->getRutaTileset().empty() && Widgets::botonAncho(tr(Texto::Recargar))) {
        tilemap->recargarTileset();
        liberarAtlas();
    }
}

void SettingsTilemap::dibujarCapas(Tilemap* tilemap, HerramientaTilemap* herramienta) {
    const int total = tilemap->cantidadCapas();
    if (herramienta) capaActiva_ = herramienta->capa();
    if (capaActiva_ >= total) capaActiva_ = total - 1;
    if (capaActiva_ < 0) capaActiva_ = 0;

    const ImGuiStyle& estilo = ImGui::GetStyle();
    const Widgets::Paleta pal = Widgets::paleta();
    const ImVec4 acento = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    const float alto = ImGui::GetFrameHeight();
    const float anchoDisponible = Widgets::anchoValor();
    const float btnCuadro = alto;
    const char* textoCol = tr(Texto::Col);
    const float anchoCol = alto + estilo.ItemInnerSpacing.x + ImGui::CalcTextSize(textoCol).x;
    const float anchoDerecha =
        anchoCol + btnCuadro * 3.0f + estilo.ItemSpacing.x * 4.0f + Ui::px(8.0f);

    if (total == 0) {
        Widgets::nota("No hay capas todavia. Agrega una capa debajo para empezar a pintar.");
    }

    // Lista ordenada de capas en tarjetas claramente separadas (arriba -> abajo).
    ImDrawList* lista = ImGui::GetWindowDrawList();
    for (int i = 0; i < total; ++i) {
        const CapaTilemap* c = tilemap->capa(i);
        if (!c) continue;
        const bool activa = (i == capaActiva_);
        const bool oculta = !c->visible;
        const bool conGizmo = (c->transform && c->transform->gizmoHabilitado);

        ImGui::PushID(i);
        const ImVec2 filaMin = ImGui::GetCursorScreenPos();
        const float altoTarjeta = alto + Ui::px(8.0f);
        const ImVec2 filaMax(filaMin.x + anchoDisponible, filaMin.y + altoTarjeta);

        ImVec4 fondo = activa
                           ? ImVec4(pal.caja.x + (acento.x - pal.caja.x) * 0.22f,
                                    pal.caja.y + (acento.y - pal.caja.y) * 0.22f,
                                    pal.caja.z + (acento.z - pal.caja.z) * 0.22f, 1.0f)
                           : (i % 2 == 0 ? pal.caja : pal.cabecera);
        if (oculta && !activa) {
            fondo.w = 0.65f;
        }
        const ImU32 colorBorde = activa
                                     ? ImGui::ColorConvertFloat4ToU32(
                                           ImVec4(acento.x, acento.y, acento.z, 0.85f))
                                     : ImGui::GetColorU32(pal.borde);
        lista->AddRectFilled(filaMin, filaMax, ImGui::GetColorU32(fondo), Ui::px(4.0f));
        lista->AddRect(filaMin, filaMax, colorBorde, Ui::px(4.0f), 0, activa ? 1.5f : 1.0f);
        if (activa) {
            lista->AddRectFilled(filaMin, ImVec2(filaMin.x + Ui::px(3.5f), filaMax.y),
                                 ImGui::ColorConvertFloat4ToU32(acento), Ui::px(2.0f),
                                 ImDrawFlags_RoundCornersLeft);
        }

        ImGui::SetCursorScreenPos(ImVec2(filaMin.x + Ui::px(8.0f), filaMin.y + Ui::px(4.0f)));

        // Casilla de visibilidad al frente de la tarjeta.
        bool visible = c->visible;
        if (ImGui::Checkbox("##vis", &visible)) {
            tilemap->setCapaVisible(i, visible);
            Widgets::notificarEdicion();
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", visible ? "Ocultar capa" : "Mostrar capa");
        }

        ImGui::SameLine(0.0f, Ui::px(6.0f));
        const float anchoNombre =
            (std::max)(Ui::px(60.0f), anchoDisponible - anchoDerecha - alto - Ui::px(18.0f));
        char etiqueta[160];
        std::snprintf(etiqueta, sizeof(etiqueta), "#%d  %s  (%dx%d)%s%s", i + 1, c->nombre.c_str(),
                      c->ancho, c->alto, conGizmo ? " [G]" : "", oculta ? " [Oculta]" : "");
        if (oculta) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        }
        if (ImGui::Selectable(etiqueta, activa, ImGuiSelectableFlags_AllowOverlap,
                              ImVec2(anchoNombre, alto))) {
            capaActiva_ = i;
        }
        if (oculta) ImGui::PopStyleColor();
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Capa #%d: %s (%dx%d)%s", i + 1, c->nombre.c_str(), c->ancho, c->alto,
                              conGizmo ? " - Gizmo activo" : "");
        }

        // Controles alineados a la derecha: Colision, Subir, Bajar, Quitar.
        ImGui::SameLine();
        ImGui::SetCursorScreenPos(
            ImVec2(filaMax.x - anchoDerecha, filaMin.y + Ui::px(4.0f)));
        bool colision = c->colision;
        if (ImGui::Checkbox(textoCol, &colision)) {
            tilemap->setCapaColision(i, colision);
            Widgets::notificarEdicion();
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Activar colision en esta capa");

        ImGui::SameLine(0.0f, estilo.ItemSpacing.x);
        ImGui::BeginDisabled(i == 0);
        const bool subir = ImGui::Button("^##subir", ImVec2(btnCuadro, alto));
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("Subir capa en el orden");

        ImGui::SameLine(0.0f, estilo.ItemSpacing.x);
        ImGui::BeginDisabled(i == total - 1);
        const bool bajar = ImGui::Button("v##bajar", ImVec2(btnCuadro, alto));
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("Bajar capa en el orden");

        ImGui::SameLine(0.0f, estilo.ItemSpacing.x);
        const bool quitar = ImGui::Button("x##quitar", ImVec2(btnCuadro, alto));
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Eliminar capa");

        ImGui::SetCursorScreenPos(ImVec2(filaMin.x, filaMax.y + Ui::px(4.0f)));
        ImGui::PopID();

        if (subir && tilemap->moverCapa(i, i - 1)) {
            if (capaActiva_ == i) capaActiva_ = i - 1;
            else if (capaActiva_ == i - 1) capaActiva_ = i;
            ultimaCapaNombre_ = -1;
            Widgets::notificarEdicion();
            break;
        }
        if (bajar && tilemap->moverCapa(i, i + 1)) {
            if (capaActiva_ == i) capaActiva_ = i + 1;
            else if (capaActiva_ == i + 1) capaActiva_ = i;
            ultimaCapaNombre_ = -1;
            Widgets::notificarEdicion();
            break;
        }
        if (quitar) {
            tilemap->eliminarCapa(i);
            if (capaActiva_ >= tilemap->cantidadCapas()) capaActiva_ = tilemap->cantidadCapas() - 1;
            if (capaActiva_ < 0) capaActiva_ = 0;
            ultimaCapaNombre_ = -1;
            Widgets::notificarEdicion();
            break;
        }
    }

    ImGui::Spacing();
    // Capa nueva: ancho y alto en celdas y el boton en la misma fila.
    Widgets::etiqueta(tr(Texto::Tamano));
    const char* textoAgregar = tr(Texto::AgregarCapa);
    const float boton = ImGui::CalcTextSize(textoAgregar).x + estilo.FramePadding.x * 2.0f;
    const float campos =
        (std::max)(2.0f, Widgets::anchoValor() - boton - estilo.ItemSpacing.x * 2.0f);
    ImGui::SetNextItemWidth(std::floor(campos * 0.5f));
    ImGui::DragInt("##ancho", &anchoCapaNueva_, 0.2f, 1, 100000);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(campos - std::floor(campos * 0.5f));
    ImGui::DragInt("##alto", &altoCapaNueva_, 0.2f, 1, 100000);
    if (anchoCapaNueva_ < 1) anchoCapaNueva_ = 1;
    if (altoCapaNueva_ < 1) altoCapaNueva_ = 1;
    ImGui::SameLine();
    if (ImGui::Button(textoAgregar)) {
        const std::string nombreUnico = tilemap->generarNombreCapaUnico("Capa");
        const int indice =
            tilemap->agregarCapa(nombreUnico, anchoCapaNueva_, altoCapaNueva_, false);
        if (indice >= 0) {
            capaActiva_ = indice;
            ultimaCapaNombre_ = -1;
            Widgets::notificarEdicion();
        }
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tr(Texto::AnchoXAltoCeldasDe));

    // Propiedades dedicadas de la capa activa: nombre editable + Transform con Gizmo activo.
    if (CapaTilemap* activa = tilemap->capa(capaActiva_)) {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::PushID(capaActiva_);
        ImGui::TextDisabled("Capa activa (#%d)", capaActiva_ + 1);
        if (!activa->visible) {
            Widgets::nota("Esta capa esta oculta: activa su casilla de visibilidad para verla y pintar.");
        }

        if (ultimaCapaNombre_ != capaActiva_ ||
            std::string(bufferNombreCapa_) != activa->nombre) {
            std::snprintf(bufferNombreCapa_, sizeof(bufferNombreCapa_), "%s",
                          activa->nombre.c_str());
            ultimaCapaNombre_ = capaActiva_;
        }
        if (Widgets::campoTexto(tr(Texto::Nombre), bufferNombreCapa_, sizeof(bufferNombreCapa_))) {
            tilemap->setCapaNombre(capaActiva_, bufferNombreCapa_);
            Widgets::notificarEdicion();
        }

        if (Transform* capaTransform = tilemap->transformDeCapa(capaActiva_)) {
            if (!settingsTransformCapa_ || ultimoTransformCapa_ != capaTransform) {
                settingsTransformCapa_ =
                    std::make_unique<SettingsTransform>(capaTransform, gameObject_);
                settingsTransformCapa_->setDimension(DimensionProyecto::DosD);
                ultimoTransformCapa_ = capaTransform;
            }
            const bool gizmoAntes = capaTransform->gizmoHabilitado;
            settingsTransformCapa_->fijarContexto(contexto_);
            settingsTransformCapa_->showDataComponent();
            tilemap->sincronizarDesdeTransformCapa(capaActiva_);
            if (capaTransform->gizmoHabilitado != gizmoAntes) {
                tilemap->setGizmoCapa(capaActiva_, capaTransform->gizmoHabilitado);
                if (capaTransform->gizmoHabilitado && herramienta) {
                    herramienta->pausar();
                }
                Widgets::notificarEdicion();
            }
        }
        ImGui::PopID();
    } else {
        settingsTransformCapa_.reset();
        ultimoTransformCapa_ = nullptr;
    }

    if (herramienta) herramienta->setCapa(capaActiva_);
}

void SettingsTilemap::dibujarHerramienta(Tilemap* tilemap, HerramientaTilemap& herramienta) {
    const char* modos[] = {tr(Texto::Pincel), tr(Texto::Borrador), tr(Texto::Relleno), tr(Texto::Rectangulo)};
    static_assert(static_cast<int>(HerramientaTilemap::Modo::Pincel) == 0 &&
                      static_cast<int>(HerramientaTilemap::Modo::Borrador) == 1 &&
                      static_cast<int>(HerramientaTilemap::Modo::Relleno) == 2 &&
                      static_cast<int>(HerramientaTilemap::Modo::Rectangulo) == 3,
                  "los botones siguen el orden del enum");
    int modo = static_cast<int>(herramienta.modo());
    if (Widgets::segmentado(modos, 4, &modo)) herramienta.setModo(static_cast<HerramientaTilemap::Modo>(modo));

    const int capaGizmo = tilemap ? tilemap->capaConGizmoActivo() : -1;
    // El pincel se activa solo con el panel desplegado; se puede pausar para
    // usar el gizmo o seleccionar otro objeto sin plegar el panel.
    if (capaGizmo >= 0) {
        Widgets::nota("Gizmo de capa activo: desactivalo o pulsa 'Volver a pintar' para usar el pincel.");
        if (Widgets::botonAncho(tr(Texto::VolverAPintar))) {
            tilemap->setGizmoCapa(capaGizmo, false);
            herramienta.retomar();
        }
    } else if (herramienta.pausado()) {
        Widgets::nota("%s", tr(Texto::PincelEnPausa));
        if (Widgets::botonAncho(tr(Texto::VolverAPintar))) herramienta.retomar();
    } else {
        Widgets::nota("%s", tr(Texto::PincelActivo));
        if (Widgets::botonAncho(tr(Texto::SalirDelPincel))) herramienta.pausar();
    }
}

void SettingsTilemap::liberarAtlas() {
    if (atlas_ != Rendering::Backend::kInvalidHandle)
        Rendering::Backend::activeBackend().destroyTexture2D(atlas_);
    atlas_ = Rendering::Backend::kInvalidHandle;
    rutaAtlas_.clear();
}

void SettingsTilemap::asegurarAtlas(Tilemap* tilemap) {
    const std::string ruta = tilemap->rutaImagenTileset();
    if (ruta == rutaAtlas_) return;
    liberarAtlas();
    rutaAtlas_ = ruta;
    int ancho = 0, alto = 0, canales = 0;
    // Sin volteo global (default 0): seguro para decodificacion concurrente.
    unsigned char* pixeles = stbi_load(ruta.c_str(), &ancho, &alto, &canales, 4);
    if (!pixeles) return;
    Rendering::Backend::Image2D imagen;
    imagen.width = ancho;
    imagen.height = alto;
    imagen.pixels = pixeles;
    atlas_ = Rendering::Backend::activeBackend().createTexture2D(imagen);
    stbi_image_free(pixeles);
}

void SettingsTilemap::dibujarPaleta(Tilemap* tilemap, HerramientaTilemap* herramienta) {
    const Tileset& ts = tilemap->getTileset();
    asegurarAtlas(tilemap);
    std::uint32_t& elegido = tileLocal_;
    if (herramienta) elegido = herramienta->tile();

    const void* textura = atlas_ != Rendering::Backend::kInvalidHandle
                              ? Rendering::Backend::activeBackend().imguiTextureId(atlas_)
                              : nullptr;
    const float lado = Ui::px(32.0f);
    const float disponible = ImGui::GetContentRegionAvail().x;
    const int porFila =
        std::max(1, static_cast<int>(disponible / (lado + ImGui::GetStyle().ItemSpacing.x + Ui::px(8.0f))));
    ImGui::BeginChild("paleta", Ui::px(0, 180), ImGuiChildFlags_Borders);
    // El id 0 es la celda vacia: los tiles validos van de 1 a tileCount (inclusive).
    for (int id = 1; id <= ts.tileCount; ++id) {
        ImGui::PushID(id);
        const bool activo = elegido == static_cast<std::uint32_t>(id);
        if (activo)
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        bool pulsado = false;
        if (textura) {
            float uv[4];
            ts.uvDeTile(static_cast<std::uint32_t>(id), uv);
            // uvDeTile da coordenadas para la imagen volteada (como la sube el
            // motor); el atlas de la paleta no esta volteado.
            pulsado = ImGui::ImageButton(
                "##tile",
                static_cast<ImTextureID>(reinterpret_cast<std::intptr_t>(textura)),
                ImVec2(lado, lado), ImVec2(uv[0], 1.0f - uv[3]), ImVec2(uv[2], 1.0f - uv[1]));
        } else {
            char etiqueta[16];
            std::snprintf(etiqueta, sizeof(etiqueta), "%d", id);
            pulsado = ImGui::Button(etiqueta, ImVec2(lado, lado));
        }
        if (activo) ImGui::PopStyleColor();
        if (pulsado) {
            elegido = static_cast<std::uint32_t>(id);
            if (const int capaGizmo = tilemap->capaConGizmoActivo(); capaGizmo >= 0) {
                tilemap->setGizmoCapa(capaGizmo, false);
            }
            if (herramienta) {
                herramienta->setTile(elegido);
                herramienta->retomar();  // elegir un tile vuelve a pintar
                if (herramienta->modo() == HerramientaTilemap::Modo::Borrador)
                    herramienta->setModo(HerramientaTilemap::Modo::Pincel);
            }
        }
        const ColisionTile col = ts.colisionDe(static_cast<std::uint32_t>(id));
        const bool solido = col.tieneColision();
        if (solido) {
            // Indicador en la paleta para bloques con colision asignada.
            const ImVec2 bMin = ImGui::GetItemRectMin();
            const ImVec2 bMax = ImGui::GetItemRectMax();
            ImDrawList* dl = ImGui::GetWindowDrawList();
            dl->AddRect(bMin, bMax, IM_COL32(76, 217, 120, 210), 2.0f, 0, 1.5f);
            dl->AddCircleFilled(ImVec2(bMax.x - 5.0f, bMin.y + 5.0f), 3.0f,
                                IM_COL32(76, 217, 120, 255));
        }
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip(Localizacion::tr(solido ? Texto::TileSolido : Texto::TileN), id);
        ImGui::PopID();
        if (id % porFila != 0) ImGui::SameLine();
    }
    ImGui::EndChild();
}

void SettingsTilemap::dibujarImagenPendiente(Tilemap* tilemap) {
    if (!imagenPendiente_.empty()) {
        Widgets::nota(tr(Texto::ImagenComoTileset),
                      std::filesystem::path(imagenPendiente_).filename().string().c_str(),
                      anchoImagenPendiente_, altoImagenPendiente_);
        int tile[2] = {anchoTile_, altoTile_};
        Widgets::etiqueta(tr(Texto::TamanoTile));
        const float separacion = ImGui::GetStyle().ItemSpacing.x;
        const float mitad = std::floor((Widgets::anchoValor() - separacion) * 0.5f);
        ImGui::SetNextItemWidth(mitad);
        ImGui::DragInt("##anchoTile", &tile[0], 0.2f, 1, 4096, "%d px");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(Widgets::anchoValor());
        ImGui::DragInt("##altoTile", &tile[1], 0.2f, 1, 4096, "%d px");
        anchoTile_ = std::max(1, tile[0]);
        altoTile_ = std::max(1, tile[1]);
        const char* botones[] = {tr(Texto::CrearTileset), tr(Texto::Cancelar)};
        const int apretado = Widgets::filaBotones(botones, 2);
        if (apretado == 0) {
            std::string rutaTileset;
            if (escribirTilesetDesdeImagen(imagenPendiente_, anchoImagenPendiente_, altoImagenPendiente_,
                                           anchoTile_, altoTile_, rutaTileset, errorImagen_)) {
                tilemap->setRutaTileset(rutaTileset);
                imagenPendiente_.clear();
                errorImagen_.clear();
            }
        } else if (apretado == 1) {
            imagenPendiente_.clear();
            errorImagen_.clear();
        }
    }
    if (!errorImagen_.empty()) textoError(errorImagen_.c_str());
}
