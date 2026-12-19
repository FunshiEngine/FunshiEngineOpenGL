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

#include "../../Tema/TemaEditor.h"
#include "../../Widgets/Widgets.h"
#include "../SelectorArchivoProyecto.h"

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

// Texto con el color de un rol (error o aviso), seleccionable y copiable.
void textoRol(TemaEditor::RolColor rol, const char* texto) {
    const ImVec4 col = TemaEditor::color(rol);
    Widgets::textoMultilineaSeleccionable("##textoRolTerreno", texto ? std::string(texto) : std::string(),
                                          ImVec2(-1.0f, 0.0f), true, &col, 100.0f);
}

// Fila con un desplegable de resoluciones (33, 65, ... 4097).
bool comboResolucion(const char* etiqueta, int& indice) {
    static char textos[kCantidadResoluciones][16];
    static const char* opciones[kCantidadResoluciones];
    for (int i = 0; i < kCantidadResoluciones; ++i) {
        std::snprintf(textos[i], sizeof(textos[i]), "%d", kResoluciones[i]);
        opciones[i] = textos[i];
    }
    return Widgets::campoCombo(etiqueta, &indice, opciones, kCantidadResoluciones);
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
        if (mensajeError_) textoRol(TemaEditor::RolColor::Error, mensaje_.c_str());
        else Widgets::nota("%s", mensaje_.c_str());
    }
}

void SettingsTerreno::dibujarDatos(Terreno& terreno) {
    using Localizacion::tr;
    // Archivo .ftern: de la lista del proyecto o arrastrado del explorador.
    CampoArchivo campo;
    campo.etiqueta = tr(Texto::TerrenoArchivo);
    campo.vacio = tr(Texto::NingunTerreno);
    campo.conNinguno = false;
    std::string ruta;
    if (campoArchivo(&contexto_, campo, terreno.getRutaDatos(), esFtern, ruta)) {
        terreno.cargarDatos(ruta);
        datosReemplazados();
    }
    if (terreno.tieneDatos()) {
        dibujarVertices(terreno);
        Widgets::nota(tr(Texto::TerrenoVertices), terreno.resolucion(), terreno.resolucion());
    } else {
        Widgets::nota("%s", tr(Texto::TerrenoSinDatos));
    }
    if (!terreno.getUltimoError().empty())
        textoRol(TemaEditor::RolColor::Error, terreno.getUltimoError().c_str());

    if (terreno.tieneCambiosSinGuardar()) {
        textoRol(TemaEditor::RolColor::Aviso, tr(Texto::TerrenoCambiosSinGuardar));
        const char* botones[] = {tr(Texto::TerrenoGuardar), tr(Texto::TerrenoCargar)};
        const int apretado = Widgets::filaBotones(botones, 2);
        if (apretado == 0) terreno.guardarDatos();
        if (apretado == 1) {
            terreno.cargarDatos(terreno.getRutaDatos());
            datosReemplazados();
        }
    } else if (!terreno.getRutaDatos().empty() && Widgets::botonAncho(tr(Texto::TerrenoCargar))) {
        terreno.cargarDatos(terreno.getRutaDatos());
        datosReemplazados();
    }
}

void SettingsTerreno::dibujarVertices(Terreno& terreno) {
    using Localizacion::tr;
    const int actual = terreno.resolucion();
    if (actual != verticesVistos_) {
        verticesVistos_ = actual;
        verticesElegidos_ = actual;
    }
    int indice = 0;
    for (int i = 0; i < kCantidadResoluciones; ++i)
        if (kResoluciones[i] == verticesElegidos_) indice = i;
    if (comboResolucion(tr(Texto::TerrenoCambiarVertices), indice)) verticesElegidos_ = kResoluciones[indice];
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tr(Texto::TerrenoVerticesAyuda));
    if (verticesElegidos_ == actual) return;
    if (verticesElegidos_ < actual) textoRol(TemaEditor::RolColor::Aviso, tr(Texto::TerrenoVerticesMenos));
    if (verticesElegidos_ >= kResoluciones[kCantidadResoluciones - 1])
        textoRol(TemaEditor::RolColor::Aviso, tr(Texto::TerrenoVerticesMemoria));
    if (!Widgets::botonAncho(tr(Texto::TerrenoAplicarVertices))) return;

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
    using Localizacion::tr;
    if (!Widgets::seccion(tr(Texto::TerrenoGenerar), !terreno.tieneDatos())) return;
    const char* presets[kCantidadPresets];
    for (int i = 0; i < kCantidadPresets; ++i) presets[i] = tr(kPresets[i].texto);
    Widgets::campoCombo(tr(Texto::TerrenoTipo), &preset_, presets, kCantidadPresets);
    comboResolucion(tr(Texto::TerrenoResolucion), indiceResolucion_);
    ImGui::PushID("generar");
    Widgets::campoVector3(tr(Texto::TerrenoTamano), tamano_, 1.0f, 1.0f, 100000.0f, "%.1f");
    ImGui::PopID();

    // Semilla: el numero y un boton para sortear otra en la misma fila.
    Widgets::etiqueta(tr(Texto::TerrenoSemilla));
    const char* textoAleatoria = tr(Texto::TerrenoSemillaAleatoria);
    const float boton = ImGui::CalcTextSize(textoAleatoria).x + ImGui::GetStyle().FramePadding.x * 2.0f;
    ImGui::SetNextItemWidth(std::max(1.0f, Widgets::anchoValor() - boton - ImGui::GetStyle().ItemSpacing.x));
    ImGui::DragInt("##semilla", &semilla_, 1.0f);
    ImGui::SameLine();
    if (ImGui::Button(textoAleatoria)) semilla_ = static_cast<int>(std::random_device{}() & 0x7FFFFFFF);

    Widgets::campoFloat(tr(Texto::TerrenoNivelPlano), &nivelPlano_, 0.5f, 0.0f, 100.0f, "%.0f %%");
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tr(Texto::TerrenoNivelPlanoAyuda));
    if (terreno.tieneDatos()) Widgets::nota("%s", tr(Texto::TerrenoReemplazaDatos));
    const char* botones[] = {tr(Texto::TerrenoGenerarBoton), tr(Texto::TerrenoCrearPlano)};
    const int apretado = Widgets::filaBotones(botones, 2);
    Widgets::terminarSeccion();
    const bool generar = apretado == 0;
    const bool plano = apretado == 1;
    if (!generar && !plano) return;

    const std::string destino = rutaDestino(terreno);
    if (destino.empty()) {
        mensaje_ = tr(Texto::TerrenoSinProyecto);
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
    using Localizacion::tr;
    // Las medidas se copian del terreno salvo mientras se arrastran; se
    // aplican al soltar (remallar en cada cuadro seria muy lento).
    if (editandoMedidas_ && !ImGui::IsAnyItemActive()) editandoMedidas_ = false;
    if (!editandoMedidas_) {
        medidas_[0] = terreno.ancho();
        medidas_[1] = terreno.alto();
        medidas_[2] = terreno.largo();
    }
    ImGui::PushID("medidas");
    const Widgets::Edicion edicion =
        Widgets::campoVector3(tr(Texto::TerrenoTamano), medidas_, 0.5f, 0.01f, 100000.0f, "%.2f");
    ImGui::PopID();
    if (edicion.empezo) editandoMedidas_ = true;
    if (edicion.termino) {
        terreno.setTamano(medidas_[0], medidas_[1], medidas_[2]);
        datosReemplazados();
    }

    float distancia = terreno.getDistanciaDetalle();
    if (Widgets::campoFloat(tr(Texto::TerrenoDistanciaDetalle), &distancia, 1.0f, 0.0f, 100000.0f, "%.0f"))
        terreno.setDistanciaDetalle(distancia);

    float contraste = terreno.getContrasteMezcla();
    if (Widgets::campoFloat("Contraste mezcla", &contraste, 0.1f, 0.0f, 8.0f))
        terreno.setContrasteMezcla(contraste);
}

void SettingsTerreno::dibujarCapas(Terreno& terreno) {
    using Localizacion::tr;
    const std::string titulo = std::string(tr(Texto::TerrenoCapas)) + " (" +
                               std::to_string(terreno.cantidadCapas()) + ")###capas";
    if (!Widgets::seccion(titulo.c_str())) return;
    int quitar = -1;
    for (int i = 0; i < terreno.cantidadCapas(); ++i) {
        const CapaTerreno& capa = terreno.capa(i);
        ImGui::PushID(i);
        // Cabecera de la capa: su color y su nombre, desplegable.
        const float lado = ImGui::GetFrameHeight();
        ImGui::ColorButton("##muestra", ImVec4(capa.color[0], capa.color[1], capa.color[2], 1.0f),
                           ImGuiColorEditFlags_NoTooltip, ImVec2(lado, lado));
        ImGui::SameLine();
        if (Widgets::seccion((capa.nombre + "###capa").c_str())) {
            char nombre[128];
            std::snprintf(nombre, sizeof(nombre), "%s", capa.nombre.c_str());
            if (Widgets::campoTexto(tr(Texto::TerrenoCapaNombre), nombre, sizeof(nombre)))
                terreno.setCapaNombre(i, nombre);
            float color[3] = {capa.color[0], capa.color[1], capa.color[2]};
            if (Widgets::campoColor(tr(Texto::TerrenoCapaColor), color))
                terreno.setCapaColor(i, color[0], color[1], color[2]);

            CampoArchivo campoTextura;
            campoTextura.etiqueta = tr(Texto::TerrenoCapaTextura);
            campoTextura.vacio = tr(Texto::NingunaImagen);
            std::string nueva;
            if (campoArchivo(&contexto_, campoTextura, capa.rutaTextura, esImagen, nueva))
                terreno.setCapaTextura(i, nueva);
            float tamano = capa.tamanoTextura;
            if (Widgets::campoFloat(tr(Texto::TerrenoCapaTamano), &tamano, 0.1f, 0.01f, 10000.0f))
                terreno.setCapaTamanoTextura(i, tamano);

            CampoArchivo campoNormal;
            campoNormal.etiqueta = "Mapa normal";
            campoNormal.vacio = tr(Texto::NingunaImagen);
            if (campoArchivo(&contexto_, campoNormal, capa.rutaNormal, esImagen, nueva))
                terreno.setCapaNormal(i, nueva);
            if (!capa.rutaNormal.empty()) {
                float fuerzaN = capa.fuerzaNormal;
                if (Widgets::campoFloat("Fuerza normal", &fuerzaN, 0.05f, 0.0f, 2.0f))
                    terreno.setCapaFuerzaNormal(i, fuerzaN);
            }
            bool antiTiling = capa.antiTiling;
            if (Widgets::casilla("Anti-repetición", &antiTiling)) terreno.setCapaAntiTiling(i, antiTiling);
            ImGui::BeginDisabled(terreno.cantidadCapas() <= 1);
            if (Widgets::botonAncho(tr(Texto::TerrenoQuitarCapa))) quitar = i;
            ImGui::EndDisabled();
            Widgets::terminarSeccion();
        }
        ImGui::PopID();
    }

    const bool lleno = terreno.cantidadCapas() >= Terreno::kCapasMax;
    ImGui::BeginDisabled(lleno);
    const bool agregar = Widgets::botonAncho(tr(Texto::TerrenoAgregarCapa));
    ImGui::EndDisabled();
    Widgets::terminarSeccion();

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
