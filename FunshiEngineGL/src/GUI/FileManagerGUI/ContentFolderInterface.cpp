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
#include "ContentFolderInterfaceDetalle.h"
#include "../../Localizacion/Localizacion.h"
#include "../EditorTexto/DocumentoTexto.h"
#include "../../Configuracion/AppsPorExtension.h"
#include "../../Events/EditorEventBus.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"
#include "../Widgets/Busqueda.h"
#include "../../Assets/Tipos/TiposArchivo.h"

#include <algorithm>
#include <cctype>

using Localizacion::Texto;

namespace {

// Tipo que se muestra en gris debajo del nombre de cada tarjeta.
std::string tipoLegible(const FileManager::EntradaDirectorio& entrada) {
    if (entrada.esCarpeta) return Localizacion::tr(Texto::TipoCarpeta);
    std::string ext = entrada.extension;
    for (char& c : ext) c = (char)std::tolower((unsigned char)c);
    if (ext == ".mtl") return Localizacion::tr(Texto::TipoMaterial);
    switch (TiposArchivo::clasificar(entrada.ruta)) {
    case TipoArchivo::Prefab: return Localizacion::tr(Texto::TipoPrefab);
    case TipoArchivo::Modelo3D: return Localizacion::tr(Texto::TipoModelo3D);
    case TipoArchivo::Imagen: return Localizacion::tr(Texto::Imagen);
    case TipoArchivo::Audio: return Localizacion::tr(Texto::Audio);
    case TipoArchivo::Tileset: return Localizacion::tr(Texto::TipoTileset);
    case TipoArchivo::PerfilParticulas: return Localizacion::tr(Texto::TipoParticulas);
    case TipoArchivo::ClipAnimacion: return Localizacion::tr(Texto::TipoAnimacion);
    case TipoArchivo::InterfazHtml: return Localizacion::tr(Texto::TipoInterfazHtml);
    case TipoArchivo::ScriptCpp: return std::string(Localizacion::tr(Texto::Script)) + " C++";
    case TipoArchivo::ScriptJava: return std::string(Localizacion::tr(Texto::Script)) + " Java";
    case TipoArchivo::ScriptRust: return std::string(Localizacion::tr(Texto::Script)) + " Rust";
    case TipoArchivo::ScriptKotlin: return std::string(Localizacion::tr(Texto::Script)) + " Kotlin";
    case TipoArchivo::Proyecto: return Localizacion::tr(Texto::TipoProyecto);
    case TipoArchivo::Desconocido: break;
    }
    // Sin tipo conocido: la extension en mayusculas (TXT, MTL, ...).
    if (ext.size() > 1) {
        std::string mayus = ext.substr(1);
        for (char& c : mayus) c = (char)std::toupper((unsigned char)c);
        return mayus;
    }
    return Localizacion::tr(Texto::Archivo);
}

}  // namespace

ContentFolderInterface::ContentFolderInterface(bool stateGUI, FileManager* fileManager)
    : GeneralUserInterface(WindowNames::ShowFolder, stateGUI, ImGuiWindowFlags_None),
      fileManager(fileManager) {}

void ContentFolderInterface::setIconosGUI(IconosGUI* iconosG) { iconosGUI = iconosG; }

void ContentFolderInterface::setEditorEventBus(EditorEventBus* bus) noexcept {
    eventoArchivos_ = bus;
}

void ContentFolderInterface::setStatusBar(StatusBarInterface* barra) noexcept {
    statusBar_ = barra;
}

void ContentFolderInterface::setConsultaArchivoAbierto(
    std::function<int(const std::string&)> consulta) {
    consultaArchivoAbierto_ = std::move(consulta);
}

void ContentFolderInterface::importarRutas(
    const std::vector<std::string>& rutas, const std::string& destino) {
    if (rutas.empty()) return;

    const ImportarArchivos::Resultado resultado =
        ImportarArchivos::pegar(fileManager, destino, rutas);

    if (resultado.copiados > 0) {
        // Invalidacion explicita del cache del grid: el mtime del directorio
        // puede no haberse actualizado todavia y el archivo nuevo no
        // apareceria hasta el siguiente cambio (mismo criterio que el resto
        // de operaciones del panel).
        invalidarCache();
    }
    // Las carpetas aparecen en el arbol de navegacion, asi que hay que
    // rescanearlo. Los archivos no: por ellos el contador no se toca, para no
    // colapsar el arbol de carpetas por un pegado.
    if (resultado.carpetasCopiadas > 0) {
        fileManager->getSelection()->contadorCambios++;
    }

    if (statusBar_ == nullptr) return;

    if (!resultado.errores.empty()) {
        std::string mensaje =
            resultado.copiados > 0
                ? Localizacion::formato(Texto::ImportadosConError, resultado.copiados,
                                        resultado.errores.front().c_str())
                : Localizacion::formato(Texto::NoSePudoImportar, resultado.errores.front().c_str());
        if (resultado.errores.size() > 1) {
            mensaje += Localizacion::formato(Texto::YMas,
                                             static_cast<int>(resultado.errores.size() - 1));
        }
        statusBar_->mostrarMensaje(mensaje);
        return;
    }

    statusBar_->mostrarMensaje(Localizacion::formato(Texto::ImportadosN, resultado.copiados));
}

void ContentFolderInterface::atenderPegadoDelSistema(
    const std::string& destino) {
    // Con un campo de texto activo (por ejemplo el nombre de un elemento
    // nuevo), el Ctrl+V es del texto, no del portapapeles de archivos.
    if (ImGui::IsAnyItemActive()) return;
    if (!ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)) return;
    if (!ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_V)) return;

    IServicioPortapapeles* portapapeles = fileManager->getPortapapeles();
    if (portapapeles == nullptr) {
        if (statusBar_ != nullptr) {
            statusBar_->mostrarMensaje(
                Localizacion::tr(Texto::ElPortapapelesDelSistemaNo));
        }
        return;
    }

    std::string motivo;
    if (!portapapeles->disponible(&motivo)) {
        if (statusBar_ != nullptr) {
            statusBar_->mostrarMensaje(
                motivo.empty()
                    ? std::string(Localizacion::tr(Texto::PortapapelesNoDisponible))
                    : motivo);
        }
        return;
    }

    const std::vector<std::string> rutas = portapapeles->archivosEnPortapapeles();
    if (rutas.empty()) {
        if (statusBar_ != nullptr) {
            statusBar_->mostrarMensaje(
                Localizacion::tr(Texto::ElPortapapelesDelSistemaNo2));
        }
        return;
    }
    importarRutas(rutas, destino);
}

std::string ContentFolderInterface::crearNuevoElemento() {
    FileSelection* sel = fileManager->getSelection();
    if (!sel->carpetaActual)
        return "No hay ninguna carpeta seleccionada: no se puede crear el elemento.";
    if (nombreNuevo[0] == '\0')
        return "Escribe un nombre para el elemento.";

    const std::string destFolder =
        sel->carpetaActual->getPathRoot() + PATH_SEP +
        sel->carpetaActual->getPathName();

    if (creandoCarpeta) {
        const CrearCarpeta::Resultado resultado =
            CrearCarpeta::crear(fileManager, destFolder, nombreNuevo);
        if (!resultado.creada) return resultado.error;
        // El contador ya lo sube el helper: el arbol de carpetas cambia y se
        // rescanceara al detectarlo. La carpeta visible se conserva por
        // rutaVisible.
    } else {
        std::string nombre = nombreNuevo;
        const bool esScriptNuevo = creandoScript || creandoScriptJava ||
                                   creandoScriptRust || creandoScriptKotlin;
        if (esScriptNuevo) {
            const std::string ext =
                creandoScriptJava
                    ? ".java"
                    : (creandoScriptRust
                           ? ".rs"
                           : (creandoScriptKotlin ? ".kt" : ".cpp"));
            if (nombre.find(ext) == std::string::npos) nombre += ext;
        }

        // Script componente usa la convencion <ClassName>.ext: la clase es el
        // nombre sin extension. La plantilla vive en FileManager.
        std::string contenido;
        if (esScriptNuevo) {
            std::string clase = nombre;
            const size_t dot = clase.find_last_of('.');
            if (dot != std::string::npos) clase = clase.substr(0, dot);
            const std::string lang =
                creandoScriptJava
                    ? "java"
                    : (creandoScriptRust
                           ? "rust"
                           : (creandoScriptKotlin ? "kotlin" : "cpp"));
            contenido = fileManager->plantillaScriptLenguaje(clase, lang);
        }

        const std::string ruta = destFolder + PATH_SEP + nombre;
        // No sube el contador: los archivos no aparecen en el arbol de
        // carpetas y no merece colapsar la navegacion por un rescaneo.
        if (!fileManager->crearArchivo(ruta, contenido))
            return "No se pudo crear el elemento: el nombre ya existe o la "
                   "carpeta no tiene permisos de escritura.";
    }

    creandoCarpeta = false;
    creandoScript = false;
    creandoScriptJava = false;
    creandoScriptRust = false;
    creandoScriptKotlin = false;
    memset(nombreNuevo, 0, sizeof(nombreNuevo));
    return std::string();  // sin error: el elemento quedo creado
}

void ContentFolderInterface::recorrer(const std::string& path) {
    FileSelection* sel = fileManager->getSelection();

    // Re-scanear solo si cambio la ruta mostrada o el mtime del directorio
    // (mtime de un directorio sube al agregar/quitar entradas, justo lo que
    // pinta este panel; crear/renombrar/borrar dentro lo actualiza).
    const auto mtime = FileManager::mtimeDirectorio(path);
    if (path != cacheCarpeta || mtime != cacheMtime) {
        cacheCarpeta = path;
        cacheMtime = mtime;
        if (!FileManager::listarDirectorio(path, cacheEntradas))
            cacheEntradas.clear();
        cacheTipos.clear();
        cacheTipos.reserve(cacheEntradas.size());
        for (const FileManager::EntradaDirectorio& entrada : cacheEntradas)
            cacheTipos.push_back(tipoLegible(entrada));
    }

    // Tarjetas: cada entrada es una caja con su icono, el nombre y el tipo en
    // gris. El tamano lo elige la barra del panel.
    const float escala = std::clamp(tamanoTarjetas_, 0.5f, 2.0f);
    const float anchoTarjeta = Ui::px(104.0f) * escala;
    const float altoTarjeta =
        Ui::px(72.0f) * escala + ImGui::GetTextLineHeight() * 2.0f + Ui::px(12.0f);
    const float spacing = Ui::px(10.0f);
    const float stepX = anchoTarjeta + spacing;
    const float stepY = altoTarjeta + spacing;

    ImGui::Dummy(ImVec2(0.0f, Ui::px(2.0f)));
    float xBase = ImGui::GetCursorPosX();
    float availX = ImGui::GetContentRegionAvail().x;
    int columnas = std::max(1, (int)((availX + spacing) / stepX));
    float yInicio = ImGui::GetCursorPosY();

    const bool filtrando = !Busqueda::filtroVacio(filtro_);
    size_t visibles = 0;
    for (size_t i = 0; i < cacheEntradas.size(); ++i) {
        const FileManager::EntradaDirectorio& entrada = cacheEntradas[i];
        const std::string& nombre = entrada.nombre;
        if (filtrando && !Busqueda::coincide(nombre, filtro_)) continue;
        const std::string& fullPath = entrada.ruta;
        const bool esCarpeta = entrada.esCarpeta;
        const std::string& extension = entrada.extension;

        std::string uniqueID = "##" + fullPath;

        int fila = (int)(visibles / (size_t)columnas);
        int col = (int)(visibles % (size_t)columnas);
        ++visibles;
        ImGui::SetCursorPosY(yInicio + fila * stepY);
        ImGui::SetCursorPosX(xBase + col * stepX);

        ImGui::BeginGroup();
        ImGui::PushID(uniqueID.c_str());

        ImTextureID icono = ImTextureID_Invalid;
        if (iconosGUI) {
            icono = esCarpeta ? iconosGUI->getIconoCarpeta() : iconosGUI->getIconoPorExtension(extension);
        }

        const ImVec2 minimo = ImGui::GetCursorScreenPos();
        const ImVec2 maximo(minimo.x + anchoTarjeta, minimo.y + altoTarjeta);
        if (ImGui::InvisibleButton(uniqueID.c_str(), ImVec2(anchoTarjeta, altoTarjeta)))
            seleccionado_ = fullPath;
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) seleccionado_ = fullPath;
        const std::string& tipo = i < cacheTipos.size() ? cacheTipos[i] : std::string();
        const int estadoAbierto =
            (!esCarpeta && consultaArchivoAbierto_) ? consultaArchivoAbierto_(fullPath) : 0;
        Widgets::tarjeta(minimo, maximo, icono, nombre.c_str(), tipo.c_str(),
                         seleccionado_ == fullPath, ImGui::IsItemHovered(),
                         estadoAbierto >= 1, estadoAbierto >= 2);

        // Menu contextual de la celda -> Abrir / Configurar app / Renombrar / Eliminar.
        Widgets::comenzarEstiloMenus();
        if (ImGui::BeginPopupContextItem("PopRenombrar")) {
            if (!esCarpeta && DocumentoTexto::esEditable(fullPath)) {
                const std::string extNorm = AppsPorExtension::normalizarExtension(extension);
                const std::string appExt = AppsPorExtension::obtener(extNorm);
                if (eventoArchivos_ && Widgets::opcionMenu("Abrir en Editor de texto")) {
                    EditorEvent ev;
                    ev.type = EditorEventType::AbrirEnEditorTexto;
                    ev.ruta = fullPath;
                    eventoArchivos_->publish(ev);
                    ImGui::CloseCurrentPopup();
                }
                if (!appExt.empty()) {
                    const std::string lblApp =
                        "Abrir con " + AppsPorExtension::nombreLegible(appExt);
                    if (Widgets::opcionMenu(lblApp.c_str())) {
                        if (!FileManager::abrirConAppExterna(appExt, fullPath) && eventoArchivos_) {
                            EditorEvent ev;
                            ev.type = EditorEventType::AbrirEnEditorTexto;
                            ev.ruta = fullPath;
                            eventoArchivos_->publish(ev);
                        }
                        ImGui::CloseCurrentPopup();
                    }
                }
                if (!extNorm.empty()) {
                    const std::string lblConfig =
                        "Establecer app por defecto (" + extNorm + ")...";
                    if (Widgets::opcionMenu(lblConfig.c_str())) {
                        extensionConfigApp_ = extNorm;
                        std::snprintf(comandoAppExtension_, sizeof(comandoAppExtension_), "%s",
                                      appExt.c_str());
                        abrirPopupAppExtension_ = true;
                        ImGui::CloseCurrentPopup();
                    }
                }
                ImGui::Separator();
            }
            if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::Renombrar).c_str())) {
                // El modal compartido se encarga del disco y del aviso a la
                // escena; aca solo se le pasa el elemento y su nombre actual.
                modalRenombrar.solicitar(fullPath, esCarpeta, nombre);
                ImGui::CloseCurrentPopup();
            }
            ImGui::Separator();
            if (esCarpeta) {
                if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::EliminarCarpeta).c_str())) {
                    carpetaAEliminarGrid = fullPath;
                    confirmarEliminarCarpetaGrid = true;
                    ImGui::CloseCurrentPopup();
                }
            } else {
                if (eventoArchivos_ && (extension == ".png" || extension == ".jpg" ||
                                        extension == ".jpeg" || extension == ".bmp" ||
                                        extension == ".tga")) {
                    if (Widgets::opcionMenu("Editar en pestana Sprites")) {
                        EditorEvent ev;
                        ev.type = EditorEventType::AbrirEnEditorSprites;
                        ev.ruta = fullPath;
                        eventoArchivos_->publish(ev);
                        ImGui::CloseCurrentPopup();
                    }
                    ImGui::Separator();
                } else if (eventoArchivos_ &&
                           nombre.size() > 15 &&
                           nombre.compare(nombre.size() - 15, 15, ".animgraph.json") == 0) {
                    if (Widgets::opcionMenu("Abrir en pestana Animaciones")) {
                        EditorEvent ev;
                        ev.type = EditorEventType::AbrirEnAnimaciones;
                        ev.ruta = fullPath;
                        eventoArchivos_->publish(ev);
                        ImGui::CloseCurrentPopup();
                    }
                    ImGui::Separator();
                }
                if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::EliminarArchivo).c_str())) {
                    archivoAEliminar = fullPath;
                    confirmarEliminarArchivo = true;
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::EndPopup();
        }
        Widgets::terminarEstiloMenus();

        // --- DETECCION DE DOBLE CLIC (solo sobre el item bajo el cursor) ---
        // IsMouseDoubleClicked es un estado global por-frame: sin el check de
        // IsItemHovered, en el frame del doble clic reaccionaban TODAS las
        // celdas dibujadas (abriendo apps de varios archivos o navegando al
        // ultimo folder procesado, no al que estaba bajo el cursor).
        const bool isDoubleClicked =
            ImGui::IsItemHovered() &&
            ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);

        if (isDoubleClicked) {
            if (esCarpeta && sel->carpetaActual) {
                // Solo se registra la ruta a abrir; el arbol la
                // aplica al inicio de su contentGUI contra el arbol vigente.
                sel->navegacionPendiente =
                    sel->carpetaActual->getPathRoot() + PATH_SEP +
                    sel->carpetaActual->getPathName() + PATH_SEP + nombre;
            } else if (!esCarpeta) {
                // Abre el archivo con la app predeterminada del sistema (la E/S
                // nativa vive en FileManager; aqui solo se delega).
                // Los archivos de texto y scripts se abren en el editor de
                // texto del motor; el resto, con la app del sistema.
                if (eventoArchivos_ &&
                    nombre.size() > 15 &&
                    nombre.compare(nombre.size() - 15, 15, ".animgraph.json") == 0) {
                    EditorEvent abrir;
                    abrir.type = EditorEventType::AbrirEnAnimaciones;
                    abrir.ruta = fullPath;
                    eventoArchivos_->publish(abrir);
                } else if (eventoArchivos_ &&
                           (extension == ".png" || extension == ".bmp" ||
                            extension == ".tga")) {
                    EditorEvent abrir;
                    abrir.type = EditorEventType::AbrirEnEditorSprites;
                    abrir.ruta = fullPath;
                    eventoArchivos_->publish(abrir);
                } else if (DocumentoTexto::esEditable(fullPath) && eventoArchivos_) {
                    const std::string appExt = AppsPorExtension::obtener(extension);
                    if (!appExt.empty() && FileManager::abrirConAppExterna(appExt, fullPath)) {
                        // Abierto con la aplicacion externa configurada para esta extension.
                    } else {
                        EditorEvent abrir;
                        abrir.type = EditorEventType::AbrirEnEditorTexto;
                        abrir.ruta = fullPath;
                        eventoArchivos_->publish(abrir);
                    }
                } else {
                    FileManager::abrirConAppPredeterminada(fullPath);
                }
            }
        }

        if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID)) {
            // Un solo payload por arrastre: ImGui guarda UNO y un segundo
            // SetDragDropPayload lo reemplaza. Cada destino decide si acepta el
            // archivo mirando su tipo (TiposArchivo::clasificar).
            ImGui::SetDragDropPayload("ARCHIVO_PATH", fullPath.c_str(), fullPath.size() + 1);
            ImGui::Text("%s", Localizacion::tr(Texto::SoltarEnZonaDeDestino));
            ImGui::Text("%s", nombre.c_str());
            ImGui::EndDragDropSource();
        }

        // Destino de arrastre sobre una CARPETA concreta de la celda. Sin esto
        // la unica forma de soltar en una carpeta era acertar el vacio de abajo,
        // que encima copiaba. Ahora la celda es destino: MUEVE, y con Ctrl
        // copia. El tooltip aparece solo mientras se arrastra, para no tapar
        // nada en reposo.
        if (esCarpeta) {
            // El tooltip va ANTES de aceptar el payload: en cuanto se acepta,
            // el arrastre termina y ya no hay nada sobre lo que hovering.
            if (const ImGuiPayload* arrastre = ImGui::GetDragDropPayload()) {
                if (strcmp(arrastre->DataType, "ARCHIVO_PATH") == 0 &&
                    ImGui::IsItemHovered()) {
                    if (ctrlOCmd())
                        ImGui::SetTooltip(Localizacion::tr(Texto::CopiarDentroDe), nombre.c_str());
                    else
                        ImGui::SetTooltip(Localizacion::tr(Texto::MoverACtrlCopiar),
                                          nombre.c_str());
                }
            }
            if (ImGui::BeginDragDropTarget()) {
                if (const ImGuiPayload* aceptado =
                        ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
                    const char* origen = static_cast<const char*>(aceptado->Data);
                    // El destino es la CARPETA, no su contenido.
                    // El mtime puede no haberse actualizado todavia tras el
                    // movimiento, asi que ademas de refrescar se invalida el
                    // cache a proposito para AMBAS carpetas (origen y destino).
                    std::string origenCarpeta;
                    if (origen &&
                        soltarEnCarpeta(fileManager, eventoArchivos_, origen,
                                        fullPath, ctrlOCmd(), &origenCarpeta)) {
                        // Invalidar cache de la carpeta destino (la visible)
                        invalidarCache();
                        // Invalidar cache de la carpeta origen si es distinta
                        if (!origenCarpeta.empty() && origenCarpeta != cacheCarpeta) {
                            cacheCarpeta.clear();
                            cacheMtime = std::filesystem::file_time_type{};
                        }
                    }
                }
                ImGui::EndDragDropTarget();
            }
        }

        // El nombre puede quedar cortado en la tarjeta: completo al pasar.
        if (ImGui::IsItemHovered() && !ImGui::GetDragDropPayload() &&
            ImGui::CalcTextSize(nombre.c_str()).x > anchoTarjeta - Ui::px(12.0f)) {
            if (!esCarpeta && !extension.empty())
                ImGui::SetTooltip(Localizacion::tr(Texto::NombreYTipo), nombre.c_str(), extension.c_str());
            else
                ImGui::SetTooltip("%s", nombre.c_str());
        }

        ImGui::PopID();
        ImGui::EndGroup();
    }
    if (filtrando && visibles == 0) {
        ImGui::SetCursorPosY(yInicio);
        ImGui::TextDisabled("%s", Localizacion::tr(Texto::SinResultados));
    } else if (visibles > 0) {
        // Que el area desplazable llegue hasta la ultima fila.
        const int filas = (int)((visibles + (size_t)columnas - 1) / (size_t)columnas);
        ImGui::SetCursorPos(ImVec2(xBase, yInicio + filas * stepY - spacing));
        ImGui::Dummy(ImVec2(0.0f, 0.0f));
    }
}
