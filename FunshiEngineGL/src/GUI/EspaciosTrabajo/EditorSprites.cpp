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
#include "../Tema/TemaEditor.h"
#include "../Widgets/Busqueda.h"
#include "../Widgets/Widgets.h"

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

bool esTemaOscuro() {
    const ImVec4 t = ImGui::GetStyle().Colors[ImGuiCol_Text];
    return t.x * 0.299f + t.y * 0.587f + t.z * 0.114f > 0.5f;
}

ImVec4 acentoConAlfa(float alfa) {
    const ImVec4 a = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    return ImVec4(a.x, a.y, a.z, alfa);
}

ImVec4 colorConAlfa(const ImVec4& base, float alfa) {
    return ImVec4(base.x, base.y, base.z, alfa);
}

void dibujarFondoAjedrez(ImDrawList* dl, const ImVec2& minP, const ImVec2& maxP,
                         float celda) {
    const bool oscuro = esTemaOscuro();
    const ImU32 par =
        oscuro ? IM_COL32(62, 62, 62, 255) : IM_COL32(226, 226, 226, 255);
    const ImU32 impar =
        oscuro ? IM_COL32(46, 46, 46, 255) : IM_COL32(204, 204, 204, 255);
    for (float y = minP.y; y < maxP.y; y += celda) {
        for (float x = minP.x; x < maxP.x; x += celda) {
            const int ix = static_cast<int>((x - minP.x) / celda);
            const int iy = static_cast<int>((y - minP.y) / celda);
            dl->AddRectFilled(
                ImVec2(x, y),
                ImVec2(std::min(x + celda, maxP.x), std::min(y + celda, maxP.y)),
                ((ix + iy) % 2 == 0) ? par : impar);
        }
    }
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

void EditorSprites::configurarProyecto(const std::string& raizAssets) {
    trazando_ = false;
    tieneSeleccion_ = false;
    abrirModalNuevo_ = false;
    abrirModalRedimensionar_ = false;
    filtroSprites_[0] = '\0';
    nuevoLienzo(32, 32, {0, 0, 0, 0});
    lienzo_.marcarGuardado();
    raizProyectoEscaneada_ = raizAssets;
    archivosEscaneados_ = false;
    refrescarArchivosProyecto();
}

void EditorSprites::refrescarArchivosProyecto() {
    archivosPng_.clear();
    archivosEscaneados_ = true;
    const std::string raiz = !raizProyectoEscaneada_.empty()
                                 ? raizProyectoEscaneada_
                                 : EditorConfig::raizAssetsFijada();
    raizProyectoEscaneada_ = raiz;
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
    const std::string raizActual = EditorConfig::raizAssetsFijada();
    if (!archivosEscaneados_ ||
        (!raizActual.empty() && raizActual != raizProyectoEscaneada_)) {
        if (!raizActual.empty() && raizActual != raizProyectoEscaneada_) {
            configurarProyecto(raizActual);
        } else {
            refrescarArchivosProyecto();
        }
    }
    sincronizarTexturaGpu();

    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(ancho, alto), ImGuiCond_Always);
    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoDocking |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

    Widgets::comenzarEstilo();
    if (ImGui::Begin("##EspacioSprites", nullptr, flags)) {
        manejarAtajosTeclado();
        dibujarBarraSuperior();

        const Widgets::Paleta pal = Widgets::paleta();
        const float anchoIzq = Ui::px(268.0f);
        const float anchoDer = Ui::px(286.0f);
        const float altoRestante = std::max(Ui::px(80.0f), ImGui::GetContentRegionAvail().y);

        ImGui::BeginChild("##SpritesPanelIzq", ImVec2(anchoIzq, altoRestante),
                          ImGuiChildFlags_None);
        dibujarPanelIzquierdo();
        ImGui::EndChild();

        ImGui::SameLine();

        const float anchoCentro =
            std::max(Ui::px(240.0f),
                     ImGui::GetContentRegionAvail().x - anchoDer - Ui::px(6.0f));
        ImGui::PushStyleColor(ImGuiCol_ChildBg, pal.campo);
        ImGui::PushStyleColor(ImGuiCol_Border, pal.borde);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Ui::px(4.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Ui::px(6.0f, 6.0f));
        ImGui::BeginChild("##SpritesCanvasCentro", ImVec2(anchoCentro, altoRestante),
                          ImGuiChildFlags_Borders,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        dibujarCanvasCentral();
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor(2);

        ImGui::SameLine();

        ImGui::BeginChild("##SpritesPanelDer", ImVec2(0, altoRestante),
                          ImGuiChildFlags_None);
        dibujarPanelDerecho();
        ImGui::EndChild();

        dibujarModales();
    }
    ImGui::End();
    Widgets::terminarEstilo();
}

void EditorSprites::dibujarBarraSuperior() {
    Widgets::comenzarBarraPanel();

    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("Sprite");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(Ui::px(170.0f));
    ImGui::InputText("##NombreSprite", nombreArchivo_, sizeof(nombreArchivo_));
    if (lienzo_.modificado()) {
        ImGui::SameLine(0.0f, Ui::px(4.0f));
        ImGui::TextColored(TemaEditor::color(TemaEditor::RolColor::Aviso), "*");
    }

    ImGui::SameLine(0.0f, Ui::px(10.0f));
    if (ImGui::Button("Nuevo...")) abrirModalNuevo_ = true;
    ImGui::SameLine();
    if (Widgets::botonPrincipal("Guardar (Ctrl+S)", ImVec2(Ui::px(124.0f), 0.0f)))
        guardarActual();

    ImGui::SameLine(0.0f, Ui::px(10.0f));
    ImGui::BeginDisabled(!lienzo_.puedeDeshacer());
    if (ImGui::Button("Deshacer")) lienzo_.deshacer();
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(!lienzo_.puedeRehacer());
    if (ImGui::Button("Rehacer")) lienzo_.rehacer();
    ImGui::EndDisabled();

    ImGui::SameLine(0.0f, Ui::px(10.0f));
    if (ImGui::Button("Encuadrar")) pendienteEncuadrar_ = true;

    ImGui::SameLine(0.0f, Ui::px(8.0f));
    const Widgets::Segmento grillas[] = {
        {ImTextureID_Invalid, "Grilla px", "Mostrar cuadricula de pixeles"},
        {ImTextureID_Invalid, "Grilla sheet", "Mostrar divisiones de spritesheet"},
    };
    const bool grillasActivas[2] = {mostrarGrillaPixeles_, mostrarGrillaSheet_};
    const int grillaPulsada =
        Widgets::grupoInterruptores("##grillasSprite", grillas, 2, grillasActivas);
    if (grillaPulsada == 0) mostrarGrillaPixeles_ = !mostrarGrillaPixeles_;
    if (grillaPulsada == 1) mostrarGrillaSheet_ = !mostrarGrillaSheet_;

    if (mostrarGrillaSheet_) {
        ImGui::SameLine(0.0f, Ui::px(6.0f));
        ImGui::SetNextItemWidth(Ui::px(46.0f));
        if (ImGui::DragInt("##SheetC", &sheetCols_, 0.1f, 1, 64))
            sheetCols_ = std::max(1, sheetCols_);
        ImGui::SameLine(0.0f, Ui::px(4.0f));
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("x");
        ImGui::SameLine(0.0f, Ui::px(4.0f));
        ImGui::SetNextItemWidth(Ui::px(46.0f));
        if (ImGui::DragInt("##SheetF", &sheetFilas_, 0.1f, 1, 64))
            sheetFilas_ = std::max(1, sheetFilas_);
    }

    if (!mensajeEstado_.empty()) {
        ImGui::SameLine(0.0f, Ui::px(12.0f));
        ImGui::AlignTextToFramePadding();
        const TemaEditor::RolColor rol =
            mensajeEsError_ ? TemaEditor::RolColor::Error : TemaEditor::RolColor::Exito;
        ImGui::TextColored(TemaEditor::color(rol), "%s", mensajeEstado_.c_str());
    }

    Widgets::terminarBarraPanel();
}

void EditorSprites::dibujarPanelIzquierdo() {
    Widgets::OpcionesCaja op;
    op.sinMenu = true;

    if (Widgets::comenzarCaja("Herramientas", "##CajaHerramientasSprites", op).abierta) {
        const char* etiquetas[] = {
            "Pincel [B]", "Borrador [E]",
            "Cubeta [G]", "Gotero [I]",
            "Linea [L]",  "Rect [R]",
            "Elipse [O]", "Selec [M]",
        };
        int elegida = static_cast<int>(herramienta_);
        if (Widgets::segmentado(etiquetas, 8, &elegida, 2)) {
            herramienta_ = static_cast<HerramientaSprite>(elegida);
        }

        ImGui::Spacing();
        if (Widgets::campoEntero("Tamano px", &tamanoPincel_, 0.1f, 1, 16)) {
            tamanoPincel_ = std::clamp(tamanoPincel_, 1, 16);
        }
        Widgets::casilla("Rellenar figuras", &rellenoFiguras_);
        Widgets::casilla("Simetria H", &simetriaH_);
        Widgets::casilla("Simetria V", &simetriaV_);

        if (tieneSeleccion_) {
            ImGui::Spacing();
            if (Widgets::botonAncho("Borrar seleccion (Supr)")) {
                lienzo_.guardarSnapshot();
                lienzo_.limpiarRectangulo(selX0_, selY0_, selX1_, selY1_);
            }
        }
    }
    Widgets::terminarCaja();

    if (Widgets::comenzarCaja("Transformaciones", "##CajaTransSprites", op).abierta) {
        const char* filaVoltear[] = {"Voltear H", "Voltear V"};
        const int accVoltear = Widgets::filaBotones(filaVoltear, 2);
        if (accVoltear == 0) {
            lienzo_.guardarSnapshot();
            lienzo_.voltearHorizontal();
        } else if (accVoltear == 1) {
            lienzo_.guardarSnapshot();
            lienzo_.voltearVertical();
        }

        const char* filaGeo[] = {"Rotar 90°", "Redimensionar..."};
        const int accGeo = Widgets::filaBotones(filaGeo, 2);
        if (accGeo == 0) {
            lienzo_.guardarSnapshot();
            lienzo_.rotar90Horario();
            pendienteEncuadrar_ = true;
        } else if (accGeo == 1) {
            redimAncho_ = lienzo_.ancho();
            redimAlto_ = lienzo_.alto();
            abrirModalRedimensionar_ = true;
        }
    }
    Widgets::terminarCaja();

    Widgets::OpcionesCaja opLista;
    opLista.sinMenu = true;
    opLista.hastaAbajo = true;
    if (Widgets::comenzarCaja("Sprites del proyecto", "##CajaListaSprites", opLista).abierta) {
        const float anchoRefrescar = Ui::px(72.0f);
        const float anchoBuscar = std::max(
            Ui::px(80.0f), ImGui::GetContentRegionAvail().x - anchoRefrescar - Ui::px(6.0f));
        Widgets::campoBuscar("##BuscarSprites", filtroSprites_, sizeof(filtroSprites_),
                             anchoBuscar, "Buscar...");
        ImGui::SameLine();
        if (ImGui::Button("Refrescar", ImVec2(anchoRefrescar, 0.0f))) {
            refrescarArchivosProyecto();
        }

        ImGui::Spacing();
        const float altoLista = std::max(Ui::px(90.0f), ImGui::GetContentRegionAvail().y);
        ImGui::BeginChild("##ListaPngs", ImVec2(0.0f, altoLista), ImGuiChildFlags_None);
        if (archivosPng_.empty()) {
            Widgets::nota("Sin imagenes en src/");
        } else {
            int visibles = 0;
            const float alto = Widgets::altoFila();
            for (int i = 0; i < static_cast<int>(archivosPng_.size()); ++i) {
                const std::string& ruta = archivosPng_[static_cast<std::size_t>(i)];
                const std::string rel = EditorConfig::relativizarRuta(ruta);
                if (!Busqueda::coincide(rel, filtroSprites_)) continue;
                ++visibles;
                std::error_code ecEq;
                const bool sel = !rutaAbierta_.empty() &&
                                 (ruta == rutaAbierta_ ||
                                  fs::weakly_canonical(ruta, ecEq) ==
                                      fs::weakly_canonical(rutaAbierta_, ecEq));
                ImGui::PushID(i);
                const ImVec2 ini = ImGui::GetCursorScreenPos();
                const float anchoFila = ImGui::GetContentRegionAvail().x;
                const ImVec2 fin(ini.x + anchoFila, ini.y + alto);
                if (ImGui::InvisibleButton("##itemPng", ImVec2(std::max(1.0f, anchoFila), alto))) {
                    abrirArchivo(ruta);
                }
                const bool encima = ImGui::IsItemHovered();
                Widgets::fondoFila(ini, fin, sel, encima);
                Widgets::contenidoFila(ImVec2(ini.x + Ui::px(6.0f), ini.y), alto,
                                       ImTextureID_Invalid, rel.c_str(), nullptr, fin.x);
                if (encima) ImGui::SetTooltip("%s", rel.c_str());
                ImGui::PopID();
            }
            if (visibles == 0) Widgets::nota("Sin coincidencias.");
        }
        ImGui::EndChild();
    }
    Widgets::terminarCaja();
}

void EditorSprites::dibujarCanvasCentral() {
    const Widgets::Paleta pal = Widgets::paleta();
    const bool oscuro = esTemaOscuro();
    const ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    const ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    const float altoHud = ImGui::GetTextLineHeight() + Ui::px(10.0f);
    const ImVec2 areaSize(canvasSize.x, std::max(40.0f, canvasSize.y - altoHud));
    const ImVec2 areaMax(canvasPos.x + areaSize.x, canvasPos.y + areaSize.y);

    if (pendienteEncuadrar_) encuadrarEnCanvas(areaSize.x, areaSize.y);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 fondoCanvas =
        ImGui::GetColorU32(oscuro ? ImVec4(0.095f, 0.095f, 0.095f, 1.0f)
                                  : ImVec4(0.87f, 0.87f, 0.87f, 1.0f));
    dl->AddRectFilled(canvasPos, areaMax, fondoCanvas, Ui::px(3.0f));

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

    // 1) Fondo ajedrezado neutro bajo el sprite
    const float celda = std::max(8.0f, zoom_ >= 8.0f ? zoom_ : 10.0f);
    dibujarFondoAjedrez(dl, imgMin, imgMax, celda);

    // 2) Textura del lienzo (pixel-perfect GL_NEAREST)
    if (texHandle_ != Rendering::Backend::kInvalidHandle) {
        ImTextureID texId = reinterpret_cast<ImTextureID>(
            Rendering::Backend::activeBackend().imguiTextureId(texHandle_));
        dl->AddImage(texId, imgMin, imgMax);
    }

    // 3) Grilla de pixeles (si zoom >= 6)
    if (mostrarGrillaPixeles_ && zoom_ >= 6.0f) {
        const ImU32 colGrid =
            oscuro ? IM_COL32(255, 255, 255, 34) : IM_COL32(0, 0, 0, 34);
        for (int gx = 1; gx < lienzo_.ancho(); ++gx) {
            const float sx = imgMin.x + static_cast<float>(gx) * zoom_;
            dl->AddLine(ImVec2(sx, imgMin.y), ImVec2(sx, imgMax.y), colGrid);
        }
        for (int gy = 1; gy < lienzo_.alto(); ++gy) {
            const float sy = imgMin.y + static_cast<float>(gy) * zoom_;
            dl->AddLine(ImVec2(imgMin.x, sy), ImVec2(imgMax.x, sy), colGrid);
        }
    }

    // 4) Grilla de spritesheet (usa el color de acento activo)
    if (mostrarGrillaSheet_ && (sheetCols_ > 1 || sheetFilas_ > 1)) {
        const ImU32 colSheet = ImGui::GetColorU32(acentoConAlfa(0.85f));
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

    // Borde neutro del sprite
    const ImU32 colBordeSprite =
        oscuro ? IM_COL32(150, 150, 150, 200) : IM_COL32(95, 95, 95, 210);
    dl->AddRect(imgMin, imgMax, colBordeSprite, 0.0f, 0, 1.5f);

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

    const ImU32 colGuia = ImGui::GetColorU32(
        colorConAlfa(TemaEditor::color(TemaEditor::RolColor::Aviso), 0.92f));
    const ImU32 colAcentoFuerte = ImGui::GetColorU32(acentoConAlfa(0.95f));
    const ImU32 colAcentoRelleno = ImGui::GetColorU32(acentoConAlfa(0.22f));

    if (trazando_) {
        if (herramienta_ == HerramientaSprite::Linea) {
            const ImVec2 a(imgMin.x + (static_cast<float>(trazoInicioX_) + 0.5f) * zoom_,
                           imgMin.y + (static_cast<float>(trazoInicioY_) + 0.5f) * zoom_);
            const ImVec2 b(imgMin.x + (static_cast<float>(trazoActualX_) + 0.5f) * zoom_,
                           imgMin.y + (static_cast<float>(trazoActualY_) + 0.5f) * zoom_);
            dl->AddLine(a, b, colGuia, 2.0f);
        } else if (herramienta_ == HerramientaSprite::Rectangulo ||
                   herramienta_ == HerramientaSprite::Seleccion) {
            ImVec2 rMin, rMax;
            pxARect(trazoInicioX_, trazoInicioY_, trazoActualX_, trazoActualY_,
                    rMin, rMax);
            dl->AddRect(rMin, rMax, colGuia, 0.0f, 0, 2.0f);
        } else if (herramienta_ == HerramientaSprite::Elipse) {
            ImVec2 rMin, rMax;
            pxARect(trazoInicioX_, trazoInicioY_, trazoActualX_, trazoActualY_,
                    rMin, rMax);
            dl->AddRect(rMin, rMax, colAcentoFuerte, 0.0f, 0, 1.5f);
        }
    }

    if (tieneSeleccion_) {
        ImVec2 rMin, rMax;
        pxARect(selX0_, selY0_, selX1_, selY1_, rMin, rMax);
        dl->AddRectFilled(rMin, rMax, colAcentoRelleno);
        dl->AddRect(rMin, rMax, colAcentoFuerte, 0.0f, 0, 2.0f);
    }

    // Cursor de pixel con doble contraste (legible sobre cualquier color y tema)
    if (cursorDentro_) {
        const ImVec2 cMin(imgMin.x + static_cast<float>(cursorPxX_ - radio) * zoom_,
                          imgMin.y + static_cast<float>(cursorPxY_ - radio) * zoom_);
        const ImVec2 cMax(imgMin.x + static_cast<float>(cursorPxX_ + radio + 1) * zoom_,
                          imgMin.y + static_cast<float>(cursorPxY_ + radio + 1) * zoom_);
        dl->AddRect(ImVec2(cMin.x - 1.0f, cMin.y - 1.0f),
                    ImVec2(cMax.x + 1.0f, cMax.y + 1.0f),
                    IM_COL32(0, 0, 0, 180), 0.0f, 0, 1.5f);
        dl->AddRect(cMin, cMax, IM_COL32(255, 255, 255, 235), 0.0f, 0, 1.5f);
    }

    dl->PopClipRect();

    // 7) HUD inferior del canvas
    dl->AddLine(ImVec2(canvasPos.x, areaMax.y + Ui::px(2.0f)),
                ImVec2(areaMax.x, areaMax.y + Ui::px(2.0f)),
                ImGui::GetColorU32(pal.borde));
    ImGui::SetCursorScreenPos(ImVec2(canvasPos.x + Ui::px(4.0f), areaMax.y + Ui::px(5.0f)));
    ImGui::TextDisabled("Cursor: %s   |   Lienzo: %dx%d px   |   Zoom: %.0f%%   |   %s",
                        cursorDentro_
                            ? (std::to_string(cursorPxX_) + ", " +
                               std::to_string(cursorPxY_))
                                  .c_str()
                            : "-",
                        lienzo_.ancho(), lienzo_.alto(), zoom_ * 100.0f,
                        nombreHerramienta(herramienta_));
}

void EditorSprites::dibujarPanelDerecho() {
    const Widgets::Paleta pal = Widgets::paleta();
    Widgets::OpcionesCaja op;
    op.sinMenu = true;

    if (Widgets::comenzarCaja("Color", "##CajaColorSprites", op).abierta) {
        ImGui::ColorButton("##Prim", ImVec4(colorPrimario_[0], colorPrimario_[1],
                                            colorPrimario_[2], colorPrimario_[3]),
                           0, ImVec2(Ui::px(30.0f), Ui::px(30.0f)));
        ImGui::SameLine();
        ImGui::ColorButton("##Sec", ImVec4(colorSecundario_[0], colorSecundario_[1],
                                           colorSecundario_[2], colorSecundario_[3]),
                           0, ImVec2(Ui::px(24.0f), Ui::px(24.0f)));
        ImGui::SameLine();
        if (ImGui::Button("Intercambiar [X]", ImVec2(-1.0f, Ui::px(30.0f)))) {
            for (int i = 0; i < 4; ++i) std::swap(colorPrimario_[i], colorSecundario_[i]);
        }

        ImGui::Spacing();
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::ColorPicker4("##PickerSprite", colorPrimario_,
                            ImGuiColorEditFlags_AlphaBar |
                                ImGuiColorEditFlags_DisplayRGB |
                                ImGuiColorEditFlags_DisplayHex |
                                ImGuiColorEditFlags_NoSidePreview);

        ImGui::Spacing();
        if (Widgets::seccion("Paleta", true)) {
            const float disp = ImGui::GetContentRegionAvail().x;
            const float sep = Ui::px(4.0f);
            const float lado = std::max(Ui::px(18.0f), std::floor((disp - sep * 7.0f) / 8.0f));
            for (int i = 0; i < static_cast<int>(kPaletaBase.size()); ++i) {
                if (i % 8 != 0) ImGui::SameLine(0.0f, sep);
                const ColorPixel c = kPaletaBase[static_cast<std::size_t>(i)];
                ImGui::PushID(i);
                const ImVec4 v(c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f);
                if (ImGui::ColorButton("##Pal", v, ImGuiColorEditFlags_NoTooltip,
                                       ImVec2(lado, lado))) {
                    setColorPrimario(c);
                }
                ImGui::PopID();
            }
            Widgets::terminarSeccion();
        }

        if (!coloresRecientes_.empty() && Widgets::seccion("Recientes", true)) {
            const float disp = ImGui::GetContentRegionAvail().x;
            const float sep = Ui::px(4.0f);
            const float lado = std::max(Ui::px(18.0f), std::floor((disp - sep * 5.0f) / 6.0f));
            for (int i = 0; i < static_cast<int>(coloresRecientes_.size()); ++i) {
                if (i % 6 != 0) ImGui::SameLine(0.0f, sep);
                const ColorPixel c = coloresRecientes_[static_cast<std::size_t>(i)];
                ImGui::PushID(100 + i);
                const ImVec4 v(c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f);
                if (ImGui::ColorButton("##Rec", v, ImGuiColorEditFlags_NoTooltip,
                                       ImVec2(lado, lado))) {
                    setColorPrimario(c);
                }
                ImGui::PopID();
            }
            Widgets::terminarSeccion();
        }
    }
    Widgets::terminarCaja();

    Widgets::OpcionesCaja opPreview;
    opPreview.sinMenu = true;
    opPreview.hastaAbajo = true;
    if (Widgets::comenzarCaja("Vista previa", "##CajaPreviewSprites", opPreview).abierta) {
        const int totalFrames = std::max(1, sheetCols_ * sheetFilas_);
        if (totalFrames > 1) {
            const char* ctrl[] = {previewAnimando_ ? "Pausar" : "Reproducir", "Reiniciar"};
            const int acc = Widgets::filaBotones(ctrl, 2);
            if (acc == 0) previewAnimando_ = !previewAnimando_;
            if (acc == 1) {
                previewFrame_ = 0;
                previewAcum_ = 0.0f;
            }
            Widgets::campoDeslizador("FPS", &previewFps_, 1.0f, 30.0f, "%.0f");
            if (previewAnimando_ && previewFps_ > 0.0f) {
                previewAcum_ += ImGui::GetIO().DeltaTime;
                const float periodo = 1.0f / previewFps_;
                while (previewAcum_ >= periodo) {
                    previewAcum_ -= periodo;
                    previewFrame_ = (previewFrame_ + 1) % totalFrames;
                }
            }
            ImGui::Spacing();
        } else {
            previewFrame_ = 0;
        }

        const float disp = ImGui::GetContentRegionAvail().x;
        const float lado = std::clamp(disp, Ui::px(96.0f), Ui::px(140.0f));
        const float offsetX = std::max(0.0f, (disp - lado) * 0.5f);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offsetX);
        const ImVec2 p0 = ImGui::GetCursorScreenPos();
        const ImVec2 p1(p0.x + lado, p0.y + lado);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dibujarFondoAjedrez(dl, p0, p1, Ui::px(10.0f));
        if (texHandle_ != Rendering::Backend::kInvalidHandle) {
            const int col = previewFrame_ % std::max(1, sheetCols_);
            const int fil = previewFrame_ / std::max(1, sheetCols_);
            const float u0 =
                static_cast<float>(col) / static_cast<float>(std::max(1, sheetCols_));
            const float v0 =
                static_cast<float>(fil) / static_cast<float>(std::max(1, sheetFilas_));
            const float u1 =
                static_cast<float>(col + 1) / static_cast<float>(std::max(1, sheetCols_));
            const float v1 =
                static_cast<float>(fil + 1) / static_cast<float>(std::max(1, sheetFilas_));
            ImTextureID texId = reinterpret_cast<ImTextureID>(
                Rendering::Backend::activeBackend().imguiTextureId(texHandle_));
            dl->AddImage(texId, p0, p1, ImVec2(u0, v0), ImVec2(u1, v1));
        }
        dl->AddRect(p0, p1, ImGui::GetColorU32(pal.borde), Ui::px(3.0f), 0, 1.0f);
        ImGui::Dummy(ImVec2(lado, lado));
        if (totalFrames > 1) {
            Widgets::nota("Frame %d / %d (%dx%d)", previewFrame_ + 1, totalFrames,
                          sheetCols_, sheetFilas_);
        }
    }
    Widgets::terminarCaja();
}

void EditorSprites::dibujarModales() {
    const Widgets::Paleta pal = Widgets::paleta();
    const ImVec2 centro = ImGui::GetMainViewport()->GetCenter();

    if (abrirModalNuevo_) {
        ImGui::OpenPopup("Nuevo Sprite##Modal");
        abrirModalNuevo_ = false;
    }
    ImGui::SetNextWindowPos(centro, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(Ui::px(360.0f), 0.0f), ImGuiCond_Appearing);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, pal.ventana);
    if (ImGui::BeginPopupModal("Nuevo Sprite##Modal", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize |
                                   ImGuiWindowFlags_NoSavedSettings)) {
        Widgets::nota("Tamano inicial del lienzo:");
        const char* presetsTxt[] = {"16", "32", "64", "128", "256"};
        const int presetsVal[] = {16, 32, 64, 128, 256};
        const int elegido = Widgets::filaBotones(presetsTxt, 5);
        if (elegido >= 0) {
            nuevoAncho_ = presetsVal[elegido];
            nuevoAlto_ = presetsVal[elegido];
        }
        ImGui::Spacing();
        Widgets::campoEntero("Ancho (px)", &nuevoAncho_, 1.0f, 1, 2048);
        Widgets::campoEntero("Alto (px)", &nuevoAlto_, 1.0f, 1, 2048);
        Widgets::casilla("Fondo transparente", &nuevoTransparente_);

        ImGui::Spacing();
        if (Widgets::botonPrincipal("Crear", ImVec2(Ui::px(120.0f), 0.0f))) {
            const ColorPixel fondo =
                nuevoTransparente_ ? ColorPixel{0, 0, 0, 0} : colorPrimarioPx();
            nuevoLienzo(nuevoAncho_, nuevoAlto_, fondo);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancelar", ImVec2(Ui::px(100.0f), 0.0f)) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor();

    if (abrirModalRedimensionar_) {
        ImGui::OpenPopup("Redimensionar Sprite##Modal");
        abrirModalRedimensionar_ = false;
    }
    ImGui::SetNextWindowPos(centro, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(Ui::px(360.0f), 0.0f), ImGuiCond_Appearing);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, pal.ventana);
    if (ImGui::BeginPopupModal("Redimensionar Sprite##Modal", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize |
                                   ImGuiWindowFlags_NoSavedSettings)) {
        Widgets::campoEntero("Nuevo ancho", &redimAncho_, 1.0f, 1, 2048);
        Widgets::campoEntero("Nuevo alto", &redimAlto_, 1.0f, 1, 2048);
        Widgets::casilla("Reescalar (Nearest)", &redimReescalar_);

        ImGui::Spacing();
        if (Widgets::botonPrincipal("Aplicar", ImVec2(Ui::px(120.0f), 0.0f))) {
            lienzo_.guardarSnapshot();
            lienzo_.redimensionar(redimAncho_, redimAlto_, redimReescalar_);
            pendienteEncuadrar_ = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancelar", ImVec2(Ui::px(100.0f), 0.0f)) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor();
}
