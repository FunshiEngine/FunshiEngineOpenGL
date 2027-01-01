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
#include "SceneObjectTreeDetalle.h"
#include "../../Localizacion/Localizacion.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"

using Localizacion::Texto;

void SceneObjectTree::dibujarDialogosModales() {
    if (dialogoActivo == DialogoTipo::Ninguno || !objetoEnDialogo) return;

    // Dialogo Cambiar ID
    if (dialogoActivo == DialogoTipo::CambiarID) {
        if (dialogoRecienAbierto) {
            ImGui::OpenPopup("###DialogoCambiarID");
            dialogoRecienAbierto = false;
        }
        if (Widgets::comenzarModal(
                Localizacion::etiqueta(Texto::DialogoCambiarID, "###DialogoCambiarID").c_str())) {
            if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
            ImGui::Text(Localizacion::tr(Texto::NuevoIDPara), objetoEnDialogo->inputName);
            ImGui::SetNextItemWidth(Ui::px(260.0f));
            const bool enter = ImGui::InputText(
                "##id", bufferDialogo, sizeof(bufferDialogo),
                ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_EnterReturnsTrue);
            if (!errorDialogoId_.empty()) {
                ImGui::Spacing();
                ImGui::TextColored(TemaEditor::color(TemaEditor::RolColor::Error), "%s",
                                   errorDialogoId_.c_str());
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            const bool confirmado =
                Widgets::botonPrincipal(Localizacion::etiqueta(Texto::Aceptar).c_str(),
                                        Ui::px(120, 0)) ||
                enter;
            ImGui::SameLine();
            const bool cancelado =
                ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0)) ||
                ImGui::IsKeyPressed(ImGuiKey_Escape, false);
            // Con un id que ya usa otro objeto el modal sigue abierto, con el
            // motivo a la vista y el texto en el campo para corregirlo.
            bool idRepetido = false;
            if (confirmado) {
                int nuevoId = std::atoi(bufferDialogo);
                const bool esRaiz = objetoEnDialogo->getParentEntity() == nullptr;
                if (nuevoId > 0 || (esRaiz && nuevoId >= 0)) {
                    // El registro mantiene el indice por id y rechaza ids
                    // repetidos; un objeto que ya no esta registrado cierra
                    // el dialogo sin cambios.
                    bool aplicado = false;
                    if (scene) {
                        aplicado = scene->cambiarId(objetoEnDialogo, nuevoId);
                        idRepetido = !aplicado && scene->contains(objetoEnDialogo);
                    } else {
                        objetoEnDialogo->setId(nuevoId);
                        aplicado = true;
                    }
                    if (aplicado) {
                        if (events)
                            events->publish({SceneEventType::ComponentChanged,
                                             objetoEnDialogo->getHandle(),
                                             ObjetoHandle{},
                                             objetoEnDialogo->getId()});
                    } else if (idRepetido) {
                        char aviso[256];
                        std::snprintf(aviso, sizeof(aviso), Localizacion::tr(Texto::IdEnUso),
                                      nuevoId);
                        errorDialogoId_ = aviso;
                    }
                }
            }
            if (cancelado || (confirmado && !idRepetido)) {
                errorDialogoId_.clear();
                dialogoActivo = DialogoTipo::Ninguno;
                objetoEnDialogo = nullptr;
                ImGui::CloseCurrentPopup();
            }
            Widgets::terminarModal();
        }
    }

    // Dialogo Renombrar
    if (dialogoActivo == DialogoTipo::Renombrar) {
        if (dialogoRecienAbierto) {
            ImGui::OpenPopup("###DialogoRenombrar");
        }
        if (Widgets::comenzarModal(
                Localizacion::etiqueta(Texto::DialogoRenombrar, "###DialogoRenombrar").c_str())) {
            if (dialogoRecienAbierto) {
                ImGui::SetKeyboardFocusHere();
                dialogoRecienAbierto = false;
            }
            ImGui::Text("%s", Localizacion::tr(Texto::NuevoNombre));
            ImGui::SetNextItemWidth(Ui::px(260.0f));
            bool enterPresionado = ImGui::InputText(
                "##nombre", bufferDialogo, sizeof(bufferDialogo),
                ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            bool confirmado =
                Widgets::botonPrincipal(Localizacion::etiqueta(Texto::Aceptar).c_str(),
                                        Ui::px(120, 0));
            ImGui::SameLine();
            bool cancelado =
                ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0)) ||
                ImGui::IsKeyPressed(ImGuiKey_Escape, false);
            if (confirmado || cancelado || enterPresionado) {
                if ((confirmado || enterPresionado) && bufferDialogo[0] != '\0') {
                    std::snprintf(objetoEnDialogo->inputName,
                                  sizeof(objetoEnDialogo->inputName), "%s",
                                  bufferDialogo);
                    if (events)
                        events->publish({SceneEventType::ComponentChanged,
                                         objetoEnDialogo->getHandle(),
                                         ObjetoHandle{},
                                         objetoEnDialogo->getId()});
                }
                dialogoActivo = DialogoTipo::Ninguno;
                objetoEnDialogo = nullptr;
                ImGui::CloseCurrentPopup();
            }
            Widgets::terminarModal();
        }
    }

    // Dialogo Eliminar (soporta 1 objeto o seleccion multiple en grupo)
    if (dialogoActivo == DialogoTipo::Eliminar) {
        if (dialogoRecienAbierto) {
            ImGui::OpenPopup("###DialogoEliminar");
            dialogoRecienAbierto = false;
        }
        if (Widgets::comenzarModal(
                Localizacion::etiqueta(Texto::DialogoEliminar, "###DialogoEliminar").c_str())) {
            if (objetosEnDialogoEliminar_.size() > 1) {
                ImGui::Text("Eliminar %zu objetos seleccionados?",
                            objetosEnDialogoEliminar_.size());
            } else if (objetoEnDialogo) {
                ImGui::Text(Localizacion::tr(Texto::EliminarID),
                            objetoEnDialogo->inputName, objetoEnDialogo->getId());
            }
            // El borrado va por BorrarObjetoComando / ComandoAgrupado: se deshace con Ctrl+Z.
            ImGui::TextDisabled("%s", Localizacion::tr(Texto::PuedeDeshacerseConCtrlZ));
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (Widgets::botonPrincipal(Localizacion::etiqueta(Texto::Eliminar).c_str(),
                                        Ui::px(120, 0))) {
                renombrando = nullptr;
                if (!objetosEnDialogoEliminar_.empty()) {
                    objetosAEliminar_ = resolverObjetos(objetosEnDialogoEliminar_);
                } else if (objetoEnDialogo) {
                    objetosAEliminar_ = {objetoEnDialogo};
                }
                dialogoActivo = DialogoTipo::Ninguno;
                objetoEnDialogo = nullptr;
                objetosEnDialogoEliminar_.clear();
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0)) ||
                ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
                dialogoActivo = DialogoTipo::Ninguno;
                objetoEnDialogo = nullptr;
                objetosEnDialogoEliminar_.clear();
                ImGui::CloseCurrentPopup();
            }
            Widgets::terminarModal();
        }
    }

    // Dialogo Vaciar escena: quita todos los objetos de la raiz en un solo
    // paso de deshacer.
    if (dialogoActivo == DialogoTipo::VaciarEscena) {
        if (dialogoRecienAbierto) {
            ImGui::OpenPopup("###DialogoVaciarEscena");
            dialogoRecienAbierto = false;
        }
        if (Widgets::comenzarModal(
                Localizacion::etiqueta(Texto::VaciarEscena, "###DialogoVaciarEscena").c_str())) {
            ImGui::Text(Localizacion::tr(Texto::ConfirmarVaciarEscena),
                        nombreEscenaVisible().c_str());
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (Widgets::botonPrincipal(Localizacion::etiqueta(Texto::VaciarEscena).c_str(),
                                        Ui::px(140, 0))) {
                vaciarEscenaPendiente_ = true;
                dialogoActivo = DialogoTipo::Ninguno;
                objetoEnDialogo = nullptr;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0)) ||
                ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
                dialogoActivo = DialogoTipo::Ninguno;
                objetoEnDialogo = nullptr;
                ImGui::CloseCurrentPopup();
            }
            Widgets::terminarModal();
        }
    }

    // Dialogo Crear Prefab
    if (dialogoActivo == DialogoTipo::CrearPrefab) {
        if (dialogoRecienAbierto) {
            ImGui::OpenPopup("###DialogoCrearPrefab");
            dialogoRecienAbierto = false;
        }
        if (Widgets::comenzarModal(
                Localizacion::etiqueta(Texto::DialogoCrearPrefab, "###DialogoCrearPrefab").c_str())) {
            if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
            ImGui::Text("%s", Localizacion::tr(Texto::NombreDelPrefab));
            ImGui::SetNextItemWidth(Ui::px(260.0f));
            const bool enter = ImGui::InputText(
                "##NombrePrefab", bufferDialogo, sizeof(bufferDialogo),
                ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            const bool confirmado =
                Widgets::botonPrincipal(Localizacion::etiqueta(Texto::Crear).c_str(),
                                        Ui::px(120, 0)) ||
                enter;
            ImGui::SameLine();
            const bool cancelado =
                ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0)) ||
                ImGui::IsKeyPressed(ImGuiKey_Escape, false);
            if (confirmado) {
                if (bufferDialogo[0] != '\0' && editor && editor->getPrefabLibrary()) {
                    editor->getPrefabLibrary()->crearPrefab(bufferDialogo, objetoEnDialogo, editor);
                }
            }
            if (confirmado || cancelado) {
                dialogoActivo = DialogoTipo::Ninguno;
                objetoEnDialogo = nullptr;
                ImGui::CloseCurrentPopup();
            }
            Widgets::terminarModal();
        }
    }
}

void SceneObjectTree::applyDeferredOperations() {
    GestorComandos* comandos =
        editor ? editor->getGestorComandos() : nullptr;
    if (objetoAReParentar && objetoPadreNuevo && editor && comandos) {
        std::vector<GameObject*> candidatos;
        if (editor->cantidadSeleccion() > 1 &&
            editor->estaSeleccionado(objetoAReParentar)) {
            candidatos = editor->seleccionSinDescendientes();
        } else {
            candidatos.push_back(objetoAReParentar);
        }
        std::vector<GameObject*> validos;
        for (GameObject* obj : candidatos) {
            if (!obj || !scene || !scene->contains(obj) ||
                obj == objetoPadreNuevo ||
                obj->getParentEntity() == objetoPadreNuevo ||
                esDescendiente(objetoPadreNuevo, obj)) {
                continue;
            }
            validos.push_back(obj);
        }
        if (validos.size() == 1) {
            comandos->ejecutar(std::make_unique<ReparentarComando>(
                editor, validos[0], objetoPadreNuevo, scene));
        } else if (validos.size() > 1) {
            auto grupo = std::make_unique<ComandoAgrupado>("Reparentar objetos");
            for (GameObject* obj : validos) {
                grupo->agregar(std::make_unique<ReparentarComando>(
                    editor, obj, objetoPadreNuevo, scene));
            }
            comandos->ejecutar(std::move(grupo));
        }
    }
    objetoAReParentar = nullptr;
    objetoPadreNuevo = nullptr;

    // Archivo soltado sobre una fila: se aplica al objeto de esa fila.
    if (!archivoSoltado_.empty() && objetoDestinoArchivo_ && editor &&
        scene && scene->contains(objetoDestinoArchivo_)) {
        const ArrastreArchivos::Resultado r = ArrastreArchivos::aplicarAObjeto(
            *editor, *objetoDestinoArchivo_, archivoSoltado_);
        if (r.ok && r.objeto) editor->selectObject(r.objeto);
        else std::cerr << "[SceneObjectTree] " << archivoSoltado_ << ": " << r.mensaje << std::endl;
    }
    archivoSoltado_.clear();
    objetoDestinoArchivo_ = nullptr;

    // Componente arrastrado desde el Inspector y soltado sobre un GameObject:
    // se clona y se asigna al destino con soporte de deshacer (Ctrl+Z).
    if (componenteSoltado_ && objetoDestinoComponente_ && editor && scene &&
        scene->contains(objetoDestinoComponente_) &&
        objetoDestinoComponente_ != scene->getRoot()) {
        GameObject* origen = scene->getObjectByID(origenObjetoComponente_);
        GameObject* destino = objetoDestinoComponente_;
        Component* comp = componenteSoltado_;
        ListaDE<Component*>* listaOrigen = origen ? origen->getComponents() : nullptr;
        if (origen && origen != destino && listaOrigen &&
            listaOrigen->isElement(comp)) {
            const std::string tipo = nombreSimpleTipo(typeid(*comp));
            const DescriptorComponente* desc =
                CatalogoComponentes::instancia().buscar(tipo);
            const bool bloqueadoPorRaiz = desc && desc->soloRaiz;
            const bool cumplePrerequisito =
                !desc || !desc->prerequisito || desc->prerequisito(*destino);
            if (!bloqueadoPorRaiz && cumplePrerequisito) {
                if (tipo == "Transform") {
                    Transform* tOrigen = dynamic_cast<Transform*>(comp);
                    Transform* tDestino = destino->getComponent<Transform>();
                    if (tOrigen && tDestino) {
                        const float* p = tOrigen->getTranslatef();
                        const float* r = tOrigen->getRotatef();
                        const float* s = tOrigen->getScalef();
                        if (comandos) {
                            auto cmd = std::make_unique<TransformComando>(
                                editor, destino, scene);
                            cmd->setNuevoEstado(p[0], p[1], p[2], r[0], r[1],
                                                r[2], r[3], s[0], s[1], s[2]);
                            comandos->ejecutar(std::move(cmd));
                        } else {
                            tDestino->setTranslatef(p[0], p[1], p[2]);
                            tDestino->setRotatef(r[0], r[1], r[2], r[3]);
                            tDestino->setScalef(s[0], s[1], s[2]);
                            if (RigidBody* rb = destino->getComponent<RigidBody>())
                                rb->syncGameObjectToPhysics();
                            if (events)
                                events->publish({SceneEventType::ComponentChanged,
                                                 destino->getHandle(),
                                                 ObjetoHandle{},
                                                 destino->getId()});
                        }
                    }
                } else {
                    std::unique_ptr<Component> clon =
                        ClonadorObjetos::clonarComponente(comp, *destino);
                    if (clon) {
                        if (Model* modelo = dynamic_cast<Model*>(clon.get())) {
                            modelo->setAssetManager(editor->getAssetManager());
                        }
                        const bool repetible = (tipo == "Script");
                        if (!repetible && destino->hasComponent(tipo)) {
                            if (comandos) {
                                comandos->ejecutar(
                                    std::make_unique<QuitarComponenteComando>(
                                        editor, destino, tipo, scene));
                            } else if (Component* prev =
                                           destino->getComponentByName(tipo)) {
                                editor->removeComponent(destino, prev);
                            }
                        }
                        if (comandos) {
                            comandos->ejecutar(
                                std::make_unique<AgregarComponenteComando>(
                                    editor, destino, std::move(clon), scene));
                        } else {
                            editor->addComponent(destino, std::move(clon));
                        }
                    }
                }
            }
        }
    }
    origenObjetoComponente_ = -1;
    componenteSoltado_ = nullptr;
    objetoDestinoComponente_ = nullptr;

    if (crearSimplePendiente_ || crearUiPendiente_) {
        const bool simple = crearSimplePendiente_;
        const bool ui = crearUiPendiente_;
        const MenuCrearInterfaz::ElementoUI elementoUi = elementoUiPendiente_;
        GameObject* padre = padreCreacionPendiente_;
        crearSimplePendiente_ = false;
        crearUiPendiente_ = false;
        padreCreacionPendiente_ = nullptr;

        if (editor && scene) {
            GameObject* raiz = scene->getRoot();
            if (!padre || !scene->contains(padre)) padre = raiz;

            auto expandirAncestros = [this, raiz](GameObject* hijo) {
                for (Entity* p = hijo ? hijo->getParentEntity() : nullptr; p;
                     p = p->getParentEntity()) {
                    GameObject* go = dynamic_cast<GameObject*>(p);
                    if (go && go != raiz) {
                        openNodeIds_.insert(go->getId());
                        sincronizarAperturaImGui_ = true;
                    }
                }
            };

            if (simple && comandos) {
                auto comando = std::make_unique<CrearObjetoComando>(
                    editor, scene,
                    GameObjectFactory::createSimpleObject(raiz),
                    padre);
                CrearObjetoComando* cmd = comando.get();
                comandos->ejecutar(std::move(comando));
                if (GameObject* creado = scene->getObjectByID(cmd->idCreado())) {
                    expandirAncestros(creado);
                    editor->selectObject(creado);
                    anclaSeleccion_ = creado->getHandle();
                }
            } else if (ui) {
                if (GameObject* creado = MenuCrearInterfaz::crear(
                        editor, scene, elementoUi, padre, true)) {
                    expandirAncestros(creado);
                    anclaSeleccion_ = creado->getHandle();
                }
            }
        }
    }

    if (!objetosADesanidar_.empty()) {
        std::vector<GameObject*> pendientes = std::move(objetosADesanidar_);
        objetosADesanidar_.clear();
        GameObject* raiz = scene ? scene->getRoot() : nullptr;
        if (editor && comandos && raiz) {
            std::vector<GameObject*> validos;
            for (GameObject* obj : pendientes) {
                if (obj && scene->contains(obj) && esCandidatoADesanidar(obj, raiz)) {
                    validos.push_back(obj);
                }
            }
            if (validos.size() == 1) {
                comandos->ejecutar(std::make_unique<ReparentarComando>(
                    editor, validos[0], raiz, scene));
            } else if (validos.size() > 1) {
                auto grupo = std::make_unique<ComandoAgrupado>("Desanidar objetos");
                for (GameObject* obj : validos) {
                    grupo->agregar(std::make_unique<ReparentarComando>(
                        editor, obj, raiz, scene));
                }
                comandos->ejecutar(std::move(grupo));
            }
        }
    }

    if (vaciarEscenaPendiente_) {
        vaciarEscenaPendiente_ = false;
        if (editor && comandos && scene) {
            renombrando = nullptr;
            objetoSeleccionPendiente = nullptr;
            objetosCopiados_.clear();
            cortePendiente = false;
            objetosAPegar_.clear();
            openNodeIds_.clear();
            comandos->ejecutar(std::make_unique<LimpiarEscenaComando>(editor, scene));
        }
    }

    if (!objetosAEliminar_.empty()) {
        std::vector<GameObject*> pendientes = std::move(objetosAEliminar_);
        objetosAEliminar_.clear();
        if (editor && comandos && scene) {
            std::vector<GameObject*> validos;
            for (GameObject* obj : pendientes) {
                if (!obj || obj == scene->getRoot() || !scene->contains(obj)) continue;
                openNodeIds_.erase(obj->getId());
                if (renombrando == obj) renombrando = nullptr;
                validos.push_back(obj);
            }
            if (validos.size() == 1) {
                comandos->ejecutar(
                    std::make_unique<BorrarObjetoComando>(editor, validos[0], scene));
            } else if (validos.size() > 1) {
                auto grupo = std::make_unique<ComandoAgrupado>("Eliminar objetos");
                for (GameObject* obj : validos) {
                    grupo->agregar(
                        std::make_unique<BorrarObjetoComando>(editor, obj, scene));
                }
                comandos->ejecutar(std::move(grupo));
            }
        }
    }

    if (!objetosAPegar_.empty()) {
        std::vector<GameObject*> fuentes = std::move(objetosAPegar_);
        objetosAPegar_.clear();
        GameObject* destinoBase = padreDePegado;
        padreDePegado = nullptr;
        if (editor && scene && comandos) {
            if (!destinoBase || !scene->contains(destinoBase)) destinoBase = nullptr;
            std::vector<GameObject*> validas;
            for (GameObject* f : fuentes) {
                if (f && f != scene->getRoot() && scene->contains(f)) {
                    validas.push_back(f);
                }
            }
            if (!validas.empty()) {
                // Orden en ComandoAgrupado: primero todos los DuplicarObjetoComando
                // y, si es corte, luego todos los BorrarObjetoComando. Asi deshacer()
                // (en orden inverso) restaura los originales antes de borrar clones.
                auto grupo = std::make_unique<ComandoAgrupado>(
                    cortePendiente ? "Mover objetos" : "Pegar objetos");
                for (GameObject* fuente : validas) {
                    GameObject* destino = destinoBase;
                    if (destino && (destino == fuente || esDescendiente(destino, fuente))) {
                        destino = nullptr;
                    }
                    grupo->agregar(std::make_unique<DuplicarObjetoComando>(
                        editor, fuente, destino, scene));
                }
                if (cortePendiente) {
                    for (GameObject* fuente : validas) {
                        openNodeIds_.erase(fuente->getId());
                        if (renombrando == fuente) renombrando = nullptr;
                        grupo->agregar(std::make_unique<BorrarObjetoComando>(
                            editor, fuente, scene));
                    }
                    objetosCopiados_.clear();
                    cortePendiente = false;
                }
                comandos->ejecutar(std::move(grupo));
            }
        }
    }
}

std::vector<ObjetoHandle> SceneObjectTree::handlesDe(
    const std::vector<GameObject*>& objetos) {
    std::vector<ObjetoHandle> handles;
    handles.reserve(objetos.size());
    for (const GameObject* objeto : objetos) {
        if (objeto) handles.push_back(objeto->getHandle());
    }
    return handles;
}

std::vector<GameObject*> SceneObjectTree::resolverObjetos(
    const std::vector<ObjetoHandle>& handles) const {
    std::vector<GameObject*> objetos;
    if (!scene) return objetos;
    objetos.reserve(handles.size());
    for (ObjetoHandle handle : handles) {
        if (GameObject* objeto = scene->resolver(handle)) objetos.push_back(objeto);
    }
    return objetos;
}

bool SceneObjectTree::esDescendiente(GameObject* nodo, GameObject* ancestro) {
    for (Entity* p = nodo ? nodo->getParentEntity() : nullptr; p;
         p = p->getParentEntity()) {
        if (p == ancestro) return true;
    }
    return false;
}

void SceneObjectTree::manejarAtajos() {
    if (!editor || !scene) return;
    if (!ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)) return;
    // Con un campo de texto activo (renombrado), Ctrl+C/V son del texto.
    if (ImGui::IsAnyItemActive()) return;
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_C) ||
        ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_X)) {
        auto objetivos = editor->seleccionSinDescendientes();
        if (objetivos.empty()) return;
        objetosCopiados_ = handlesDe(objetivos);
        cortePendiente =
            ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_X);
    }
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_V)) {
        // Quedan los copiados que siguen en la escena (por handle), sin la raiz.
        GameObject* raiz = scene->getRoot();
        objetosCopiados_.erase(
            std::remove_if(objetosCopiados_.begin(), objetosCopiados_.end(),
                           [&](ObjetoHandle handle) {
                               GameObject* obj = scene->resolver(handle);
                               return !obj || obj == raiz;
                           }),
            objetosCopiados_.end());
        if (objetosCopiados_.empty()) {
            cortePendiente = false;
            return;
        }
        // Pegar con un objeto seleccionado entra como su hijo; sin seleccion
        // (clic en el vacio deselecciona) entra a la raiz. Diferido como el
        // resto: mutar el arbol aca invalidaria el recorrido.
        objetosAPegar_ = resolverObjetos(objetosCopiados_);
        padreDePegado = editor->getSelectedObject();
    }
}
