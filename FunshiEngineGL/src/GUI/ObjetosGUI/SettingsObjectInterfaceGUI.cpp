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
#include "SettingsObjectInterfaceDetalle.h"
#include "ArrastreComponente.h"
#include "CambioPanel.h"
#include "../../Localizacion/Localizacion.h"
#include "../WindowNames.h"
#include "../Tema/Escala.h"
#include "../../Objetos/ObjetoEscena.h"
#include "../../Objetos/PortapapelesComponente.h"
#include "../../Scenes/Registro/SceneRegistry.h"
#include "../../Scenes/Juego/RecolectorCanvas.h"
#include "../Widgets/Widgets.h"
#include "../../Herramientas/IconosGUI/IconosGUI.h"

#include <algorithm>
#include <cfloat>

#include <cstdio>

using Localizacion::Texto;

void SettingsObjectInterface::initGUI() {
    // Grises neutros y filas compactas del Inspector (ver Widgets::Paleta).
    Widgets::comenzarEstilo();
    ImGui::Begin(WindowNames::titulo(getNameGui()).c_str(), &stateGUI, getFlagGui());
    ImGui::PushID(object);
}

void SettingsObjectInterface::contentGUI() {
    if (!object) return;

    // Con varios objetos seleccionados se muestran solo los componentes que
    // tienen todos, y lo que se edita, agrega o quita vale para todos.
    const std::vector<GameObject*> otros = otrosSeleccionados();
    const bool multiple = !otros.empty();
    std::vector<GameObject*> todos;
    std::vector<std::string> comunes;
    if (multiple) {
        todos.push_back(object);
        todos.insert(todos.end(), otros.begin(), otros.end());
        comunes = EdicionMultiple::clavesComunes(todos);
    }

    // La raiz de la escena no tiene nombre ni tag propios: el nombre es el de
    // la escena (se cambia en el panel Escenas) y solo lleva sus propiedades.
    const bool esRaiz = dynamic_cast<ObjetoEscena*>(object) != nullptr;

    auto cargarBufferTag = [&](const std::string& tag) {
        tagBuffer_.fill('\0');
        std::memcpy(tagBuffer_.data(), tag.data(),
                    std::min(tag.size(), tagBuffer_.size() - 1));
        tagSincronizado_ = tag;
        tagBufferOwner_ = object;
    };

    const std::string tagActual = object->getTag();
    if (tagBufferOwner_ != object || tagSincronizado_ != tagActual) {
        cargarBufferTag(tagActual);
    }

    if (!esRaiz && multiple) {
        dibujarCabeceraMultiple(todos.size());
    } else if (!esRaiz) {
    // Cabecera del objeto: el icono del objeto en un bloque a la izquierda y,
    // a su lado, el nombre con el ID en gris y debajo la etiqueta (tag). El
    // nombre identifica al objeto en la jerarquia; el tag lo agrupa para los
    // scripts (varios objetos comparten tag).
    Widgets::bloqueIcono(iconosGUI_ ? iconosGUI_->getIconoGameObject() : ImTextureID_Invalid);
    ImGui::BeginGroup();
    {
        char textoId[32];
        std::snprintf(textoId, sizeof(textoId), Localizacion::tr(Texto::IdDelObjeto),
                      object->getId());
        const float anchoId = ImGui::CalcTextSize(textoId).x + ImGui::GetStyle().ItemSpacing.x;
        ImGui::SetNextItemWidth(std::max(1.0f, ImGui::GetContentRegionAvail().x - anchoId));
        if (ImGui::InputTextWithHint("##NombreObjeto", Localizacion::tr(Texto::Nombre),
                                     object->inputName, sizeof(object->inputName))) {
            object->setDirty(true);
        }
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", textoId);
    }

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(Localizacion::tr(Texto::EtiquetaObjeto));
    ImGui::SameLine(0.0f, Ui::px(8.0f));
    ImGui::SetNextItemWidth(std::max(1.0f, ImGui::GetContentRegionAvail().x));
    // Un solo desplegable: arriba se escribe una etiqueta nueva (Enter la
    // aplica) y debajo se elige una de las ya registradas.
    const std::string tagVigente = object->getTag();
    if (ImGui::BeginCombo("##TagObjeto", tagVigente.c_str())) {
        if (ImGui::IsWindowAppearing()) {
            cargarBufferTag(tagVigente);
            ImGui::SetKeyboardFocusHere();
        }
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::InputTextWithHint("##TagNuevo", Localizacion::tr(Texto::EtiquetaObjeto),
                                     tagBuffer_.data(), tagBuffer_.size(),
                                     ImGuiInputTextFlags_EnterReturnsTrue)) {
            object->setTag(tagBuffer_.data());
            object->setDirty(true);
            cargarBufferTag(object->getTag());
            ImGui::CloseCurrentPopup();
        }
        ImGui::Separator();
        for (const std::string& tag : TagRegistry::registrados()) {
            const bool seleccionado = tag == tagVigente;
            if (ImGui::Selectable(tag.c_str(), seleccionado)) {
                object->setTag(tag);
                object->setDirty(true);
                cargarBufferTag(object->getTag());
            }
        }
        ImGui::EndCombo();
    }
    ImGui::EndGroup();
    ImGui::Dummy(ImVec2(0.0f, Ui::px(2.0f)));
    }

    // MOSTRAMOS COMPONENTES
    iterandoComponentes = true;
    componenteABorrar = nullptr;
    // Mover arriba/abajo y pegar desde el menu de la caja: se aplican al
    // terminar el recorrido para no mutar la lista mientras se itera.
    SettingsComponent* componenteAMover = nullptr;
    int direccionMovimiento = 0;
    bool pegarComoNuevo = false;
    Component* pegarValoresDestino = nullptr;

    // Purga preventiva: elimina settings de componentes que ya no existen
    // en el objeto (evita punteros colgantes si el evento de estructura
    // no se proceso a tiempo).
    purgarSettingsHuerfanos();

    // En los elementos de un Canvas manda el rectangulo: la transformacion 3D
    // no tiene efecto y se oculta del inspector. El Canvas en modo Mundo la
    // conserva, porque con ella se coloca en la escena.
    const bool ocultarTransform =
        !esRaiz && RecolectorCanvas::sinTransformacion(*object);

    if (!listaDESettingsComponent->isEmpty()) {
        Position<SettingsComponent*>* position =
            listaDESettingsComponent->first();

        while (position != nullptr && position->getElement() != nullptr) {
            SettingsComponent* comp = position->getElement();
            if (!comp) {
                position = (position != listaDESettingsComponent->last())
                               ? listaDESettingsComponent->next(position)
                               : nullptr;
                continue;
            }
            ImGui::PushID(comp);

            // Obtener componente subyacente de forma segura
            Component* componenteReal = comp->getComponent();
            if (!componenteReal) {
                ImGui::PopID();
                position = (position != listaDESettingsComponent->last())
                               ? listaDESettingsComponent->next(position)
                               : nullptr;
                continue;
            }

            // Verificacion adicional: el componente debe seguir en el objeto
            // Usamos el tipo almacenado para no depender de punteros
            bool componenteValido = false;
            if (object) {
                ListaDE<Component*>* componentes = object->getComponents();
                if (componentes && !componentes->isEmpty()) {
                    const std::string& tipoEsperado = comp->getTipoComponente();
                    if (!tipoEsperado.empty()) {
                        Position<Component*>* pc = componentes->first();
                        while (pc != nullptr) {
                            Component* c = pc->getElement();
                            if (c) {
                                std::string tipoActual = demangle(typeid(*c).name());
                                if (tipoActual == tipoEsperado) {
                                    componenteValido = true;
                                    break;
                                }
                            }
                            pc = (pc != componentes->last())
                                     ? componentes->next(pc)
                                     : nullptr;
                        }
                    }
                }
            }
            if (componenteValido && ocultarTransform &&
                dynamic_cast<Transform*>(componenteReal))
                componenteValido = false;
            // Con varios objetos, solo lo que comparten todos (y una vez).
            std::string claveComp;
            if (componenteValido && multiple) {
                claveComp = EdicionMultiple::clave(*componenteReal);
                componenteValido =
                    std::find(comunes.begin(), comunes.end(), claveComp) != comunes.end() &&
                    EdicionMultiple::buscar(*object, claveComp) == componenteReal;
            }
            if (!componenteValido) {
                ImGui::PopID();
                position = (position != listaDESettingsComponent->last())
                               ? listaDESettingsComponent->next(position)
                               : nullptr;
                continue;
            }

            // Nombre visible: el del catalogo en el idioma vigente (no el
            // nombre del tipo de C++). Los scripts muestran su propio nombre.
            std::string compName;
            if (Script* script = dynamic_cast<Script*>(componenteReal)) {
                std::string nombreScript = script->nombreParaMostrar();
                if (nombreScript.empty()) nombreScript = Localizacion::tr(Texto::CompScript);
                char titulo[256];
                std::snprintf(titulo, sizeof(titulo), Localizacion::tr(Texto::ScriptConNombre),
                              nombreScript.c_str());
                compName = titulo;
            } else {
                std::string tipo = comp->getTipoComponente();
                if (tipo.empty() && componenteReal) tipo = demangle(typeid(*componenteReal).name());
                const DescriptorComponente* d = CatalogoComponentes::instancia().buscar(tipo);
                compName = d ? Localizacion::tr(d->texto) : tipo;
            }
            if (compName.empty()) compName = Localizacion::tr(Texto::Componente);
            // Cada componente es una caja: cabecera con flecha, icono, casilla
            // de activo (si el componente la tiene), nombre en negrita y menu
            // de tres puntos; debajo, el panel del componente.
            SettingsScript* scriptSettings =
                dynamic_cast<SettingsScript*>(comp);
            const DescriptorComponente* descriptor =
                CatalogoComponentes::instancia().buscar(comp->getTipoComponente());
            const bool soloRaiz = descriptor && descriptor->soloRaiz;
            Widgets::OpcionesCaja opciones;
            if (resolutorIconos_)
                opciones.icono = resolutorIconos_->iconoPara(comp->getTipoComponente());
            bool activo = true;
            if (comp->tieneActivoEnCabecera()) {
                activo = comp->activoEnCabecera();
                opciones.activo = &activo;
            }
            opciones.forzarAbierta = scriptSettings && scriptSettings->estaEditandoNombre();
            // Foto antes de la cabecera: la casilla de activo tambien se copia.
            GestorComandos* gestorComandos = editor ? editor->getGestorComandos() : nullptr;
            const std::size_t comandosAntes = gestorComandos ? gestorComandos->cantidadDeshacer() : 0;
            if (multiple) replicador_.antes(*componenteReal, claveComp);
            // ID fijo: plegar un componente no se pierde al cambiar de idioma.
            const Widgets::ResultadoCaja caja =
                Widgets::comenzarCaja(compName.c_str(), "##caja", opciones);
            if (caja.cambioActivo) {
                comp->fijarActivoEnCabecera(activo);
                object->setDirty(true);
            }
            const bool open = caja.abierta;
            // Desplegado y con foco retenido: el objeto no pierde la seleccion
            // por un clic en la escena hasta que se pliegue el panel.
            if (open && comp->retieneFoco() && editor) editor->retenerFoco();

            // El menu se abre con clic derecho en la cabecera o con los tres
            // puntos.
            if (!soloRaiz && caja.abrirMenu) ImGui::OpenPopup("ComponentContext");
            Widgets::comenzarEstiloMenus();
            if (!soloRaiz && ImGui::BeginPopupContextItem(
                    "ComponentContext",
                    ImGuiPopupFlags_MouseButtonRight)) {
                if (!multiple) {
                if (scriptSettings &&
                    Widgets::opcionMenu(Localizacion::etiqueta(Texto::RenombrarComponente).c_str()))
                    scriptSettings->iniciarEdicionNombre();
                PortapapelesComponente& portapapeles =
                    PortapapelesComponente::instancia();
                if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::CopiarComponente).c_str()))
                    portapapeles.copiar(*componenteReal);
                const bool puedePegarValores =
                    portapapeles.coincideTipo(*componenteReal);
                if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::PegarValoresComponente).c_str(),
                                        ImTextureID_Invalid, nullptr, false, puedePegarValores)) {
                    pegarValoresDestino = componenteReal;
                }
                const bool puedePegarNuevo =
                    object && portapapeles.puedePegarComoNuevo(*object);
                if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::PegarComponenteComoNuevo).c_str(),
                                        ImTextureID_Invalid, nullptr, false, puedePegarNuevo)) {
                    pegarComoNuevo = true;
                }
                ImGui::Separator();
                const bool esPrimero = position == listaDESettingsComponent->first();
                const bool esUltimo = position == listaDESettingsComponent->last();
                if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::SubirComponente).c_str(),
                                        ImTextureID_Invalid, nullptr, false, !esPrimero)) {
                    componenteAMover = comp;
                    direccionMovimiento = -1;
                }
                if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::BajarComponente).c_str(),
                                        ImTextureID_Invalid, nullptr, false, !esUltimo)) {
                    componenteAMover = comp;
                    direccionMovimiento = 1;
                }
                ImGui::Separator();
                }
                if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::EliminarComponente).c_str())) {
                    Component* target = comp->getComponent();
                    // Por el gestor: Ctrl+Z restaura el componente quitado.
                    if (multiple && editor)
                        quitarEnSeleccion(claveComp, todos);
                    else if (target && editor && editor->getGestorComandos())
                        editor->getGestorComandos()->ejecutar(
                            std::make_unique<QuitarComponenteComando>(
                                editor, object,
                                demangle(typeid(*target).name()),
                                editor->getScene()));
                    else if (editor)
                        editor->removeComponent(object, target);
                    else
                        object->deleteComponent(target);
                    componenteABorrar = comp;
                    ImGui::EndPopup();
                    Widgets::terminarEstiloMenus();
                    Widgets::terminarCaja();
                    ImGui::PopID();
                    break;
                }
                ImGui::EndPopup();
            }
            Widgets::terminarEstiloMenus();

            if (!multiple && ImGui::BeginDragDropSource(
                    ImGuiDragDropFlags_SourceNoHoldToOpenOthers)) {
                ArrastreComponente::Payload datosArrastre;
                datosArrastre.settings = comp;
                if (!esRaiz && !soloRaiz && object && componenteReal) {
                    datosArrastre.origenObjetoId = object->getId();
                    datosArrastre.componente = componenteReal;
                }
                std::snprintf(datosArrastre.nombreVisible,
                              sizeof(datosArrastre.nombreVisible), "%s",
                              compName.c_str());
                ImGui::SetDragDropPayload(ArrastreComponente::kPayload,
                                          &datosArrastre, sizeof(datosArrastre));
                ImGui::Text("%s", compName.c_str());
                ImGui::EndDragDropSource();
            }

            if (!multiple && ImGui::BeginDragDropTarget()) {
                if (const ImGuiPayload* payload =
                        ImGui::AcceptDragDropPayload(ArrastreComponente::kPayload)) {
                    if (payload->Data &&
                        payload->DataSize == sizeof(ArrastreComponente::Payload)) {
                        ArrastreComponente::Payload datosArrastre;
                        std::memcpy(&datosArrastre, payload->Data,
                                    sizeof(datosArrastre));
                        SettingsComponent* draggedComp = datosArrastre.settings;
                        auto posA =
                            listaDESettingsComponent->whatElementPosition(
                                draggedComp);
                        auto posB = listaDESettingsComponent->whatElementPosition(
                            comp);
                        if (posA && posB && posA != posB) {
                            listaDESettingsComponent->swapPositions(posA, posB);
                        }
                    }
                }
                ImGui::EndDragDropTarget();
            }
            // Archivo soltado sobre la cabecera del componente: se aplica al
            // objeto inspeccionado al terminar el recorrido (agregar un componente
            // ahora invalidaria la lista que se esta iterando).
            if (ImGui::BeginDragDropTarget()) {
                if (const ImGuiPayload* payload =
                        ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
                    if (payload->Data)
                        archivoSoltado_ = static_cast<const char*>(payload->Data);
                }
                ImGui::EndDragDropTarget();
            }

            if (open) {
                comp->setMostrarVisualesDepuracion(
                    mostrarVisualesDepuracion_);
                EntornoPanel contexto;
                contexto.editor = editor;
                contexto.objeto = object;
                contexto.iconos = iconosGUI_;
                contexto.archivos = archivos_;
                comp->fijarContexto(contexto);
                const std::uint64_t edicionesAntes = Widgets::contadorEdiciones();
                comp->showDataComponent();
                if (Widgets::contadorEdiciones() != edicionesAntes) {
                    object->setDirty(true);
                }
                if (multiple && !EdicionMultiple::tieneVariables(claveComp))
                    ImGui::TextDisabled("%s", Localizacion::tr(Texto::SoloEnPrincipal));
            }
            Widgets::terminarCaja();
            if (multiple) {
                EditorController* ed = editor;
                const std::size_t cambios = replicador_.despues(
                    *componenteReal, otros, [ed](GameObject& o) {
                        o.setDirty(true);
                        if (ed && o.getComponent<RigidBody>()) ed->refreshRigidBody(&o);
                    });
                if (cambios > 0 && !edicionMultipleAbierta_) {
                    edicionMultipleAbierta_ = true;
                    comandosAlEmpezar_ = comandosAntes;
                }
            }

            ImGui::PopID();
            position = (position != listaDESettingsComponent->last())
                           ? listaDESettingsComponent->next(position)
                           : nullptr;
        }
    }

    iterandoComponentes = false;
    // Se cierra al soltar el control (un arrastre se replica en vivo y se
    // deshace de una vez) o si la seleccion cambio a mitad de la edicion.
    if (replicador_.hayPendiente() && (!multiple || !ImGui::IsAnyItemActive()))
        cerrarEdicionMultiple();

    auto ejecutarAgregarComponente =
        [&](std::unique_ptr<Component> componente) {
            if (!componente || !object || !editor) return;
            if (GestorComandos* comandos = editor->getGestorComandos())
                comandos->ejecutar(
                    std::make_unique<AgregarComponenteComando>(
                        editor, object, std::move(componente),
                        editor->getScene()));
            else
                editor->addComponent(object, std::move(componente));
        };

    auto ejecutarPegarValores = [&](Component* destinoComp) {
        PortapapelesComponente& portapapeles = PortapapelesComponente::instancia();
        if (!destinoComp || !object || !portapapeles.coincideTipo(*destinoComp)) return;
        std::vector<char> antes;
        if (!PortapapelesComponente::capturarBytes(*destinoComp, antes)) return;
        const std::vector<char> despues = portapapeles.bytes();
        const std::string tipoComp = portapapeles.tipo();
        EditorController* ed = editor;
        GameObject* obj = object;
        int indiceEnTipo = 0;
        if (ListaDE<Component*>* comps = obj->getComponents(); comps && !comps->isEmpty()) {
            Position<Component*>* pc = comps->first();
            while (pc != nullptr) {
                Component* c = pc->getElement();
                if (c == destinoComp) break;
                if (c && nombreSimpleTipo(typeid(*c)) == tipoComp) ++indiceEnTipo;
                pc = (pc != comps->last()) ? comps->next(pc) : nullptr;
            }
        }
        auto localizar = CambioPanel::localizador(
            ed, obj, destinoComp, [tipoComp, indiceEnTipo](GameObject* o) -> Component* {
                if (!o || !o->getComponents() || o->getComponents()->isEmpty()) return nullptr;
                int vistos = 0;
                Position<Component*>* pc = o->getComponents()->first();
                while (pc != nullptr) {
                    Component* c = pc->getElement();
                    if (c && nombreSimpleTipo(typeid(*c)) == tipoComp) {
                        if (vistos == indiceEnTipo) return c;
                        ++vistos;
                    }
                    pc = (pc != o->getComponents()->last()) ? o->getComponents()->next(pc) : nullptr;
                }
                return o->getComponentByName(tipoComp);
            });
        const int idObj = obj ? obj->getId() : 0;
        auto aplicar = [ed, obj, idObj, localizar](const std::vector<char>& datos) {
            Component* c = localizar();
            if (!c) return;
            GameObject* dueno = (ed && ed->getScene() && idObj > 0)
                                    ? ed->getScene()->getObjectByID(idObj)
                                    : obj;
            if (!dueno) return;
            if (ed)
                ed->aplicarBytesComponente(dueno, c, datos);
            else if (PortapapelesComponente::aplicarBytes(*c, *dueno, datos))
                dueno->setDirty(true);
        };
        CambioPanel::ejecutar(ed, "Pegar valores del componente",
                              [aplicar, despues]() { aplicar(despues); },
                              [aplicar, antes]() { aplicar(antes); });
    };

    if (pegarValoresDestino && !componenteABorrar) {
        ejecutarPegarValores(pegarValoresDestino);
    }
    if (pegarComoNuevo && !componenteABorrar && object) {
        if (std::unique_ptr<Component> copia =
                PortapapelesComponente::instancia().crearCopiaPara(*object)) {
            ejecutarAgregarComponente(std::move(copia));
            reconciliarComponentes();
        }
    }

    if (componenteAMover && !componenteABorrar) {
        auto pos = listaDESettingsComponent->whatElementPosition(componenteAMover);
        if (pos) {
            Position<SettingsComponent*>* otra = nullptr;
            if (direccionMovimiento < 0 && pos != listaDESettingsComponent->first())
                otra = listaDESettingsComponent->prev(pos);
            else if (direccionMovimiento > 0 && pos != listaDESettingsComponent->last())
                otra = listaDESettingsComponent->next(pos);
            if (otra) listaDESettingsComponent->swapPositions(pos, otra);
        }
    }

    // Boton para agregar componentes; el mismo menu sale con clic derecho en
    // un lugar vacio del inspector.
    bool abrirMenuAgregar = false;
    ImVec2 posMenuAgregar;
    float anchoMenuAgregar = 0.0f;
    if (object && editor && !esRaiz) {
        ImGui::Dummy(ImVec2(0.0f, Ui::px(4.0f)));
        if (Widgets::botonAncho(Localizacion::etiqueta(Texto::AgregarComponente).c_str())) {
            abrirMenuAgregar = true;
            posMenuAgregar = ImVec2(ImGui::GetItemRectMin().x, ImGui::GetItemRectMax().y);
            anchoMenuAgregar = ImGui::GetItemRectSize().x;
        }
    }

    // Toda la ventana es destino de archivos: los campos de cada panel tienen
    // su propio destino y, como ImGui entrega el payload al destino mas chico
    // bajo el mouse, este solo recibe lo que se suelta fuera de ellos.
    if (object && !esRaiz) {
        ImGuiWindow* ventana = ImGui::GetCurrentWindow();
        if (ImGui::BeginDragDropTargetCustom(ventana->InnerRect,
                                             ImGui::GetID("##InspectorDropArchivo"))) {
            if (const ImGuiPayload* payload =
                    ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
                if (payload->Data)
                    archivoSoltado_ = static_cast<const char*>(payload->Data);
            }
            ImGui::EndDragDropTarget();
        }
    }
    if (!archivoSoltado_.empty()) {
        const std::string ruta = std::move(archivoSoltado_);
        archivoSoltado_.clear();
        if (object && editor) {
            const ArrastreArchivos::Resultado r =
                ArrastreArchivos::aplicarAObjeto(*editor, *object, ruta);
            if (!r.ok)
                std::cerr << "[Inspector] " << ruta << ": " << r.mensaje << std::endl;
            else if (r.objeto && r.objeto != object)
                editor->selectObject(r.objeto);
        }
    }

    // Procesar borrado diferido fuera de la iteracion
    if (componenteABorrar) {
        // El componente ya se libero: reconciliar purga el panel huerfano y
        // crea los que falten, sin descartar el estado del resto de paneles.
        componenteABorrar = nullptr;
        reconciliarComponentes();
    }

    // Menu contextual en area vacia del inspector: agregar componente
    if (abrirMenuAgregar) {
        ImGui::OpenPopup("InspectorAddComponentPopup");
        ImGui::SetNextWindowPos(posMenuAgregar);
        ImGui::SetNextWindowSizeConstraints(ImVec2(anchoMenuAgregar, 0.0f), ImVec2(FLT_MAX, FLT_MAX));
    }
    Widgets::comenzarEstiloMenus();
    if (!esRaiz && ImGui::BeginPopupContextWindow(
            "InspectorAddComponentPopup",
            ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {
        if (object && editor) {
            // Pegar componente copiado directamente desde clic derecho en el
            // area vacia del inspector (como nuevo o sobrescribiendo valores).
            PortapapelesComponente& portapapeles = PortapapelesComponente::instancia();
            if (!multiple && portapapeles.tieneDatos()) {
                const DescriptorComponente* descClip =
                    CatalogoComponentes::instancia().buscar(portapapeles.tipo());
                const std::string nombreClip =
                    descClip ? Localizacion::tr(descClip->texto) : portapapeles.tipo();
                const ImTextureID iconoClip =
                    resolutorIconos_ ? resolutorIconos_->iconoPara(portapapeles.tipo())
                                     : ImTextureID_Invalid;
                const bool puedeNuevo = portapapeles.puedePegarComoNuevo(*object);
                Component* existente = object->getComponentByName(portapapeles.tipo());
                if (puedeNuevo) {
                    const std::string label =
                        std::string(Localizacion::tr(Texto::PegarComponente)) +
                        " (" + nombreClip + ")###PegarCompNuevo";
                    if (Widgets::opcionMenu(label.c_str(), iconoClip)) {
                        if (std::unique_ptr<Component> copia =
                                portapapeles.crearCopiaPara(*object)) {
                            ejecutarAgregarComponente(std::move(copia));
                        }
                    }
                } else if (existente) {
                    const std::string label =
                        std::string(Localizacion::tr(Texto::PegarValoresComponente)) +
                        " (" + nombreClip + ")###PegarCompValores";
                    if (Widgets::opcionMenu(label.c_str(), iconoClip)) {
                        ejecutarPegarValores(existente);
                    }
                } else {
                    const std::string label =
                        std::string(Localizacion::tr(Texto::PegarComponente)) +
                        " (" + nombreClip + ")###PegarCompBloqueado";
                    Widgets::opcionMenu(label.c_str(), iconoClip, nullptr, false, false);
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
                        if (descClip && descClip->esCollider &&
                            object->getComponent<Collider>() != nullptr) {
                            ImGui::SetTooltip("Este objeto ya tiene un colisionador");
                        } else if (descClip && !descClip->requisito.empty()) {
                            ImGui::SetTooltip("%s", descClip->requisito.c_str());
                        }
                    }
                }
                ImGui::Separator();
            }

            // El catalogo define que componentes existen, en que dimension
            // aplican, que requisitos piden y en que submenu se agrupan. El
            // menu solo filtra y dibuja; agregar un componente nuevo no toca
            // este bloque.
            const DimensionProyecto dimension = dimensionProyecto();
            const std::vector<DescriptorComponente>& descriptores =
                CatalogoComponentes::instancia().descriptores();

            auto visible = [&](const DescriptorComponente& d) {
                if (d.soloRaiz) return false;
                if (!dimensionesIncluyen(d.dimensiones, dimension)) return false;
                if (d.prerequisito && !d.prerequisito(*object)) return false;
                return true;
            };
            auto dibujarItems = [&](const std::string& submenu) {
                for (const DescriptorComponente& d : descriptores) {
                    if (d.submenu != submenu) continue;
                    if (!visible(d)) continue;
                    // Con varios objetos se agrega a los que lo admiten.
                    bool permitido = false;
                    for (GameObject* o : multiple ? todos : std::vector<GameObject*>{object})
                        permitido = permitido ||
                                    (o && CatalogoComponentes::instancia().puedeAgregar(*o, d.nombre));
                    const ImTextureID iconoComp =
                        resolutorIconos_ ? resolutorIconos_->iconoPara(d.nombre)
                                         : ImTextureID_Invalid;
                    if (Widgets::opcionMenu(Localizacion::etiqueta(d.texto).c_str(),
                                            iconoComp, nullptr, false, permitido)) {
                        if (multiple)
                            agregarEnSeleccion(d, todos);
                        else if (d.crear)
                            ejecutarAgregarComponente(d.crear(*object));
                    }
                    if (!permitido &&
                        ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
                        ImGui::SetTooltip(
                            "%s", d.esCollider
                                      ? "Este objeto ya tiene un colisionador"
                                      : "Este objeto ya tiene este componente");
                    }
                }
            };

            dibujarItems(std::string());
            // Submenus en orden de aparicion, omitiendo los que no tienen
            // ningun item visible para la dimension vigente.
            std::vector<std::string> submenus;
            for (const DescriptorComponente& d : descriptores) {
                if (d.submenu.empty()) continue;
                if (std::find(submenus.begin(), submenus.end(), d.submenu) ==
                    submenus.end())
                    submenus.push_back(d.submenu);
            }
            for (const std::string& submenu : submenus) {
                bool hayItemVisible = false;
                Texto textoSubmenu = Texto::Componente;
                for (const DescriptorComponente& d : descriptores) {
                    if (d.submenu == submenu) textoSubmenu = d.textoSubmenu;
                    if (d.submenu == submenu && visible(d)) {
                        hayItemVisible = true;
                        break;
                    }
                }
                if (!hayItemVisible) continue;
                // El submenu se identifica por su clave interna, no por el
                // texto: cambiar de idioma no lo cierra.
                const std::string tituloSubmenu =
                    std::string(Localizacion::tr(textoSubmenu)) + "###" + submenu;
                if (ImGui::BeginMenu(tituloSubmenu.c_str())) {
                    dibujarItems(submenu);
                    ImGui::EndMenu();
                }
            }
        }
        ImGui::EndPopup();
    }
    Widgets::terminarEstiloMenus();
}

void SettingsObjectInterface::endGUI() {
    ImGui::PopID();
    ImGui::End();
    Widgets::terminarEstilo();
}

void SettingsObjectInterface::printGUI() {
    if (stateGUI) {
        initGUI();
        contentGUI();
        endGUI();
    }
}
