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
#include "StatusBarInterface.h"
#include "../Tema/TemaEditor.h"

#include "BarraProgresoTexto.h"
#include "../WindowNames.h"
#include "../../Events/EditorEventBus.h"
#include "../../Objetos/GameObject.h"
#include "../../Objetos/Componentes/Scripting/Script.h"
#include "../../Scenes/Registro/SceneRegistry.h"
#include "../../EngineTime.h"
#include "../../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../../Diagnosticos/RegistroDiagnosticos.h"
#include "../../Hilos/MotorHilos.h"

#include "../Widgets/Widgets.h"
#include "../Widgets/Busqueda.h"
#include "../Tema/Escala.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <imgui.h>
#include <imgui_internal.h>
#include <nlohmann/json.hpp>
#include "../../Localizacion/Localizacion.h"

using Localizacion::Texto;

StatusBarInterface::StatusBarInterface(bool stateGUI)
    : GeneralUserInterface(WindowNames::Status, stateGUI, ImGuiWindowFlags_None) {}

void StatusBarInterface::bindScene(SceneRegistry* scene) {
    if (scene_ != scene) {
        scene_ = scene;
        ++revisionEstadoLocal_;
    }
}

void StatusBarInterface::setEditorEventBus(EditorEventBus* bus) {
    busEditor = bus;
}

void StatusBarInterface::setEstadoCompilacion(
    bool enCurso, const std::string& actual, std::size_t hecha,
    std::size_t total,
    const std::vector<ScriptRuntime::ResultadoCarga>& resultados,
    bool /*overlayProgreso*/, bool /*overlayResultado*/) {
    // Convertir a log simple: "cargando scripts: #######42%". El formato acota
    // hecha a total, asi que un productor desincronizado no puede construir una
    // longitud negativa (length_error).
    if (enCurso && total > 0) {
        const std::string barra = BarraProgresoTexto::formatear(hecha, total);
        const int pct = BarraProgresoTexto::porcentaje(hecha, total);
        mensajeTemporal_ = "cargando scripts: " + barra + std::to_string(pct) + "%";
        temporizadorMensaje_ = 0.5f; // visible medio segundo por frame
    }
    // Guardar estado para mostrar en contentGUI. Con total 0 no hay progreso
    // valido: se apaga el indicador para que la lista no divida por cero.
    const bool nuevoCompilando = enCurso && total > 0;
    if (compilando_ != nuevoCompilando || actual_ != actual ||
        hecha_ != hecha || total_ != total ||
        resultados_.size() != resultados.size()) {
        ++revisionEstadoLocal_;
    }
    compilando_ = nuevoCompilando;
    actual_ = actual;
    hecha_ = hecha;
    total_ = total;
    resultados_ = resultados;
}

void StatusBarInterface::mostrarMensaje(const std::string& mensaje) {
    mensajeTemporal_ = mensaje;
    temporizadorMensaje_ = 4.0f;
    ++revisionEstadoLocal_;
}

namespace {

using LineasConsola::Linea;
using LineasConsola::Nivel;

std::string conFormato(const char* formato, const std::string& valor) {
    char buffer[1024];
    std::snprintf(buffer, sizeof(buffer), formato, valor.c_str());
    return buffer;
}

Linea info(std::string texto) {
    Linea l;
    l.texto = LineasConsola::unaLinea(std::move(texto));
    return l;
}

Nivel nivelDe(NivelDiagnostico nivel) {
    switch (nivel) {
    case NivelDiagnostico::Advertencia: return Nivel::Aviso;
    case NivelDiagnostico::Error:
    case NivelDiagnostico::Critico: return Nivel::Error;
    default: return Nivel::Info;
    }
}

std::string claveLinea(const Linea& l) {
    return std::to_string(static_cast<int>(l.nivel)) + '\x1f' + l.texto;
}

// clave == claveLinea(l), sin armar la cadena.
bool esClaveDe(const Linea& l, const std::string& clave) {
    const std::string nivel = std::to_string(static_cast<int>(l.nivel));
    return clave.size() == nivel.size() + 1 + l.texto.size() &&
           clave.compare(0, nivel.size(), nivel) == 0 && clave[nivel.size()] == '\x1f' &&
           clave.compare(nivel.size() + 1, std::string::npos, l.texto) == 0;
}

}  // namespace

std::vector<LineasConsola::Linea> StatusBarInterface::recogerLineas() {
    std::vector<Linea> lineas;

    // Herramientas externas: se sondean de forma asincrona en MotorHilos para
    // no bloquear el primer frame al abrir la consola de registro.
    if (!toolchainListo_) {
        bool recibido = false;
        {
            std::lock_guard<std::mutex> lock(toolchainAsync_->mtx);
            if (toolchainAsync_->listo) {
                toolchain_ = toolchainAsync_->datos;
                toolchainListo_ = true;
                toolchainEnCurso_ = false;
                recibido = true;
            }
        }
        if (!recibido && !toolchainEnCurso_) {
            toolchainEnCurso_ = true;
            auto estado = toolchainAsync_;
            if (!MotorHilos::compartido().encolar([estado]() {
                    const auto res = ScriptRuntime::estadoHerramientas();
                    std::lock_guard<std::mutex> lock(estado->mtx);
                    estado->datos = res;
                    estado->listo = true;
                })) {
                toolchain_ = ScriptRuntime::estadoHerramientas();
                toolchainListo_ = true;
                toolchainEnCurso_ = false;
            }
        }
    }
    lineas.push_back(info(conFormato(Localizacion::tr(Texto::CompiladorC),
                                     toolchain_.compiladorCpp.empty()
                                         ? Localizacion::tr(Texto::CompiladorNoDetectado)
                                         : toolchain_.compiladorCpp)));
    lineas.push_back(info(conFormato(Localizacion::tr(Texto::CacheDeArtefactos),
                                     toolchain_.cache.empty() ? "-" : toolchain_.cache)));
    if (toolchain_.soporteJava) {
        lineas.push_back(info(conFormato(Localizacion::tr(Texto::Javac),
                                         toolchain_.javac.empty()
                                             ? Localizacion::tr(Texto::JavacNoEncontrado)
                                             : toolchain_.javac)));
        lineas.push_back(info(conFormato(Localizacion::tr(Texto::Libjvm),
                                         toolchain_.libjvm.empty()
                                             ? Localizacion::tr(Texto::LibjvmNoEncontrada)
                                             : toolchain_.libjvm)));
        lineas.push_back(info(conFormato(Localizacion::tr(Texto::JVM),
                                         toolchain_.jvmArrancada
                                             ? Localizacion::tr(Texto::JvmArrancada)
                                             : Localizacion::tr(Texto::JvmPendiente))));
    } else {
        lineas.push_back(info(Localizacion::tr(Texto::ScriptsJavaBackendNoCompilado)));
    }

    // Scripts de la escena: uno por linea con su estado.
    if (scene_) {
        ListaDE<GameObject*>* objs = scene_->getGameObjects();
        Position<GameObject*>* pos = (objs && !objs->isEmpty()) ? objs->first() : nullptr;
        while (pos && pos->getElement()) {
            ListaDE<Component*>* componentes = pos->getElement()->getComponents();
            Position<Component*>* posicion =
                (componentes && !componentes->isEmpty()) ? componentes->first() : nullptr;
            while (posicion) {
                if (Script* script = dynamic_cast<Script*>(posicion->getElement())) {
                    const std::string fuente = script->rutaFuente().empty()
                                                   ? std::string(Localizacion::tr(Texto::SinFuente))
                                                   : script->rutaFuente();
                    Linea l;
                    if (compilando_ && script->rutaFuente() == actual_) {
                        l.texto = fuente + ": cargando " +
                                  std::to_string(BarraProgresoTexto::porcentaje(hecha_, total_)) + "%";
                    } else if (script->estaCargado()) {
                        l.texto = fuente + ": cargado";
                    } else if (!script->ultimoError().empty()) {
                        l.nivel = Nivel::Error;
                        l.texto = LineasConsola::unaLinea(fuente + ": " + script->ultimoError());
                        l.detalle = script->ultimoError();
                    } else {
                        l.texto = fuente + ": esperando";
                    }
                    lineas.push_back(std::move(l));
                }
                posicion = posicion != componentes->last() ? componentes->next(posicion) : nullptr;
            }
            pos = (pos != objs->last()) ? objs->next(pos) : nullptr;
        }
    }

    // Diagnosticos: con hora local, modulo y mensaje; el proyecto y la traza
    // quedan en el detalle.
    for (const EventoDiagnostico& evento : RegistroDiagnosticos::global().ultimos(500)) {
        Linea l;
        l.nivel = nivelDe(evento.nivel);
        l.hora = LineasConsola::horaLocal(evento.fechaUtc);
        l.texto = LineasConsola::unaLinea(evento.modulo.empty() ? evento.mensaje
                                                                : evento.modulo + ": " + evento.mensaje);
        if (evento.mensaje.find('\n') != std::string::npos) l.detalle = evento.mensaje;
        if (!evento.proyecto.empty()) {
            if (!l.detalle.empty()) l.detalle += '\n';
            l.detalle += conFormato(Localizacion::tr(Texto::Proyecto), evento.proyecto);
        }
        if (!evento.traza.empty()) {
            if (!l.detalle.empty()) l.detalle += '\n';
            l.detalle += evento.traza;
        }
        lineas.push_back(std::move(l));
    }

    // Mensaje temporal (progreso de compilacion o exportacion).
    if (!mensajeTemporal_.empty()) lineas.push_back(info(mensajeTemporal_));

    lineas = LineasConsola::agrupar(lineas);
    for (int& c : cantidades_) c = 0;
    for (const Linea& l : lineas) cantidades_[static_cast<int>(l.nivel)] += l.repeticiones;
    return lineas;
}

void StatusBarInterface::revisarArchivoLog() {
    // El log es del proyecto activo: si el registro cambio de archivo (se
    // entro a otro proyecto), el respaldo tambien es el de ese proyecto.
    auto& registro = RegistroDiagnosticos::global();
    if (registro.archivo() != archivoLogVisto_) {
        archivoLogVisto_ = registro.archivo();
        rutaRespaldo_ = archivoLogVisto_;
        rutaRespaldo_.replace_extension(".respaldo.jsonl");
        std::error_code ec;
        hayRespaldo_ = std::filesystem::file_size(rutaRespaldo_, ec) > 0 && !ec;
    }
}

void StatusBarInterface::limpiarRegistro() {
    // Antes de vaciar se guarda una copia, para poder recuperarla.
    auto& registro = RegistroDiagnosticos::global();
    std::ifstream entrada(registro.archivo(), std::ios::in | std::ios::binary);
    std::string contenidoActual((std::istreambuf_iterator<char>(entrada)),
                                std::istreambuf_iterator<char>());
    std::ofstream salida(rutaRespaldo_, std::ios::out | std::ios::binary | std::ios::trunc);
    if (salida) {
        salida << contenidoActual;
        salida.flush();
        hayRespaldo_ = true;
    }
    registro.limpiarTodo();
    elegida_.clear();
}

void StatusBarInterface::recuperarRegistro() {
    // El respaldo va ANTES del contenido actual, en orden cronologico.
    auto eventosRespaldo = RegistroDiagnosticos::leerArchivo(rutaRespaldo_, 10000);
    if (!eventosRespaldo.empty())
        RegistroDiagnosticos::global().insertarAntes(std::move(eventosRespaldo));
    std::ofstream salida(rutaRespaldo_, std::ios::out | std::ios::binary | std::ios::trunc);
    hayRespaldo_ = false;
}

void StatusBarInterface::dibujarBarraRegistro() {
    revisarArchivoLog();
    const bool hayEventos = !RegistroDiagnosticos::global().ultimos(1).empty();
    ImGui::BeginDisabled(!hayEventos);
    if (ImGui::Button(Localizacion::etiqueta(Texto::Limpiar, "###limpiarRegistro").c_str()))
        limpiarRegistro();
    ImGui::EndDisabled();
    if (hayRespaldo_) {
        ImGui::SameLine(0.0f, Ui::px(4.0f));
        if (ImGui::Button(Localizacion::etiqueta(Texto::Recuperar, "###recuperarRegistro").c_str()))
            recuperarRegistro();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", Localizacion::tr(Texto::HayRespaldoDeLog));
    }
    ImGui::SameLine(0.0f, Ui::px(4.0f));
    const bool hayLineas = !obtenerLineasCacheadas().empty();
    ImGui::BeginDisabled(!hayLineas);
    if (ImGui::Button("Copiar###copiarRegistro")) {
        const std::string texto = textoRegistroVisible(!elegida_.empty());
        if (!texto.empty()) ImGui::SetClipboardText(texto.c_str());
    }
    ImGui::EndDisabled();
    ImGui::SameLine(0.0f, Ui::px(12.0f));
    const int apretado = Widgets::filtrosNivel("##niveles", cantidades_, nivelesVisibles_);
    if (apretado >= 0) nivelesVisibles_[apretado] = !nivelesVisibles_[apretado];
    if (ImGui::IsItemHovered()) {
        // Ayuda segun el boton que esta bajo el mouse.
        const float x = ImGui::GetIO().MousePos.x - ImGui::GetItemRectMin().x;
        const float tercio = ImGui::GetItemRectSize().x / 3.0f;
        const int i = std::clamp(static_cast<int>(x / std::max(1.0f, tercio)), 0, 2);
        static const Texto ayudas[] = {Texto::MostrarInformacion, Texto::MostrarAvisos,
                                       Texto::MostrarErrores};
        ImGui::SetTooltip("%s", Localizacion::tr(ayudas[i]));
    }
    // Buscador pegado a la derecha.
    const float anchoBuscar = Ui::px(230.0f);
    ImGui::SameLine(0.0f, Ui::px(12.0f));
    const float sobra = ImGui::GetContentRegionAvail().x - anchoBuscar;
    if (sobra > 0.0f) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + sobra);
    Widgets::campoBuscar("##buscarRegistro", busqueda_, sizeof(busqueda_),
                         std::min(anchoBuscar, ImGui::GetContentRegionAvail().x),
                         Localizacion::tr(Texto::Buscar));
}

const std::vector<LineasConsola::Linea>& StatusBarInterface::obtenerLineasCacheadas() {
    if (!toolchainListo_ && toolchainAsync_) {
        std::lock_guard<std::mutex> lock(toolchainAsync_->mtx);
        if (toolchainAsync_->listo) {
            toolchain_ = toolchainAsync_->datos;
            toolchainListo_ = true;
            toolchainEnCurso_ = false;
            ++revisionEstadoLocal_;
        }
    }
    const std::uint64_t revDiag = RegistroDiagnosticos::global().revision();
    const std::size_t idiomaActual = Localizacion::idiomaActual();
    const auto ahora = std::chrono::steady_clock::now();
    const bool venceEscena =
        scene_ != nullptr &&
        (ahora - ultimoRefrescoEscena_ >= std::chrono::milliseconds(500));
    if (!cacheLineasValida_ || revDiag != ultimaRevisionDiag_ ||
        revisionEstadoLocal_ != ultimaRevisionLocal_ ||
        idiomaActual != ultimoIdioma_ || venceEscena) {
        lineasCache_ = recogerLineas();
        ultimaRevisionDiag_ = revDiag;
        ultimaRevisionLocal_ = revisionEstadoLocal_;
        ultimoIdioma_ = idiomaActual;
        ultimoRefrescoEscena_ = ahora;
        cacheLineasValida_ = true;
    }
    return lineasCache_;
}

std::string StatusBarInterface::textoRegistroVisible(bool soloElegida) {
    const std::vector<Linea>& lineas = obtenerLineasCacheadas();
    const bool buscando = !Busqueda::filtroVacio(busqueda_);
    std::string salida;
    for (const Linea& l : lineas) {
        if (!nivelesVisibles_[static_cast<int>(l.nivel)]) continue;
        if (buscando && !Busqueda::coincide(l.texto, busqueda_) &&
            !Busqueda::coincide(l.detalle, busqueda_))
            continue;
        if (soloElegida && claveLinea(l) != elegida_) continue;
        if (!salida.empty()) salida += "\n";
        if (!l.hora.empty()) salida += "[" + l.hora + "] ";
        salida += l.texto;
        if (!l.detalle.empty()) {
            salida += "\n" + l.detalle;
        }
    }
    return salida;
}

void StatusBarInterface::contentGUI() {
    revisarArchivoLog();
    const std::vector<Linea>& lineas = obtenerLineasCacheadas();
    const bool buscando = !Busqueda::filtroVacio(busqueda_);

    if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
        !ImGui::IsAnyItemActive() && ImGui::GetIO().KeyCtrl &&
        ImGui::IsKeyPressed(ImGuiKey_C, false)) {
        const std::string texto = textoRegistroVisible(!elegida_.empty());
        if (!texto.empty()) ImGui::SetClipboardText(texto.c_str());
    }

    ImDrawList* lista = ImGui::GetWindowDrawList();
    const Widgets::Paleta paleta = Widgets::paleta();
    const float ancho = ImGui::GetContentRegionAvail().x;
    const float alto = ImGui::GetTextLineHeight() + Ui::px(8.0f);
    const float radio = std::floor(ImGui::GetTextLineHeight() * 0.36f);
    const float xHora = Ui::px(28.0f);
    const float xTexto = xHora + ImGui::CalcTextSize("00:00:00").x + Ui::px(14.0f);
    const ImVec2 inicio = ImGui::GetCursorScreenPos();

    // Fondo de las filas en un canal y su contenido en otro, para que el
    // detalle de la elegida (texto normal de ImGui) quede sobre su fondo.
    ImDrawListSplitter capas;
    capas.Split(lista, 2);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x, 0.0f));
    // Lineas que pasan los filtros de nivel y la busqueda, en orden; la
    // elegida (si se ve) se recuerda por su posicion entre ellas.
    // La linea con su menu contextual abierto en el cuadro anterior se dibuja
    // aunque quede fuera de la ventana, para que el menu siga abierto.
    indicesVisibles_.clear();
    const std::size_t ninguna = indicesVisibles_.max_size();
    std::size_t posicionElegida = ninguna;
    std::size_t posicionMenu = ninguna;
    for (std::size_t i = 0; i < lineas.size(); ++i) {
        const Linea& l = lineas[i];
        if (!nivelesVisibles_[static_cast<int>(l.nivel)]) continue;
        if (buscando && !Busqueda::coincide(l.texto, busqueda_) &&
            !Busqueda::coincide(l.detalle, busqueda_))
            continue;
        if (!elegida_.empty() && esClaveDe(l, elegida_)) posicionElegida = indicesVisibles_.size();
        if (!claveMenuAbierto_.empty() && esClaveDe(l, claveMenuAbierto_))
            posicionMenu = indicesVisibles_.size();
        indicesVisibles_.push_back(i);
    }
    claveMenuAbierto_.clear();
    lineasDibujadas_ = 0;

    // Dibuja la linea visible numero `fila` (la paridad decide el fondo).
    auto dibujarLinea = [&](std::size_t fila) {
        const Linea& l = lineas[indicesVisibles_[fila]];
        const std::string clave = claveLinea(l);
        const bool elegida = clave == elegida_;
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::PushID(clave.c_str());
        if (ImGui::InvisibleButton("##linea", ImVec2(ancho, alto)))
            elegida_ = elegida ? std::string() : clave;
        const bool encima = ImGui::IsItemHovered();
        Widgets::comenzarEstiloMenus();
        if (ImGui::BeginPopupContextItem("##ctxLinea")) {
            claveMenuAbierto_ = clave;
            if (Widgets::opcionMenu("Copiar", ImTextureID_Invalid, "Ctrl+C")) {
                std::string bloque;
                if (!l.hora.empty()) bloque += "[" + l.hora + "] ";
                bloque += l.texto;
                if (!l.detalle.empty()) bloque += "\n" + l.detalle;
                ImGui::SetClipboardText(bloque.c_str());
            }
            if (Widgets::opcionMenu("Copiar todo el registro")) {
                const std::string todo = textoRegistroVisible(false);
                if (!todo.empty()) ImGui::SetClipboardText(todo.c_str());
            }
            ImGui::EndPopup();
        }
        Widgets::terminarEstiloMenus();
        ImGui::PopID();

        float abajo = p.y + alto;
        capas.SetCurrentChannel(lista, 1);
        Widgets::simboloNivel(lista, ImVec2(p.x + Ui::px(14.0f), p.y + alto * 0.5f),
                              static_cast<Widgets::Nivel>(l.nivel), radio);
        const float yTexto = p.y + (alto - ImGui::GetTextLineHeight()) * 0.5f;
        if (!l.hora.empty())
            lista->AddText(ImVec2(p.x + xHora, yTexto), ImGui::GetColorU32(ImGuiCol_TextDisabled),
                           l.hora.c_str());
        float derecha = p.x + ancho - Ui::px(8.0f);
        if (l.repeticiones > 1) {
            Widgets::insigniaCantidad(lista, derecha, p.y + alto * 0.5f, l.repeticiones);
            derecha -= Ui::px(36.0f);
        }
        ImGui::PushStyleColor(ImGuiCol_Text, Widgets::colorTextoNivel(static_cast<Widgets::Nivel>(l.nivel)));
        const char* fin = l.texto.c_str() + l.texto.size();
        const ImVec2 tam = ImGui::CalcTextSize(l.texto.c_str(), fin);
        ImGui::RenderTextEllipsis(lista, ImVec2(p.x + xTexto, yTexto),
                                  ImVec2(derecha, yTexto + tam.y), derecha, l.texto.c_str(), fin, &tam);
        ImGui::PopStyleColor();
        if (encima && !elegida && p.x + xTexto + tam.x > derecha)
            ImGui::SetTooltip("%s", l.texto.c_str());

        // La elegida muestra el texto completo y su detalle en un campo de solo
        // lectura seleccionable para poder resaltar y copiar cualquier fragmento.
        if (elegida) {
            std::string bloque = l.texto;
            if (!l.detalle.empty()) {
                bloque += "\n" + l.detalle;
            }
            ImGui::SetCursorScreenPos(ImVec2(p.x + xTexto, p.y + alto));
            const float anchoDetalle = (std::max)(Ui::px(80.0f), ancho - xTexto - Ui::px(10.0f));
            const ImVec4 colDetalle = ImGui::GetStyleColorVec4(ImGuiCol_Text);
            ImGui::PushID(clave.c_str());
            Widgets::textoMultilineaSeleccionable("##detalleLinea", bloque,
                                                  ImVec2(anchoDetalle, 0.0f), true, &colDetalle,
                                                  180.0f);
            ImGui::PopID();
            abajo = ImGui::GetItemRectMax().y + Ui::px(6.0f);
            ImGui::SetCursorScreenPos(ImVec2(p.x, abajo));
        }

        capas.SetCurrentChannel(lista, 0);
        ImVec4 fondo = fila % 2 ? paleta.caja : paleta.cabecera;
        if (elegida) {
            const ImVec4 a = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
            fondo = ImVec4(a.x, a.y, a.z, 0.30f);
        } else if (encima) {
            fondo = paleta.cabeceraEncima;
        }
        lista->AddRectFilled(p, ImVec2(p.x + ancho, abajo), ImGui::GetColorU32(fondo));
        ++lineasDibujadas_;
    };
    // Las lineas de un renglon miden lo mismo: solo se dibujan las que caen
    // en la ventana. La elegida (mas alta por su detalle) va aparte, siempre
    // dibujada, entre el tramo de arriba y el de abajo.
    auto dibujarTramo = [&](std::size_t desde, std::size_t hasta) {
        if (desde >= hasta) return;
        ImGuiListClipper recorte;
        recorte.Begin(static_cast<int>(hasta - desde));
        if (posicionMenu >= desde && posicionMenu < hasta)
            recorte.IncludeItemByIndex(static_cast<int>(posicionMenu - desde));
        while (recorte.Step()) {
            for (int i = recorte.DisplayStart; i < recorte.DisplayEnd; ++i)
                dibujarLinea(desde + static_cast<std::size_t>(i));
        }
    };
    const std::size_t cantidad = indicesVisibles_.size();
    if (posicionElegida < cantidad) {
        dibujarTramo(0, posicionElegida);
        dibujarLinea(posicionElegida);
        dibujarTramo(posicionElegida + 1, cantidad);
    } else {
        dibujarTramo(0, cantidad);
    }
    const float ultimo = ImGui::GetCursorScreenPos().y;
    ImGui::PopStyleVar();
    capas.Merge(lista);

    if (cantidad == 0) {
        ImGui::TextDisabled("%s", Localizacion::tr(buscando ? Texto::SinResultados : Texto::SinMensajes));
    } else {
        lista->AddRect(inicio, ImVec2(inicio.x + ancho, ultimo), ImGui::GetColorU32(paleta.borde),
                       Ui::px(4.0f));
        ImGui::SetCursorScreenPos(ImVec2(inicio.x, ultimo));
        ImGui::Dummy(ImVec2(0.0f, Ui::px(4.0f)));
    }
}

void StatusBarInterface::printGUI() {
    // Ya no tiene ventana propia: su contenido se dibuja en la pestana
    // "Registro" de la Consola. Aca solo corre el temporizador del mensaje.
    if (temporizadorMensaje_ > 0.0f) {
        temporizadorMensaje_ -= Time::getDeltaTime();
        if (temporizadorMensaje_ <= 0.0f) {
            mensajeTemporal_.clear();
            temporizadorMensaje_ = 0.0f;
            ++revisionEstadoLocal_;
        }
    }
}
