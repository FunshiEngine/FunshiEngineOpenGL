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

#include "../../Configuracion/EditorConfig.h"
#include "../../Configuracion/ProjectPaths.h"
#include "../../Localizacion/Localizacion.h"
#include "../../Objetos/Componentes/Efectos/AnimadorEsqueletico.h"
#include "../../Objetos/Componentes/Efectos/AnimadorTransform.h"
#include "../../Objetos/Componentes/Juego2D/Animador2D.h"
#include "../../Objetos/Componentes/Render/SpriteRenderer.h"
#include "../../Objetos/GameObject.h"
#include "../../Scenes/Registro/SceneRegistry.h"
#include "../Tema/Escala.h"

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

float distanciaPuntoSegmento(ImVec2 p, ImVec2 a, ImVec2 b) {
    const float vx = b.x - a.x;
    const float vy = b.y - a.y;
    const float len2 = vx * vx + vy * vy;
    if (len2 < 1e-4f) {
        const float dx = p.x - a.x;
        const float dy = p.y - a.y;
        return std::sqrt(dx * dx + dy * dy);
    }
    float t = ((p.x - a.x) * vx + (p.y - a.y) * vy) / len2;
    t = std::clamp(t, 0.0f, 1.0f);
    const float px = a.x + t * vx;
    const float py = a.y + t * vy;
    return std::sqrt((p.x - px) * (p.x - px) + (p.y - py) * (p.y - py));
}

ImVec2 evaluarBezier(ImVec2 p0, ImVec2 p1, ImVec2 p2, ImVec2 p3, float t) {
    const float u = 1.0f - t;
    const float tt = t * t;
    const float uu = u * u;
    const float uuu = uu * u;
    const float ttt = tt * t;
    return ImVec2(uuu * p0.x + 3.0f * uu * t * p1.x + 3.0f * u * tt * p2.x + ttt * p3.x,
                  uuu * p0.y + 3.0f * uu * t * p1.y + 3.0f * u * tt * p2.y + ttt * p3.y);
}

void dibujarFlecha(ImDrawList* dl, ImVec2 desde, ImVec2 hacia, ImU32 color,
                   float grosor) {
    const float dx = hacia.x - desde.x;
    const float dy = hacia.y - desde.y;
    const float len = std::sqrt(dx * dx + dy * dy);
    const float curva = std::clamp(len * 0.35f, 40.0f, 140.0f);
    const ImVec2 p1(desde.x + curva, desde.y);
    const ImVec2 p2(hacia.x - curva, hacia.y);
    dl->AddBezierCubic(desde, p1, p2, hacia, color, grosor);

    // Punta de flecha en el punto medio (t = 0.55) y en la llegada.
    const ImVec2 a = evaluarBezier(desde, p1, p2, hacia, 0.50f);
    const ImVec2 b = evaluarBezier(desde, p1, p2, hacia, 0.56f);
    float tx = b.x - a.x;
    float ty = b.y - a.y;
    const float tlen = std::sqrt(tx * tx + ty * ty);
    if (tlen > 1e-4f) {
        tx /= tlen;
        ty /= tlen;
        const float sz = 7.5f + grosor;
        const ImVec2 nx(-ty, tx);
        const ImVec2 pA(b.x - tx * sz + nx.x * (sz * 0.55f),
                        b.y - ty * sz + nx.y * (sz * 0.55f));
        const ImVec2 pB(b.x - tx * sz - nx.x * (sz * 0.55f),
                        b.y - ty * sz - nx.y * (sz * 0.55f));
        dl->AddTriangleFilled(b, pA, pB, color);
    }
}

bool tieneAlgunAnimador(GameObject* obj) {
    if (!obj) return false;
    return obj->getComponent<Animador2D>() != nullptr ||
           obj->getComponent<AnimadorTransform>() != nullptr ||
           obj->getComponent<AnimadorEsqueletico>() != nullptr;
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
    stbi_set_flip_vertically_on_load(0);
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

void EditorAnimaciones::nuevoGrafo(TipoEstadoAnimacion tipoInicial) {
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
    archivosTextura_.clear();
    archivosClip_.clear();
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
    std::sort(archivosTextura_.begin(), archivosTextura_.end());
    std::sort(archivosClip_.begin(), archivosClip_.end());
}

void EditorAnimaciones::actualizarPreview(float dt) {
    if (!previewReproduciendo_ || dt <= 0.0f) return;
    if (grafo_.estados.empty()) return;

    if (previewMaquina_.estadoActual() == nullptr) {
        previewMaquina_.reiniciarConGrafo(&grafo_);
    }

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
    if (!archivosEscaneados_) refrescarArchivosProyecto();

    actualizarPreview(ImGui::GetIO().DeltaTime);

    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(ancho, alto), ImGuiCond_Always);
    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoDocking;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Ui::px(8), Ui::px(8)));
    if (ImGui::Begin("##EspacioAnimaciones", nullptr, flags)) {
        // Atajo Ctrl+S para guardar el grafo.
        const ImGuiIO& io = ImGui::GetIO();
        if (io.KeyCtrl && !io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_S)) {
            guardarActual();
        }

        dibujarBarraSuperior();
        ImGui::Separator();

        const float anchoIzq = Ui::px(270.0f);
        const float anchoDer = Ui::px(320.0f);
        const float altoRestante = ImGui::GetContentRegionAvail().y;

        ImGui::BeginChild("##AnimPanelIzq", ImVec2(anchoIzq, altoRestante), true);
        dibujarPanelIzquierdo(anchoIzq);
        ImGui::EndChild();

        ImGui::SameLine();

        const float anchoCentro =
            std::max(Ui::px(240.0f), ImGui::GetContentRegionAvail().x - anchoDer - Ui::px(8.0f));
        ImGui::BeginChild("##AnimCanvasCentro", ImVec2(anchoCentro, altoRestante),
                          true, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        dibujarCanvasCentral();
        ImGui::EndChild();

        ImGui::SameLine();

        ImGui::BeginChild("##AnimInspectorDer", ImVec2(0, altoRestante), true);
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
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

void EditorAnimaciones::dibujarBarraSuperior() {
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Grafo:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(Ui::px(180.0f));
    if (ImGui::InputText("##NombreGrafo", nombreArchivo_, sizeof(nombreArchivo_))) {
        grafo_.nombre = quitarSufijoGrafo(nombreArchivo_);
        marcarSucio();
    }
    if (sucio_) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.25f, 1.0f), "*");
    }

    ImGui::SameLine();
    if (ImGui::Button("Nuevo")) nuevoGrafo();
    ImGui::SameLine();
    if (ImGui::Button("Guardar (Ctrl+S)")) guardarActual();
    ImGui::SameLine();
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
        ImGui::SameLine();
        const ImVec4 col = mensajeEsError_
                               ? ImVec4(1.0f, 0.42f, 0.42f, 1.0f)
                               : ImVec4(0.45f, 0.90f, 0.55f, 1.0f);
        ImGui::TextColored(col, "  %s", mensajeEstado_.c_str());
    }
}

void EditorAnimaciones::dibujarPanelIzquierdo(float /*ancho*/) {
    // 1) Objeto de escena vinculado
    ImGui::TextDisabled("OBJETO DE ESCENA");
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
                        abrirParaObjeto(o);
                    }
                }
                pos = (pos == objs->last()) ? nullptr : objs->next(pos);
            }
        }
        ImGui::EndCombo();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // 2) Archivos .animgraph.json del proyecto
    ImGui::TextDisabled("DIAGRAMAS DEL PROYECTO");
    ImGui::SameLine();
    if (ImGui::SmallButton("Refrescar")) refrescarArchivosProyecto();

    ImGui::BeginChild("##ListaGrafos", ImVec2(0, Ui::px(110.0f)), true);
    if (archivosGrafo_.empty()) {
        ImGui::TextDisabled("Sin .animgraph.json en src/");
    } else {
        for (const std::string& ruta : archivosGrafo_) {
            const std::string nombre = fs::path(ruta).filename().string();
            const bool sel = (ruta == rutaAbierta_);
            if (ImGui::Selectable(nombre.c_str(), sel)) {
                abrirArchivo(ruta);
            }
        }
    }
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // 3) Parametros y pruebas en vivo
    ImGui::TextDisabled("PARAMETROS (PRUEBA EN VIVO)");
    ImGui::SetNextItemWidth(Ui::px(120.0f));
    ImGui::InputText("##NuevoParamNombre", nuevoParamNombre_,
                     sizeof(nuevoParamNombre_));
    ImGui::SameLine();
    const char* tipos[] = {"Bool", "Int", "Float", "Trigger"};
    ImGui::SetNextItemWidth(Ui::px(80.0f));
    ImGui::Combo("##NuevoParamTipo", &nuevoParamTipo_, tipos, 4);
    ImGui::SameLine();
    if (ImGui::Button("+##AddParam")) {
        std::string nom = nuevoParamNombre_;
        if (!nom.empty() && !grafo_.buscarParametro(nom)) {
            ParametroAnimacion p;
            p.nombre = nom;
            p.tipo = static_cast<TipoParametroAnimacion>(nuevoParamTipo_);
            grafo_.parametros.push_back(p);
            marcarSucio();
        }
    }

    ImGui::BeginChild("##ListaParams", ImVec2(0, 0), true);
    int eliminarIdx = -1;
    for (int i = 0; i < static_cast<int>(grafo_.parametros.size()); ++i) {
        ParametroAnimacion& p = grafo_.parametros[static_cast<std::size_t>(i)];
        ImGui::PushID(i);
        ImGui::Text("%s", p.nombre.c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("[%s]", nombreTipoParam(p.tipo));
        ImGui::SameLine();
        if (ImGui::SmallButton("X")) eliminarIdx = i;

        // Control en vivo sobre previewMaquina_ (y actualiza valor por defecto).
        if (p.tipo == TipoParametroAnimacion::Bool) {
            bool v = previewMaquina_.getBool(p.nombre, p.valorBool);
            if (ImGui::Checkbox("Activo", &v)) {
                previewMaquina_.setBool(p.nombre, v);
                p.valorBool = v;
                marcarSucio();
            }
        } else if (p.tipo == TipoParametroAnimacion::Int) {
            int v = previewMaquina_.getInt(p.nombre, p.valorInt);
            ImGui::SetNextItemWidth(-1.0f);
            if (ImGui::DragInt("##IntVal", &v, 0.2f)) {
                previewMaquina_.setInt(p.nombre, v);
                p.valorInt = v;
                marcarSucio();
            }
        } else if (p.tipo == TipoParametroAnimacion::Float) {
            float v = previewMaquina_.getFloat(p.nombre, p.valorFloat);
            ImGui::SetNextItemWidth(-1.0f);
            if (ImGui::DragFloat("##FloatVal", &v, 0.05f)) {
                previewMaquina_.setFloat(p.nombre, v);
                p.valorFloat = v;
                marcarSucio();
            }
        } else {
            if (ImGui::Button("Disparar Trigger", ImVec2(-1.0f, 0.0f))) {
                previewMaquina_.dispararTrigger(p.nombre);
            }
        }
        ImGui::Separator();
        ImGui::PopID();
    }
    if (eliminarIdx >= 0) {
        grafo_.parametros.erase(grafo_.parametros.begin() + eliminarIdx);
        marcarSucio();
    }
    ImGui::EndChild();
}

void EditorAnimaciones::dibujarCanvasCentral() {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    const ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    const ImVec2 canvasMax(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y);

    // Fondo y grilla
    dl->AddRectFilled(canvasPos, canvasMax, IM_COL32(22, 24, 30, 255));
    const float pasoGrid = 32.0f * zoom_;
    if (pasoGrid >= 8.0f) {
        const float offX = std::fmod(panX_, pasoGrid);
        const float offY = std::fmod(panY_, pasoGrid);
        for (float gx = offX; gx < canvasSize.x; gx += pasoGrid) {
            dl->AddLine(ImVec2(canvasPos.x + gx, canvasPos.y),
                        ImVec2(canvasPos.x + gx, canvasMax.y),
                        IM_COL32(38, 42, 52, 255));
        }
        for (float gy = offY; gy < canvasSize.y; gy += pasoGrid) {
            dl->AddLine(ImVec2(canvasPos.x, canvasPos.y + gy),
                        ImVec2(canvasMax.x, canvasPos.y + gy),
                        IM_COL32(38, 42, 52, 255));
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

    // 1) Dibujar transiciones
    for (const TransicionAnimacion& tr : grafo_.transiciones) {
        ImVec2 aMin, aMax, bMin, bMax;
        if (!rectNodo(tr.desdeId, aMin, aMax) || !rectNodo(tr.haciaId, bMin, bMax))
            continue;
        const ImVec2 pIni(aMax.x, (aMin.y + aMax.y) * 0.5f);
        const ImVec2 pFin(bMin.x, (bMin.y + bMax.y) * 0.5f);
        const bool sel = (tr.id == transicionSeleccionadaId_);
        const ImU32 col = sel ? IM_COL32(255, 198, 72, 255)
                              : (tr.desdeId == kIdCualquierEstado
                                     ? IM_COL32(175, 130, 255, 220)
                                     : IM_COL32(165, 185, 215, 210));
        dibujarFlecha(dl, pIni, pFin, col, sel ? 3.2f : 2.0f);
    }

    // Linea temporal al arrastrar nueva transicion
    if (creandoTransicion_) {
        ImVec2 aMin, aMax;
        if (rectNodo(transicionDesdeId_, aMin, aMax)) {
            const ImVec2 pIni(aMax.x, (aMin.y + aMax.y) * 0.5f);
            dibujarFlecha(dl, pIni, io.MousePos, IM_COL32(110, 220, 255, 240), 2.5f);
        }
    }

    // 2) Dibujar nodo "Cualquier Estado" (Any State)
    {
        ImVec2 nMin, nMax;
        rectNodo(kIdCualquierEstado, nMin, nMax);
        dl->AddRectFilled(nMin, nMax, IM_COL32(62, 42, 92, 245), 8.0f);
        dl->AddRect(nMin, nMax, IM_COL32(168, 120, 245, 255), 8.0f, 0, 2.0f);
        dl->AddText(ImVec2(nMin.x + 12.0f * zoom_, nMin.y + 14.0f * zoom_),
                    IM_COL32(240, 232, 255, 255), "Cualquier Estado");
        // Puerto de salida derecho
        const ImVec2 puerto(nMax.x, (nMin.y + nMax.y) * 0.5f);
        dl->AddCircleFilled(puerto, 6.0f * zoom_, IM_COL32(190, 150, 255, 255));
    }

    // 3) Dibujar nodos de estado
    const int idActivoPreview = previewMaquina_.estadoActualId();
    for (const EstadoAnimacion& est : grafo_.estados) {
        ImVec2 nMin, nMax;
        rectNodo(est.id, nMin, nMax);
        const bool sel = (est.id == estadoSeleccionadoId_);
        const bool activo = (est.id == idActivoPreview);

        const ImU32 fondo = IM_COL32(38, 43, 54, 248);
        const ImU32 header =
            activo ? IM_COL32(215, 145, 32, 255)
                   : (est.esInicial ? IM_COL32(42, 148, 92, 255)
                                    : IM_COL32(55, 92, 145, 255));
        const ImU32 borde = sel ? IM_COL32(255, 215, 95, 255)
                                : IM_COL32(95, 108, 130, 220);

        dl->AddRectFilled(nMin, nMax, fondo, 8.0f);
        dl->AddRectFilled(nMin, ImVec2(nMax.x, nMin.y + 24.0f * zoom_), header,
                          8.0f, ImDrawFlags_RoundCornersTop);
        dl->AddRect(nMin, nMax, borde, 8.0f, 0, sel ? 2.6f : 1.5f);

        std::string titulo = est.nombre;
        if (est.esInicial) titulo += " [Inicio]";
        dl->AddText(ImVec2(nMin.x + 8.0f * zoom_, nMin.y + 5.0f * zoom_),
                    IM_COL32(255, 255, 255, 255), titulo.c_str());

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
        dl->AddText(ImVec2(nMin.x + 8.0f * zoom_, nMin.y + 34.0f * zoom_),
                    IM_COL32(205, 212, 225, 255), detalle);

        // Puertos de entrada (izq) y salida (der)
        const ImVec2 pIn(nMin.x, (nMin.y + nMax.y) * 0.5f);
        const ImVec2 pOut(nMax.x, (nMin.y + nMax.y) * 0.5f);
        dl->AddCircleFilled(pIn, 5.0f * zoom_, IM_COL32(140, 160, 190, 230));
        dl->AddCircleFilled(pOut, 6.0f * zoom_, IM_COL32(105, 205, 255, 255));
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

    auto hitPuertoSalida = [&](ImVec2 p) -> int {
        const float r = std::max(10.0f, 11.0f * zoom_);
        for (const EstadoAnimacion& est : grafo_.estados) {
            ImVec2 mn, mx;
            rectNodo(est.id, mn, mx);
            const ImVec2 puerto(mx.x, (mn.y + mx.y) * 0.5f);
            const float dx = p.x - puerto.x;
            const float dy = p.y - puerto.y;
            if (dx * dx + dy * dy <= r * r) return est.id;
        }
        ImVec2 mn, mx;
        rectNodo(kIdCualquierEstado, mn, mx);
        const ImVec2 puerto(mx.x, (mn.y + mx.y) * 0.5f);
        const float dx = p.x - puerto.x;
        const float dy = p.y - puerto.y;
        if (dx * dx + dy * dy <= r * r) return kIdCualquierEstado;
        return 0;
    };

    if (canvasHover && !io.KeyAlt && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        const int puertoId = hitPuertoSalida(io.MousePos);
        if (puertoId != 0) {
            creandoTransicion_ = true;
            transicionDesdeId_ = puertoId;
        } else {
            const int nodoId = hitNodo(io.MousePos);
            if (nodoId != 0) {
                arrastrandoNodo_ = true;
                nodoArrastradoId_ = nodoId;
                if (nodoId != kIdCualquierEstado) {
                    estadoSeleccionadoId_ = nodoId;
                    transicionSeleccionadaId_ = 0;
                    // Doble click fuerza el estado en la vista previa
                    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                        previewMaquina_.forzarEstadoPorId(nodoId);
                    }
                }
            } else {
                // Probar hit sobre transiciones
                int trHit = 0;
                for (const TransicionAnimacion& tr : grafo_.transiciones) {
                    ImVec2 aMin, aMax, bMin, bMax;
                    if (!rectNodo(tr.desdeId, aMin, aMax) ||
                        !rectNodo(tr.haciaId, bMin, bMax))
                        continue;
                    const ImVec2 pIni(aMax.x, (aMin.y + aMax.y) * 0.5f);
                    const ImVec2 pFin(bMin.x, (bMin.y + bMax.y) * 0.5f);
                    const float len = std::hypot(pFin.x - pIni.x, pFin.y - pIni.y);
                    const float curva = std::clamp(len * 0.35f, 40.0f, 140.0f);
                    const ImVec2 c1(pIni.x + curva, pIni.y);
                    const ImVec2 c2(pFin.x - curva, pFin.y);
                    ImVec2 prev = pIni;
                    bool tocada = false;
                    for (int s = 1; s <= 12; ++s) {
                        const ImVec2 cur = evaluarBezier(pIni, c1, c2, pFin,
                                                         static_cast<float>(s) / 12.0f);
                        if (distanciaPuntoSegmento(io.MousePos, prev, cur) < 9.0f) {
                            tocada = true;
                            break;
                        }
                        prev = cur;
                    }
                    if (tocada) {
                        trHit = tr.id;
                        break;
                    }
                }
                transicionSeleccionadaId_ = trHit;
                if (trHit != 0) estadoSeleccionadoId_ = 0;
            }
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

    if (creandoTransicion_ && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
        const int destino = hitNodo(io.MousePos);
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
        transicionDesdeId_ = 0;
    }

    // Menu contextual con clic derecho
    if (canvasHover && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        const ImVec2 m = pantallaAMundo(io.MousePos);
        menuContextoPosX_ = m.x;
        menuContextoPosY_ = m.y;
        menuContextoNodoId_ = hitNodo(io.MousePos);
        ImGui::OpenPopup("##MenuCanvasAnim");
    }

    if (ImGui::BeginPopup("##MenuCanvasAnim")) {
        if (menuContextoNodoId_ > 0) {
            if (ImGui::MenuItem("Marcar como estado inicial")) {
                for (EstadoAnimacion& e : grafo_.estados)
                    e.esInicial = (e.id == menuContextoNodoId_);
                marcarSucio();
            }
            if (ImGui::MenuItem("Crear transicion desde aqui")) {
                creandoTransicion_ = true;
                transicionDesdeId_ = menuContextoNodoId_;
            }
            if (ImGui::MenuItem("Duplicar estado")) {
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
            if (grafo_.estados.size() > 1 && ImGui::MenuItem("Eliminar estado")) {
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
        } else {
            if (ImGui::MenuItem("Nuevo estado aqui")) {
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
            if (ImGui::MenuItem("Centrar vista")) {
                panX_ = 80.0f;
                panY_ = 60.0f;
                zoom_ = 1.0f;
            }
        }
        ImGui::EndPopup();
    }

    // Ayuda discreta en la esquina inferior del lienzo
    dl->AddText(ImVec2(canvasPos.x + 10.0f, canvasMax.y - 22.0f),
                IM_COL32(150, 160, 180, 210),
                "Arrastra desde el punto azul derecho para conectar estados  |  Rueda: zoom  |  Click medio: mover  |  Click derecho: menu");

    dl->PopClipRect();
}

void EditorAnimaciones::dibujarInspectorDerecho(float ancho) {
    ImGui::TextDisabled("INSPECTOR");
    ImGui::Separator();

    const float altoPreview = Ui::px(220.0f);
    const float altoPropiedades =
        std::max(Ui::px(140.0f), ImGui::GetContentRegionAvail().y - altoPreview);

    ImGui::BeginChild("##AnimProps", ImVec2(0, altoPropiedades), false);
    if (EstadoAnimacion* est = grafo_.buscarEstado(estadoSeleccionadoId_)) {
        char bufNombre[128];
        std::snprintf(bufNombre, sizeof(bufNombre), "%s", est->nombre.c_str());
        if (ImGui::InputText("Nombre", bufNombre, sizeof(bufNombre))) {
            est->nombre = bufNombre;
            marcarSucio();
        }

        bool esIni = est->esInicial;
        if (ImGui::Checkbox("Estado inicial", &esIni)) {
            for (EstadoAnimacion& otro : grafo_.estados)
                otro.esInicial = (otro.id == est->id) ? esIni : false;
            marcarSucio();
        }

        int tipoIdx = static_cast<int>(est->tipo);
        const char* tipos[] = {"Sprite 2D", "Transform (.anim.json)", "Esqueletico 3D"};
        if (ImGui::Combo("Tipo", &tipoIdx, tipos, 3)) {
            est->tipo = static_cast<TipoEstadoAnimacion>(tipoIdx);
            marcarSucio();
        }

        ImGui::Separator();
        if (est->tipo == TipoEstadoAnimacion::Sprite2D) {
            const char* texLabel = est->rutaTextura.empty()
                                       ? "(usar textura del SpriteRenderer)"
                                       : est->rutaTextura.c_str();
            if (ImGui::BeginCombo("Textura", texLabel)) {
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
            if (ImGui::Button(Localizacion::tr(Localizacion::Texto::ExplorarSprites),
                              ImVec2(-1.0f, 0.0f))) {
                exploradorSprites_.abrir(EditorConfig::raizAssetsFijada(),
                                         est->rutaTextura, est->columnas,
                                         est->filas);
            }

            if (ImGui::DragInt("Columnas", &est->columnas, 0.1f, 1, 256)) {
                est->columnas = std::max(1, est->columnas);
                marcarSucio();
            }
            if (ImGui::DragInt("Filas", &est->filas, 0.1f, 1, 256)) {
                est->filas = std::max(1, est->filas);
                marcarSucio();
            }
            if (ImGui::DragInt("Primer frame", &est->primerFrame, 0.1f, 0,
                               std::max(0, est->columnas * est->filas - 1))) {
                marcarSucio();
            }
            if (ImGui::DragInt("Ultimo frame (-1=fin)", &est->ultimoFrame, 0.1f,
                               -1, std::max(0, est->columnas * est->filas - 1))) {
                marcarSucio();
            }
            if (ImGui::DragFloat("FPS", &est->fps, 0.25f, 0.5f, 120.0f, "%.1f")) {
                marcarSucio();
            }
        } else if (est->tipo == TipoEstadoAnimacion::Transform) {
            const char* clipLabel =
                est->rutaClip.empty() ? "(seleccionar .anim.json)" : est->rutaClip.c_str();
            if (ImGui::BeginCombo("Clip", clipLabel)) {
                for (const std::string& cl : archivosClip_) {
                    if (ImGui::Selectable(cl.c_str(), cl == est->rutaClip)) {
                        est->rutaClip = cl;
                        marcarSucio();
                    }
                }
                ImGui::EndCombo();
            }
            if (ImGui::DragFloat("Velocidad", &est->velocidad, 0.05f, 0.0f, 10.0f))
                marcarSucio();
        } else {
            char bufClip[128];
            std::snprintf(bufClip, sizeof(bufClip), "%s", est->rutaClip.c_str());
            if (ImGui::InputText("Clip esqueletico", bufClip, sizeof(bufClip))) {
                est->rutaClip = bufClip;
                marcarSucio();
            }
            if (ImGui::DragFloat("Velocidad", &est->velocidad, 0.05f, 0.0f, 10.0f))
                marcarSucio();
            if (ImGui::DragFloat("Blend (s)", &est->duracionBlend, 0.02f, 0.0f, 3.0f))
                marcarSucio();
        }

        if (ImGui::Checkbox("Bucle", &est->bucle)) marcarSucio();

        ImGui::Spacing();
        if (ImGui::Button("Probar este estado", ImVec2(-1.0f, 0.0f))) {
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
            ImGui::Text("Transicion: %s -> %s", desde.c_str(), hacia.c_str());
            if (ImGui::Checkbox("Esperar fin del clip", &tr.esperarFinClip))
                marcarSucio();
            if (ImGui::DragFloat("Duracion blend (s)", &tr.duracionBlend, 0.01f,
                                 0.0f, 3.0f))
                marcarSucio();

            ImGui::Separator();
            ImGui::TextDisabled("CONDICIONES (todas deben cumplirse)");
            int borrarCond = -1;
            for (int c = 0; c < static_cast<int>(tr.condiciones.size()); ++c) {
                CondicionTransicionAnim& cond =
                    tr.condiciones[static_cast<std::size_t>(c)];
                ImGui::PushID(c);
                const char* pLabel =
                    cond.parametro.empty() ? "(parametro)" : cond.parametro.c_str();
                ImGui::SetNextItemWidth(Ui::px(110.0f));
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
                ImGui::SameLine();
                ImGui::SetNextItemWidth(Ui::px(82.0f));
                if (ImGui::BeginCombo("##CondOp", nombreOperador(cond.operador))) {
                    auto opcionOp = [&](OperadorCondicionAnim op) {
                        if (ImGui::Selectable(nombreOperador(op),
                                              cond.operador == op)) {
                            cond.operador = op;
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
                    ImGui::SameLine();
                    ImGui::SetNextItemWidth(Ui::px(58.0f));
                    if (ImGui::DragInt("##UmbralI", &cond.umbralInt, 0.2f))
                        marcarSucio();
                } else if (pDef && pDef->tipo == TipoParametroAnimacion::Float) {
                    ImGui::SameLine();
                    ImGui::SetNextItemWidth(Ui::px(58.0f));
                    if (ImGui::DragFloat("##UmbralF", &cond.umbralFloat, 0.05f))
                        marcarSucio();
                }

                ImGui::SameLine();
                if (ImGui::SmallButton("X")) borrarCond = c;
                ImGui::PopID();
            }
            if (borrarCond >= 0) {
                tr.condiciones.erase(tr.condiciones.begin() + borrarCond);
                marcarSucio();
            }
            if (ImGui::Button("+ Agregar condicion")) {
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

            ImGui::Spacing();
            if (ImGui::Button("Eliminar transicion", ImVec2(-1.0f, 0.0f))) {
                grafo_.transiciones.erase(it);
                transicionSeleccionadaId_ = 0;
                marcarSucio();
            }
        }
    } else {
        ImGui::TextWrapped(
            "Selecciona un estado o una flecha de transicion en el diagrama "
            "para editar sus propiedades.");
    }
    ImGui::EndChild();

    ImGui::Separator();
    dibujarVistaPrevia(ancho);
}

void EditorAnimaciones::dibujarVistaPrevia(float /*ancho*/) {
    ImGui::TextDisabled("VISTA PREVIA EN VIVO");
    const EstadoAnimacion* est = previewMaquina_.estadoActual();
    ImGui::Text("Estado activo: %s", est ? est->nombre.c_str() : "(ninguno)");
    if (ImGui::SmallButton(previewReproduciendo_ ? "Pausar" : "Reproducir"))
        previewReproduciendo_ = !previewReproduciendo_;
    ImGui::SameLine();
    if (ImGui::SmallButton("Reiniciar")) sincronizarPreviewMaquina(true);

    if (!est) return;
    if (est->tipo != TipoEstadoAnimacion::Sprite2D) {
        ImGui::TextDisabled("Clip: %s",
                            est->rutaClip.empty() ? "(vacio)" : est->rutaClip.c_str());
        return;
    }

    asegurarTexturaPreview(est->rutaTextura);
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float lado = std::clamp(std::min(avail.x, avail.y - 4.0f), 64.0f, 150.0f);
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    const ImVec2 p1(p0.x + lado, p0.y + lado);
    ImDrawList* dl = ImGui::GetWindowDrawList();

    // Fondo ajedrezado
    const float celda = 10.0f;
    for (float y = 0.0f; y < lado; y += celda) {
        for (float x = 0.0f; x < lado; x += celda) {
            const bool par = (static_cast<int>(x / celda) + static_cast<int>(y / celda)) % 2 == 0;
            dl->AddRectFilled(ImVec2(p0.x + x, p0.y + y),
                              ImVec2(std::min(p0.x + x + celda, p1.x),
                                     std::min(p0.y + y + celda, p1.y)),
                              par ? IM_COL32(55, 58, 66, 255) : IM_COL32(40, 42, 48, 255));
        }
    }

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
    dl->AddRect(p0, p1, IM_COL32(110, 120, 140, 220));
    ImGui::Dummy(ImVec2(lado, lado));
}
