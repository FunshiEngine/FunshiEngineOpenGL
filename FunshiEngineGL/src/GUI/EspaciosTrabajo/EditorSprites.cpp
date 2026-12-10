/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique
    SPDX-License-Identifier: Apache-2.0
*/
#include "EditorSprites.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <system_error>

#include <imgui.h>

#include "../../Assets/Imagenes/TextureManager.h"
#include "../../Configuracion/EditorConfig.h"
#include "../Tema/Escala.h"

namespace fs = std::filesystem;

namespace {

std::string aMinusculas(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

std::string quitarExtensionPng(std::string nombre) {
    const std::string low = aMinusculas(nombre);
    if (low.size() > 4 && low.compare(low.size() - 4, 4, ".png") == 0)
        return nombre.substr(0, nombre.size() - 4);
    return nombre;
}

std::string carpetaSpritesProyecto() {
    const std::string raiz = EditorConfig::raizAssetsFijada();
    if (!raiz.empty()) return (fs::path(raiz) / "Sprites").string();
    return (fs::current_path() / "Sprites").string();
}

const char* nombreHerramienta(HerramientaSprite h) {
    switch (h) {
        case HerramientaSprite::Pincel: return "Pincel (B)";
        case HerramientaSprite::Borrador: return "Borrador (E)";
        case HerramientaSprite::Cubeta: return "Cubeta (G)";
        case HerramientaSprite::Cuentagotas: return "Cuentagotas (I)";
        case HerramientaSprite::Linea: return "Linea (L)";
        case HerramientaSprite::Rectangulo: return "Rectangulo (R)";
        case HerramientaSprite::Elipse: return "Elipse (O)";
        case HerramientaSprite::Seleccion: return "Seleccion (M)";
    }
    return "Pincel";
}

constexpr std::array<ColorPixel, 16> kPaletaBase = {{
    {0, 0, 0, 255},       {255, 255, 255, 255}, {127, 127, 127, 255},
    {195, 195, 195, 255}, {237, 28, 36, 255},   {255, 127, 39, 255},
    {255, 242, 0, 255},   {34, 177, 76, 255},   {0, 162, 232, 255},
    {63, 72, 204, 255},   {163, 73, 164, 255},  {136, 0, 21, 255},
    {185, 122, 87, 255},  {255, 174, 201, 255}, {153, 217, 234, 255},
    {181, 230, 29, 255},
}};

std::uint8_t floatAByte(float v) noexcept {
    return static_cast<std::uint8_t>(std::clamp(std::round(v * 255.0f), 0.0f, 255.0f));
}

}  // namespace

EditorSprites::EditorSprites() {
    nuevoLienzo(32, 32, {0, 0, 0, 0});
}

EditorSprites::~EditorSprites() {
    liberarTexturaGpu();
}

void EditorSprites::liberarTexturaGpu() {
    if (texHandle_ != Rendering::Backend::kInvalidHandle) {
        Rendering::Backend::activeBackend().destroyTexture2D(texHandle_);
        texHandle_ = Rendering::Backend::kInvalidHandle;
    }
    texW_ = 0;
    texH_ = 0;
    texVersion_ = 0;
}

void EditorSprites::sincronizarTexturaGpu() {
    if (!lienzo_.valido()) return;
    if (texHandle_ != Rendering::Backend::kInvalidHandle &&
        texVersion_ == lienzo_.version() && texW_ == lienzo_.ancho() &&
        texH_ == lienzo_.alto()) {
        return;
    }

    Rendering::Backend::Image2D img;
    img.width = lienzo_.ancho();
    img.height = lienzo_.alto();
    img.pixels = lienzo_.pixeles().data();
    img.format = Rendering::Backend::TextureFormat::RGBA8;
    img.filter = Rendering::Backend::TextureFilter::Nearest;
    img.clampToEdge = true;

    auto& backend = Rendering::Backend::activeBackend();
    if (texHandle_ == Rendering::Backend::kInvalidHandle ||
        texW_ != img.width || texH_ != img.height) {
        liberarTexturaGpu();
        texHandle_ = backend.createTexture2D(img);
        texW_ = img.width;
        texH_ = img.height;
    } else {
        backend.updateTexture2D(texHandle_, img);
    }
    texVersion_ = lienzo_.version();
}

void EditorSprites::encuadrarEnCanvas(float canvasAncho, float canvasAlto) {
    if (!lienzo_.valido() || canvasAncho <= 20.0f || canvasAlto <= 20.0f) return;
    const float zX = (canvasAncho * 0.78f) / static_cast<float>(lienzo_.ancho());
    const float zY = (canvasAlto * 0.78f) / static_cast<float>(lienzo_.alto());
    zoom_ = std::clamp(std::floor(std::min(zX, zY)), 1.0f, 32.0f);
    if (zoom_ < 1.0f) zoom_ = 1.0f;
    panX_ = (canvasAncho - static_cast<float>(lienzo_.ancho()) * zoom_) * 0.5f;
    panY_ = (canvasAlto - static_cast<float>(lienzo_.alto()) * zoom_) * 0.5f;
    pendienteEncuadrar_ = false;
}

ColorPixel EditorSprites::colorPrimarioPx() const noexcept {
    return {floatAByte(colorPrimario_[0]), floatAByte(colorPrimario_[1]),
            floatAByte(colorPrimario_[2]), floatAByte(colorPrimario_[3])};
}

ColorPixel EditorSprites::colorSecundarioPx() const noexcept {
    return {floatAByte(colorSecundario_[0]), floatAByte(colorSecundario_[1]),
            floatAByte(colorSecundario_[2]), floatAByte(colorSecundario_[3])};
}

void EditorSprites::setColorPrimario(ColorPixel c) noexcept {
    colorPrimario_[0] = static_cast<float>(c.r) / 255.0f;
    colorPrimario_[1] = static_cast<float>(c.g) / 255.0f;
    colorPrimario_[2] = static_cast<float>(c.b) / 255.0f;
    colorPrimario_[3] = static_cast<float>(c.a) / 255.0f;
}

void EditorSprites::registrarColorReciente(ColorPixel c) {
    auto it = std::find(coloresRecientes_.begin(), coloresRecientes_.end(), c);
    if (it != coloresRecientes_.end()) coloresRecientes_.erase(it);
    coloresRecientes_.insert(coloresRecientes_.begin(), c);
    if (coloresRecientes_.size() > 12) coloresRecientes_.resize(12);
}

void EditorSprites::nuevoLienzo(int ancho, int alto, ColorPixel relleno) {
    lienzo_.crearNuevo(ancho, alto, relleno);
    rutaAbierta_.clear();
    std::snprintf(nombreArchivo_, sizeof(nombreArchivo_), "%s", "nuevo_sprite");
    tieneSeleccion_ = false;
    pendienteEncuadrar_ = true;
    mensajeEstado_.clear();
    mensajeEsError_ = false;
}

bool EditorSprites::abrirArchivo(const std::string& rutaAbsoluta) {
    refrescarArchivosProyecto();
    std::string error;
    if (!lienzo_.cargarDesdeArchivo(rutaAbsoluta, error)) {
        mensajeEstado_ = error;
        mensajeEsError_ = true;
        return false;
    }
    rutaAbierta_ = rutaAbsoluta;
    const std::string base =
        quitarExtensionPng(fs::path(rutaAbsoluta).filename().string());
    std::snprintf(nombreArchivo_, sizeof(nombreArchivo_), "%s", base.c_str());
    tieneSeleccion_ = false;
    pendienteEncuadrar_ = true;
    mensajeEstado_ = "Abierto: " + fs::path(rutaAbsoluta).filename().string();
    mensajeEsError_ = false;
    return true;
}

void EditorSprites::notificarRecargaTextura(const std::string& rutaAbsoluta) {
    if (textureManager_) {
        textureManager_->invalidarTextura(rutaAbsoluta);
        const std::string rel = EditorConfig::relativizarRuta(rutaAbsoluta);
        if (rel != rutaAbsoluta) textureManager_->invalidarTextura(rel);
    }
    if (onSpriteGuardado_) onSpriteGuardado_(rutaAbsoluta);
}

bool EditorSprites::guardarActual() {
    const std::string limpio = quitarExtensionPng(nombreArchivo_);
    if (!rutaAbierta_.empty()) {
        const std::string baseAbierta =
            quitarExtensionPng(fs::path(rutaAbierta_).filename().string());
        if (limpio.empty() || limpio == baseAbierta) {
            std::string error;
            if (!lienzo_.guardarPng(rutaAbierta_, error)) {
                mensajeEstado_ = error;
                mensajeEsError_ = true;
                return false;
            }
            lienzo_.marcarGuardado();
            notificarRecargaTextura(rutaAbierta_);
            mensajeEstado_ = "Guardado y recargado: " +
                             fs::path(rutaAbierta_).filename().string();
            mensajeEsError_ = false;
            refrescarArchivosProyecto();
            return true;
        }
    }
    return guardarComo(limpio.empty() ? "nuevo_sprite" : limpio);
}

bool EditorSprites::guardarComo(const std::string& nombreBase) {
    const std::string carpeta = carpetaSpritesProyecto();
    std::error_code ec;
    fs::create_directories(carpeta, ec);
    const std::string limpio = quitarExtensionPng(nombreBase);
    const std::string destino = (fs::path(carpeta) / (limpio + ".png")).string();

    std::string error;
    if (!lienzo_.guardarPng(destino, error)) {
        mensajeEstado_ = error;
        mensajeEsError_ = true;
        return false;
    }
    rutaAbierta_ = destino;
    std::snprintf(nombreArchivo_, sizeof(nombreArchivo_), "%s", limpio.c_str());
    lienzo_.marcarGuardado();
    notificarRecargaTextura(destino);
    mensajeEstado_ = "Guardado en " + EditorConfig::relativizarRuta(destino);
    mensajeEsError_ = false;
    refrescarArchivosProyecto();
    return true;
}

void EditorSprites::refrescarArchivosProyecto() {
    archivosPng_.clear();
    archivosEscaneados_ = true;
    const std::string raiz = EditorConfig::raizAssetsFijada();
    if (raiz.empty()) return;
    std::error_code ec;
    if (!fs::is_directory(raiz, ec)) return;

    fs::recursive_directory_iterator it(
        raiz, fs::directory_options::skip_permission_denied, ec);
    const fs::recursive_directory_iterator fin;
    for (; !ec && it != fin; it.increment(ec)) {
        std::error_code ecReg;
        if (!it->is_regular_file(ecReg) || ecReg) continue;
        const std::string ext = aMinusculas(it->path().extension().string());
        if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp" ||
            ext == ".tga") {
            archivosPng_.push_back(it->path().string());
        }
    }
    std::sort(archivosPng_.begin(), archivosPng_.end());
}

void EditorSprites::manejarAtajosTeclado() {
    const ImGuiIO& io = ImGui::GetIO();
    if (io.WantTextInput) return;

    if (io.KeyCtrl) {
        if (ImGui::IsKeyPressed(ImGuiKey_S)) guardarActual();
        if (ImGui::IsKeyPressed(ImGuiKey_Z)) {
            if (io.KeyShift)
                lienzo_.rehacer();
            else
                lienzo_.deshacer();
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Y)) lienzo_.rehacer();
        return;
    }

    if (ImGui::IsKeyPressed(ImGuiKey_B)) herramienta_ = HerramientaSprite::Pincel;
    if (ImGui::IsKeyPressed(ImGuiKey_E)) herramienta_ = HerramientaSprite::Borrador;
    if (ImGui::IsKeyPressed(ImGuiKey_G)) herramienta_ = HerramientaSprite::Cubeta;
    if (ImGui::IsKeyPressed(ImGuiKey_I)) herramienta_ = HerramientaSprite::Cuentagotas;
    if (ImGui::IsKeyPressed(ImGuiKey_L)) herramienta_ = HerramientaSprite::Linea;
    if (ImGui::IsKeyPressed(ImGuiKey_R)) herramienta_ = HerramientaSprite::Rectangulo;
    if (ImGui::IsKeyPressed(ImGuiKey_O)) herramienta_ = HerramientaSprite::Elipse;
    if (ImGui::IsKeyPressed(ImGuiKey_M)) herramienta_ = HerramientaSprite::Seleccion;
    if (ImGui::IsKeyPressed(ImGuiKey_X)) {
        for (int i = 0; i < 4; ++i) std::swap(colorPrimario_[i], colorSecundario_[i]);
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Escape)) tieneSeleccion_ = false;
    if (tieneSeleccion_ && ImGui::IsKeyPressed(ImGuiKey_Delete)) {
        lienzo_.guardarSnapshot();
        lienzo_.limpiarRectangulo(selX0_, selY0_, selX1_, selY1_);
    }
}

void EditorSprites::renderizarPantallaCompleta(float x, float y, float ancho,
                                               float alto) {
    if (!archivosEscaneados_) refrescarArchivosProyecto();
    sincronizarTexturaGpu();

    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(ancho, alto), ImGuiCond_Always);
    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoDocking;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Ui::px(8), Ui::px(8)));
    if (ImGui::Begin("##EspacioSprites", nullptr, flags)) {
        manejarAtajosTeclado();
        dibujarBarraSuperior();
        ImGui::Separator();

        const float anchoIzq = Ui::px(250.0f);
        const float anchoDer = Ui::px(280.0f);
        const float altoRestante = ImGui::GetContentRegionAvail().y;

        ImGui::BeginChild("##SpritesPanelIzq", ImVec2(anchoIzq, altoRestante), true);
        dibujarPanelIzquierdo();
        ImGui::EndChild();

        ImGui::SameLine();

        const float anchoCentro =
            std::max(Ui::px(240.0f),
                     ImGui::GetContentRegionAvail().x - anchoDer - Ui::px(8.0f));
        ImGui::BeginChild("##SpritesCanvasCentro", ImVec2(anchoCentro, altoRestante),
                          true,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        dibujarCanvasCentral();
        ImGui::EndChild();

        ImGui::SameLine();

        ImGui::BeginChild("##SpritesPanelDer", ImVec2(0, altoRestante), true);
        dibujarPanelDerecho();
        ImGui::EndChild();

        dibujarModales();
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

void EditorSprites::dibujarBarraSuperior() {
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Sprite:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(Ui::px(170.0f));
    ImGui::InputText("##NombreSprite", nombreArchivo_, sizeof(nombreArchivo_));
    if (lienzo_.modificado()) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.25f, 1.0f), "*");
    }

    ImGui::SameLine();
    if (ImGui::Button("Nuevo...")) abrirModalNuevo_ = true;
    ImGui::SameLine();
    if (ImGui::Button("Guardar (Ctrl+S)")) guardarActual();
    ImGui::SameLine();
    ImGui::BeginDisabled(!lienzo_.puedeDeshacer());
    if (ImGui::Button("Deshacer")) lienzo_.deshacer();
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(!lienzo_.puedeRehacer());
    if (ImGui::Button("Rehacer")) lienzo_.rehacer();
    ImGui::EndDisabled();

    ImGui::SameLine();
    if (ImGui::Button("Encuadrar")) pendienteEncuadrar_ = true;
    ImGui::SameLine();
    ImGui::Checkbox("Grilla px", &mostrarGrillaPixeles_);
    ImGui::SameLine();
    ImGui::Checkbox("Grilla sheet", &mostrarGrillaSheet_);
    if (mostrarGrillaSheet_) {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(Ui::px(45.0f));
        if (ImGui::DragInt("##SheetC", &sheetCols_, 0.1f, 1, 64))
            sheetCols_ = std::max(1, sheetCols_);
        ImGui::SameLine();
        ImGui::TextUnformatted("x");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(Ui::px(45.0f));
        if (ImGui::DragInt("##SheetF", &sheetFilas_, 0.1f, 1, 64))
            sheetFilas_ = std::max(1, sheetFilas_);
    }

    if (!mensajeEstado_.empty()) {
        ImGui::SameLine();
        const ImVec4 col = mensajeEsError_
                               ? ImVec4(1.0f, 0.42f, 0.42f, 1.0f)
                               : ImVec4(0.45f, 0.90f, 0.55f, 1.0f);
        ImGui::TextColored(col, "  %s", mensajeEstado_.c_str());
    }
}

void EditorSprites::dibujarPanelIzquierdo() {
    ImGui::TextDisabled("HERRAMIENTAS");
    auto botonHerramienta = [&](HerramientaSprite h, const char* texto) {
        const bool activa = (herramienta_ == h);
        if (activa) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.48f, 0.78f, 1.0f));
        }
        if (ImGui::Button(texto, ImVec2(Ui::px(110.0f), 0.0f))) herramienta_ = h;
        if (activa) ImGui::PopStyleColor();
    };

    botonHerramienta(HerramientaSprite::Pincel, "Pincel [B]");
    ImGui::SameLine();
    botonHerramienta(HerramientaSprite::Borrador, "Borrador [E]");

    botonHerramienta(HerramientaSprite::Cubeta, "Cubeta [G]");
    ImGui::SameLine();
    botonHerramienta(HerramientaSprite::Cuentagotas, "Gotero [I]");

    botonHerramienta(HerramientaSprite::Linea, "Linea [L]");
    ImGui::SameLine();
    botonHerramienta(HerramientaSprite::Rectangulo, "Rect [R]");

    botonHerramienta(HerramientaSprite::Elipse, "Elipse [O]");
    ImGui::SameLine();
    botonHerramienta(HerramientaSprite::Seleccion, "Selec [M]");

    ImGui::Spacing();
    ImGui::SliderInt("Tamano px", &tamanoPincel_, 1, 16);
    ImGui::Checkbox("Rellenar figuras", &rellenoFiguras_);
    ImGui::Checkbox("Simetria Horizontal", &simetriaH_);
    ImGui::Checkbox("Simetria Vertical", &simetriaV_);

    if (tieneSeleccion_) {
        if (ImGui::Button("Borrar seleccion (Supr)", ImVec2(-1.0f, 0.0f))) {
            lienzo_.guardarSnapshot();
            lienzo_.limpiarRectangulo(selX0_, selY0_, selX1_, selY1_);
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("TRANSFORMACIONES");
    if (ImGui::Button("Voltear H", ImVec2(Ui::px(110.0f), 0.0f))) {
        lienzo_.guardarSnapshot();
        lienzo_.voltearHorizontal();
    }
    ImGui::SameLine();
    if (ImGui::Button("Voltear V", ImVec2(Ui::px(110.0f), 0.0f))) {
        lienzo_.guardarSnapshot();
        lienzo_.voltearVertical();
    }
    if (ImGui::Button("Rotar 90°", ImVec2(Ui::px(110.0f), 0.0f))) {
        lienzo_.guardarSnapshot();
        lienzo_.rotar90Horario();
        pendienteEncuadrar_ = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Redimensionar...", ImVec2(Ui::px(110.0f), 0.0f))) {
        redimAncho_ = lienzo_.ancho();
        redimAlto_ = lienzo_.alto();
        abrirModalRedimensionar_ = true;
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("SPRITES DEL PROYECTO");
    ImGui::SameLine();
    if (ImGui::SmallButton("Refrescar")) refrescarArchivosProyecto();

    ImGui::BeginChild("##ListaPngs", ImVec2(0, 0), true);
    if (archivosPng_.empty()) {
        ImGui::TextDisabled("Sin imagenes en src/");
    } else {
        for (const std::string& ruta : archivosPng_) {
            const std::string rel = EditorConfig::relativizarRuta(ruta);
            const bool sel = (ruta == rutaAbierta_);
            if (ImGui::Selectable(rel.c_str(), sel)) abrirArchivo(ruta);
        }
    }
    ImGui::EndChild();
}

void EditorSprites::dibujarCanvasCentral() {
    const ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    const ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    const float altoHud = Ui::px(24.0f);
    const ImVec2 areaSize(canvasSize.x, std::max(40.0f, canvasSize.y - altoHud));
    const ImVec2 areaMax(canvasPos.x + areaSize.x, canvasPos.y + areaSize.y);

    if (pendienteEncuadrar_) encuadrarEnCanvas(areaSize.x, areaSize.y);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(canvasPos, areaMax, IM_COL32(20, 22, 27, 255));

    ImGui::InvisibleButton("##SpriteCanvasHit", areaSize,
                           ImGuiButtonFlags_MouseButtonLeft |
                               ImGuiButtonFlags_MouseButtonRight |
                               ImGuiButtonFlags_MouseButtonMiddle);
    const bool hover = ImGui::IsItemHovered();
    const ImGuiIO& io = ImGui::GetIO();

    // Zoom centrado en el cursor
    if (hover && std::fabs(io.MouseWheel) > 0.01f) {
        const float pxAntes = (io.MousePos.x - canvasPos.x - panX_) / zoom_;
        const float pyAntes = (io.MousePos.y - canvasPos.y - panY_) / zoom_;
        const float factor = io.MouseWheel > 0.0f ? 1.2f : (1.0f / 1.2f);
        zoom_ = std::clamp(zoom_ * factor, 1.0f, 64.0f);
        panX_ = io.MousePos.x - canvasPos.x - pxAntes * zoom_;
        panY_ = io.MousePos.y - canvasPos.y - pyAntes * zoom_;
    }

    // Pan con click medio o Alt+Izquierdo
    const bool paneando =
        hover && (ImGui::IsMouseDragging(ImGuiMouseButton_Middle) ||
                  (io.KeyAlt && ImGui::IsMouseDragging(ImGuiMouseButton_Left)));
    if (paneando) {
        panX_ += io.MouseDelta.x;
        panY_ += io.MouseDelta.y;
    }

    const ImVec2 imgMin(canvasPos.x + panX_, canvasPos.y + panY_);
    const ImVec2 imgMax(imgMin.x + static_cast<float>(lienzo_.ancho()) * zoom_,
                        imgMin.y + static_cast<float>(lienzo_.alto()) * zoom_);

    dl->PushClipRect(canvasPos, areaMax, true);

    // 1) Fondo ajedrezado bajo el sprite
    const float celda = std::max(8.0f, zoom_ >= 8.0f ? zoom_ : 10.0f);
    for (float y = imgMin.y; y < imgMax.y; y += celda) {
        for (float x = imgMin.x; x < imgMax.x; x += celda) {
            const int ix = static_cast<int>((x - imgMin.x) / celda);
            const int iy = static_cast<int>((y - imgMin.y) / celda);
            dl->AddRectFilled(
                ImVec2(x, y),
                ImVec2(std::min(x + celda, imgMax.x), std::min(y + celda, imgMax.y)),
                ((ix + iy) % 2 == 0) ? IM_COL32(66, 70, 78, 255)
                                     : IM_COL32(46, 49, 56, 255));
        }
    }

    // 2) Textura del lienzo (pixel-perfect GL_NEAREST)
    if (texHandle_ != Rendering::Backend::kInvalidHandle) {
        ImTextureID texId = reinterpret_cast<ImTextureID>(
            Rendering::Backend::activeBackend().imguiTextureId(texHandle_));
        dl->AddImage(texId, imgMin, imgMax);
    }

    // 3) Grilla de pixeles (si zoom >= 6)
    if (mostrarGrillaPixeles_ && zoom_ >= 6.0f) {
        const ImU32 colGrid = IM_COL32(255, 255, 255, 36);
        for (int gx = 1; gx < lienzo_.ancho(); ++gx) {
            const float sx = imgMin.x + static_cast<float>(gx) * zoom_;
            dl->AddLine(ImVec2(sx, imgMin.y), ImVec2(sx, imgMax.y), colGrid);
        }
        for (int gy = 1; gy < lienzo_.alto(); ++gy) {
            const float sy = imgMin.y + static_cast<float>(gy) * zoom_;
            dl->AddLine(ImVec2(imgMin.x, sy), ImVec2(imgMax.x, sy), colGrid);
        }
    }

    // 4) Grilla de spritesheet
    if (mostrarGrillaSheet_ && (sheetCols_ > 1 || sheetFilas_ > 1)) {
        const ImU32 colSheet = IM_COL32(90, 210, 255, 190);
        const float pasoX = (imgMax.x - imgMin.x) / static_cast<float>(sheetCols_);
        const float pasoY = (imgMax.y - imgMin.y) / static_cast<float>(sheetFilas_);
        for (int c = 1; c < sheetCols_; ++c) {
            const float sx = imgMin.x + pasoX * static_cast<float>(c);
            dl->AddLine(ImVec2(sx, imgMin.y), ImVec2(sx, imgMax.y), colSheet, 1.5f);
        }
        for (int f = 1; f < sheetFilas_; ++f) {
            const float sy = imgMin.y + pasoY * static_cast<float>(f);
            dl->AddLine(ImVec2(imgMin.x, sy), ImVec2(imgMax.x, sy), colSheet, 1.5f);
        }
    }

    // Borde del sprite
    dl->AddRect(imgMin, imgMax, IM_COL32(150, 165, 190, 220), 0.0f, 0, 1.5f);

    // 5) Interaccion de dibujo sobre pixeles
    const int px = static_cast<int>(std::floor((io.MousePos.x - imgMin.x) / zoom_));
    const int py = static_cast<int>(std::floor((io.MousePos.y - imgMin.y) / zoom_));
    cursorDentro_ =
        hover && px >= 0 && px < lienzo_.ancho() && py >= 0 && py < lienzo_.alto();
    if (cursorDentro_) {
        cursorPxX_ = px;
        cursorPxY_ = py;
    }

    // Click derecho rapido = cuentagotas en cualquier herramienta
    if (cursorDentro_ && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        setColorPrimario(lienzo_.obtenerPixel(px, py));
    }

    const int radio = std::max(0, (tamanoPincel_ - 1) / 2);
    if (cursorDentro_ && !io.KeyAlt && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        if (herramienta_ == HerramientaSprite::Cuentagotas) {
            setColorPrimario(lienzo_.obtenerPixel(px, py));
        } else if (herramienta_ == HerramientaSprite::Cubeta) {
            lienzo_.guardarSnapshot();
            const ColorPixel col = colorPrimarioPx();
            lienzo_.rellenarCubeta(px, py, col);
            registrarColorReciente(col);
        } else if (herramienta_ == HerramientaSprite::Pincel ||
                   herramienta_ == HerramientaSprite::Borrador) {
            lienzo_.guardarSnapshot();
            trazando_ = true;
            trazoInicioX_ = trazoPrevX_ = trazoActualX_ = px;
            trazoInicioY_ = trazoPrevY_ = trazoActualY_ = py;
            const ColorPixel col = (herramienta_ == HerramientaSprite::Borrador)
                                       ? ColorPixel{0, 0, 0, 0}
                                       : colorPrimarioPx();
            lienzo_.pintarPincel(px, py, radio, col, simetriaH_, simetriaV_);
            if (herramienta_ == HerramientaSprite::Pincel)
                registrarColorReciente(col);
        } else {
            // Linea, Rectangulo, Elipse, Seleccion
            trazando_ = true;
            trazoInicioX_ = trazoPrevX_ = trazoActualX_ = px;
            trazoInicioY_ = trazoPrevY_ = trazoActualY_ = py;
        }
    }

    if (trazando_ && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        const int cx = std::clamp(px, 0, std::max(0, lienzo_.ancho() - 1));
        const int cy = std::clamp(py, 0, std::max(0, lienzo_.alto() - 1));
        trazoActualX_ = cx;
        trazoActualY_ = cy;
        if (herramienta_ == HerramientaSprite::Pincel ||
            herramienta_ == HerramientaSprite::Borrador) {
            if (cx != trazoPrevX_ || cy != trazoPrevY_) {
                const ColorPixel col =
                    (herramienta_ == HerramientaSprite::Borrador)
                        ? ColorPixel{0, 0, 0, 0}
                        : colorPrimarioPx();
                lienzo_.dibujarLinea(trazoPrevX_, trazoPrevY_, cx, cy, radio, col,
                                     simetriaH_, simetriaV_);
                trazoPrevX_ = cx;
                trazoPrevY_ = cy;
            }
        }
    }

    if (trazando_ && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
        const ColorPixel col = colorPrimarioPx();
        if (herramienta_ == HerramientaSprite::Linea) {
            lienzo_.guardarSnapshot();
            lienzo_.dibujarLinea(trazoInicioX_, trazoInicioY_, trazoActualX_,
                                 trazoActualY_, radio, col, simetriaH_, simetriaV_);
            registrarColorReciente(col);
        } else if (herramienta_ == HerramientaSprite::Rectangulo) {
            lienzo_.guardarSnapshot();
            lienzo_.dibujarRectangulo(trazoInicioX_, trazoInicioY_, trazoActualX_,
                                      trazoActualY_, rellenoFiguras_,
                                      std::max(1, tamanoPincel_), col);
            registrarColorReciente(col);
        } else if (herramienta_ == HerramientaSprite::Elipse) {
            lienzo_.guardarSnapshot();
            lienzo_.dibujarElipse(trazoInicioX_, trazoInicioY_, trazoActualX_,
                                  trazoActualY_, rellenoFiguras_, col);
            registrarColorReciente(col);
        } else if (herramienta_ == HerramientaSprite::Seleccion) {
            selX0_ = std::min(trazoInicioX_, trazoActualX_);
            selY0_ = std::min(trazoInicioY_, trazoActualY_);
            selX1_ = std::max(trazoInicioX_, trazoActualX_);
            selY1_ = std::max(trazoInicioY_, trazoActualY_);
            tieneSeleccion_ = true;
        }
        trazando_ = false;
    }

    // 6) Overlay de vista previa de figura o seleccion
    auto pxARect = [&](int x0, int y0, int x1, int y1, ImVec2& rMin, ImVec2& rMax) {
        const int mnX = std::min(x0, x1);
        const int mnY = std::min(y0, y1);
        const int mxX = std::max(x0, x1);
        const int mxY = std::max(y0, y1);
        rMin = ImVec2(imgMin.x + static_cast<float>(mnX) * zoom_,
                      imgMin.y + static_cast<float>(mnY) * zoom_);
        rMax = ImVec2(imgMin.x + static_cast<float>(mxX + 1) * zoom_,
                      imgMin.y + static_cast<float>(mxY + 1) * zoom_);
    };

    if (trazando_) {
        if (herramienta_ == HerramientaSprite::Linea) {
            const ImVec2 a(imgMin.x + (static_cast<float>(trazoInicioX_) + 0.5f) * zoom_,
                           imgMin.y + (static_cast<float>(trazoInicioY_) + 0.5f) * zoom_);
            const ImVec2 b(imgMin.x + (static_cast<float>(trazoActualX_) + 0.5f) * zoom_,
                           imgMin.y + (static_cast<float>(trazoActualY_) + 0.5f) * zoom_);
            dl->AddLine(a, b, IM_COL32(255, 220, 80, 230), 2.0f);
        } else if (herramienta_ == HerramientaSprite::Rectangulo ||
                   herramienta_ == HerramientaSprite::Seleccion) {
            ImVec2 rMin, rMax;
            pxARect(trazoInicioX_, trazoInicioY_, trazoActualX_, trazoActualY_,
                    rMin, rMax);
            dl->AddRect(rMin, rMax, IM_COL32(255, 220, 80, 230), 0.0f, 0, 2.0f);
        } else if (herramienta_ == HerramientaSprite::Elipse) {
            ImVec2 rMin, rMax;
            pxARect(trazoInicioX_, trazoInicioY_, trazoActualX_, trazoActualY_,
                    rMin, rMax);
            dl->AddRect(rMin, rMax, IM_COL32(120, 225, 255, 190), 0.0f, 0, 1.5f);
        }
    }

    if (tieneSeleccion_) {
        ImVec2 rMin, rMax;
        pxARect(selX0_, selY0_, selX1_, selY1_, rMin, rMax);
        dl->AddRectFilled(rMin, rMax, IM_COL32(80, 170, 255, 45));
        dl->AddRect(rMin, rMax, IM_COL32(110, 205, 255, 240), 0.0f, 0, 2.0f);
    }

    // Cursor de pixel resaltado
    if (cursorDentro_) {
        const ImVec2 cMin(imgMin.x + static_cast<float>(cursorPxX_ - radio) * zoom_,
                          imgMin.y + static_cast<float>(cursorPxY_ - radio) * zoom_);
        const ImVec2 cMax(imgMin.x + static_cast<float>(cursorPxX_ + radio + 1) * zoom_,
                          imgMin.y + static_cast<float>(cursorPxY_ + radio + 1) * zoom_);
        dl->AddRect(cMin, cMax, IM_COL32(255, 255, 255, 220), 0.0f, 0, 1.5f);
    }

    dl->PopClipRect();

    // 7) HUD inferior del canvas
    ImGui::Text("Cursor: %s   |   Lienzo: %dx%d px   |   Zoom: %.0f%%   |   %s",
                cursorDentro_
                    ? (std::to_string(cursorPxX_) + ", " + std::to_string(cursorPxY_)).c_str()
                    : "-",
                lienzo_.ancho(), lienzo_.alto(), zoom_ * 100.0f,
                nombreHerramienta(herramienta_));
}

void EditorSprites::dibujarPanelDerecho() {
    ImGui::TextDisabled("COLOR");
    ImGui::ColorButton("##Prim", ImVec4(colorPrimario_[0], colorPrimario_[1],
                                        colorPrimario_[2], colorPrimario_[3]),
                       0, ImVec2(Ui::px(34), Ui::px(34)));
    ImGui::SameLine();
    ImGui::ColorButton("##Sec", ImVec4(colorSecundario_[0], colorSecundario_[1],
                                       colorSecundario_[2], colorSecundario_[3]),
                       0, ImVec2(Ui::px(28), Ui::px(28)));
    ImGui::SameLine();
    if (ImGui::Button("Intercambiar [X]")) {
        for (int i = 0; i < 4; ++i) std::swap(colorPrimario_[i], colorSecundario_[i]);
    }

    ImGui::ColorPicker4("##PickerSprite", colorPrimario_,
                        ImGuiColorEditFlags_AlphaBar |
                            ImGuiColorEditFlags_DisplayRGB |
                            ImGuiColorEditFlags_DisplayHex |
                            ImGuiColorEditFlags_NoSidePreview);

    ImGui::Spacing();
    ImGui::TextDisabled("PALETA");
    for (int i = 0; i < static_cast<int>(kPaletaBase.size()); ++i) {
        if (i % 8 != 0) ImGui::SameLine();
        const ColorPixel c = kPaletaBase[static_cast<std::size_t>(i)];
        ImGui::PushID(i);
        const ImVec4 v(c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f);
        if (ImGui::ColorButton("##Pal", v, ImGuiColorEditFlags_NoTooltip,
                               ImVec2(Ui::px(24), Ui::px(24)))) {
            setColorPrimario(c);
        }
        ImGui::PopID();
    }

    if (!coloresRecientes_.empty()) {
        ImGui::Spacing();
        ImGui::TextDisabled("RECIENTES");
        for (int i = 0; i < static_cast<int>(coloresRecientes_.size()); ++i) {
            if (i % 6 != 0) ImGui::SameLine();
            const ColorPixel c = coloresRecientes_[static_cast<std::size_t>(i)];
            ImGui::PushID(100 + i);
            const ImVec4 v(c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f);
            if (ImGui::ColorButton("##Rec", v, ImGuiColorEditFlags_NoTooltip,
                                   ImVec2(Ui::px(24), Ui::px(24)))) {
                setColorPrimario(c);
            }
            ImGui::PopID();
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("VISTA PREVIA");
    const int totalFrames = std::max(1, sheetCols_ * sheetFilas_);
    if (totalFrames > 1) {
        if (ImGui::SmallButton(previewAnimando_ ? "Pausar" : "Play"))
            previewAnimando_ = !previewAnimando_;
        ImGui::SameLine();
        ImGui::SetNextItemWidth(Ui::px(110.0f));
        ImGui::SliderFloat("FPS", &previewFps_, 1.0f, 30.0f, "%.0f");
        if (previewAnimando_ && previewFps_ > 0.0f) {
            previewAcum_ += ImGui::GetIO().DeltaTime;
            const float periodo = 1.0f / previewFps_;
            while (previewAcum_ >= periodo) {
                previewAcum_ -= periodo;
                previewFrame_ = (previewFrame_ + 1) % totalFrames;
            }
        }
    } else {
        previewFrame_ = 0;
    }

    const float lado = Ui::px(120.0f);
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    const ImVec2 p1(p0.x + lado, p0.y + lado);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p0, p1, IM_COL32(45, 48, 56, 255));
    if (texHandle_ != Rendering::Backend::kInvalidHandle) {
        const int col = previewFrame_ % std::max(1, sheetCols_);
        const int fil = previewFrame_ / std::max(1, sheetCols_);
        const float u0 = static_cast<float>(col) / static_cast<float>(std::max(1, sheetCols_));
        const float v0 = static_cast<float>(fil) / static_cast<float>(std::max(1, sheetFilas_));
        const float u1 = static_cast<float>(col + 1) / static_cast<float>(std::max(1, sheetCols_));
        const float v1 = static_cast<float>(fil + 1) / static_cast<float>(std::max(1, sheetFilas_));
        ImTextureID texId = reinterpret_cast<ImTextureID>(
            Rendering::Backend::activeBackend().imguiTextureId(texHandle_));
        dl->AddImage(texId, p0, p1, ImVec2(u0, v0), ImVec2(u1, v1));
    }
    dl->AddRect(p0, p1, IM_COL32(120, 130, 150, 220));
    ImGui::Dummy(ImVec2(lado, lado));
}

void EditorSprites::dibujarModales() {
    if (abrirModalNuevo_) {
        ImGui::OpenPopup("Nuevo Sprite##Modal");
        abrirModalNuevo_ = false;
    }
    if (ImGui::BeginPopupModal("Nuevo Sprite##Modal", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("Presets:");
        const int presets[] = {16, 32, 64, 128, 256};
        for (int p : presets) {
            ImGui::SameLine();
            char lbl[16];
            std::snprintf(lbl, sizeof(lbl), "%dx%d", p, p);
            if (ImGui::SmallButton(lbl)) {
                nuevoAncho_ = p;
                nuevoAlto_ = p;
            }
        }
        ImGui::DragInt("Ancho (px)", &nuevoAncho_, 1.0f, 1, 2048);
        ImGui::DragInt("Alto (px)", &nuevoAlto_, 1.0f, 1, 2048);
        ImGui::Checkbox("Fondo transparente", &nuevoTransparente_);

        if (ImGui::Button("Crear", ImVec2(Ui::px(100), 0))) {
            const ColorPixel fondo =
                nuevoTransparente_ ? ColorPixel{0, 0, 0, 0} : colorPrimarioPx();
            nuevoLienzo(nuevoAncho_, nuevoAlto_, fondo);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancelar", ImVec2(Ui::px(100), 0))) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (abrirModalRedimensionar_) {
        ImGui::OpenPopup("Redimensionar Sprite##Modal");
        abrirModalRedimensionar_ = false;
    }
    if (ImGui::BeginPopupModal("Redimensionar Sprite##Modal", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::DragInt("Nuevo ancho", &redimAncho_, 1.0f, 1, 2048);
        ImGui::DragInt("Nuevo alto", &redimAlto_, 1.0f, 1, 2048);
        ImGui::Checkbox("Reescalar contenido (Nearest)", &redimReescalar_);
        if (ImGui::Button("Aplicar", ImVec2(Ui::px(100), 0))) {
            lienzo_.guardarSnapshot();
            lienzo_.redimensionar(redimAncho_, redimAlto_, redimReescalar_);
            pendienteEncuadrar_ = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancelar", ImVec2(Ui::px(100), 0))) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}
