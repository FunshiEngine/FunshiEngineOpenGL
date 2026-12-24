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
#include "CarpetaPadre.h"
#include "../../Configuracion/AppsPorExtension.h"
#include "../../Localizacion/Localizacion.h"
#include "../WindowNames.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"
#include "MigasRuta.h"
#include "imgui_internal.h"

using Localizacion::Texto;

void ContentFolderInterface::initGUI() {
    FileSelection* sel = fileManager->getSelection();
    // Guard: sel puede ser nullptr si fileManager no esta inicializado
    // Mismos grises y medidas que el Inspector (se cierra en endGUI).
    Widgets::comenzarEstilo();
    if (!sel) {
        ImGui::Begin(WindowNames::titulo(getNameGui()).c_str(), &dockAlive_, getFlagGui());
        return;
    }
    // Usa dockAlive_ (siempre true) para que la ventana exista en g.Windows
    // cada frame y ImGui pueda re-aplicar su DockId al restaurar el ini.
    // stateGUI controla solo la visibilidad visual (usuario cierra con X).
    ImGui::Begin(WindowNames::titulo(getNameGui()).c_str(), &dockAlive_, getFlagGui());

    // Nota: carpetaActual se valida y re-resuelve en FileManager::refrescar()
    // cuando cambia contadorCambios. Aquí no dereferenciamos carpetaActual
    // para evitar crashes si es un puntero colgante (p.ej. tras borrar la
    // carpeta que se estaba viendo; contentGUI() la anula antes de borrar).

    if (abrirMenuAgregar_) {
        ImGui::OpenPopup("AddFilesPopup");
        abrirMenuAgregar_ = false;
    }
    Widgets::comenzarEstiloMenus();
    if (ImGui::BeginPopupContextWindow("AddFilesPopup", ImGuiPopupFlags_MouseButtonRight)) {
        const ImTextureID icCarpeta =
            iconosGUI ? iconosGUI->getIconoCarpeta() : ImTextureID_Invalid;
        if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::NuevoScript).c_str())) {
            // Abre dialogo para elegir tipo de script (C++, Java, Rust o Kotlin)
            tipoScriptSeleccionado = 0; // default C++
            abrirPopupTipoScript = true;
            ImGui::CloseCurrentPopup();
        }
        if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::NuevaCarpeta).c_str(), icCarpeta)) {
            creandoCarpeta = true; creandoScript = false;
            creandoScriptJava = false;
            creandoScriptRust = false;
            creandoScriptKotlin = false;
            memset(nombreNuevo, 0, sizeof(nombreNuevo));
            abrirPopupNombre = true;
            ImGui::CloseCurrentPopup();
        }
        if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::NuevoArchivo).c_str())) {
            creandoCarpeta = false; creandoScript = false;
            creandoScriptJava = false;
            creandoScriptRust = false;
            creandoScriptKotlin = false;
            memset(nombreNuevo, 0, sizeof(nombreNuevo));
            abrirPopupNombre = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::Separator();
        if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::CopiarCarpetaExistente).c_str(),
                                icCarpeta, nullptr, false, sel->carpetaActual != nullptr) &&
            sel->carpetaActual) {
            std::string sourceFolder = FileManager::seleccionarCarpetaSistema();
            if (!sourceFolder.empty()) {
                const std::string destFolder =
                    sel->carpetaActual->getPathRoot() + PATH_SEP +
                    sel->carpetaActual->getPathName();
                // La barra invertida solo separa donde el sistema la trata
                // como separador; en Linux es un caracter del nombre.
                const std::string::size_type pos = indiceSeparadorFinal(sourceFolder);
                std::string folderName = (pos != std::string::npos) ? sourceFolder.substr(pos + 1) : sourceFolder;
                const std::string finalDest = destFolder + PATH_SEP + folderName;
                if (fileManager->copiarCarpeta(sourceFolder, finalDest)) {
                    // El arbol se rescancea porque aparecen carpetas nuevas.
                    sel->contadorCambios++;
                }
            }
        }
        if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::CopiarArchivoExistente).c_str(),
                                ImTextureID_Invalid, nullptr, false,
                                sel->carpetaActual != nullptr) &&
            sel->carpetaActual) {
            std::string sourceFile = FileManager::seleccionarArchivoSistema();
            if (!sourceFile.empty()) {
                const std::string destFolder =
                    sel->carpetaActual->getPathRoot() + PATH_SEP +
                    sel->carpetaActual->getPathName();
                const std::string::size_type pos = indiceSeparadorFinal(sourceFile);
                std::string fileName = (pos != std::string::npos) ? sourceFile.substr(pos + 1) : sourceFile;
                const std::string finalDest = destFolder + PATH_SEP + fileName;
                // Sin contador: copiar un archivo no modifica el arbol.
                fileManager->copiarArchivo(sourceFile, finalDest);
                // Invalidacion explicita del cache del grid: el mtime del
                // directorio puede no haberse actualizado todavia, y el
                // archivo copiado tiene que aparecer en el panel (mismo
                // criterio que el resto de operaciones del panel).
                invalidarCache();
            }
        }
        ImGui::EndPopup();
    }
    Widgets::terminarEstiloMenus();

    if (abrirPopupNombre) {
        ImGui::OpenPopup("###Ingresar nombre");
        abrirPopupNombre = false;
        errorNuevoElemento.clear();
    }

    if (Widgets::comenzarModal(
            Localizacion::etiqueta(Texto::IngresarNombre, "###Ingresar nombre").c_str())) {
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        // Frase entera por caso: "del %s" no se traduce bien a otros idiomas.
        ImGui::TextUnformatted(Localizacion::tr(
            creandoCarpeta ? Texto::EscribeElNombreDeLa
                           : (creandoScriptJava ? Texto::EscribeNombreScriptJava
                                                : (creandoScript ? Texto::EscribeNombreScriptCpp
                                                                 : Texto::EscribeNombreArchivo))));
        ImGui::SetNextItemWidth(Ui::px(280.0f));
        const bool enter = ImGui::InputText(
            "##nombreNuevo", nombreNuevo, IM_ARRAYSIZE(nombreNuevo),
            ImGuiInputTextFlags_EnterReturnsTrue);
        if (!errorNuevoElemento.empty()) {
            ImGui::Spacing();
            ImGui::TextColored(TemaEditor::color(TemaEditor::RolColor::Error), "%s",
                               errorNuevoElemento.c_str());
        }
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        const bool confirmado =
            Widgets::botonPrincipal(Localizacion::etiqueta(Texto::Crear).c_str(), Ui::px(120, 0)) ||
            enter;
        if (confirmado) {
            // Cierra solo si el elemento quedo creado; si no, el popup sigue
            // abierto con el motivo y el texto para corregirlo.
            errorNuevoElemento = crearNuevoElemento();
            if (errorNuevoElemento.empty())
                ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        const bool cancelar =
            ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0)) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false);
        if (cancelar) {
            memset(nombreNuevo, 0, sizeof(nombreNuevo));
            ImGui::CloseCurrentPopup();
        }
        Widgets::terminarModal();
    }

    // Renombre del elemento del grid. El modal (campo enfocado al abrir,
    // Enter confirma) y el camino de disco/aviso viven en RenombrarElemento.h,
    // compartidos con el arbol.
    const RenombrarElemento::Resultado renombre = modalRenombrar.dibujar();
    if (renombre.confirmado &&
        RenombrarElemento::ejecutar(fileManager, eventoArchivos_,
                                    renombre.ruta, renombre.nombreNuevo)) {
        // Si era carpeta, el arbol se rescancea; el cache del grid se invalida
        // solo por mtime en el proximo recorrer().
        if (renombre.esCarpeta) sel->contadorCambios++;
    }

    // El "+" del panel Proyecto pide el script aca, donde vive el dialogo.
    if (sel->pedirNuevoScript) {
        abrirPopupTipoScript = true;
        sel->pedirNuevoScript = false;
    }

    // Modal: configurar app externa por defecto para una extension de script.
    if (abrirPopupAppExtension_) {
        ImGui::OpenPopup("###AppPorExtension");
        abrirPopupAppExtension_ = false;
    }
    if (Widgets::comenzarModal("App por defecto para scripts###AppPorExtension")) {
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        ImGui::Text("Extensión: %s", extensionConfigApp_.c_str());
        ImGui::PushTextWrapPos(Ui::px(380.0f));
        ImGui::TextDisabled(
            "Elegí un ejecutable o comando (ej. code, kate, nvim-qt). Dejalo vacío para usar el Editor de texto nativo.");
        ImGui::PopTextWrapPos();
        ImGui::Spacing();
        const float sep = Ui::px(6.0f);
        const float anchoExplorar = Ui::px(36.0f);
        ImGui::SetNextItemWidth(Ui::px(340.0f));
        const bool enter = ImGui::InputText("##appExtInput", comandoAppExtension_,
                                            sizeof(comandoAppExtension_),
                                            ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine(0.0f, sep);
        if (ImGui::Button("...##explorarAppExt", ImVec2(anchoExplorar, 0.0f))) {
            const std::string elegida = FileManager::seleccionarArchivoSistema();
            if (!elegida.empty()) {
                std::snprintf(comandoAppExtension_, sizeof(comandoAppExtension_), "%s",
                              elegida.c_str());
            }
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Buscar ejecutable en el sistema");
        }
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        if (Widgets::botonPrincipal(Localizacion::etiqueta(Texto::Guardar).c_str(),
                                    ImVec2(Ui::px(110.0f), 0.0f)) ||
            enter) {
            AppsPorExtension::establecer(extensionConfigApp_, comandoAppExtension_);
            if (statusBar_) {
                const std::string nombreApp = AppsPorExtension::nombreLegible(comandoAppExtension_);
                statusBar_->mostrarMensaje(
                    nombreApp.empty()
                        ? ("Extensión " + extensionConfigApp_ + ": Editor de texto nativo")
                        : ("Extensión " + extensionConfigApp_ + ": " + nombreApp));
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Usar editor de texto")) {
            AppsPorExtension::quitar(extensionConfigApp_);
            comandoAppExtension_[0] = '\0';
            if (statusBar_) {
                statusBar_->mostrarMensaje("Extensión " + extensionConfigApp_ +
                                           ": Editor de texto nativo");
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str()) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            ImGui::CloseCurrentPopup();
        }
        Widgets::terminarModal();
    }

    // Modal para seleccionar tipo de script (C++, Java, Rust o Kotlin)
    if (abrirPopupTipoScript) {
        ImGui::OpenPopup("###Seleccionar Tipo de Script");
        abrirPopupTipoScript = false;
    }
    if (Widgets::comenzarModal(
            Localizacion::etiqueta(Texto::SeleccionarTipoDeScript, "###Seleccionar Tipo de Script").c_str())) {
        ImGui::Text("%s", Localizacion::tr(Texto::SeleccionaElTipoDeScript));
        ImGui::Spacing();
        static const char* const kTiposScript[] = {
            "C++ (.cpp)", "Java (.java)", "Rust (.rs)", "Kotlin (.kt)"};
        Widgets::segmentado(kTiposScript, 4, &tipoScriptSeleccionado, 2, Ui::px(280.0f));
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        const bool confirmado =
            Widgets::botonPrincipal(Localizacion::etiqueta(Texto::Continuar).c_str(),
                                    Ui::px(120, 0)) ||
            ImGui::IsKeyPressed(ImGuiKey_Enter, false);
        if (confirmado) {
            creandoCarpeta = false;
            creandoScript = (tipoScriptSeleccionado == 0);
            creandoScriptJava = (tipoScriptSeleccionado == 1);
            creandoScriptRust = (tipoScriptSeleccionado == 2);
            creandoScriptKotlin = (tipoScriptSeleccionado == 3);
            memset(nombreNuevo, 0, sizeof(nombreNuevo));
            abrirPopupNombre = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0)) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            ImGui::CloseCurrentPopup();
        }
        Widgets::terminarModal();
    }

    // Modal de confirmacion para eliminar archivo
    if (confirmarEliminarArchivo && !archivoAEliminar.empty()) {
        ImGui::OpenPopup("###ConfirmarEliminarArchivo");
        confirmarEliminarArchivo = false;
    }
    if (Widgets::comenzarModal(
            Localizacion::etiqueta(Texto::ConfirmarEliminarArchivo, "###ConfirmarEliminarArchivo").c_str())) {
        ImGui::Text(Localizacion::tr(Texto::PreguntaEliminarArchivo), archivoAEliminar.c_str());
        ImGui::TextDisabled("%s", Localizacion::tr(Texto::EstaAccionNoSePuede));
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        if (Widgets::botonPrincipal(Localizacion::etiqueta(Texto::Eliminar).c_str(),
                                    Ui::px(120, 0))) {
            archivoAEliminarConfirmado = archivoAEliminar;
            archivoAEliminar.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0)) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            archivoAEliminar.clear();
            ImGui::CloseCurrentPopup();
        }
        Widgets::terminarModal();
    }

    // Modal de confirmacion para eliminar carpeta desde el grid
    if (confirmarEliminarCarpetaGrid && !carpetaAEliminarGrid.empty()) {
        ImGui::OpenPopup("###ConfirmarEliminarCarpetaGrid");
        confirmarEliminarCarpetaGrid = false;
    }
    if (Widgets::comenzarModal(
            Localizacion::etiqueta(Texto::ConfirmarEliminarCarpetaGrid, "###ConfirmarEliminarCarpetaGrid").c_str())) {
        ImGui::Text(Localizacion::tr(Texto::EliminarCarpetaYTodoSu), carpetaAEliminarGrid.c_str());
        ImGui::TextDisabled("%s", Localizacion::tr(Texto::EstaAccionNoSePuede));
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        if (Widgets::botonPrincipal(Localizacion::etiqueta(Texto::Eliminar).c_str(),
                                    Ui::px(120, 0))) {
            carpetaAEliminarGridConfirmada = carpetaAEliminarGrid;
            carpetaAEliminarGrid.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0)) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            carpetaAEliminarGrid.clear();
            ImGui::CloseCurrentPopup();
        }
        Widgets::terminarModal();
    }
}

void ContentFolderInterface::contentGUI() {
    FileSelection* sel = fileManager->getSelection();
    if (!sel->carpetaActual) return;
    const std::string destFolder =
        sel->carpetaActual->getPathRoot() + PATH_SEP +
        sel->carpetaActual->getPathName();

    // Eliminacion diferida: ejecutada ANTES de recorrer() para que el cache
    // del grid se invalide y no muestre el elemento "fantasma" en este frame.
    if (!archivoAEliminarConfirmado.empty()) {
        fileManager->eliminarArchivo(archivoAEliminarConfirmado);
        // Forzar invalidacion del cache: el mtime del directorio puede no
        // actualizarse inmediatamente en algunos FS; limpiamos el cache manualmente.
        invalidarCache();
        archivoAEliminarConfirmado.clear();
        // No sube contadorCambios: archivos no estan en el arbol de carpetas.
    }
    if (!carpetaAEliminarGridConfirmada.empty()) {
        // Si la carpeta que se va a eliminar es la que se esta viendo,
        // navegar a la carpeta padre ANTES de borrar para no quedar
        // en una vista invalida.
        if (sel->carpetaActual) {
            std::string rutaActual =
                sel->carpetaActual->getPathRoot() + PATH_SEP + sel->carpetaActual->getPathName();
            if (rutaActual == carpetaAEliminarGridConfirmada) {
                // Construir ruta del padre: pathRoot + parent path del pathName
                fs::path padrePath(sel->carpetaActual->getPathName());
                padrePath = padrePath.parent_path();
                if (!padrePath.empty() && padrePath != padrePath.root_name()) {
                    std::string rutaPadre = sel->carpetaActual->getPathRoot() + PATH_SEP + padrePath.string();
                    sel->rutaVisible = rutaPadre;  // Solo actualizar ruta; NO tocar carpetaActual
                } else {
                    // Si no hay padre (raiz), ir a la raiz del proyecto
                    sel->rutaVisible = sel->carpetaActual->getPathRoot() + PATH_SEP + fileManager->getRootName();
                }

                // Invalidar carpetaActual AHORA para que initGUI() no intente
                // acceder a un puntero colgante (la carpeta se borra del disco y
                // el arbol se reconstruira en el proximo frame via contadorCambios).
                sel->carpetaActual = nullptr;

                // Subir contador para que el arbol se refresque en el SIGUIENTE frame
                // y re-resuelva carpetaActual desde rutaVisible (FileManager::refrescar)
                sel->contadorCambios++;
            }
        }

        // AHORA sí: ejecutar borrado (la vista ya está en carpeta padre via rutaVisible)
        if (fileManager->eliminarCarpeta(carpetaAEliminarGridConfirmada)) {
            // contadorCambios ya se subio arriba
        }
        // Forzar invalidacion del cache del grid tambien para carpetas.
        invalidarCache();
        carpetaAEliminarGridConfirmada.clear();
    }

    // Archivos soltados sobre la ventana del editor desde el explorador del
    // sistema: el sistema los entrega fuera del frame de la GUI, asi que el
    // servicio los encola y aqui se drenan, cuando ya se sabe que carpeta
    // esta viendo (la visible es el destino).
    if (IServicioDrop* receptor = fileManager->getReceptorDrop()) {
        const std::vector<std::string> rutas = receptor->drenar();
        if (!rutas.empty()) importarRutas(rutas, destFolder);
    }

    // Pegar con Ctrl+V lo que el sistema tiene en el portapapeles.
    atenderPegadoDelSistema(destFolder);

    dibujarBarra(sel);
    if (!sel->carpetaActual) return;  // se eligio otra carpeta en la ruta

    // El grid va en una ventana hija: la barra queda fija al desplazarse.
    ImGui::BeginChild("##grillaContenido", ImVec2(0.0f, 0.0f));
    recorrer(destFolder);

    // Zona de drop del grid: mientras se arrastra un "ARCHIVO_PATH" (desde este
    // mismo grid o de otro origen del editor, p.ej. el inspector), el espacio
    // vacio bajo las celdas es destino: soltar MUEVE el elemento a la carpeta
    // visible, y con Ctrl lo copia (misma semantica que soltar sobre una celda
    // de carpeta). Solo se dibuja durante el arrastre, asi no roba clicks ni
    // crece el area desplazable: la zona cubre lo que sobra hasta abajo.
    if (const ImGuiPayload* dragPayload = ImGui::GetDragDropPayload()) {
        if (strcmp(dragPayload->DataType, "ARCHIVO_PATH") == 0) {
            const float alturaZona = ImGui::GetContentRegionAvail().y;
            if (alturaZona >= 24.0f) {
                ImGui::InvisibleButton(
                    "zonaDropArchivos",
                    ImVec2(ImGui::GetContentRegionAvail().x, alturaZona));
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", Localizacion::tr(ctrlOCmd()
                        ? Texto::CopiarEnLaCarpetaActual
                        : Texto::MoverALaCarpetaActual));
                if (ImGui::BeginDragDropTarget()) {
                    if (const ImGuiPayload* aceptado =
                            ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
                        const char* origen =
                            static_cast<const char*>(aceptado->Data);
                        std::string origenCarpeta;
                        if (origen &&
                            soltarEnCarpeta(fileManager, eventoArchivos_,
                                            origen, destFolder, ctrlOCmd(),
                                            &origenCarpeta)) {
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
        }
    }
    // Clic en el vacio: suelta la tarjeta elegida; con el derecho, el menu
    // para crear o copiar en la carpeta.
    if (ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) {
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) seleccionado_.clear();
        if (ImGui::IsMouseReleased(ImGuiMouseButton_Right)) abrirMenuAgregar_ = true;
    }
    ImGui::EndChild();
}

void ContentFolderInterface::endGUI() {
    ImGui::End();
    Widgets::terminarEstilo();
}

void ContentFolderInterface::irACarpeta(FileSelection* sel, const std::string& ruta) {
    // Mismo camino que "subir": la ruta queda visible y el arbol re-resuelve
    // la carpeta en el proximo refresco (sin punteros viejos).
    sel->rutaVisible = ruta;
    sel->carpetaActual = nullptr;
    sel->contadorCambios++;
    invalidarCache();
}

void ContentFolderInterface::dibujarBarra(FileSelection* sel) {
    const std::string pathRoot = sel->carpetaActual->getPathRoot();
    const std::string pathName = sel->carpetaActual->getPathName();
    const std::string actual = pathRoot + PATH_SEP + pathName;
    const std::string nombreRaiz = fileManager->getRootName();

    Widgets::comenzarBarraPanel();
    // Boton para subir a la carpeta padre; en la raiz no hace nada.
    const std::string rutaPadre = rutaCarpetaPadre(pathRoot, pathName, nombreRaiz);
    ImGui::BeginDisabled(rutaPadre.empty());
    const ImVec2 pFlecha = ImGui::GetCursorScreenPos();
    const float alto = ImGui::GetFrameHeight();
    if (ImGui::Button("##subir", ImVec2(alto, alto)) && !rutaPadre.empty())
        irACarpeta(sel, rutaPadre);
    ImGui::RenderArrow(ImGui::GetWindowDrawList(),
                       ImVec2(pFlecha.x + alto * 0.5f - ImGui::GetFontSize() * 0.35f,
                              pFlecha.y + alto * 0.5f - ImGui::GetFontSize() * 0.4f),
                       ImGui::GetColorU32(ImGuiCol_Text), ImGuiDir_Up, 0.7f);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("%s", Localizacion::tr(Texto::SubirACarpetaPadre));
    ImGui::SameLine(0.0f, Ui::px(6.0f));

    // Buscador y tamano van a la derecha; la ruta ocupa el resto.
    const float anchoBuscar = Ui::px(220.0f);
    const float anchoTamano = Ui::px(120.0f);
    const float separacion = Ui::px(10.0f);
    const float disponible = ImGui::GetContentRegionAvail().x;
    const float anchoMigas =
        std::max(Ui::px(80.0f), disponible - anchoBuscar - anchoTamano - separacion * 2.0f);

    const std::vector<MigasRuta::Parte> partes =
        MigasRuta::partes(fileManager->getPathProyect(), fileManager->getDisplayRootName(), actual);
    std::vector<const char*> nombres;
    nombres.reserve(partes.size());
    for (const MigasRuta::Parte& parte : partes) nombres.push_back(parte.nombre.c_str());
    const int apretada = Widgets::migas("##ruta", nombres.data(), (int)nombres.size(),
                                        iconosGUI ? iconosGUI->getIconoCarpeta() : ImTextureID_Invalid,
                                        anchoMigas);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", actual.c_str());

    ImGui::SameLine(0.0f, separacion);
    Widgets::campoBuscar("##buscarContenido", filtro_, sizeof(filtro_), anchoBuscar,
                         Localizacion::tr(Texto::Buscar));
    ImGui::SameLine(0.0f, separacion);
    ImGui::SetNextItemWidth(anchoTamano);
    ImGui::SliderFloat("##tamano", &tamanoTarjetas_, 0.6f, 1.8f, "");
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", Localizacion::tr(Texto::TamanoIconos));
    Widgets::terminarBarraPanel();

    if (apretada >= 0 && apretada < (int)partes.size()) irACarpeta(sel, partes[apretada].ruta);
}

void ContentFolderInterface::printGUI() {
    FileSelection* sel = fileManager->getSelection();
    // Guard: sel puede ser nullptr si fileManager no esta inicializado
    if (!sel) return;

    // Refrescar arbol ANTES de initGUI() si contadorCambios ha cambiado.
    // initGUI() dereferencia carpetaActual (en la barra de menu), y si el
    // arbol se reconstruyo en otro panel (TreeFilesInterface) o por cambio
    // externo, carpetaActual puede ser un puntero colgante. FileManager::refrescar()
    // re-resuelve carpetaActual desde rutaVisible de forma segura.
    if (sel->contadorCambios != ultimoContadorVisto || fileManager->huboCambiosExternos()) {
        fileManager->refrescar();
        ultimoContadorVisto = sel->contadorCambios;
    }

    const bool hayCarpeta = sel->carpetaActual != nullptr;
    // La ventana SIEMPRE existe en g.Windows (initGUI/endGUI cada frame)
    // para que ImGui pueda re-aplicar su DockId al restaurar el ini.
    // El contenido solo se dibuja si hay carpeta o stateGUI (visibilidad).
    initGUI();
    if (stateGUI || hayCarpeta) {
        stateGUI = true;
        contentGUI();
    }
    endGUI();
}
