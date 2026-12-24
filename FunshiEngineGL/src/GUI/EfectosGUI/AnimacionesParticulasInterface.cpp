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
#include "AnimacionesParticulasInterface.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <string>

#include <imgui.h>

#include "../../Assets/Imagenes/StbImageLoader.h"
#include "../../Configuracion/EditorConfig.h"
#include "../../Configuracion/ProjectPaths.h"
#include "../../Localizacion/Localizacion.h"
#include "../../Particulas/Perfil/EscritorPerfil.h"
#include "../../Particulas/Perfil/LectorPerfil.h"
#include "../Tema/Escala.h"
#include "../Tema/TemaEditor.h"
#include "../Widgets/Widgets.h"
#include "../WindowNames.h"

using Localizacion::Texto;
using Localizacion::tr;

namespace {

bool esJson(const char* ruta) {
    std::string extension = std::filesystem::path(ruta).extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return extension == ".json";
}

std::string quitarSufijoClip(std::string nombre) {
    auto minus = [](std::string s) {
        std::transform(s.begin(), s.end(), s.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    };
    const std::string low = minus(nombre);
    if (low.size() > 10 && low.compare(low.size() - 10, 10, ".anim.json") == 0) {
        return nombre.substr(0, nombre.size() - 10);
    }
    if (low.size() > 5 && low.compare(low.size() - 5, 5, ".json") == 0) {
        return nombre.substr(0, nombre.size() - 5);
    }
    return nombre;
}

}  // namespace

AnimacionesParticulasInterface::AnimacionesParticulasInterface()
    : GeneralUserInterface(WindowNames::AnimacionesParticulas, false,
                           ImGuiWindowFlags_None) {}

void AnimacionesParticulasInterface::printGUI() {
    if (!stateGUI) return;
    Widgets::comenzarEstilo();
    const bool mostrar = ImGui::Begin(WindowNames::titulo(nameGUI).c_str(), &stateGUI, flagGUI);
    if (mostrar) contentGUI();
    ImGui::End();
    Widgets::terminarEstilo();
}

void AnimacionesParticulasInterface::contentGUI() {
    Widgets::comenzarBarraPanel();
    const Widgets::Segmento vistas[] = {
        {ImTextureID_Invalid, tr(Texto::Particulas), nullptr},
        {ImTextureID_Invalid, tr(Texto::Animaciones), nullptr}};
    Widgets::grupoSegmentado("##vistaTallerEfectos", vistas, 2, &vistaActiva_);
    Widgets::terminarBarraPanel();

    ImGui::BeginChild("##cuerpoTallerEfectos", ImVec2(0.0f, 0.0f));
    if (vistaActiva_ == 0)
        pestanaParticulas();
    else
        pestanaAnimaciones();

    if (!mensaje_.empty()) {
        ImGui::Spacing();
        const ImVec4 col = mensajeError_ ? TemaEditor::color(TemaEditor::RolColor::Error)
                                         : TemaEditor::color(TemaEditor::RolColor::Exito);
        Widgets::textoMultilineaSeleccionable("##mensajeEfectos", mensaje_,
                                              ImVec2(-1.0f, 0.0f), true, &col, 90.0f);
    }
    ImGui::EndChild();
}

void AnimacionesParticulasInterface::pestanaParticulas() {
    dibujarDatosGenerales();
    dibujarCurvaTamanos();
    dibujarCurvaColores();
    dibujarZonaCarga();
}

void AnimacionesParticulasInterface::pestanaAnimaciones() {
    Widgets::OpcionesCaja op;
    op.sinMenu = true;
    op.abiertaPorDefecto = true;

    if (Widgets::comenzarCaja(tr(Texto::Animaciones), "##cajaClipDatos", op).abierta) {
        char nombre[128];
        std::snprintf(nombre, sizeof(nombre), "%s", clip_.nombre.c_str());
        if (Widgets::campoTexto("Nombre del clip", nombre, sizeof(nombre)))
            clip_.nombre = nombre;
        Widgets::casilla(tr(Texto::Bucle), &clip_.bucle);
    }
    Widgets::terminarCaja();

    char tituloKf[64];
    std::snprintf(tituloKf, sizeof(tituloKf), "Keyframes (%zu, %.2f s)",
                  clip_.keyframes.size(), clip_.duracion());
    if (Widgets::comenzarCaja(tituloKf, "##cajaKeyframes", op).abierta) {
        if (Widgets::botonAncho("Agregar keyframe")) {
            KeyframeTransform k;
            k.tiempo = clip_.keyframes.empty() ? 0.0f : clip_.duracion() + 0.5f;
            k.tienePosicion = true;
            clip_.keyframes.push_back(k);
        }

        int aEliminar = -1;
        for (std::size_t i = 0; i < clip_.keyframes.size(); ++i) {
            KeyframeTransform& k = clip_.keyframes[i];
            ImGui::PushID(static_cast<int>(i));
            char cabecera[64];
            std::snprintf(cabecera, sizeof(cabecera), "Keyframe %zu (%.2f s)###kf", i, k.tiempo);
            if (Widgets::seccion(cabecera, false)) {
                Widgets::campoFloat("Tiempo (s)", &k.tiempo, 0.05f, 0.0f, 300.0f, "%.2f");
                int easingIdx = k.easing == EasingAnimacion::Suave ? 1 : 0;
                const char* easings[] = {"Lineal", "Suave"};
                if (Widgets::campoCombo("Easing", &easingIdx, easings, 2)) {
                    k.easing = easingIdx == 1 ? EasingAnimacion::Suave
                                              : EasingAnimacion::Lineal;
                }
                Widgets::casilla("Posicion", &k.tienePosicion);
                if (k.tienePosicion) Widgets::campoVector3("XYZ", k.posicion, 0.1f);
                Widgets::casilla("Rotacion", &k.tieneRotacion);
                if (k.tieneRotacion) Widgets::campoVector("Ang/Eje", k.rotacion, 4, 1.0f);
                Widgets::casilla("Escala", &k.tieneEscala);
                if (k.tieneEscala) Widgets::campoVector3("Esc", k.escala, 0.05f);
                if (Widgets::botonAncho(tr(Texto::Quitar))) aEliminar = static_cast<int>(i);
                Widgets::terminarSeccion();
            }
            ImGui::PopID();
        }
        if (aEliminar >= 0 && static_cast<std::size_t>(aEliminar) < clip_.keyframes.size()) {
            clip_.keyframes.erase(clip_.keyframes.begin() + aEliminar);
        }
    }
    Widgets::terminarCaja();

    if (Widgets::comenzarCaja(tr(Texto::Archivo), "##cajaClipArchivo", op).abierta) {
        Widgets::CampoObjeto dropClip;
        std::string nombreActualClip =
            rutaClipAbierto_.empty()
                ? std::string()
                : std::filesystem::path(rutaClipAbierto_).filename().string();
        dropClip.nombre = nombreActualClip.c_str();
        dropClip.nombreVacio = "Arrastra un clip .anim.json";
        dropClip.detalle = rutaClipAbierto_.c_str();
        Widgets::campoObjeto("Cargar clip", dropClip);
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
                const char* rutaSoltada = static_cast<const char*>(payload->Data);
                if (rutaSoltada && *rutaSoltada && esJson(rutaSoltada)) {
                    ClipAnimacion cargado;
                    std::string error;
                    if (cargarClipDesdeJson(rutaSoltada, cargado, error)) {
                        clip_ = std::move(cargado);
                        rutaClipAbierto_ = rutaSoltada;
                        baseClipAbierto_ = quitarSufijoClip(
                            std::filesystem::path(rutaSoltada).filename().string());
                        std::snprintf(nombreArchivoClip_, sizeof(nombreArchivoClip_), "%s",
                                      baseClipAbierto_.c_str());
                        mensaje_ = "Clip cargado desde " +
                                   EditorConfig::relativizarRuta(rutaSoltada);
                        mensajeError_ = false;
                    } else {
                        mensaje_ = "No es un clip valido: " + error;
                        mensajeError_ = true;
                    }
                }
            }
            ImGui::EndDragDropTarget();
        }

        Widgets::campoTexto("Archivo (.anim.json)", nombreArchivoClip_,
                            sizeof(nombreArchivoClip_));
        if (Widgets::botonPrincipal("Generar clip", ImVec2(0.0f, 0.0f))) generarClipAnimacion();
    }
    Widgets::terminarCaja();
}

void AnimacionesParticulasInterface::dibujarDatosGenerales() {
    Widgets::OpcionesCaja op;
    op.sinMenu = true;
    op.abiertaPorDefecto = true;

    if (Widgets::comenzarCaja(tr(Texto::Particulas), "##cajaPartDatos", op).abierta) {
        char nombre[128];
        std::snprintf(nombre, sizeof(nombre), "%s", perfil_.nombre.c_str());
        if (Widgets::campoTexto(tr(Texto::NombreDelEfecto), nombre, sizeof(nombre)))
            perfil_.nombre = nombre;

        Widgets::campoRango(tr(Texto::VidaMinima), &perfil_.vidaMinima, &perfil_.vidaMaxima,
                            0.05f, 0.05f, 60.0f, "%.2f s");
        Widgets::campoRango(tr(Texto::VelocidadMinima), &perfil_.velocidadMinima,
                            &perfil_.velocidadMaxima, 0.1f, 0.0f, 50.0f, "%.2f");
        Widgets::campoVector3(tr(Texto::Aceleracion), perfil_.aceleracion, 0.05f, -20.0f, 20.0f);
        Widgets::campoFloat(tr(Texto::Rozamiento), &perfil_.rozamiento, 0.05f, 0.0f, 5.0f, "%.2f");

        ImGui::PushID("TexturaEfecto");
        Widgets::CampoObjeto campoTex;
        campoTex.nombre = perfil_.textura.c_str();
        campoTex.nombreVacio = tr(Texto::ArrastraUnaImagen);
        campoTex.detalle = perfil_.textura.c_str();
        const Widgets::AccionCampoObjeto acc = Widgets::campoObjeto(tr(Texto::Texturas), campoTex);
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
                const char* rutaSoltada = static_cast<const char*>(payload->Data);
                int ancho = 0, alto = 0;
                if (rutaSoltada && *rutaSoltada &&
                    StbImageLoader::dimensiones(rutaSoltada, ancho, alto)) {
                    perfil_.textura = EditorConfig::relativizarRuta(rutaSoltada);
                } else if (rutaSoltada && *rutaSoltada) {
                    std::cerr << "[Efectos] el archivo arrastrado no es una imagen valida: "
                              << rutaSoltada << std::endl;
                }
            }
            ImGui::EndDragDropTarget();
        }
        if (acc.elegir && !perfil_.textura.empty()) perfil_.textura.clear();
        if (!perfil_.textura.empty() && Widgets::botonAncho(tr(Texto::Quitar)))
            perfil_.textura.clear();
        ImGui::PopID();
    }
    Widgets::terminarCaja();
}

void AnimacionesParticulasInterface::dibujarCurvaTamanos() {
    Widgets::OpcionesCaja op;
    op.sinMenu = true;
    op.abiertaPorDefecto = true;

    if (Widgets::comenzarCaja(tr(Texto::CurvaDeTamanoDelNacimiento), "##cajaCurvaTam", op)
            .abierta) {
        int puntos = static_cast<int>(perfil_.tamanos.size());
        if (Widgets::campoEntero(tr(Texto::Puntos), &puntos, 0.2f, 0, 64)) {
            puntos = std::clamp(puntos, 0, 64);
            perfil_.tamanos.resize(static_cast<std::size_t>(puntos), 1.0f);
        }
        for (std::size_t i = 0; i < perfil_.tamanos.size(); ++i) {
            ImGui::PushID(static_cast<int>(i));
            char etq[32];
            std::snprintf(etq, sizeof(etq), "Punto %d", static_cast<int>(i));
            Widgets::campoFloat(etq, &perfil_.tamanos[i], 0.01f, 0.0f, 10.0f, "%.2f");
            ImGui::PopID();
        }
    }
    Widgets::terminarCaja();
}

void AnimacionesParticulasInterface::dibujarCurvaColores() {
    Widgets::OpcionesCaja op;
    op.sinMenu = true;
    op.abiertaPorDefecto = true;

    if (Widgets::comenzarCaja(tr(Texto::CurvaDeColorDelNacimiento), "##cajaCurvaCol", op)
            .abierta) {
        int puntos = static_cast<int>(perfil_.colores.size());
        if (Widgets::campoEntero(tr(Texto::Puntos), &puntos, 0.2f, 0, 64)) {
            puntos = std::clamp(puntos, 0, 64);
            perfil_.colores.resize(static_cast<std::size_t>(puntos), {1.0f, 1.0f, 1.0f, 1.0f});
        }
        for (std::size_t i = 0; i < perfil_.colores.size(); ++i) {
            ImGui::PushID(static_cast<int>(i));
            char etq[32];
            std::snprintf(etq, sizeof(etq), "Punto %d", static_cast<int>(i));
            Widgets::campoColor4(etq, perfil_.colores[i].data());
            ImGui::PopID();
        }
    }
    Widgets::terminarCaja();
}

void AnimacionesParticulasInterface::dibujarZonaCarga() {
    Widgets::OpcionesCaja op;
    op.sinMenu = true;
    op.abiertaPorDefecto = true;

    if (Widgets::comenzarCaja(tr(Texto::Archivo), "##cajaPartArchivo", op).abierta) {
        Widgets::CampoObjeto dropPerfil;
        dropPerfil.nombre = nombreArchivo_;
        dropPerfil.nombreVacio = tr(Texto::ArrastraAquiUnPerfilJson);
        Widgets::campoObjeto("Perfil", dropPerfil);
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
                const char* rutaSoltada = static_cast<const char*>(payload->Data);
                if (rutaSoltada && *rutaSoltada && esJson(rutaSoltada)) {
                    PerfilParticula cargado;
                    std::string error;
                    if (cargarPerfilDesdeJson(rutaSoltada, cargado, error)) {
                        perfil_ = cargado;
                        std::snprintf(nombreArchivo_, sizeof(nombreArchivo_), "%s",
                                      cargado.nombre.c_str());
                        mensaje_ = "Perfil cargado desde el archivo.";
                        mensajeError_ = false;
                    } else {
                        mensaje_ = "No es un perfil valido: " + error;
                        mensajeError_ = true;
                    }
                } else if (rutaSoltada && *rutaSoltada) {
                    std::cerr << "[Efectos] el archivo arrastrado no es un perfil (.json): "
                              << rutaSoltada << std::endl;
                }
            }
            ImGui::EndDragDropTarget();
        }

        Widgets::campoTexto(tr(Texto::NombreDelArchivo), nombreArchivo_, sizeof(nombreArchivo_));
        if (Widgets::botonPrincipal(tr(Texto::GenerarPerfil), ImVec2(0.0f, 0.0f)))
            generarPerfil();
    }
    Widgets::terminarCaja();
}

void AnimacionesParticulasInterface::generarPerfil() {
    const std::string nombre = nombreArchivo_;
    if (nombre.empty()) {
        mensaje_ = "Escribe el nombre del archivo del efecto.";
        mensajeError_ = true;
        return;
    }
    if (!ProjectPaths::esNombreValido(nombre)) {
        mensaje_ = "El nombre del archivo tiene caracteres no permitidos.";
        mensajeError_ = true;
        return;
    }
    const std::string raiz = EditorConfig::raizAssetsFijada();
    if (raiz.empty()) {
        mensaje_ = "Abre un proyecto para generar perfiles.";
        mensajeError_ = true;
        return;
    }
    const std::string ruta =
        (std::filesystem::path(raiz) / "Particulas" / (nombre + ".json")).string();
    if (std::filesystem::exists(ruta)) {
        mensaje_ = "Ya existe un efecto con ese nombre: elige otro.";
        mensajeError_ = true;
        return;
    }
    std::string error;
    if (!guardarPerfilAJson(ruta, perfil_, error)) {
        mensaje_ = "No se pudo generar el perfil: " + error;
        mensajeError_ = true;
        return;
    }
    mensaje_ = "Perfil generado en " + EditorConfig::relativizarRuta(ruta) +
               " (aparece en el explorador de contenido).";
    mensajeError_ = false;
}

void AnimacionesParticulasInterface::generarClipAnimacion() {
    std::string nombre = quitarSufijoClip(nombreArchivoClip_);
    while (!nombre.empty() && nombre.front() == ' ') nombre.erase(nombre.begin());
    while (!nombre.empty() && nombre.back() == ' ') nombre.pop_back();
    if (nombre.empty()) {
        mensaje_ = "Escribe el nombre del archivo del clip.";
        mensajeError_ = true;
        return;
    }
    if (!ProjectPaths::esNombreValido(nombre)) {
        mensaje_ = "El nombre del archivo tiene caracteres no permitidos.";
        mensajeError_ = true;
        return;
    }
    const std::string raiz = EditorConfig::raizAssetsFijada();
    if (raiz.empty()) {
        mensaje_ = "Abre un proyecto para generar clips de animacion.";
        mensajeError_ = true;
        return;
    }
    std::string ruta;
    if (!rutaClipAbierto_.empty() && nombre == baseClipAbierto_) {
        ruta = rutaClipAbierto_;
    } else {
        ruta = (std::filesystem::path(raiz) / "Animaciones" / (nombre + ".anim.json")).string();
    }
    std::string error;
    if (!guardarClipAJson(ruta, clip_, error)) {
        mensaje_ = "No se pudo guardar el clip: " + error;
        mensajeError_ = true;
        return;
    }
    rutaClipAbierto_ = ruta;
    baseClipAbierto_ = nombre;
    mensaje_ = "Clip guardado en " + EditorConfig::relativizarRuta(ruta) +
               " (aparece en el explorador de contenido).";
    mensajeError_ = false;
}
