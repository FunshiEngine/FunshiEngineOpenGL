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
#include "SettingsTerreno.h"

#include <cstdio>
#include <filesystem>
#include <memory>
#include <random>
#include <typeinfo>

#include <funshi_assets/TerrenoAsset.h>
#include <imgui.h>

#include "../../../Assets/Tipos/TiposArchivo.h"
#include "../../../Comandos/GestorComandos.h"
#include "../../../Comandos/Terreno/CapasTerrenoComando.h"
#include "../../../Comandos/Terreno/ResolucionTerrenoComando.h"
#include "../../../Configuracion/EditorConfig.h"
#include "../../../Herramientas/TypeUtils.h"
#include "../../../Localizacion/Localizacion.h"
#include "../../../Objetos/Componentes/Terreno/Terreno.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Scenes/Editor/EditorController.h"

using Localizacion::Texto;
namespace fs = std::filesystem;

namespace {

struct OpcionPreset {
    const char* id;  // nombre del preset en FunshiEngineAssets
    Texto texto;
};
constexpr OpcionPreset kPresets[] = {
    {"montanas", Texto::TerrenoTipoMontanas}, {"colinas", Texto::TerrenoTipoColinas},
    {"islas", Texto::TerrenoTipoIslas},       {"desierto", Texto::TerrenoTipoDesierto},
    {"meseta", Texto::TerrenoTipoMeseta},     {"volcan", Texto::TerrenoTipoVolcan},
    {"plano", Texto::TerrenoTipoPlano},
};
constexpr int kCantidadPresets = static_cast<int>(sizeof(kPresets) / sizeof(kPresets[0]));
constexpr int kResoluciones[] = {33, 65, 129, 257, 513, 1025, 2049, 4097};
constexpr int kCantidadResoluciones =
    static_cast<int>(sizeof(kResoluciones) / sizeof(kResoluciones[0]));

// Campo de texto para una ruta. Devuelve true al confirmar con Enter o al
// soltar encima un archivo del explorador que cumple el filtro.
template <typename Filtro>
bool campoRuta(const char* etiqueta, std::string& ruta, Filtro aceptar) {
    char buffer[1024];
    const std::string visible = ruta.empty() ? ruta : EditorConfig::relativizarRuta(ruta);
    std::snprintf(buffer, sizeof(buffer), "%s", visible.c_str());
    bool cambio = false;
    if (ImGui::InputText(etiqueta, buffer, sizeof(buffer),
                         ImGuiInputTextFlags_EnterReturnsTrue)) {
        ruta = buffer[0] ? EditorConfig::absolutizarRuta(buffer) : std::string();
        cambio = true;
    }
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
            const std::string soltada(static_cast<const char*>(payload->Data));
            if (aceptar(soltada)) {
                ruta = EditorConfig::absolutizarRuta(soltada);
                cambio = true;
            }
        }
        ImGui::EndDragDropTarget();
    }
    return cambio;
}

bool esFtern(const std::string& ruta) { return fs::path(ruta).extension() == ".ftern"; }

bool esImagen(const std::string& ruta) {
    return TiposArchivo::clasificar(ruta) == TipoArchivo::Imagen;
}

// Nombre de archivo a partir del nombre del objeto: sin separadores ni
// caracteres que el sistema de archivos rechace.
std::string nombreArchivo(const char* nombreObjeto) {
    std::string nombre = (nombreObjeto && nombreObjeto[0]) ? nombreObjeto : "Terreno";
    for (char& c : nombre)
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' ||
            c == '<' || c == '>' || c == '|')
            c = '_';
    return nombre;
}

}  // namespace

SettingsTerreno::SettingsTerreno(GameObject* objeto, EditorController* editor)
    : SettingsComponent(demangle(typeid(Terreno).name())), gameObject_(objeto), editor_(editor) {}

Component* SettingsTerreno::getComponent() { return objetivo<Terreno>(gameObject_); }

void SettingsTerreno::showDataComponent() {
    Terreno* terreno = objetivo<Terreno>(gameObject_);
    if (!terreno) return;
    dibujarDatos(*terreno);
    if (terreno->tieneDatos()) dibujarPinceles(*terreno);
    dibujarGenerar(*terreno);
    if (terreno->tieneDatos()) {
        dibujarMedidas(*terreno);
        dibujarCapas(*terreno);
    }
    if (!mensaje_.empty()) {
        if (mensajeError_) ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), "%s", mensaje_.c_str());
        else ImGui::TextWrapped("%s", mensaje_.c_str());
    }
}

void SettingsTerreno::dibujarDatos(Terreno& terreno) {
    ImGui::SeparatorText(Localizacion::tr(Texto::TerrenoDatos));
    if (terreno.tieneDatos()) {
        ImGui::Text(Localizacion::tr(Texto::TerrenoVertices), terreno.resolucion(),
                    terreno.resolucion());
        dibujarVertices(terreno);
    } else {
        ImGui::TextWrapped("%s", Localizacion::tr(Texto::TerrenoSinDatos));
    }
    if (!terreno.getUltimoError().empty())
        ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), "%s", terreno.getUltimoError().c_str());

    std::string ruta = terreno.getRutaDatos();
    if (campoRuta(Localizacion::etiqueta(Texto::TerrenoArchivo, "##ftern").c_str(), ruta, esFtern)) {
        terreno.cargarDatos(ruta);
        datosReemplazados();
    }
    if (!terreno.getRutaDatos().empty()) {
        if (ImGui::Button(Localizacion::etiqueta(Texto::TerrenoCargar).c_str())) {
            terreno.cargarDatos(terreno.getRutaDatos());
            datosReemplazados();
        }
    }
    if (terreno.tieneCambiosSinGuardar()) {
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "%s",
                           Localizacion::tr(Texto::TerrenoCambiosSinGuardar));
        if (ImGui::Button(Localizacion::etiqueta(Texto::TerrenoGuardar).c_str()))
            terreno.guardarDatos();
    }
}

void SettingsTerreno::dibujarVertices(Terreno& terreno) {
    const int actual = terreno.resolucion();
    if (actual != verticesVistos_) {
        verticesVistos_ = actual;
        verticesElegidos_ = actual;
    }
    char texto[16];
    std::snprintf(texto, sizeof(texto), "%d", verticesElegidos_);
    if (ImGui::BeginCombo(Localizacion::etiqueta(Texto::TerrenoCambiarVertices).c_str(), texto)) {
        for (int i = 0; i < kCantidadResoluciones; ++i) {
            std::snprintf(texto, sizeof(texto), "%d", kResoluciones[i]);
            if (ImGui::Selectable(texto, kResoluciones[i] == verticesElegidos_))
                verticesElegidos_ = kResoluciones[i];
        }
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", Localizacion::tr(Texto::TerrenoVerticesAyuda));
    if (verticesElegidos_ == actual) return;
    if (verticesElegidos_ < actual)
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "%s",
                           Localizacion::tr(Texto::TerrenoVerticesMenos));
    if (verticesElegidos_ >= kResoluciones[kCantidadResoluciones - 1])
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "%s",
                           Localizacion::tr(Texto::TerrenoVerticesMemoria));
    if (!ImGui::Button(Localizacion::etiqueta(Texto::TerrenoAplicarVertices).c_str())) return;

    // Remuestrear es destructivo al bajar: el deshacer guarda los datos enteros.
    auto antes = terreno.copiaDatos();
    if (!terreno.cambiarResolucion(verticesElegidos_)) {
        mensaje_ = terreno.getUltimoError();
        mensajeError_ = true;
        return;
    }
    mensaje_.clear();
    datosReemplazados();
    GestorComandos* comandos = editor_ ? editor_->getGestorComandos() : nullptr;
    if (comandos && gameObject_)
        comandos->ejecutar(std::make_unique<ResolucionTerrenoComando>(
            editor_->getScene(), gameObject_->getId(), std::move(antes), terreno.copiaDatos(),
            "Vertices del terreno: " + std::to_string(verticesElegidos_)));
}

void SettingsTerreno::dibujarGenerar(Terreno& terreno) {
    if (!ImGui::CollapsingHeader(Localizacion::etiqueta(Texto::TerrenoGenerar).c_str(),
                                 terreno.tieneDatos() ? 0 : ImGuiTreeNodeFlags_DefaultOpen))
        return;
    if (ImGui::BeginCombo(Localizacion::etiqueta(Texto::TerrenoTipo).c_str(),
                          Localizacion::tr(kPresets[preset_].texto))) {
        for (int i = 0; i < kCantidadPresets; ++i)
            if (ImGui::Selectable(Localizacion::tr(kPresets[i].texto), i == preset_)) preset_ = i;
        ImGui::EndCombo();
    }
    char resolucion[16];
    std::snprintf(resolucion, sizeof(resolucion), "%d", kResoluciones[indiceResolucion_]);
    if (ImGui::BeginCombo(Localizacion::etiqueta(Texto::TerrenoResolucion).c_str(), resolucion)) {
        for (int i = 0; i < kCantidadResoluciones; ++i) {
            std::snprintf(resolucion, sizeof(resolucion), "%d", kResoluciones[i]);
            if (ImGui::Selectable(resolucion, i == indiceResolucion_)) indiceResolucion_ = i;
        }
        ImGui::EndCombo();
    }
    ImGui::DragFloat3(Localizacion::etiqueta(Texto::TerrenoTamano, "##generar").c_str(), tamano_,
                      1.0f, 1.0f, 100000.0f, "%.1f");
    ImGui::InputInt(Localizacion::etiqueta(Texto::TerrenoSemilla).c_str(), &semilla_);
    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::TerrenoSemillaAleatoria).c_str()))
        semilla_ = static_cast<int>(std::random_device{}() & 0x7FFFFFFF);

    const bool generar = ImGui::Button(Localizacion::etiqueta(Texto::TerrenoGenerarBoton).c_str());
    ImGui::SameLine();
    const bool plano = ImGui::Button(Localizacion::etiqueta(Texto::TerrenoCrearPlano).c_str());
    ImGui::SliderFloat(Localizacion::etiqueta(Texto::TerrenoNivelPlano).c_str(), &nivelPlano_,
                       0.0f, 100.0f, "%.0f %%");
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", Localizacion::tr(Texto::TerrenoNivelPlanoAyuda));
    if (terreno.tieneDatos())
        ImGui::TextDisabled("%s", Localizacion::tr(Texto::TerrenoReemplazaDatos));
    if (!generar && !plano) return;

    const std::string destino = rutaDestino(terreno);
    if (destino.empty()) {
        mensaje_ = Localizacion::tr(Texto::TerrenoSinProyecto);
        mensajeError_ = true;
        return;
    }
    const int res = kResoluciones[indiceResolucion_];
    bool ok = false;
    if (generar) {
        funshi::assets::ParametrosGeneracionTerreno p;
        funshi::assets::cargarPresetTerreno(kPresets[preset_].id, p);
        p.resolucion = res;
        p.resolucionSplat = 0;
        for (int i = 0; i < 3; ++i) p.tamanoMundo[i] = tamano_[i];
        p.semilla = static_cast<unsigned int>(semilla_);
        ok = terreno.generar(p, destino);
    } else {
        ok = terreno.crearPlano(res, tamano_[0], tamano_[1], tamano_[2],
                                nivelPlano_ / 100.0f, destino);
    }
    mensajeError_ = !ok;
    mensaje_ = ok ? EditorConfig::relativizarRuta(destino) : terreno.getUltimoError();
    if (ok) datosReemplazados();
}

void SettingsTerreno::dibujarMedidas(Terreno& terreno) {
    if (!editandoMedidas_) {
        medidas_[0] = terreno.ancho();
        medidas_[1] = terreno.alto();
        medidas_[2] = terreno.largo();
    }
    ImGui::DragFloat3(Localizacion::etiqueta(Texto::TerrenoTamano, "##medidas").c_str(), medidas_,
                      0.5f, 0.01f, 100000.0f, "%.2f");
    if (ImGui::IsItemActivated()) editandoMedidas_ = true;
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        terreno.setTamano(medidas_[0], medidas_[1], medidas_[2]);
        datosReemplazados();
    }
    if (ImGui::IsItemDeactivated()) editandoMedidas_ = false;

    float distancia = terreno.getDistanciaDetalle();
    if (ImGui::DragFloat(Localizacion::etiqueta(Texto::TerrenoDistanciaDetalle).c_str(),
                         &distancia, 1.0f, 0.0f, 100000.0f, "%.0f"))
        terreno.setDistanciaDetalle(distancia);

    float contraste = terreno.getContrasteMezcla();
    if (ImGui::DragFloat("Contraste mezcla##contraste_mezcla", &contraste, 0.1f, 0.0f, 8.0f,
                         "%.2f"))
        terreno.setContrasteMezcla(contraste);
}

void SettingsTerreno::dibujarCapas(Terreno& terreno) {
    const std::string titulo = std::string(Localizacion::tr(Texto::TerrenoCapas)) + " (" +
                               std::to_string(terreno.cantidadCapas()) + ")###capas";
    if (!ImGui::CollapsingHeader(titulo.c_str())) return;
    int quitar = -1;
    for (int i = 0; i < terreno.cantidadCapas(); ++i) {
        const CapaTerreno& capa = terreno.capa(i);
        ImGui::PushID(i);
        // Cabecera de la capa: su color y su nombre, desplegable.
        ImGui::ColorButton("##muestra", ImVec4(capa.color[0], capa.color[1], capa.color[2], 1.0f),
                           ImGuiColorEditFlags_NoTooltip);
        ImGui::SameLine();
        const bool abierta = ImGui::TreeNodeEx("##capa", ImGuiTreeNodeFlags_SpanAvailWidth, "%s",
                                               capa.nombre.c_str());
        if (abierta) {
            char nombre[128];
            std::snprintf(nombre, sizeof(nombre), "%s", capa.nombre.c_str());
            if (ImGui::InputText(Localizacion::etiqueta(Texto::TerrenoCapaNombre).c_str(), nombre,
                                 sizeof(nombre)))
                terreno.setCapaNombre(i, nombre);
            float color[3] = {capa.color[0], capa.color[1], capa.color[2]};
            if (ImGui::ColorEdit3(Localizacion::etiqueta(Texto::TerrenoCapaColor).c_str(), color))
                terreno.setCapaColor(i, color[0], color[1], color[2]);
            std::string textura = capa.rutaTextura;
            if (campoRuta(Localizacion::etiqueta(Texto::TerrenoCapaTextura).c_str(), textura,
                          esImagen))
                terreno.setCapaTextura(i, textura);
            if (!capa.rutaTextura.empty()) {
                ImGui::SameLine();
                if (ImGui::Button(Localizacion::etiqueta(Texto::Quitar).c_str()))
                    terreno.setCapaTextura(i, "");
            }
            float tamano = capa.tamanoTextura;
            if (ImGui::DragFloat(Localizacion::etiqueta(Texto::TerrenoCapaTamano).c_str(), &tamano,
                                 0.1f, 0.01f, 10000.0f, "%.2f"))
                terreno.setCapaTamanoTextura(i, tamano);
            std::string normal = capa.rutaNormal;
            if (campoRuta("Mapa normal##normal_capa", normal, esImagen))
                terreno.setCapaNormal(i, normal);
            if (!capa.rutaNormal.empty()) {
                ImGui::SameLine();
                if (ImGui::Button("Quitar##quitar_normal_capa"))
                    terreno.setCapaNormal(i, "");
                float fuerzaN = capa.fuerzaNormal;
                if (ImGui::DragFloat("Fuerza normal##fuerza_normal", &fuerzaN, 0.05f, 0.0f, 2.0f,
                                     "%.2f"))
                    terreno.setCapaFuerzaNormal(i, fuerzaN);
            }
            bool antiTiling = capa.antiTiling;
            if (ImGui::Checkbox("Anti-repeticion##anti_tiling", &antiTiling))
                terreno.setCapaAntiTiling(i, antiTiling);
            ImGui::BeginDisabled(terreno.cantidadCapas() <= 1);
            if (ImGui::Button(Localizacion::etiqueta(Texto::TerrenoQuitarCapa).c_str())) quitar = i;
            ImGui::EndDisabled();
            ImGui::TreePop();
        }
        ImGui::PopID();
    }

    const bool lleno = terreno.cantidadCapas() >= Terreno::kCapasMax;
    ImGui::BeginDisabled(lleno);
    const bool agregar = ImGui::Button(Localizacion::etiqueta(Texto::TerrenoAgregarCapa).c_str());
    ImGui::EndDisabled();

    // Agregar o quitar es un comando: Ctrl+Z lo deshace con la pintura que
    // movio (la pintura solo se guarda si cambian los canales del splatmap).
    if (!agregar && quitar < 0) return;
    const int canales = terreno.datos() ? terreno.datos()->canalesSplat : 0;
    const int despuesCantidad = terreno.cantidadCapas() + (agregar ? 1 : -1);
    const bool muevePintura =
        terreno.tieneDatos() && (quitar >= 0 || Terreno::canalesPara(despuesCantidad) != canales);
    EstadoCapasTerreno antes = terreno.estadoCapas(muevePintura);
    std::string descripcion;
    if (agregar) {
        const int indice = terreno.agregarCapa(terreno.capaNueva());
        descripcion = "Agregar capa " + terreno.capa(indice).nombre;
    } else {
        descripcion = "Quitar capa " + terreno.capa(quitar).nombre;
        terreno.quitarCapa(quitar);
        // El pincel apuntaba quizas a la capa quitada o a una que se corrio.
        if (editor_) {
            int& capaPincel = editor_->getHerramientaTerreno().opciones().capa;
            if (capaPincel >= quitar) capaPincel = std::max(capaPincel - 1, 0);
        }
    }
    GestorComandos* comandos = editor_ ? editor_->getGestorComandos() : nullptr;
    if (comandos && gameObject_)
        comandos->ejecutar(std::make_unique<CapasTerrenoComando>(
            editor_->getScene(), gameObject_->getId(), std::move(antes),
            terreno.estadoCapas(muevePintura), std::move(descripcion)));
}

std::string SettingsTerreno::rutaDestino(const Terreno& terreno) const {
    if (!terreno.getRutaDatos().empty()) return terreno.getRutaDatos();
    const std::string& raiz = EditorConfig::raizAssetsFijada();
    if (raiz.empty()) return std::string();
    const std::string base = nombreArchivo(gameObject_ ? gameObject_->inputName : nullptr);
    const fs::path carpeta = fs::path(raiz) / "Terrenos";
    // Otro terreno puede tener ya ese nombre: no se le pisa el archivo.
    fs::path ruta = carpeta / (base + ".ftern");
    std::error_code ec;
    for (int n = 2; fs::exists(ruta, ec); ++n)
        ruta = carpeta / (base + "_" + std::to_string(n) + ".ftern");
    return ruta.string();
}

void SettingsTerreno::datosReemplazados() {
    if (editor_ && gameObject_) editor_->refreshRigidBody(gameObject_);
}
