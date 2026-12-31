/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique
    SPDX-License-Identifier: Apache-2.0
*/
#include "EditorAnimaciones.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <system_error>

#include <imgui.h>
#include <stb_image/stb_image.h>

#include "../../Animacion/GeometriaGrafoAnimacion.h"
#include "../../Assets/Mallas/Mesh.h"
#include "../../Configuracion/EditorConfig.h"
#include "../../Configuracion/ProjectPaths.h"
#include "../../Localizacion/Localizacion.h"
#include "../../Objetos/Componentes/Efectos/AnimadorEsqueletico.h"
#include "../../Objetos/Componentes/Efectos/AnimadorTransform.h"
#include "../../Objetos/Componentes/Juego2D/Animador2D.h"
#include "../../Objetos/Componentes/Render/Model.h"
#include "../../Objetos/Componentes/Render/SpriteRenderer.h"
#include "../../Objetos/GameObject.h"
#include "../../Scenes/Registro/SceneRegistry.h"
#include "../Tema/Escala.h"
#include "../Tema/TemaEditor.h"
#include "../Widgets/Busqueda.h"
#include "../Widgets/Widgets.h"

namespace fs = std::filesystem;

namespace {

constexpr float kNodoAncho = 185.0f;
constexpr float kNodoAlto = 74.0f;
constexpr float kAnyAncho = 165.0f;
constexpr float kAnyAlto = 48.0f;

std::string aMinusculas(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

bool terminaCon(const std::string& texto, const std::string& sufijo) {
    if (texto.size() < sufijo.size()) return false;
    return texto.compare(texto.size() - sufijo.size(), sufijo.size(), sufijo) == 0;
}

std::string quitarSufijoGrafo(std::string nombre) {
    const std::string low = aMinusculas(nombre);
    if (terminaCon(low, ".animgraph.json"))
        return nombre.substr(0, nombre.size() - 15);
    if (terminaCon(low, ".json"))
        return nombre.substr(0, nombre.size() - 5);
    return nombre;
}

std::string carpetaAnimacionesProyecto() {
    const std::string raiz = EditorConfig::raizAssetsFijada();
    if (!raiz.empty()) return (fs::path(raiz) / "Animaciones").string();
    return (fs::current_path() / "Animaciones").string();
}

const char* nombreTipoEstado(TipoEstadoAnimacion t) {
    switch (t) {
        case TipoEstadoAnimacion::Sprite2D: return "Sprite 2D";
        case TipoEstadoAnimacion::Transform: return "Transform";
        case TipoEstadoAnimacion::Esqueletico: return "Esqueletico";
    }
    return "Sprite 2D";
}

const char* nombreTipoParam(TipoParametroAnimacion t) {
    switch (t) {
        case TipoParametroAnimacion::Bool: return "Bool";
        case TipoParametroAnimacion::Int: return "Int";
        case TipoParametroAnimacion::Float: return "Float";
        case TipoParametroAnimacion::Trigger: return "Trigger";
    }
    return "Bool";
}

const char* nombreOperador(OperadorCondicionAnim op) {
    switch (op) {
        case OperadorCondicionAnim::EsTrue: return "es true";
        case OperadorCondicionAnim::EsFalse: return "es false";
        case OperadorCondicionAnim::Igual: return "==";
        case OperadorCondicionAnim::Distinto: return "!=";
        case OperadorCondicionAnim::Mayor: return ">";
        case OperadorCondicionAnim::MayorIgual: return ">=";
        case OperadorCondicionAnim::Menor: return "<";
        case OperadorCondicionAnim::MenorIgual: return "<=";
        case OperadorCondicionAnim::Disparado: return "disparado";
    }
    return "==";
}

void dibujarPuntaFlecha(ImDrawList* dl, ImVec2 punta,
                        GeometriaGrafoAnimacion::Vec2Anim tangente,
                        ImU32 color, float tamano) {
    const float tx = tangente.x;
    const float ty = tangente.y;
    const ImVec2 nx(-ty, tx);
    const ImVec2 pA(punta.x - tx * tamano + nx.x * (tamano * 0.52f),
                    punta.y - ty * tamano + nx.y * (tamano * 0.52f));
    const ImVec2 pB(punta.x - tx * tamano - nx.x * (tamano * 0.52f),
                    punta.y - ty * tamano - nx.y * (tamano * 0.52f));
    dl->AddTriangleFilled(punta, pA, pB, color);
}

void dibujarArcoCuadratico(ImDrawList* dl, ImVec2 pIni, ImVec2 ctrl,
                           ImVec2 pFin, ImVec2 pMid,
                           GeometriaGrafoAnimacion::Vec2Anim tangMid,
                           GeometriaGrafoAnimacion::Vec2Anim tangFin,
                           ImU32 color, float grosor, float escalaFlecha) {
    dl->AddBezierQuadratic(pIni, ctrl, pFin, color, grosor, 24);
    const float szMid = (6.8f + grosor * 0.7f) * escalaFlecha;
    const float szFin = (7.4f + grosor * 0.7f) * escalaFlecha;
    dibujarPuntaFlecha(dl, pMid, tangMid, color, szMid);
    dibujarPuntaFlecha(dl, pFin, tangFin, color, szFin);
}

bool tieneAlgunAnimador(GameObject* obj) {
    if (!obj) return false;
    return obj->getComponent<Animador2D>() != nullptr ||
           obj->getComponent<AnimadorTransform>() != nullptr ||
           obj->getComponent<AnimadorEsqueletico>() != nullptr;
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

ImU32 textoSobre(const ImVec4& fondo) {
    const float lum = fondo.x * 0.299f + fondo.y * 0.587f + fondo.z * 0.114f;
    return lum > 0.58f ? IM_COL32(24, 24, 24, 255) : IM_COL32(248, 248, 248, 255);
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

EditorAnimaciones::EditorAnimaciones() {
    nuevoGrafo(TipoEstadoAnimacion::Sprite2D);
}

EditorAnimaciones::~EditorAnimaciones() {
    liberarTexturaPreview();
}

void EditorAnimaciones::liberarTexturaPreview() {
    if (previewTexHandle_ != Rendering::Backend::kInvalidHandle) {
        Rendering::Backend::activeBackend().destroyTexture2D(previewTexHandle_);
        previewTexHandle_ = Rendering::Backend::kInvalidHandle;
    }
    previewTexturaRuta_.clear();
    previewTexW_ = 0;
    previewTexH_ = 0;
}

void EditorAnimaciones::asegurarTexturaPreview(const std::string& rutaTextura) {
    std::string rutaAbs = rutaTextura.empty()
                              ? std::string()
                              : EditorConfig::absolutizarRuta(rutaTextura);
    if (rutaAbs.empty()) {
        if (GameObject* obj = resolverObjetoVinculado()) {
            if (auto* sp = obj->getComponent<SpriteRenderer>()) {
                rutaAbs = EditorConfig::absolutizarRuta(sp->getRutaTextura());
            }
        }
    }
    if (rutaAbs == previewTexturaRuta_) return;

    liberarTexturaPreview();
    previewTexturaRuta_ = rutaAbs;
    if (rutaAbs.empty()) return;

    int w = 0, h = 0, ch = 0;
    unsigned char* data = stbi_load(rutaAbs.c_str(), &w, &h, &ch, 4);
    if (!data || w <= 0 || h <= 0) {
        if (data) stbi_image_free(data);
        return;
    }

    Rendering::Backend::Image2D img;
    img.width = w;
    img.height = h;
    img.pixels = data;
    img.format = Rendering::Backend::TextureFormat::RGBA8;
    img.filter = Rendering::Backend::TextureFilter::Nearest;
    img.clampToEdge = true;
    previewTexHandle_ = Rendering::Backend::activeBackend().createTexture2D(img);
    previewTexW_ = w;
    previewTexH_ = h;
    stbi_image_free(data);
}

void EditorAnimaciones::sincronizarPreviewMaquina(bool reiniciar) {
    if (reiniciar) {
        previewMaquina_.reiniciarConGrafo(&grafo_);
        previewFrame_ = 0;
        previewAcumulador_ = 0.0f;
        previewClipFin_ = false;
        previewUltimoEstadoId_ = 0;
    } else {
        previewMaquina_.actualizarReferenciaGrafo(&grafo_);
    }
}

void EditorAnimaciones::marcarSucio() {
    sucio_ = true;
    sincronizarPreviewMaquina(false);
}

TipoEstadoAnimacion EditorAnimaciones::tipoPorDefectoProyecto() const noexcept {
    return dimensionProyecto_ == DimensionProyecto::DosD
               ? TipoEstadoAnimacion::Sprite2D
               : TipoEstadoAnimacion::Esqueletico;
}

void EditorAnimaciones::configurarProyecto(const std::string& raizAssets,
                                           DimensionProyecto dimension) {
    dimensionProyecto_ = dimension;
    objetoVinculadoId_ = -1;
    accionPendiente_ = AccionPendienteGrafo::Ninguna;
    rutaPendiente_.clear();
    objetoPendienteId_ = -1;
    abrirModalConfirmar_ = false;
    modalSoloConfirmarNuevo_ = false;
    filtroGrafos_[0] = '\0';
    liberarTexturaPreview();
    exploradorSprites_.reiniciarProyecto();
    nuevoGrafo(tipoPorDefectoProyecto());
    raizProyectoEscaneada_ = raizAssets;
    archivosEscaneados_ = false;
    refrescarArchivosProyecto();
}

void EditorAnimaciones::setDimensionProyecto(DimensionProyecto dimension) {
    dimensionProyecto_ = dimension;
    if (grafoEsVacioPorDefecto() && !grafo_.estados.empty()) {
        grafo_.estados[0].tipo = tipoPorDefectoProyecto();
        sincronizarPreviewMaquina(true);
    }
}

void EditorAnimaciones::nuevoGrafo() { nuevoGrafo(tipoPorDefectoProyecto()); }

void EditorAnimaciones::nuevoGrafo(TipoEstadoAnimacion tipoInicial) {
    limpiarEstadoInteraccion();
    grafo_ = GrafoAnimacion::crearPorDefecto("Controlador");
    if (!grafo_.estados.empty()) {
        grafo_.estados[0].tipo = tipoInicial;
        estadoSeleccionadoId_ = grafo_.estados[0].id;
    }
    transicionSeleccionadaId_ = 0;
    rutaAbierta_.clear();
    std::snprintf(nombreArchivo_, sizeof(nombreArchivo_), "%s", "controlador");
    sucio_ = false;
    mensajeEstado_.clear();
    mensajeEsError_ = false;
    sincronizarPreviewMaquina(true);
}

GameObject* EditorAnimaciones::resolverObjetoVinculado() const {
    if (!scene_ || objetoVinculadoId_ < 0) return nullptr;
    return scene_->getObjectByID(objetoVinculadoId_);
}

void EditorAnimaciones::abrirParaObjeto(GameObject* objeto) {
    refrescarArchivosProyecto();
    if (!objeto) return;
    objetoVinculadoId_ = objeto->getId();

    std::string rutaExistente;
    TipoEstadoAnimacion tipo = TipoEstadoAnimacion::Sprite2D;
    if (auto* a2d = objeto->getComponent<Animador2D>()) {
        rutaExistente = a2d->rutaGrafoEstado();
        tipo = TipoEstadoAnimacion::Sprite2D;
    } else if (auto* atr = objeto->getComponent<AnimadorTransform>()) {
        rutaExistente = atr->rutaGrafoEstado();
        tipo = TipoEstadoAnimacion::Transform;
    } else if (auto* aes = objeto->getComponent<AnimadorEsqueletico>()) {
        rutaExistente = aes->rutaGrafoEstado();
        tipo = TipoEstadoAnimacion::Esqueletico;
    }

    if (!rutaExistente.empty()) {
        if (abrirArchivo(EditorConfig::absolutizarRuta(rutaExistente))) return;
    }

    nuevoGrafo(tipo);
    std::string base = (objeto->inputName[0] != '\0')
                           ? std::string(objeto->inputName)
                           : std::string("controlador");
    std::snprintf(nombreArchivo_, sizeof(nombreArchivo_), "%s_anim", base.c_str());
    grafo_.nombre = nombreArchivo_;
    if (!grafo_.estados.empty()) {
        EstadoAnimacion& e0 = grafo_.estados[0];
        if (auto* a2d = objeto->getComponent<Animador2D>()) {
            e0.tipo = TipoEstadoAnimacion::Sprite2D;
            e0.columnas = a2d->getColumnas();
            e0.filas = a2d->getFilas();
            e0.primerFrame = a2d->getPrimerFrame();
            e0.ultimoFrame = a2d->getUltimoFrame();
            e0.fps = a2d->getFps();
            e0.bucle = a2d->getBucle();
            if (auto* sp = objeto->getComponent<SpriteRenderer>())
                e0.rutaTextura = EditorConfig::relativizarRuta(sp->getRutaTextura());
        } else if (auto* atr = objeto->getComponent<AnimadorTransform>()) {
            e0.tipo = TipoEstadoAnimacion::Transform;
            e0.rutaClip = EditorConfig::relativizarRuta(atr->rutaClip());
            e0.velocidad = atr->velocidad();
            e0.bucle = atr->bucle();
        } else if (auto* aes = objeto->getComponent<AnimadorEsqueletico>()) {
            e0.tipo = TipoEstadoAnimacion::Esqueletico;
            e0.rutaClip = aes->clipActivo();
            e0.velocidad = aes->velocidad();
            e0.duracionBlend = aes->duracionBlend();
            e0.bucle = aes->bucle();
        }
    }
    sincronizarPreviewMaquina(true);
}

bool EditorAnimaciones::abrirArchivo(const std::string& rutaAbsoluta) {
    GrafoAnimacion cargado;
    std::string error;
    if (!cargarGrafoAnimacionDesdeJson(rutaAbsoluta, cargado, error)) {
        mensajeEstado_ = error;
        mensajeEsError_ = true;
        return false;
    }
    limpiarEstadoInteraccion();
    grafo_ = std::move(cargado);
    rutaAbierta_ = rutaAbsoluta;
    const std::string base = quitarSufijoGrafo(fs::path(rutaAbsoluta).filename().string());
    std::snprintf(nombreArchivo_, sizeof(nombreArchivo_), "%s", base.c_str());
    estadoSeleccionadoId_ = grafo_.estados.empty() ? 0 : grafo_.estados[0].id;
    transicionSeleccionadaId_ = 0;
    sucio_ = false;
    mensajeEstado_ = "Cargado: " + fs::path(rutaAbsoluta).filename().string();
    mensajeEsError_ = false;
    sincronizarPreviewMaquina(true);
    return true;
}

bool EditorAnimaciones::guardarActual() {
    const std::string limpio = quitarSufijoGrafo(nombreArchivo_);
    if (!rutaAbierta_.empty()) {
        const std::string baseAbierta =
            quitarSufijoGrafo(fs::path(rutaAbierta_).filename().string());
        if (limpio.empty() || limpio == baseAbierta) {
            std::string error;
            if (!guardarGrafoAnimacionAJson(rutaAbierta_, grafo_, error)) {
                mensajeEstado_ = error;
                mensajeEsError_ = true;
                return false;
            }
            sucio_ = false;
            mensajeEstado_ = "Guardado: " + fs::path(rutaAbierta_).filename().string();
            mensajeEsError_ = false;
            // Si el objeto vinculado ya apunta a este grafo, recargarlo en vivo.
            if (GameObject* obj = resolverObjetoVinculado()) {
                if (auto* a2d = obj->getComponent<Animador2D>();
                    a2d && !a2d->rutaGrafoEstado().empty()) {
                    a2d->recargarGrafoEstado();
                }
                if (auto* atr = obj->getComponent<AnimadorTransform>();
                    atr && !atr->rutaGrafoEstado().empty()) {
                    atr->recargarGrafoEstado();
                }
                if (auto* aes = obj->getComponent<AnimadorEsqueletico>();
                    aes && !aes->rutaGrafoEstado().empty()) {
                    aes->recargarGrafoEstado();
                }
            }
            refrescarArchivosProyecto();
            return true;
        }
    }
    return guardarComo(limpio.empty() ? "controlador" : limpio);
}

bool EditorAnimaciones::guardarComo(const std::string& nombreBase) {
    const std::string carpeta = carpetaAnimacionesProyecto();
    std::error_code ec;
    fs::create_directories(carpeta, ec);
    const std::string limpio = quitarSufijoGrafo(nombreBase);
    const std::string destino =
        (fs::path(carpeta) / (limpio + ".animgraph.json")).string();
    grafo_.nombre = limpio;

    std::string error;
    if (!guardarGrafoAnimacionAJson(destino, grafo_, error)) {
        mensajeEstado_ = error;
        mensajeEsError_ = true;
        return false;
    }
    rutaAbierta_ = destino;
    std::snprintf(nombreArchivo_, sizeof(nombreArchivo_), "%s", limpio.c_str());
    sucio_ = false;
    mensajeEstado_ = "Guardado en " + EditorConfig::relativizarRuta(destino);
    mensajeEsError_ = false;
    refrescarArchivosProyecto();
    return true;
}

void EditorAnimaciones::asignarAObjetoVinculado() {
    GameObject* obj = resolverObjetoVinculado();
    if (!obj) {
        mensajeEstado_ = "Selecciona un objeto de la escena con animador.";
        mensajeEsError_ = true;
        return;
    }
    if (rutaAbierta_.empty() || sucio_) {
        if (!guardarActual()) return;
    }
    const std::string rutaRel = EditorConfig::relativizarRuta(rutaAbierta_);
    bool asignado = false;
    if (auto* a2d = obj->getComponent<Animador2D>()) {
        a2d->setRutaGrafoEstado(rutaRel);
        a2d->aplicarFrameActual(*obj);
        asignado = true;
    } else if (auto* atr = obj->getComponent<AnimadorTransform>()) {
        atr->setRutaGrafoEstado(rutaRel);
        asignado = true;
    } else if (auto* aes = obj->getComponent<AnimadorEsqueletico>()) {
        aes->setRutaGrafoEstado(rutaRel);
        asignado = true;
    }
    if (asignado) {
        obj->setDirty(true);
        mensajeEstado_ = "Grafo asignado a '" + std::string(obj->inputName) +
                         "' (guarda la escena con Ctrl+S).";
        mensajeEsError_ = false;
    } else {
        mensajeEstado_ = "El objeto '" + std::string(obj->inputName) +
                         "' no tiene un componente Animador.";
        mensajeEsError_ = true;
    }
}

void EditorAnimaciones::refrescarArchivosProyecto() {
    archivosGrafo_.clear();
    formasGrafo_.clear();
    archivosTextura_.clear();
    archivosClip_.clear();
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
        const std::string p = it->path().string();
        const std::string low = aMinusculas(p);
        if (terminaCon(low, ".animgraph.json")) {
            archivosGrafo_.push_back(p);
        } else if (terminaCon(low, ".anim.json")) {
            archivosClip_.push_back(EditorConfig::relativizarRuta(p));
        } else if (terminaCon(low, ".png") || terminaCon(low, ".jpg") ||
                   terminaCon(low, ".jpeg") || terminaCon(low, ".tga")) {
            archivosTextura_.push_back(EditorConfig::relativizarRuta(p));
        }
    }
    std::sort(archivosGrafo_.begin(), archivosGrafo_.end());
    RutasAbiertas::calcularFormas(archivosGrafo_, formasGrafo_);
    std::sort(archivosTextura_.begin(), archivosTextura_.end());
    std::sort(archivosClip_.begin(), archivosClip_.end());
}

void EditorAnimaciones::actualizarPreview(float dt) {
    if (!previewReproduciendo_ || dt <= 0.0f) return;
    if (grafo_.estados.empty()) return;

    if (previewMaquina_.estadoActual() == nullptr) {
        previewMaquina_.reiniciarConGrafo(&grafo_);
    }

    // El editor modifica grafo_ en el lugar: la vista previa vuelve a resolver
    // parametros y transiciones en cada cuadro.
    previewMaquina_.invalidarIndices();
    if (previewMaquina_.evaluarTransiciones(previewClipFin_)) {
        previewFrame_ = 0;
        previewAcumulador_ = 0.0f;
        previewClipFin_ = false;
    }

    const EstadoAnimacion* est = previewMaquina_.estadoActual();
    if (!est) return;

    if (previewUltimoEstadoId_ != est->id) {
        previewUltimoEstadoId_ = est->id;
        previewFrame_ = std::max(0, est->primerFrame);
        previewAcumulador_ = 0.0f;
        previewClipFin_ = false;
    }

    if (est->tipo == TipoEstadoAnimacion::Sprite2D) {
        const int cols = std::max(1, est->columnas);
        const int filas = std::max(1, est->filas);
        const int total = cols * filas;
        const int fin = est->ultimoFrame < 0
                            ? total - 1
                            : std::clamp(est->ultimoFrame, 0, total - 1);
        const int ini = std::clamp(est->primerFrame, 0, fin);
        if (previewFrame_ < ini || previewFrame_ > fin) previewFrame_ = ini;
        const float fps = est->fps > 0.0f ? est->fps : 8.0f;
        const float periodo = 1.0f / fps;
        previewAcumulador_ += dt;
        int pasos = 0;
        while (previewAcumulador_ >= periodo && pasos < 32) {
            previewAcumulador_ -= periodo;
            ++pasos;
            if (previewFrame_ >= fin) {
                if (est->bucle) {
                    previewFrame_ = ini;
                } else {
                    previewClipFin_ = true;
                    break;
                }
            } else {
                ++previewFrame_;
            }
        }
    }
}

void EditorAnimaciones::renderizarPantallaCompleta(float x, float y, float ancho,
                                                   float alto) {
    const std::string raizActual = EditorConfig::raizAssetsFijada();
    if (!archivosEscaneados_ ||
        (!raizActual.empty() && raizActual != raizProyectoEscaneada_)) {
        if (!raizActual.empty() && raizActual != raizProyectoEscaneada_) {
            configurarProyecto(raizActual, dimensionProyecto_);
        } else {
            refrescarArchivosProyecto();
        }
    }

    actualizarPreview(ImGui::GetIO().DeltaTime);

    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(ancho, alto), ImGuiCond_Always);
    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoDocking |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

    Widgets::comenzarEstilo();
    if (ImGui::Begin("##EspacioAnimaciones", nullptr, flags)) {
        // Atajo Ctrl+S para guardar el grafo.
        const ImGuiIO& io = ImGui::GetIO();
        if (io.KeyCtrl && !io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_S)) {
            guardarActual();
        }

        dibujarBarraSuperior();

        const Widgets::Paleta pal = Widgets::paleta();
        const float anchoIzq = Ui::px(280.0f);
        const float anchoDer = Ui::px(330.0f);
        const float altoRestante = std::max(Ui::px(80.0f), ImGui::GetContentRegionAvail().y);

        ImGui::BeginChild("##AnimPanelIzq", ImVec2(anchoIzq, altoRestante),
                          ImGuiChildFlags_None);
        dibujarPanelIzquierdo(anchoIzq);
        ImGui::EndChild();

        ImGui::SameLine();

        const float anchoCentro =
            std::max(Ui::px(240.0f),
                     ImGui::GetContentRegionAvail().x - anchoDer - Ui::px(6.0f));
        ImGui::PushStyleColor(ImGuiCol_ChildBg, pal.campo);
        ImGui::PushStyleColor(ImGuiCol_Border, pal.borde);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Ui::px(4.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Ui::px(4.0f, 4.0f));
        ImGui::BeginChild("##AnimCanvasCentro", ImVec2(anchoCentro, altoRestante),
                          ImGuiChildFlags_Borders,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        dibujarCanvasCentral();
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor(2);

        ImGui::SameLine();

        ImGui::BeginChild("##AnimInspectorDer", ImVec2(0, altoRestante),
                          ImGuiChildFlags_None);
        dibujarInspectorDerecho(anchoDer);
        ImGui::EndChild();

        ExploradorSpritesDatos::Resultado resSprites;
        if (exploradorSprites_.dibujar(resSprites) && resSprites.confirmado &&
            !resSprites.rutasRelativas.empty()) {
            EstadoAnimacion* est = grafo_.buscarEstado(estadoSeleccionadoId_);
            if (resSprites.rutasRelativas.size() == 1) {
                if (est && est->tipo == TipoEstadoAnimacion::Sprite2D) {
                    est->rutaTextura = resSprites.rutasRelativas[0];
                    if (resSprites.comoSpritesheet) {
                        est->columnas = std::max(1, resSprites.columnas);
                        est->filas = std::max(1, resSprites.filas);
                        est->primerFrame = 0;
                        est->ultimoFrame = -1;
                    }
                    marcarSucio();
                    mensajeEstado_ = "Sprite asignado: " + est->rutaTextura;
                    mensajeEsError_ = false;
                }
            } else {
                // Multi-seleccion: creamos un estado Sprite2D por cada imagen
                // seleccionada (la primera puede completar el estado vacio actual).
                float baseX = est ? est->posX : 120.0f;
                float baseY = est ? est->posY : 120.0f;
                int creados = 0;
                for (std::size_t i = 0; i < resSprites.rutasRelativas.size(); ++i) {
                    const std::string& ruta = resSprites.rutasRelativas[i];
                    if (i == 0 && est && est->tipo == TipoEstadoAnimacion::Sprite2D &&
                        est->rutaTextura.empty()) {
                        est->rutaTextura = ruta;
                        est->columnas = 1;
                        est->filas = 1;
                        est->primerFrame = 0;
                        est->ultimoFrame = -1;
                        ++creados;
                        continue;
                    }
                    EstadoAnimacion nuevo;
                    nuevo.id = grafo_.siguienteIdEstado();
                    std::string baseNombre = fs::path(ruta).stem().string();
                    if (baseNombre.empty())
                        baseNombre = "Sprite_" + std::to_string(nuevo.id);
                    nuevo.nombre = baseNombre;
                    nuevo.tipo = TipoEstadoAnimacion::Sprite2D;
                    nuevo.rutaTextura = ruta;
                    nuevo.columnas = 1;
                    nuevo.filas = 1;
                    nuevo.primerFrame = 0;
                    nuevo.ultimoFrame = -1;
                    nuevo.posX = baseX + static_cast<float>(creados) * 210.0f;
                    nuevo.posY = baseY + (creados > 0 ? 100.0f : 0.0f);
                    nuevo.esInicial = grafo_.estados.empty();
                    grafo_.estados.push_back(nuevo);
                    estadoSeleccionadoId_ = nuevo.id;
                    ++creados;
                }
                marcarSucio();
                mensajeEstado_ = std::to_string(resSprites.rutasRelativas.size()) +
                                 " sprites agregados al diagrama.";
                mensajeEsError_ = false;
            }
            refrescarArchivosProyecto();
        }
        dibujarModales();
    }
    ImGui::End();
    Widgets::terminarEstilo();
}

void EditorAnimaciones::dibujarBarraSuperior() {
    Widgets::comenzarBarraPanel();

    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("Grafo");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(Ui::px(180.0f));
    if (ImGui::InputText("##NombreGrafo", nombreArchivo_, sizeof(nombreArchivo_))) {
        grafo_.nombre = quitarSufijoGrafo(nombreArchivo_);
        marcarSucio();
    }
    if (sucio_) {
        ImGui::SameLine(0.0f, Ui::px(4.0f));
        ImGui::TextColored(TemaEditor::color(TemaEditor::RolColor::Aviso), "*");
    }

    ImGui::SameLine(0.0f, Ui::px(10.0f));
    if (ImGui::Button("Nuevo")) solicitarNuevoGrafo();
    ImGui::SameLine();
    if (Widgets::botonPrincipal("Guardar (Ctrl+S)", ImVec2(Ui::px(124.0f), 0.0f)))
        guardarActual();

    ImGui::SameLine(0.0f, Ui::px(10.0f));
    if (ImGui::Button("+ Estado")) {
        EstadoAnimacion nuevo;
        nuevo.id = grafo_.siguienteIdEstado();
        nuevo.nombre = "Estado_" + std::to_string(nuevo.id);
        nuevo.posX = 140.0f + static_cast<float>((grafo_.estados.size() % 4) * 220);
        nuevo.posY = 120.0f + static_cast<float>((grafo_.estados.size() / 4) * 120);
        nuevo.esInicial = grafo_.estados.empty();
        if (!grafo_.estados.empty()) nuevo.tipo = grafo_.estados.front().tipo;
        grafo_.estados.push_back(nuevo);
        estadoSeleccionadoId_ = nuevo.id;
        transicionSeleccionadaId_ = 0;
        marcarSucio();
    }
    ImGui::SameLine();
    if (ImGui::Button("Centrar vista")) {
        panX_ = 80.0f;
        panY_ = 60.0f;
        zoom_ = 1.0f;
    }
    ImGui::SameLine();
    if (ImGui::Button("Asignar al objeto")) {
        asignarAObjetoVinculado();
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

void EditorAnimaciones::dibujarPanelIzquierdo(float /*ancho*/) {
    Widgets::OpcionesCaja op;
    op.sinMenu = true;

    // 1) Objeto de escena vinculado
    if (Widgets::comenzarCaja("Objeto de escena", "##CajaObjetoAnim", op).abierta) {
        GameObject* actual = resolverObjetoVinculado();
        const char* etiquetaObj =
            (actual && actual->inputName[0] != '\0') ? actual->inputName : "(ninguno)";
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::BeginCombo("##ObjAnimCombo", etiquetaObj)) {
            if (ImGui::Selectable("(ninguno)", actual == nullptr))
                objetoVinculadoId_ = -1;
            if (scene_ && scene_->getGameObjects()) {
                auto* objs = scene_->getGameObjects();
                auto* pos = objs->first();
                while (pos != nullptr) {
                    GameObject* o = pos->getElement();
                    if (o && tieneAlgunAnimador(o)) {
                        const bool sel = (o->getId() == objetoVinculadoId_);
                        std::string label = std::string(o->inputName) + " (#" +
                                            std::to_string(o->getId()) + ")";
                        if (ImGui::Selectable(label.c_str(), sel)) {
                            solicitarAbrirParaObjeto(o);
                        }
                    }
                    pos = (pos == objs->last()) ? nullptr : objs->next(pos);
                }
            }
            ImGui::EndCombo();
        }
    }
    Widgets::terminarCaja();

    // 2) Archivos .animgraph.json del proyecto
    if (Widgets::comenzarCaja("Diagramas del proyecto", "##CajaGrafosAnim", op).abierta) {
        const float anchoRefrescar = Ui::px(72.0f);
        const float anchoBuscar = std::max(
            Ui::px(80.0f), ImGui::GetContentRegionAvail().x - anchoRefrescar - Ui::px(6.0f));
        Widgets::campoBuscar("##BuscarGrafos", filtroGrafos_, sizeof(filtroGrafos_),
                             anchoBuscar, "Buscar...");
        ImGui::SameLine();
        if (ImGui::Button("Refrescar", ImVec2(anchoRefrescar, 0.0f))) {
            refrescarArchivosProyecto();
        }

        ImGui::Spacing();
        ImGui::BeginChild("##ListaGrafos", ImVec2(0.0f, Ui::px(116.0f)),
                          ImGuiChildFlags_None);
        if (archivosGrafo_.empty()) {
            Widgets::nota("Sin .animgraph.json en src/");
        } else {
            int visibles = 0;
            const float alto = Widgets::altoFila();
            for (int i = 0; i < static_cast<int>(archivosGrafo_.size()); ++i) {
                const std::string& ruta = archivosGrafo_[static_cast<std::size_t>(i)];
                const std::string nombre = fs::path(ruta).filename().string();
                if (!Busqueda::coincide(nombre, filtroGrafos_)) continue;
                ++visibles;
                const bool sel =
                    static_cast<std::size_t>(i) < formasGrafo_.size()
                        ? RutasAbiertas::coinciden(ruta, formasGrafo_[static_cast<std::size_t>(i)],
                                                   rutaAbierta_, formaAbierta_)
                        : RutasAbiertas::coinciden(ruta, rutaAbierta_);
                ImGui::PushID(i);
                const ImVec2 ini = ImGui::GetCursorScreenPos();
                const float anchoFila = ImGui::GetContentRegionAvail().x;
                const ImVec2 fin(ini.x + anchoFila, ini.y + alto);
                if (ImGui::InvisibleButton("##itemGrafo",
                                           ImVec2(std::max(1.0f, anchoFila), alto))) {
                    solicitarAbrirArchivo(ruta);
                }
                const bool encima = ImGui::IsItemHovered();
                Widgets::fondoFila(ini, fin, sel, encima);
                Widgets::contenidoFila(ImVec2(ini.x + Ui::px(6.0f), ini.y), alto,
                                       ImTextureID_Invalid, nombre.c_str(), nullptr, fin.x);
                if (encima) ImGui::SetTooltip("%s", nombre.c_str());
                ImGui::PopID();
            }
            if (visibles == 0) Widgets::nota("Sin coincidencias.");
        }
        ImGui::EndChild();
    }
    Widgets::terminarCaja();

    // 3) Parametros y pruebas en vivo
    Widgets::OpcionesCaja opParams;
    opParams.sinMenu = true;
    opParams.hastaAbajo = true;
    if (Widgets::comenzarCaja("Parametros (prueba)", "##CajaParamsAnim", opParams).abierta) {
        const float anchoBoton = ImGui::GetFrameHeight();
        const float anchoTipo = Ui::px(76.0f);
        const float sep = Ui::px(4.0f);
        const float anchoNombre = std::max(
            Ui::px(70.0f),
            ImGui::GetContentRegionAvail().x - anchoTipo - anchoBoton - sep * 2.0f);
        ImGui::SetNextItemWidth(anchoNombre);
        ImGui::InputTextWithHint("##NuevoParamNombre", "nombre...",
                                 nuevoParamNombre_, sizeof(nuevoParamNombre_));
        ImGui::SameLine(0.0f, sep);
        const char* tipos[] = {"Bool", "Int", "Float", "Trigger"};
        ImGui::SetNextItemWidth(anchoTipo);
        ImGui::Combo("##NuevoParamTipo", &nuevoParamTipo_, tipos, 4);
        ImGui::SameLine(0.0f, sep);
        if (ImGui::Button("+##AddParam", ImVec2(anchoBoton, 0.0f))) {
            std::string nom = nuevoParamNombre_;
            if (!nom.empty() && !grafo_.buscarParametro(nom)) {
                ParametroAnimacion p;
                p.nombre = nom;
                p.tipo = static_cast<TipoParametroAnimacion>(nuevoParamTipo_);
                grafo_.parametros.push_back(p);
                marcarSucio();
            }
        }

        ImGui::Spacing();
        const float altoParams = std::max(Ui::px(80.0f), ImGui::GetContentRegionAvail().y);
        ImGui::BeginChild("##ListaParams", ImVec2(0.0f, altoParams), ImGuiChildFlags_None);
        if (grafo_.parametros.empty()) {
            Widgets::nota("Agrega parametros para probar transiciones en vivo.");
        }
        int eliminarIdx = -1;
        for (int i = 0; i < static_cast<int>(grafo_.parametros.size()); ++i) {
            ParametroAnimacion& p = grafo_.parametros[static_cast<std::size_t>(i)];
            ImGui::PushID(i);

            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(p.nombre.c_str());
            ImGui::SameLine();
            ImGui::TextDisabled("[%s]", nombreTipoParam(p.tipo));
            const float anchoX = ImGui::GetFrameHeight();
            ImGui::SameLine(std::max(0.0f, ImGui::GetContentRegionAvail().x - anchoX));
            if (ImGui::Button("x##DelParam", ImVec2(anchoX, 0.0f))) eliminarIdx = i;

            // Control en vivo sobre previewMaquina_ (y actualiza valor por defecto).
            if (p.tipo == TipoParametroAnimacion::Bool) {
                bool v = previewMaquina_.getBool(p.nombre, p.valorBool);
                if (Widgets::casilla("Activo", &v)) {
                    previewMaquina_.setBool(p.nombre, v);
                    p.valorBool = v;
                    marcarSucio();
                }
            } else if (p.tipo == TipoParametroAnimacion::Int) {
                int v = previewMaquina_.getInt(p.nombre, p.valorInt);
                if (Widgets::campoEntero("Valor", &v, 0.2f)) {
                    previewMaquina_.setInt(p.nombre, v);
                    p.valorInt = v;
                    marcarSucio();
                }
            } else if (p.tipo == TipoParametroAnimacion::Float) {
                float v = previewMaquina_.getFloat(p.nombre, p.valorFloat);
                if (Widgets::campoFloat("Valor", &v, 0.05f)) {
                    previewMaquina_.setFloat(p.nombre, v);
                    p.valorFloat = v;
                    marcarSucio();
                }
            } else {
                if (Widgets::botonAncho("Disparar Trigger")) {
                    previewMaquina_.dispararTrigger(p.nombre);
                }
            }
            if (i + 1 < static_cast<int>(grafo_.parametros.size())) {
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
            }
            ImGui::PopID();
        }
        if (eliminarIdx >= 0) {
            grafo_.parametros.erase(grafo_.parametros.begin() + eliminarIdx);
            marcarSucio();
        }
        ImGui::EndChild();
    }
    Widgets::terminarCaja();
}

void EditorAnimaciones::dibujarCanvasCentral() {
    const Widgets::Paleta pal = Widgets::paleta();
    const bool oscuro = esTemaOscuro();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    const ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    const ImVec2 canvasMax(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y);

    // Fondo neutro y grilla fina + grilla mayor
    const ImU32 fondoCanvas =
        ImGui::GetColorU32(oscuro ? ImVec4(0.095f, 0.095f, 0.095f, 1.0f)
                                  : ImVec4(0.88f, 0.88f, 0.88f, 1.0f));
    const ImU32 colGridMenor =
        ImGui::GetColorU32(oscuro ? ImVec4(0.145f, 0.145f, 0.145f, 1.0f)
                                  : ImVec4(0.82f, 0.82f, 0.82f, 1.0f));
    const ImU32 colGridMayor =
        ImGui::GetColorU32(oscuro ? ImVec4(0.185f, 0.185f, 0.185f, 1.0f)
                                  : ImVec4(0.75f, 0.75f, 0.75f, 1.0f));
    dl->AddRectFilled(canvasPos, canvasMax, fondoCanvas, Ui::px(3.0f));

    const float pasoGrid = 32.0f * zoom_;
    if (pasoGrid >= 8.0f) {
        const float pasoMayor = pasoGrid * 4.0f;
        const float offX = std::fmod(panX_, pasoGrid);
        const float offY = std::fmod(panY_, pasoGrid);
        for (float gx = offX; gx < canvasSize.x; gx += pasoGrid) {
            dl->AddLine(ImVec2(canvasPos.x + gx, canvasPos.y),
                        ImVec2(canvasPos.x + gx, canvasMax.y), colGridMenor);
        }
        for (float gy = offY; gy < canvasSize.y; gy += pasoGrid) {
            dl->AddLine(ImVec2(canvasPos.x, canvasPos.y + gy),
                        ImVec2(canvasMax.x, canvasPos.y + gy), colGridMenor);
        }
        const float offMX = std::fmod(panX_, pasoMayor);
        const float offMY = std::fmod(panY_, pasoMayor);
        for (float gx = offMX; gx < canvasSize.x; gx += pasoMayor) {
            dl->AddLine(ImVec2(canvasPos.x + gx, canvasPos.y),
                        ImVec2(canvasPos.x + gx, canvasMax.y), colGridMayor);
        }
        for (float gy = offMY; gy < canvasSize.y; gy += pasoMayor) {
            dl->AddLine(ImVec2(canvasPos.x, canvasPos.y + gy),
                        ImVec2(canvasMax.x, canvasPos.y + gy), colGridMayor);
        }
    }

    ImGui::InvisibleButton("##AnimCanvasHit", canvasSize,
                           ImGuiButtonFlags_MouseButtonLeft |
                               ImGuiButtonFlags_MouseButtonMiddle |
                               ImGuiButtonFlags_MouseButtonRight);
    const bool canvasHover = ImGui::IsItemHovered();
    const ImGuiIO& io = ImGui::GetIO();

    auto mundoAPantalla = [&](float mx, float my) -> ImVec2 {
        return ImVec2(canvasPos.x + panX_ + mx * zoom_,
                      canvasPos.y + panY_ + my * zoom_);
    };
    auto pantallaAMundo = [&](ImVec2 p) -> ImVec2 {
        return ImVec2((p.x - canvasPos.x - panX_) / zoom_,
                      (p.y - canvasPos.y - panY_) / zoom_);
    };

    // Zoom con rueda sobre el canvas
    if (canvasHover && std::fabs(io.MouseWheel) > 0.01f) {
        const ImVec2 antes = pantallaAMundo(io.MousePos);
        zoom_ = std::clamp(zoom_ * (io.MouseWheel > 0.0f ? 1.12f : 0.89f), 0.4f, 2.5f);
        panX_ = io.MousePos.x - canvasPos.x - antes.x * zoom_;
        panY_ = io.MousePos.y - canvasPos.y - antes.y * zoom_;
    }

    // Pan con boton del medio o Alt+Izquierdo
    if (canvasHover &&
        (ImGui::IsMouseDragging(ImGuiMouseButton_Middle) ||
         (io.KeyAlt && ImGui::IsMouseDragging(ImGuiMouseButton_Left)))) {
        panX_ += io.MouseDelta.x;
        panY_ += io.MouseDelta.y;
    }

    auto rectNodo = [&](int id, ImVec2& minOut, ImVec2& maxOut) -> bool {
        if (id == kIdCualquierEstado) {
            minOut = mundoAPantalla(grafo_.posCualquierEstadoX,
                                    grafo_.posCualquierEstadoY);
            maxOut = ImVec2(minOut.x + kAnyAncho * zoom_,
                            minOut.y + kAnyAlto * zoom_);
            return true;
        }
        if (const EstadoAnimacion* e = grafo_.buscarEstado(id)) {
            minOut = mundoAPantalla(e->posX, e->posY);
            maxOut = ImVec2(minOut.x + kNodoAncho * zoom_,
                            minOut.y + kNodoAlto * zoom_);
            return true;
        }
        return false;
    };

    dl->PushClipRect(canvasPos, canvasMax, true);

    const ImVec4 colAviso = TemaEditor::color(TemaEditor::RolColor::Aviso);
    const ImVec4 colExito = TemaEditor::color(TemaEditor::RolColor::Exito);
    const ImU32 colAcento = ImGui::GetColorU32(acentoConAlfa(0.95f));
    const ImU32 colFlechaNormal =
        oscuro ? IM_COL32(175, 175, 175, 210) : IM_COL32(90, 90, 90, 215);
    const ImU32 colFlechaAny = ImGui::GetColorU32(acentoConAlfa(0.80f));
    const ImU32 colFlechaSel = ImGui::GetColorU32(colorConAlfa(colAviso, 1.0f));
    const ImU32 colBordeNodo = ImGui::GetColorU32(pal.borde);
    const ImU32 colTexto = ImGui::GetColorU32(ImGuiCol_Text);
    const ImU32 colTextoAtenuado = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const float radioNodo = Ui::px(6.0f);

    const float origenX = canvasPos.x + panX_;
    const float origenY = canvasPos.y + panY_;

    // Construir lista unificada de nodos en pantalla y geometrias de arcos en mundo.
    std::vector<GeometriaGrafoAnimacion::RectNodoAnim> nodosPantalla;
    nodosPantalla.reserve(grafo_.estados.size() + 1);
    {
        ImVec2 mn, mx;
        rectNodo(kIdCualquierEstado, mn, mx);
        nodosPantalla.push_back({kIdCualquierEstado, mn.x, mn.y, mx.x, mx.y});
    }
    for (const EstadoAnimacion& est : grafo_.estados) {
        ImVec2 mn, mx;
        rectNodo(est.id, mn, mx);
        nodosPantalla.push_back({est.id, mn.x, mn.y, mx.x, mx.y});
    }

    auto rectMundoDe = [&](int id, GeometriaGrafoAnimacion::RectNodoAnim& out) -> bool {
        if (id == kIdCualquierEstado) {
            out = {kIdCualquierEstado, grafo_.posCualquierEstadoX,
                   grafo_.posCualquierEstadoY,
                   grafo_.posCualquierEstadoX + kAnyAncho,
                   grafo_.posCualquierEstadoY + kAnyAlto};
            return true;
        }
        if (const EstadoAnimacion* e = grafo_.buscarEstado(id)) {
            out = {e->id, e->posX, e->posY, e->posX + kNodoAncho,
                   e->posY + kNodoAlto};
            return true;
        }
        return false;
    };

    const std::vector<GeometriaGrafoAnimacion::GeometriaArcoAnim> arcosMundo =
        GeometriaGrafoAnimacion::calcularGeometriasTransiciones(
            grafo_, kNodoAncho, kNodoAlto, kAnyAncho, kAnyAlto);

    // Precalculo de hover/snap antes de dibujar para feedback inmediato.
    const int destinoSnapId =
        creandoTransicion_
            ? GeometriaGrafoAnimacion::buscarDestinoTransicion(
                  nodosPantalla, transicionDesdeId_, io.MousePos.x, io.MousePos.y,
                  zoom_)
            : 0;
    const int puertoSalidaHoverId =
        (!arrastrandoNodo_ && !arrastrandoControlTransicion_ &&
         !creandoTransicion_ && canvasHover && !io.KeyAlt)
            ? GeometriaGrafoAnimacion::hitPuertoSalida(
                  nodosPantalla, io.MousePos.x, io.MousePos.y, zoom_)
            : 0;
    const int transicionHoverId =
        (!arrastrandoNodo_ && !creandoTransicion_ && canvasHover && !io.KeyAlt)
            ? GeometriaGrafoAnimacion::hitTransicionPantalla(
                  arcosMundo, origenX, origenY, zoom_, io.MousePos.x,
                  io.MousePos.y, 10.0f)
            : 0;

    int manijaHoverId = 0;
    const float rManijaHit = std::max(10.0f, 11.0f * zoom_);
    if (!arrastrandoNodo_ && !creandoTransicion_ && canvasHover && !io.KeyAlt) {
        float mejorManija = rManijaHit;
        for (const auto& arco : arcosMundo) {
            if (arco.transicionId != transicionSeleccionadaId_ &&
                arco.transicionId != transicionHoverId &&
                arco.transicionId != transicionControlArrastradaId_) {
                continue;
            }
            const ImVec2 pm = mundoAPantalla(arco.puntoMedio.x, arco.puntoMedio.y);
            const float d = std::hypot(io.MousePos.x - pm.x, io.MousePos.y - pm.y);
            if (d <= mejorManija) {
                mejorManija = d;
                manijaHoverId = arco.transicionId;
            }
        }
    }

    if (manijaHoverId != 0 || arrastrandoControlTransicion_) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
    } else if (puertoSalidaHoverId != 0 || destinoSnapId > 0) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }

    const float escalaFlecha = std::clamp(zoom_, 0.65f, 1.35f);
    const float rVisSalida = std::max(5.5f, 6.5f * zoom_);
    const float rVisEntrada = std::max(5.0f, 5.5f * zoom_);

    // 1) Dibujar transiciones con anti-solapamiento y manija arrastrable
    for (const auto& arco : arcosMundo) {
        const ImVec2 pIniP = mundoAPantalla(arco.pIni.x, arco.pIni.y);
        const ImVec2 pCtrlP = mundoAPantalla(arco.control.x, arco.control.y);
        const ImVec2 pFinP = mundoAPantalla(arco.pFin.x, arco.pFin.y);
        const ImVec2 pMidP = mundoAPantalla(arco.puntoMedio.x, arco.puntoMedio.y);

        const bool sel = (arco.transicionId == transicionSeleccionadaId_);
        const bool hov = (arco.transicionId == transicionHoverId ||
                          arco.transicionId == manijaHoverId);
        const bool arrastrandoEsta =
            (arrastrandoControlTransicion_ &&
             arco.transicionId == transicionControlArrastradaId_);
        const ImU32 col =
            (sel || arrastrandoEsta)
                ? colFlechaSel
                : (hov ? colAcento
                       : (arco.desdeId == kIdCualquierEstado ? colFlechaAny
                                                             : colFlechaNormal));
        const float grosor = (sel || arrastrandoEsta) ? 3.2f : (hov ? 2.8f : 2.0f);
        dibujarArcoCuadratico(dl, pIniP, pCtrlP, pFinP, pMidP,
                              arco.tangenteMedio, arco.tangenteFin, col, grosor,
                              escalaFlecha);

        if (sel || hov || arrastrandoEsta) {
            const float rVisManija = std::max(5.5f, 6.2f * zoom_);
            if (arrastrandoEsta || manijaHoverId == arco.transicionId) {
                dl->AddCircleFilled(pMidP, rVisManija + 3.5f,
                                    ImGui::GetColorU32(acentoConAlfa(0.28f)));
            }
            dl->AddCircleFilled(
                pMidP, rVisManija,
                (sel || arrastrandoEsta) ? colFlechaSel
                                         : ImGui::GetColorU32(pal.caja));
            dl->AddCircle(pMidP, rVisManija, colBordeNodo, 0, 1.5f);
        }
    }

    // Linea temporal al crear nueva transicion (con snap magnetico al borde destino)
    if (creandoTransicion_) {
        ImVec2 aMin, aMax;
        if (rectNodo(transicionDesdeId_, aMin, aMax)) {
            const ImVec2 pIni(aMax.x, (aMin.y + aMax.y) * 0.5f);
            ImVec2 pFin = io.MousePos;
            ImU32 colPrev = ImGui::GetColorU32(acentoConAlfa(0.65f));
            float grosorPrev = 2.2f;
            if (destinoSnapId > 0) {
                ImVec2 bMin, bMax;
                if (rectNodo(destinoSnapId, bMin, bMax)) {
                    const GeometriaGrafoAnimacion::RectNodoAnim rDest{
                        destinoSnapId, bMin.x, bMin.y, bMax.x, bMax.y};
                    const auto ancla = GeometriaGrafoAnimacion::anclajeBordeRect(
                        rDest, {pIni.x, pIni.y});
                    pFin = ImVec2(ancla.x, ancla.y);
                    colPrev = colAcento;
                    grosorPrev = 2.8f;
                }
            }
            const ImVec2 pMid((pIni.x + pFin.x) * 0.5f, (pIni.y + pFin.y) * 0.5f);
            const float dx = pFin.x - pIni.x;
            const float dy = pFin.y - pIni.y;
            const float len = std::hypot(dx, dy);
            const GeometriaGrafoAnimacion::Vec2Anim tang =
                len > 1e-3f ? GeometriaGrafoAnimacion::Vec2Anim{dx / len, dy / len}
                            : GeometriaGrafoAnimacion::Vec2Anim{1.0f, 0.0f};
            dibujarArcoCuadratico(dl, pIni, pMid, pFin, pMid, tang, tang,
                                  colPrev, grosorPrev, escalaFlecha);
        }
    }

    // 2) Dibujar nodo "Cualquier Estado" (Any State)
    {
        ImVec2 nMin, nMax;
        rectNodo(kIdCualquierEstado, nMin, nMax);
        dl->AddRectFilled(nMin, nMax, ImGui::GetColorU32(pal.cabecera), radioNodo);
        dl->AddRectFilled(nMin, ImVec2(nMin.x + Ui::px(4.0f), nMax.y), colAcento,
                          radioNodo, ImDrawFlags_RoundCornersLeft);
        dl->AddRect(nMin, nMax, ImGui::GetColorU32(acentoConAlfa(0.75f)), radioNodo, 0,
                    1.5f);
        ImFont* negrita = Widgets::fuenteNegrita();
        dl->AddText(negrita, ImGui::GetFontSize(),
                    ImVec2(nMin.x + 12.0f * zoom_,
                           nMin.y + ((nMax.y - nMin.y) - ImGui::GetFontSize()) * 0.5f),
                    colTexto, "Cualquier Estado");
        const ImVec2 puerto(nMax.x, (nMin.y + nMax.y) * 0.5f);
        const bool hovPuerto = (puertoSalidaHoverId == kIdCualquierEstado);
        if (hovPuerto) {
            dl->AddCircleFilled(puerto, rVisSalida + 4.5f,
                                ImGui::GetColorU32(acentoConAlfa(0.32f)));
        }
        dl->AddCircleFilled(puerto, hovPuerto ? (rVisSalida + 1.2f) : rVisSalida,
                            colAcento);
        dl->AddCircle(puerto, hovPuerto ? (rVisSalida + 1.2f) : rVisSalida,
                      colBordeNodo, 0, 1.2f);
    }

    // 3) Dibujar nodos de estado
    const int idActivoPreview = previewMaquina_.estadoActualId();
    for (const EstadoAnimacion& est : grafo_.estados) {
        ImVec2 nMin, nMax;
        rectNodo(est.id, nMin, nMax);
        const bool sel = (est.id == estadoSeleccionadoId_);
        const bool activo = (est.id == idActivoPreview);
        const bool esDestinoSnap = (destinoSnapId == est.id);

        const ImVec4 headerVec =
            activo ? colorConAlfa(colAviso, 0.92f)
                   : (est.esInicial ? colorConAlfa(colExito, 0.90f)
                                    : (sel ? acentoConAlfa(0.85f) : pal.cabecera));
        const ImU32 borde = esDestinoSnap ? colAcento : (sel ? colAcento : colBordeNodo);

        if (esDestinoSnap) {
            dl->AddRect(ImVec2(nMin.x - 3.0f, nMin.y - 3.0f),
                        ImVec2(nMax.x + 3.0f, nMax.y + 3.0f),
                        ImGui::GetColorU32(acentoConAlfa(0.45f)), radioNodo + 2.0f,
                        0, 3.0f);
        }

        dl->AddRectFilled(nMin, nMax, ImGui::GetColorU32(pal.caja), radioNodo);
        dl->AddRectFilled(nMin, ImVec2(nMax.x, nMin.y + 24.0f * zoom_),
                          ImGui::GetColorU32(headerVec), radioNodo,
                          ImDrawFlags_RoundCornersTop);
        dl->AddLine(ImVec2(nMin.x, nMin.y + 24.0f * zoom_),
                    ImVec2(nMax.x, nMin.y + 24.0f * zoom_), colBordeNodo);
        dl->AddRect(nMin, nMax, borde, radioNodo, 0,
                    esDestinoSnap ? 3.0f : (sel ? 2.2f : 1.2f));

        std::string titulo = est.nombre;
        if (est.esInicial) titulo += " [Inicio]";
        ImFont* negrita = Widgets::fuenteNegrita();
        dl->AddText(negrita, ImGui::GetFontSize(),
                    ImVec2(nMin.x + 8.0f * zoom_, nMin.y + 4.0f * zoom_),
                    textoSobre(headerVec), titulo.c_str());

        char detalle[96];
        if (est.tipo == TipoEstadoAnimacion::Sprite2D) {
            std::snprintf(detalle, sizeof(detalle), "2D  %dx%d  %.0ffps%s",
                          est.columnas, est.filas, est.fps,
                          est.bucle ? " [Loop]" : "");
        } else {
            const std::string clipNombre =
                est.rutaClip.empty()
                    ? "(sin clip)"
                    : fs::path(est.rutaClip).filename().string();
            std::snprintf(detalle, sizeof(detalle), "%s: %s",
                          nombreTipoEstado(est.tipo), clipNombre.c_str());
        }
        dl->AddText(ImVec2(nMin.x + 8.0f * zoom_, nMin.y + 36.0f * zoom_),
                    colTextoAtenuado, detalle);

        // Puertos de entrada (izq) y salida (der) con tamano minimo legible y halo hover
        const ImVec2 pIn(nMin.x, (nMin.y + nMax.y) * 0.5f);
        const ImVec2 pOut(nMax.x, (nMin.y + nMax.y) * 0.5f);
        if (esDestinoSnap) {
            dl->AddCircleFilled(pIn, rVisEntrada + 4.5f,
                                ImGui::GetColorU32(acentoConAlfa(0.35f)));
            dl->AddCircleFilled(pIn, rVisEntrada + 1.5f, colAcento);
            dl->AddCircle(pIn, rVisEntrada + 1.5f, colBordeNodo, 0, 1.4f);
        } else {
            dl->AddCircleFilled(pIn, rVisEntrada, ImGui::GetColorU32(pal.botonEncima));
            dl->AddCircle(pIn, rVisEntrada, colBordeNodo, 0, 1.2f);
        }

        const bool hovOut = (puertoSalidaHoverId == est.id);
        if (hovOut) {
            dl->AddCircleFilled(pOut, rVisSalida + 4.5f,
                                ImGui::GetColorU32(acentoConAlfa(0.32f)));
        }
        dl->AddCircleFilled(pOut, hovOut ? (rVisSalida + 1.2f) : rVisSalida,
                            colAcento);
        dl->AddCircle(pOut, hovOut ? (rVisSalida + 1.2f) : rVisSalida,
                      colBordeNodo, 0, 1.2f);
    }

    // 4) Interaccion de mouse sobre nodos, puertos y transiciones
    auto hitNodo = [&](ImVec2 p) -> int {
        for (auto it = grafo_.estados.rbegin(); it != grafo_.estados.rend(); ++it) {
            ImVec2 mn, mx;
            rectNodo(it->id, mn, mx);
            if (p.x >= mn.x && p.x <= mx.x && p.y >= mn.y && p.y <= mx.y)
                return it->id;
        }
        ImVec2 mn, mx;
        rectNodo(kIdCualquierEstado, mn, mx);
        if (p.x >= mn.x && p.x <= mx.x && p.y >= mn.y && p.y <= mx.y)
            return kIdCualquierEstado;
        return 0;
    };

    auto crearTransicionHacia = [&](int destino) {
        if (destino > 0 && destino != transicionDesdeId_) {
            TransicionAnimacion tr;
            tr.id = grafo_.siguienteIdTransicion();
            tr.desdeId = transicionDesdeId_;
            tr.haciaId = destino;
            grafo_.transiciones.push_back(tr);
            transicionSeleccionadaId_ = tr.id;
            estadoSeleccionadoId_ = 0;
            marcarSucio();
        }
        creandoTransicion_ = false;
        creandoTransicionPorClick_ = false;
        transicionDesdeId_ = 0;
    };

    auto buscarTransicionMutable = [&](int id) -> TransicionAnimacion* {
        for (TransicionAnimacion& t : grafo_.transiciones) {
            if (t.id == id) return &t;
        }
        return nullptr;
    };

    // Cancelacion limpia de creacion de transicion con Escape o clic derecho.
    bool canceloConDerecho = false;
    if (creandoTransicion_ &&
        (ImGui::IsKeyPressed(ImGuiKey_Escape) ||
         (canvasHover && ImGui::IsMouseClicked(ImGuiMouseButton_Right)))) {
        canceloConDerecho = ImGui::IsMouseClicked(ImGuiMouseButton_Right);
        creandoTransicion_ = false;
        creandoTransicionPorClick_ = false;
        transicionDesdeId_ = 0;
    }

    if (canvasHover && !io.KeyAlt && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        if (creandoTransicion_ && creandoTransicionPorClick_) {
            crearTransicionHacia(destinoSnapId);
        } else if (manijaHoverId != 0) {
            transicionSeleccionadaId_ = manijaHoverId;
            estadoSeleccionadoId_ = 0;
            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                if (TransicionAnimacion* tr = buscarTransicionMutable(manijaHoverId)) {
                    tr->controlManual = false;
                    tr->controlOffsetX = 0.0f;
                    tr->controlOffsetY = 0.0f;
                    marcarSucio();
                }
            } else {
                arrastrandoControlTransicion_ = true;
                transicionControlArrastradaId_ = manijaHoverId;
            }
        } else if (puertoSalidaHoverId != 0) {
            creandoTransicion_ = true;
            creandoTransicionPorClick_ = false;
            transicionDesdeId_ = puertoSalidaHoverId;
        } else {
            const int nodoId = hitNodo(io.MousePos);
            if (nodoId != 0) {
                arrastrandoNodo_ = true;
                nodoArrastradoId_ = nodoId;
                if (nodoId != kIdCualquierEstado) {
                    estadoSeleccionadoId_ = nodoId;
                    transicionSeleccionadaId_ = 0;
                    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                        previewMaquina_.forzarEstadoPorId(nodoId);
                    }
                }
            } else {
                transicionSeleccionadaId_ = transicionHoverId;
                if (transicionHoverId != 0) {
                    estadoSeleccionadoId_ = 0;
                    arrastrandoControlTransicion_ = true;
                    transicionControlArrastradaId_ = transicionHoverId;
                }
            }
        }
    }

    if (arrastrandoControlTransicion_) {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            if (ImGui::IsMouseDragging(ImGuiMouseButton_Left, 3.0f)) {
                if (TransicionAnimacion* tr =
                        buscarTransicionMutable(transicionControlArrastradaId_)) {
                    GeometriaGrafoAnimacion::RectNodoAnim rA, rB;
                    if (rectMundoDe(tr->desdeId, rA) &&
                        rectMundoDe(tr->haciaId, rB)) {
                        const ImVec2 mw = pantallaAMundo(io.MousePos);
                        GeometriaGrafoAnimacion::calcularOffsetDesdePuntoMedio(
                            rA, rB, {mw.x, mw.y}, tr->controlOffsetX,
                            tr->controlOffsetY);
                        tr->controlManual = true;
                        marcarSucio();
                    }
                }
            }
        } else {
            arrastrandoControlTransicion_ = false;
            transicionControlArrastradaId_ = 0;
        }
    }

    if (arrastrandoNodo_) {
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            const float dx = io.MouseDelta.x / zoom_;
            const float dy = io.MouseDelta.y / zoom_;
            if (std::fabs(dx) > 1e-4f || std::fabs(dy) > 1e-4f) {
                if (nodoArrastradoId_ == kIdCualquierEstado) {
                    grafo_.posCualquierEstadoX += dx;
                    grafo_.posCualquierEstadoY += dy;
                } else if (EstadoAnimacion* e = grafo_.buscarEstado(nodoArrastradoId_)) {
                    e->posX += dx;
                    e->posY += dy;
                }
                marcarSucio();
            }
        } else {
            arrastrandoNodo_ = false;
            nodoArrastradoId_ = 0;
        }
    }

    if (creandoTransicion_ && !creandoTransicionPorClick_ &&
        ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
        crearTransicionHacia(destinoSnapId);
    }

    // Borrado rapido de transicion seleccionada con tecla Delete.
    if (canvasHover && !io.WantTextInput && transicionSeleccionadaId_ > 0 &&
        ImGui::IsKeyPressed(ImGuiKey_Delete)) {
        const int idDel = transicionSeleccionadaId_;
        grafo_.transiciones.erase(
            std::remove_if(grafo_.transiciones.begin(), grafo_.transiciones.end(),
                           [idDel](const TransicionAnimacion& t) {
                               return t.id == idDel;
                           }),
            grafo_.transiciones.end());
        transicionSeleccionadaId_ = 0;
        marcarSucio();
    }

    // Menu contextual con clic derecho
    if (!canceloConDerecho && canvasHover &&
        ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        const ImVec2 m = pantallaAMundo(io.MousePos);
        menuContextoPosX_ = m.x;
        menuContextoPosY_ = m.y;
        menuContextoNodoId_ = hitNodo(io.MousePos);
        menuContextoTransicionId_ =
            (menuContextoNodoId_ == 0) ? transicionHoverId : 0;
        if (menuContextoTransicionId_ > 0) {
            transicionSeleccionadaId_ = menuContextoTransicionId_;
            estadoSeleccionadoId_ = 0;
        }
        ImGui::OpenPopup("##MenuCanvasAnim");
    }

    Widgets::comenzarEstiloMenus();
    if (ImGui::BeginPopup("##MenuCanvasAnim")) {
        if (menuContextoNodoId_ > 0) {
            if (Widgets::opcionMenu("Marcar como estado inicial")) {
                for (EstadoAnimacion& e : grafo_.estados)
                    e.esInicial = (e.id == menuContextoNodoId_);
                marcarSucio();
            }
            if (Widgets::opcionMenu("Crear transicion desde aqui")) {
                creandoTransicion_ = true;
                creandoTransicionPorClick_ = true;
                transicionDesdeId_ = menuContextoNodoId_;
            }
            if (Widgets::opcionMenu("Duplicar estado")) {
                if (const EstadoAnimacion* orig = grafo_.buscarEstado(menuContextoNodoId_)) {
                    EstadoAnimacion copia = *orig;
                    copia.id = grafo_.siguienteIdEstado();
                    copia.nombre += "_copia";
                    copia.esInicial = false;
                    copia.posX += 36.0f;
                    copia.posY += 36.0f;
                    grafo_.estados.push_back(copia);
                    estadoSeleccionadoId_ = copia.id;
                    marcarSucio();
                }
            }
            if (grafo_.estados.size() > 1) {
                ImGui::Separator();
                if (Widgets::opcionMenu("Eliminar estado")) {
                    const int idBorrar = menuContextoNodoId_;
                    grafo_.estados.erase(
                        std::remove_if(grafo_.estados.begin(), grafo_.estados.end(),
                                       [idBorrar](const EstadoAnimacion& e) {
                                           return e.id == idBorrar;
                                       }),
                        grafo_.estados.end());
                    grafo_.transiciones.erase(
                        std::remove_if(grafo_.transiciones.begin(),
                                       grafo_.transiciones.end(),
                                       [idBorrar](const TransicionAnimacion& t) {
                                           return t.desdeId == idBorrar ||
                                                  t.haciaId == idBorrar;
                                       }),
                        grafo_.transiciones.end());
                    if (estadoSeleccionadoId_ == idBorrar) estadoSeleccionadoId_ = 0;
                    marcarSucio();
                }
            }
        } else if (menuContextoTransicionId_ > 0) {
            TransicionAnimacion* trCtx =
                buscarTransicionMutable(menuContextoTransicionId_);
            if (trCtx && trCtx->controlManual &&
                Widgets::opcionMenu("Restablecer curva automatica")) {
                trCtx->controlManual = false;
                trCtx->controlOffsetX = 0.0f;
                trCtx->controlOffsetY = 0.0f;
                marcarSucio();
            }
            if (Widgets::opcionMenu("Eliminar transicion")) {
                const int idBorrar = menuContextoTransicionId_;
                grafo_.transiciones.erase(
                    std::remove_if(grafo_.transiciones.begin(),
                                   grafo_.transiciones.end(),
                                   [idBorrar](const TransicionAnimacion& t) {
                                       return t.id == idBorrar;
                                   }),
                    grafo_.transiciones.end());
                if (transicionSeleccionadaId_ == idBorrar)
                    transicionSeleccionadaId_ = 0;
                marcarSucio();
            }
        } else {
            if (Widgets::opcionMenu("Nuevo estado aqui")) {
                EstadoAnimacion nuevo;
                nuevo.id = grafo_.siguienteIdEstado();
                nuevo.nombre = "Estado_" + std::to_string(nuevo.id);
                nuevo.posX = menuContextoPosX_;
                nuevo.posY = menuContextoPosY_;
                nuevo.esInicial = grafo_.estados.empty();
                if (!grafo_.estados.empty()) nuevo.tipo = grafo_.estados.front().tipo;
                grafo_.estados.push_back(nuevo);
                estadoSeleccionadoId_ = nuevo.id;
                transicionSeleccionadaId_ = 0;
                marcarSucio();
            }
            if (Widgets::opcionMenu("Centrar vista")) {
                panX_ = 80.0f;
                panY_ = 60.0f;
                zoom_ = 1.0f;
            }
        }
        ImGui::EndPopup();
    }
    Widgets::terminarEstiloMenus();

    // Ayuda discreta en la esquina inferior del lienzo
    dl->AddText(ImVec2(canvasPos.x + Ui::px(10.0f), canvasMax.y - Ui::px(22.0f)),
                colTextoAtenuado,
                "Arrastra desde el punto derecho para conectar estados  |  Rueda: zoom  |  Click medio: mover  |  Click derecho: menu");

    dl->PopClipRect();
}

void EditorAnimaciones::dibujarInspectorDerecho(float ancho) {
    Widgets::OpcionesCaja op;
    op.sinMenu = true;

    if (Widgets::comenzarCaja("Inspector", "##CajaInspectorAnim", op).abierta) {
        if (EstadoAnimacion* est = grafo_.buscarEstado(estadoSeleccionadoId_)) {
            char bufNombre[128];
            std::snprintf(bufNombre, sizeof(bufNombre), "%s", est->nombre.c_str());
            if (Widgets::campoTexto("Nombre", bufNombre, sizeof(bufNombre))) {
                est->nombre = bufNombre;
                marcarSucio();
            }

            bool esIni = est->esInicial;
            if (Widgets::casilla("Estado inicial", &esIni)) {
                for (EstadoAnimacion& otro : grafo_.estados)
                    otro.esInicial = (otro.id == est->id) ? esIni : false;
                marcarSucio();
            }

            int tipoIdx = static_cast<int>(est->tipo);
            const char* tipos[] = {"Sprite 2D", "Transform (.anim.json)", "Esqueletico 3D"};
            if (Widgets::campoCombo("Tipo", &tipoIdx, tipos, 3)) {
                est->tipo = static_cast<TipoEstadoAnimacion>(tipoIdx);
                marcarSucio();
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (est->tipo == TipoEstadoAnimacion::Sprite2D) {
                const char* texLabel = est->rutaTextura.empty()
                                           ? "(textura del SpriteRenderer)"
                                           : est->rutaTextura.c_str();
                Widgets::etiqueta("Textura");
                ImGui::SetNextItemWidth(Widgets::anchoValor());
                if (ImGui::BeginCombo("##TexAnim", texLabel)) {
                    if (ImGui::Selectable("(usar textura del SpriteRenderer)",
                                          est->rutaTextura.empty())) {
                        est->rutaTextura.clear();
                        marcarSucio();
                    }
                    for (const std::string& tex : archivosTextura_) {
                        const bool sel = (tex == est->rutaTextura);
                        if (ImGui::Selectable(tex.c_str(), sel)) {
                            est->rutaTextura = tex;
                            marcarSucio();
                        }
                    }
                    ImGui::EndCombo();
                }

                ImGui::Spacing();
                if (Widgets::botonAncho(Localizacion::tr(Localizacion::Texto::ExplorarSprites))) {
                    exploradorSprites_.abrir(EditorConfig::raizAssetsFijada(),
                                             est->rutaTextura, est->columnas,
                                             est->filas);
                }
                ImGui::Spacing();

                if (Widgets::campoEntero("Columnas", &est->columnas, 0.1f, 1, 256)) {
                    est->columnas = std::max(1, est->columnas);
                    marcarSucio();
                }
                if (Widgets::campoEntero("Filas", &est->filas, 0.1f, 1, 256)) {
                    est->filas = std::max(1, est->filas);
                    marcarSucio();
                }
                const int maxFrame = std::max(0, est->columnas * est->filas - 1);
                if (Widgets::campoEntero("Primer frame", &est->primerFrame, 0.1f, 0, maxFrame)) {
                    marcarSucio();
                }
                if (Widgets::campoEntero("Ultimo frame", &est->ultimoFrame, 0.1f, -1, maxFrame)) {
                    marcarSucio();
                }
                Widgets::notaValor("-1 = hasta el final");
                if (Widgets::campoFloat("FPS", &est->fps, 0.25f, 0.5f, 120.0f, "%.1f")) {
                    marcarSucio();
                }
            } else if (est->tipo == TipoEstadoAnimacion::Transform) {
                const char* clipLabel =
                    est->rutaClip.empty() ? "(seleccionar .anim.json)" : est->rutaClip.c_str();
                Widgets::etiqueta("Clip");
                ImGui::SetNextItemWidth(Widgets::anchoValor());
                if (ImGui::BeginCombo("##ClipAnim", clipLabel)) {
                    for (const std::string& cl : archivosClip_) {
                        if (ImGui::Selectable(cl.c_str(), cl == est->rutaClip)) {
                            est->rutaClip = cl;
                            marcarSucio();
                        }
                    }
                    ImGui::EndCombo();
                }
                if (Widgets::campoFloat("Velocidad", &est->velocidad, 0.05f, 0.0f, 10.0f))
                    marcarSucio();
            } else {
                GameObject* vinculado = resolverObjetoVinculado();
                Model* modelo =
                    vinculado ? vinculado->getComponent<Model>() : nullptr;
                const Mesh* malla = modelo ? modelo->getMesh() : nullptr;
                const DatosEsqueleto* esq =
                    (malla && malla->hasSkinning() && malla->esqueleto)
                        ? malla->esqueleto.get()
                        : nullptr;

                if (esq && !esq->clips.empty()) {
                    const char* clipLabel = est->rutaClip.empty()
                                                ? esq->clips[0].nombre.c_str()
                                                : est->rutaClip.c_str();
                    Widgets::etiqueta("Clip");
                    ImGui::SetNextItemWidth(Widgets::anchoValor());
                    if (ImGui::BeginCombo("##ClipEsqAnim", clipLabel)) {
                        for (const ClipEsqueletico& clip : esq->clips) {
                            const bool sel = (clip.nombre == est->rutaClip);
                            char etiquetaClip[160];
                            std::snprintf(etiquetaClip, sizeof(etiquetaClip),
                                          "%s (%.2fs)", clip.nombre.c_str(),
                                          clip.duracionSegundos());
                            if (ImGui::Selectable(etiquetaClip, sel)) {
                                est->rutaClip = clip.nombre;
                                marcarSucio();
                            }
                        }
                        ImGui::EndCombo();
                    }
                } else {
                    char bufClip[128];
                    std::snprintf(bufClip, sizeof(bufClip), "%s",
                                  est->rutaClip.c_str());
                    if (Widgets::campoTexto("Clip", bufClip, sizeof(bufClip))) {
                        est->rutaClip = bufClip;
                        marcarSucio();
                    }
                }
                if (Widgets::campoFloat("Velocidad", &est->velocidad, 0.05f, 0.0f, 10.0f))
                    marcarSucio();
                if (Widgets::campoFloat("Blend (s)", &est->duracionBlend, 0.02f, 0.0f, 3.0f))
                    marcarSucio();

                if (esq) {
                    Widgets::nota("Esqueleto: %zu huesos | %zu clips",
                                  esq->huesos.size(), esq->clips.size());
                    if (!esq->huesos.empty() &&
                        Widgets::seccion("Huesos del esqueleto", false)) {
                        ImGui::BeginChild("##ListaHuesosAnim",
                                          ImVec2(0.0f, Ui::px(110.0f)),
                                          ImGuiChildFlags_Borders);
                        if (!esq->nodos.empty()) {
                            for (std::size_t n = 0; n < esq->nodos.size(); ++n) {
                                const NodoEsqueleto& nodo = esq->nodos[n];
                                if (nodo.indiceHueso < 0) continue;
                                if (nodo.indicePadre >= 0) {
                                    ImGui::TextDisabled("[%d] %s",
                                                        nodo.indiceHueso,
                                                        nodo.nombre.c_str());
                                } else {
                                    ImGui::Text("[%d] %s", nodo.indiceHueso,
                                                nodo.nombre.c_str());
                                }
                            }
                        } else {
                            for (std::size_t h = 0; h < esq->huesos.size(); ++h) {
                                ImGui::TextDisabled("[%zu] %s", h,
                                                    esq->huesos[h].nombre.c_str());
                            }
                        }
                        ImGui::EndChild();
                        Widgets::terminarSeccion();
                    }
                } else {
                    Widgets::nota(
                        "Vincula un objeto 3D con Model esqueletico y "
                        "AnimadorEsqueletico para listar clips y huesos.");
                }
            }

            if (Widgets::casilla("Bucle", &est->bucle)) marcarSucio();

            ImGui::Spacing();
            if (Widgets::botonPrincipal("Probar este estado", ImVec2(0.0f, 0.0f))) {
                previewMaquina_.forzarEstadoPorId(est->id);
            }
        } else if (transicionSeleccionadaId_ != 0) {
            auto it = std::find_if(
                grafo_.transiciones.begin(), grafo_.transiciones.end(),
                [this](const TransicionAnimacion& t) {
                    return t.id == transicionSeleccionadaId_;
                });
            if (it != grafo_.transiciones.end()) {
                TransicionAnimacion& tr = *it;
                const std::string desde =
                    tr.desdeId == kIdCualquierEstado
                        ? "Cualquier Estado"
                        : (grafo_.buscarEstado(tr.desdeId)
                               ? grafo_.buscarEstado(tr.desdeId)->nombre
                               : "?");
                const std::string hacia =
                    grafo_.buscarEstado(tr.haciaId)
                        ? grafo_.buscarEstado(tr.haciaId)->nombre
                        : "?";
                ImGui::PushFont(Widgets::fuenteNegrita());
                ImGui::TextWrapped("%s -> %s", desde.c_str(), hacia.c_str());
                ImGui::PopFont();
                ImGui::Spacing();

                if (Widgets::casilla("Esperar fin", &tr.esperarFinClip))
                    marcarSucio();
                if (Widgets::campoFloat("Blend (s)", &tr.duracionBlend, 0.01f, 0.0f, 3.0f))
                    marcarSucio();
                Widgets::nota("Curva: %s", tr.controlManual ? "Manual" : "Automatica");
                if (tr.controlManual &&
                    Widgets::botonAncho("Restablecer curva")) {
                    tr.controlManual = false;
                    tr.controlOffsetX = 0.0f;
                    tr.controlOffsetY = 0.0f;
                    marcarSucio();
                }

                ImGui::Spacing();
                if (Widgets::seccion("Condiciones (todas)", true)) {
                    int borrarCond = -1;
                    for (int c = 0; c < static_cast<int>(tr.condiciones.size()); ++c) {
                        CondicionTransicionAnim& cond =
                            tr.condiciones[static_cast<std::size_t>(c)];
                        ImGui::PushID(c);
                        const char* pLabel =
                            cond.parametro.empty() ? "(parametro)" : cond.parametro.c_str();
                        ImGui::SetNextItemWidth(Ui::px(102.0f));
                        if (ImGui::BeginCombo("##CondParam", pLabel)) {
                            for (const ParametroAnimacion& p : grafo_.parametros) {
                                if (ImGui::Selectable(p.nombre.c_str(),
                                                      p.nombre == cond.parametro)) {
                                    cond.parametro = p.nombre;
                                    if (p.tipo == TipoParametroAnimacion::Bool)
                                        cond.operador = OperadorCondicionAnim::EsTrue;
                                    else if (p.tipo == TipoParametroAnimacion::Trigger)
                                        cond.operador = OperadorCondicionAnim::Disparado;
                                    else
                                        cond.operador = OperadorCondicionAnim::Mayor;
                                    marcarSucio();
                                }
                            }
                            ImGui::EndCombo();
                        }

                        const ParametroAnimacion* pDef =
                            grafo_.buscarParametro(cond.parametro);
                        ImGui::SameLine(0.0f, Ui::px(4.0f));
                        ImGui::SetNextItemWidth(Ui::px(76.0f));
                        if (ImGui::BeginCombo("##CondOp", nombreOperador(cond.operador))) {
                            auto opcionOp = [&](OperadorCondicionAnim opCond) {
                                if (ImGui::Selectable(nombreOperador(opCond),
                                                      cond.operador == opCond)) {
                                    cond.operador = opCond;
                                    marcarSucio();
                                }
                            };
                            if (!pDef || pDef->tipo == TipoParametroAnimacion::Bool) {
                                opcionOp(OperadorCondicionAnim::EsTrue);
                                opcionOp(OperadorCondicionAnim::EsFalse);
                            }
                            if (!pDef || pDef->tipo == TipoParametroAnimacion::Trigger) {
                                opcionOp(OperadorCondicionAnim::Disparado);
                            }
                            if (!pDef || pDef->tipo == TipoParametroAnimacion::Int ||
                                pDef->tipo == TipoParametroAnimacion::Float) {
                                opcionOp(OperadorCondicionAnim::Igual);
                                opcionOp(OperadorCondicionAnim::Distinto);
                                opcionOp(OperadorCondicionAnim::Mayor);
                                opcionOp(OperadorCondicionAnim::MayorIgual);
                                opcionOp(OperadorCondicionAnim::Menor);
                                opcionOp(OperadorCondicionAnim::MenorIgual);
                            }
                            ImGui::EndCombo();
                        }

                        if (pDef && pDef->tipo == TipoParametroAnimacion::Int) {
                            ImGui::SameLine(0.0f, Ui::px(4.0f));
                            ImGui::SetNextItemWidth(Ui::px(54.0f));
                            if (ImGui::DragInt("##UmbralI", &cond.umbralInt, 0.2f))
                                marcarSucio();
                        } else if (pDef && pDef->tipo == TipoParametroAnimacion::Float) {
                            ImGui::SameLine(0.0f, Ui::px(4.0f));
                            ImGui::SetNextItemWidth(Ui::px(54.0f));
                            if (ImGui::DragFloat("##UmbralF", &cond.umbralFloat, 0.05f))
                                marcarSucio();
                        }

                        ImGui::SameLine(0.0f, Ui::px(4.0f));
                        if (ImGui::Button("x##DelCond", ImVec2(ImGui::GetFrameHeight(), 0.0f)))
                            borrarCond = c;
                        ImGui::PopID();
                    }
                    if (borrarCond >= 0) {
                        tr.condiciones.erase(tr.condiciones.begin() + borrarCond);
                        marcarSucio();
                    }
                    ImGui::Spacing();
                    if (Widgets::botonAncho("+ Agregar condicion")) {
                        CondicionTransicionAnim nc;
                        if (!grafo_.parametros.empty()) {
                            nc.parametro = grafo_.parametros[0].nombre;
                            if (grafo_.parametros[0].tipo == TipoParametroAnimacion::Trigger)
                                nc.operador = OperadorCondicionAnim::Disparado;
                            else if (grafo_.parametros[0].tipo == TipoParametroAnimacion::Bool)
                                nc.operador = OperadorCondicionAnim::EsTrue;
                            else
                                nc.operador = OperadorCondicionAnim::Mayor;
                        }
                        tr.condiciones.push_back(nc);
                        marcarSucio();
                    }
                    Widgets::terminarSeccion();
                }

                ImGui::Spacing();
                if (Widgets::botonAncho("Eliminar transicion")) {
                    grafo_.transiciones.erase(it);
                    transicionSeleccionadaId_ = 0;
                    marcarSucio();
                }
            }
        } else {
            Widgets::nota(
                "Selecciona un estado o una flecha de transicion en el diagrama "
                "para editar sus propiedades.");
        }
    }
    Widgets::terminarCaja();

    dibujarVistaPrevia(ancho);
}

void EditorAnimaciones::dibujarVistaPrevia(float /*ancho*/) {
    const Widgets::Paleta pal = Widgets::paleta();
    Widgets::OpcionesCaja opPreview;
    opPreview.sinMenu = true;
    opPreview.hastaAbajo = true;

    if (Widgets::comenzarCaja("Vista previa en vivo", "##CajaPreviewAnim", opPreview).abierta) {
        const EstadoAnimacion* est = previewMaquina_.estadoActual();
        Widgets::nota("Estado activo: %s", est ? est->nombre.c_str() : "(ninguno)");

        const char* ctrl[] = {previewReproduciendo_ ? "Pausar" : "Reproducir", "Reiniciar"};
        const int acc = Widgets::filaBotones(ctrl, 2);
        if (acc == 0) previewReproduciendo_ = !previewReproduciendo_;
        if (acc == 1) sincronizarPreviewMaquina(true);

        if (est) {
            if (est->tipo != TipoEstadoAnimacion::Sprite2D) {
                Widgets::nota("Clip: %s",
                              est->rutaClip.empty() ? "(vacio)" : est->rutaClip.c_str());
            } else {
                asegurarTexturaPreview(est->rutaTextura);
                ImGui::Spacing();
                const ImVec2 avail = ImGui::GetContentRegionAvail();
                const float lado =
                    std::clamp(std::min(avail.x, avail.y - Ui::px(8.0f)),
                               Ui::px(80.0f), Ui::px(156.0f));
                const float offsetX = std::max(0.0f, (avail.x - lado) * 0.5f);
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offsetX);
                const ImVec2 p0 = ImGui::GetCursorScreenPos();
                const ImVec2 p1(p0.x + lado, p0.y + lado);
                ImDrawList* dl = ImGui::GetWindowDrawList();

                dibujarFondoAjedrez(dl, p0, p1, Ui::px(10.0f));

                if (previewTexHandle_ != Rendering::Backend::kInvalidHandle) {
                    const int cols = std::max(1, est->columnas);
                    const int filas = std::max(1, est->filas);
                    const int col = previewFrame_ % cols;
                    const int fil = previewFrame_ / cols;
                    const float u0 = static_cast<float>(col) / static_cast<float>(cols);
                    const float v0 = static_cast<float>(fil) / static_cast<float>(filas);
                    const float u1 = static_cast<float>(col + 1) / static_cast<float>(cols);
                    const float v1 = static_cast<float>(fil + 1) / static_cast<float>(filas);
                    ImTextureID texId = reinterpret_cast<ImTextureID>(
                        Rendering::Backend::activeBackend().imguiTextureId(previewTexHandle_));
                    dl->AddImage(texId, p0, p1, ImVec2(u0, v0), ImVec2(u1, v1));
                }
                dl->AddRect(p0, p1, ImGui::GetColorU32(pal.borde), Ui::px(3.0f), 0, 1.0f);
                ImGui::Dummy(ImVec2(lado, lado));
            }
        }
    }
    Widgets::terminarCaja();
}
