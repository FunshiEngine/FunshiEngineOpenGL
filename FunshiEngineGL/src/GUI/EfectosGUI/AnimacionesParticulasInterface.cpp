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
#include "../Tema/TemaEditor.h"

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
#include "../../Particulas/Perfil/EscritorPerfil.h"
#include "../../Particulas/Perfil/LectorPerfil.h"
#include "../WindowNames.h"
#include "../../Localizacion/Localizacion.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"

using Localizacion::Texto;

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
    const bool mostrar = ImGui::Begin(WindowNames::titulo(nameGUI).c_str(), &stateGUI, flagGUI);
    if (mostrar) contentGUI();
    ImGui::End();
}

void AnimacionesParticulasInterface::contentGUI() {
    if (ImGui::BeginTabBar("##pestanasEfectos")) {
        if (ImGui::BeginTabItem(Localizacion::etiqueta(Texto::Particulas).c_str())) {
            pestanaParticulas();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(Localizacion::etiqueta(Texto::Animaciones).c_str())) {
            pestanaAnimaciones();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    // El resultado de la ultima operacion sirve en todas las pestañas: se
    // dibuja fuera de ellas para que no desaparezca al cambiar de pestana.
    if (!mensaje_.empty()) {
        const ImVec4 col = mensajeError_ ? TemaEditor::color(TemaEditor::RolColor::Error)
                                         : TemaEditor::color(TemaEditor::RolColor::Exito);
        Widgets::textoMultilineaSeleccionable("##mensajeEfectos", mensaje_,
                                              ImVec2(-1.0f, 0.0f), true, &col, 90.0f);
    }
}

void AnimacionesParticulasInterface::pestanaParticulas() {
    dibujarDatosGenerales();
    ImGui::Separator();
    dibujarCurvaTamanos();
    ImGui::Separator();
    dibujarCurvaColores();
    ImGui::Separator();
    dibujarZonaCarga();
}

void AnimacionesParticulasInterface::pestanaAnimaciones() {
    char nombre[128];
    std::snprintf(nombre, sizeof(nombre), "%s", clip_.nombre.c_str());
    if (ImGui::InputText("Nombre del clip##anim", nombre, sizeof(nombre)))
        clip_.nombre = nombre;
    ImGui::Checkbox(Localizacion::etiqueta(Texto::Bucle, "##clipBucle").c_str(),
                    &clip_.bucle);

    ImGui::Separator();
    ImGui::Text("Keyframes (%zu, duracion %.2f s)", clip_.keyframes.size(),
                clip_.duracion());
    if (ImGui::Button("Agregar keyframe##anim")) {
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
        std::snprintf(cabecera, sizeof(cabecera), "Keyframe %zu (%.2f s)", i,
                      k.tiempo);
        if (ImGui::TreeNode(cabecera)) {
            ImGui::DragFloat("Tiempo (s)", &k.tiempo, 0.05f, 0.0f, 300.0f,
                             "%.2f");
            int easingIdx = k.easing == EasingAnimacion::Suave ? 1 : 0;
            const char* easings[] = {"Lineal", "Suave"};
            if (ImGui::Combo("Easing", &easingIdx, easings, 2)) {
                k.easing = easingIdx == 1 ? EasingAnimacion::Suave
                                          : EasingAnimacion::Lineal;
            }
            ImGui::Checkbox("Posicion", &k.tienePosicion);
            if (k.tienePosicion)
                ImGui::DragFloat3("##pos", k.posicion, 0.1f);
            ImGui::Checkbox("Rotacion (grados, eje)", &k.tieneRotacion);
            if (k.tieneRotacion)
                ImGui::DragFloat4("##rot", k.rotacion, 1.0f);
            ImGui::Checkbox("Escala", &k.tieneEscala);
            if (k.tieneEscala)
                ImGui::DragFloat3("##esc", k.escala, 0.05f);
            if (ImGui::Button(Localizacion::etiqueta(Texto::Quitar).c_str()))
                aEliminar = static_cast<int>(i);
            ImGui::TreePop();
        }
        ImGui::PopID();
    }
    if (aEliminar >= 0 &&
        static_cast<std::size_t>(aEliminar) < clip_.keyframes.size()) {
        clip_.keyframes.erase(clip_.keyframes.begin() + aEliminar);
    }

    ImGui::Separator();
    ImGui::Button("Arrastra aqui un clip .anim.json");
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload =
                ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
            const char* rutaSoltada = static_cast<const char*>(payload->Data);
            if (rutaSoltada && *rutaSoltada && esJson(rutaSoltada)) {
                ClipAnimacion cargado;
                std::string error;
                if (cargarClipDesdeJson(rutaSoltada, cargado, error)) {
                    clip_ = std::move(cargado);
                    rutaClipAbierto_ = rutaSoltada;
                    baseClipAbierto_ = quitarSufijoClip(
                        std::filesystem::path(rutaSoltada).filename().string());
                    std::snprintf(nombreArchivoClip_,
                                  sizeof(nombreArchivoClip_), "%s",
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

    ImGui::InputText("Archivo (.anim.json)##clip", nombreArchivoClip_,
                     sizeof(nombreArchivoClip_));
    if (ImGui::Button("Generar clip##anim")) generarClipAnimacion();
}

void AnimacionesParticulasInterface::dibujarDatosGenerales() {
    // Nombre del efecto: es la etiqueta que el inspector muestra cuando el
    // emisor tiene el perfil cargado.
    char nombre[128];
    std::snprintf(nombre, sizeof(nombre), "%s", perfil_.nombre.c_str());
    if (ImGui::InputText(Localizacion::etiqueta(Texto::NombreDelEfecto).c_str(), nombre, sizeof(nombre)))
        perfil_.nombre = nombre;

    // Rango de vida y de velocidad, emparejados con el mismo acotado que usa
    // el inspector del emisor: el minimo nunca supera al maximo.
    if (ImGui::DragFloat(Localizacion::etiqueta(Texto::VidaMinima).c_str(), &perfil_.vidaMinima, 0.05f, 0.05f,
                         60.0f, "%.2f s") ||
        ImGui::DragFloat(Localizacion::etiqueta(Texto::VidaMaxima).c_str(), &perfil_.vidaMaxima, 0.05f, 0.05f,
                         60.0f, "%.2f s")) {
        if (perfil_.vidaMaxima < perfil_.vidaMinima)
            perfil_.vidaMaxima = perfil_.vidaMinima;
    }
    if (ImGui::DragFloat(Localizacion::etiqueta(Texto::VelocidadMinima).c_str(), &perfil_.velocidadMinima, 0.1f,
                         0.0f, 50.0f, "%.2f") ||
        ImGui::DragFloat(Localizacion::etiqueta(Texto::VelocidadMaxima).c_str(), &perfil_.velocidadMaxima, 0.1f,
                         0.0f, 50.0f, "%.2f")) {
        if (perfil_.velocidadMaxima < perfil_.velocidadMinima)
            perfil_.velocidadMaxima = perfil_.velocidadMinima;
    }
    ImGui::DragFloat3(Localizacion::etiqueta(Texto::Aceleracion).c_str(), perfil_.aceleracion, 0.05f, -20.0f,
                      20.0f);
    ImGui::DragFloat(Localizacion::etiqueta(Texto::Rozamiento).c_str(), &perfil_.rozamiento, 0.05f, 0.0f, 5.0f,
                     "%.2f");

    // Textura del efecto: relativa a la raiz de assets (el formato del perfil
    // es el mismo en el juego exportado). Se asigna arrastrando una imagen
    // desde el explorador de contenido, igual que en el emisor.
    ImGui::PushID("TexturaEfecto");
    ImGui::Button(perfil_.textura.empty() ? Localizacion::tr(Texto::ArrastraUnaImagen)
                                          : perfil_.textura.c_str());
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload =
                ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
            const char* rutaSoltada = static_cast<const char*>(payload->Data);
            int ancho = 0, alto = 0;
            if (rutaSoltada && *rutaSoltada &&
                StbImageLoader::dimensiones(rutaSoltada, ancho, alto)) {
                perfil_.textura =
                    EditorConfig::relativizarRuta(rutaSoltada);
            } else if (rutaSoltada && *rutaSoltada) {
                std::cerr << "[Efectos] el archivo arrastrado no es una "
                             "imagen valida: "
                          << rutaSoltada << std::endl;
            }
        }
        ImGui::EndDragDropTarget();
    }
    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::Quitar).c_str())) perfil_.textura.clear();
    ImGui::PopID();
}

void AnimacionesParticulasInterface::dibujarCurvaTamanos() {
    // Curva de multiplicadores de tamano: el primero al nacer y el ultimo al
    // morir; sin puntos el perfil no cambia el tamano. La cantidad se edita
    // con InputInt y cada punto con su propio deslizador.
    int puntos = static_cast<int>(perfil_.tamanos.size());
    ImGui::Text("%s", Localizacion::tr(Texto::CurvaDeTamanoDelNacimiento));
    ImGui::SetNextItemWidth(Ui::px(120.0f));
    if (ImGui::InputInt(Localizacion::etiqueta(Texto::Puntos, "##tamanos").c_str(), &puntos)) {
        if (puntos < 0) puntos = 0;
        if (puntos > 64) puntos = 64;
        perfil_.tamanos.resize(static_cast<std::size_t>(puntos), 1.0f);
    }
    for (std::size_t i = 0; i < perfil_.tamanos.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::DragFloat("##punto", &perfil_.tamanos[i], 0.01f, 0.0f, 10.0f,
                         "punto %d: %.2f");
        ImGui::PopID();
    }
}

void AnimacionesParticulasInterface::dibujarCurvaColores() {
    // Curva de colores RGBA, con la misma convencion que la de tamanos.
    int puntos = static_cast<int>(perfil_.colores.size());
    ImGui::Text("%s", Localizacion::tr(Texto::CurvaDeColorDelNacimiento));
    ImGui::SetNextItemWidth(Ui::px(120.0f));
    if (ImGui::InputInt(Localizacion::etiqueta(Texto::Puntos, "##colores").c_str(), &puntos)) {
        if (puntos < 0) puntos = 0;
        if (puntos > 64) puntos = 64;
        perfil_.colores.resize(static_cast<std::size_t>(puntos),
                               {1.0f, 1.0f, 1.0f, 1.0f});
    }
    for (std::size_t i = 0; i < perfil_.colores.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        char etiqueta[32];
        std::snprintf(etiqueta, sizeof(etiqueta), "punto %d", static_cast<int>(i));
        ImGui::ColorEdit4(etiqueta, perfil_.colores[i].data());
        ImGui::PopID();
    }
}

void AnimacionesParticulasInterface::dibujarZonaCarga() {
    // Retocar un efecto existente: arrastrar su .json lo trae al editor.
    ImGui::Button(Localizacion::etiqueta(Texto::ArrastraAquiUnPerfilJson).c_str());
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload =
                ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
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
                std::cerr << "[Efectos] el archivo arrastrado no es un perfil "
                             "de efecto (.json): "
                          << rutaSoltada << std::endl;
            }
        }
        ImGui::EndDragDropTarget();
    }

    // Generar: escribe <raiz de assets>/Particulas/<nombre>.json con el mismo
    // formato que lee el emisor, para que aparezca en el explorador de
    // contenido y pueda arrastrarse sobre un EmisorParticulas.
    ImGui::InputText(Localizacion::etiqueta(Texto::NombreDelArchivo).c_str(), nombreArchivo_,
                     sizeof(nombreArchivo_));
    if (ImGui::Button(Localizacion::etiqueta(Texto::GenerarPerfil).c_str())) generarPerfil();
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
        (std::filesystem::path(raiz) / "Particulas" / (nombre + ".json"))
            .string();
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
    mensaje_ = "Perfil generado en " +
               EditorConfig::relativizarRuta(ruta) +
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
        ruta = (std::filesystem::path(raiz) / "Animaciones" / (nombre + ".anim.json"))
                   .string();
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
