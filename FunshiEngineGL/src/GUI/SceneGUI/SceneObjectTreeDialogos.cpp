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

using Localizacion::Texto;

void SceneObjectTree::dibujarDialogosModales() {
    if (dialogoActivo == DialogoTipo::Ninguno || !objetoEnDialogo) return;

    // Dialogo Cambiar ID
    if (dialogoActivo == DialogoTipo::CambiarID) {
        if (dialogoRecienAbierto) {
            ImGui::OpenPopup("###DialogoCambiarID");
            dialogoRecienAbierto = false;
        }
        if (ImGui::BeginPopupModal(
                Localizacion::etiqueta(Texto::DialogoCambiarID, "###DialogoCambiarID").c_str(), nullptr,
                                   ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text(Localizacion::tr(Texto::NuevoIDPara), objetoEnDialogo->inputName);
            ImGui::InputText("##id", bufferDialogo, sizeof(bufferDialogo),
                             ImGuiInputTextFlags_CharsDecimal);
            ImGui::Separator();
            if (ImGui::Button(Localizacion::etiqueta(Texto::Aceptar).c_str(), Ui::px(120, 0))) {
                int nuevoId = std::atoi(bufferDialogo);
                const bool esRaiz = objetoEnDialogo->getParentEntity() == nullptr;
                if (nuevoId > 0 || (esRaiz && nuevoId >= 0)) {
                    objetoEnDialogo->setId(nuevoId);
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
            ImGui::SameLine();
            if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0))) {
                dialogoActivo = DialogoTipo::Ninguno;
                objetoEnDialogo = nullptr;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
    }

    // Dialogo Renombrar
    if (dialogoActivo == DialogoTipo::Renombrar) {
        if (dialogoRecienAbierto) {
            ImGui::OpenPopup("###DialogoRenombrar");
        }
        if (ImGui::BeginPopupModal(
                Localizacion::etiqueta(Texto::DialogoRenombrar, "###DialogoRenombrar").c_str(), nullptr,
                                   ImGuiWindowFlags_AlwaysAutoResize)) {
            if (dialogoRecienAbierto) {
                ImGui::SetKeyboardFocusHere();
                dialogoRecienAbierto = false;
            }
            ImGui::Text("%s", Localizacion::tr(Texto::NuevoNombre));
            bool enterPresionado = ImGui::InputText("##nombre", bufferDialogo, sizeof(bufferDialogo),
                                                     ImGuiInputTextFlags_EnterReturnsTrue);
            ImGui::Separator();
            bool confirmado = ImGui::Button(Localizacion::etiqueta(Texto::Aceptar).c_str(), Ui::px(120, 0));
            ImGui::SameLine();
            bool cancelado = ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0));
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
            ImGui::EndPopup();
        }
    }

    // Dialogo Eliminar
    if (dialogoActivo == DialogoTipo::Eliminar) {
        if (dialogoRecienAbierto) {
            ImGui::OpenPopup("###DialogoEliminar");
            dialogoRecienAbierto = false;
        }
        if (ImGui::BeginPopupModal(
                Localizacion::etiqueta(Texto::DialogoEliminar, "###DialogoEliminar").c_str(), nullptr,
                                   ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text(Localizacion::tr(Texto::EliminarID),
                        objetoEnDialogo->inputName, objetoEnDialogo->getId());
            // El borrado va por BorrarObjetoComando: se deshace con Ctrl+Z.
            ImGui::TextColored(TemaEditor::color(TemaEditor::RolColor::Atenuado),
                               "%s", Localizacion::tr(Texto::PuedeDeshacerseConCtrlZ));
            ImGui::Separator();
            if (ImGui::Button(Localizacion::etiqueta(Texto::Eliminar).c_str(), Ui::px(120, 0))) {
                if (editor) editor->clearSelection();
                renombrando = nullptr;
                objetoAEliminar = objetoEnDialogo;
                dialogoActivo = DialogoTipo::Ninguno;
                objetoEnDialogo = nullptr;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0))) {
                dialogoActivo = DialogoTipo::Ninguno;
                objetoEnDialogo = nullptr;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
    }

    // Dialogo Vaciar escena: quita todos los objetos de la raiz en un solo
    // paso de deshacer.
    if (dialogoActivo == DialogoTipo::VaciarEscena) {
        if (dialogoRecienAbierto) {
            ImGui::OpenPopup("###DialogoVaciarEscena");
            dialogoRecienAbierto = false;
        }
        if (ImGui::BeginPopupModal(
                Localizacion::etiqueta(Texto::VaciarEscena, "###DialogoVaciarEscena").c_str(),
                nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text(Localizacion::tr(Texto::ConfirmarVaciarEscena),
                        nombreEscenaVisible().c_str());
            ImGui::Separator();
            if (ImGui::Button(Localizacion::etiqueta(Texto::VaciarEscena).c_str(), Ui::px(140, 0))) {
                vaciarEscenaPendiente_ = true;
                dialogoActivo = DialogoTipo::Ninguno;
                objetoEnDialogo = nullptr;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0))) {
                dialogoActivo = DialogoTipo::Ninguno;
                objetoEnDialogo = nullptr;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
    }

    // Dialogo Crear Prefab
    if (dialogoActivo == DialogoTipo::CrearPrefab) {
        if (dialogoRecienAbierto) {
            ImGui::OpenPopup("###DialogoCrearPrefab");
            dialogoRecienAbierto = false;
        }
        if (ImGui::BeginPopupModal(
                Localizacion::etiqueta(Texto::DialogoCrearPrefab, "###DialogoCrearPrefab").c_str(), nullptr,
                                   ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("%s", Localizacion::tr(Texto::NombreDelPrefab));
            ImGui::InputText("##NombrePrefab", bufferDialogo, sizeof(bufferDialogo),
                             ImGuiInputTextFlags_EnterReturnsTrue);
            ImGui::Separator();
            if (ImGui::Button(Localizacion::etiqueta(Texto::Crear).c_str(), Ui::px(120, 0))) {
                if (bufferDialogo[0] != '\0' && editor && editor->getPrefabLibrary()) {
                    editor->getPrefabLibrary()->crearPrefab(bufferDialogo, objetoEnDialogo, editor);
                }
                dialogoActivo = DialogoTipo::Ninguno;
                objetoEnDialogo = nullptr;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0))) {
                dialogoActivo = DialogoTipo::Ninguno;
                objetoEnDialogo = nullptr;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
    }
}

void SceneObjectTree::applyDeferredOperations() {
    GestorComandos* comandos =
        editor ? editor->getGestorComandos() : nullptr;
    if (objetoAReParentar && objetoPadreNuevo && editor && comandos) {
        if (editor->cantidadSeleccion() > 1 &&
            editor->estaSeleccionado(objetoAReParentar)) {
            const auto objetivos = editor->seleccionSinDescendientes();
            for (GameObject* obj : objetivos) {
                if (!obj || obj == objetoPadreNuevo ||
                    esDescendiente(objetoPadreNuevo, obj)) {
                    continue;
                }
                comandos->ejecutar(std::make_unique<ReparentarComando>(
                    editor, obj, objetoPadreNuevo, scene));
            }
        } else {
            comandos->ejecutar(std::make_unique<ReparentarComando>(
                editor, objetoAReParentar, objetoPadreNuevo, scene));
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
                    anclaSeleccion_ = creado;
                }
            } else if (ui) {
                if (GameObject* creado = MenuCrearInterfaz::crear(
                        editor, scene, elementoUi, padre, true)) {
                    expandirAncestros(creado);
                    anclaSeleccion_ = creado;
                }
            }
        }
    }

    if (objetoADesanidar) {
        GameObject* raiz = scene ? scene->getRoot() : nullptr;
        if (editor && comandos && raiz)
            comandos->ejecutar(std::make_unique<ReparentarComando>(
                editor, objetoADesanidar, raiz, scene));
        objetoADesanidar = nullptr;
    }

    if (vaciarEscenaPendiente_) {
        vaciarEscenaPendiente_ = false;
        if (editor && comandos && scene) {
            renombrando = nullptr;
            objetoSeleccionPendiente = nullptr;
            objetoCopiado = nullptr;
            cortePendiente = false;
            openNodeIds_.clear();
            comandos->ejecutar(std::make_unique<LimpiarEscenaComando>(editor, scene));
        }
    }

    if (objetoAEliminar) {
        GameObject* doomed = objetoAEliminar;
        objetoAEliminar = nullptr;
        if (editor && comandos && editor->cantidadSeleccion() > 1 &&
            editor->estaSeleccionado(doomed)) {
            const auto objetivos = editor->seleccionSinDescendientes();
            for (GameObject* obj : objetivos) {
                if (!obj) continue;
                openNodeIds_.erase(obj->getId());
                if (renombrando == obj) renombrando = nullptr;
                comandos->ejecutar(
                    std::make_unique<BorrarObjetoComando>(editor, obj, scene));
            }
        } else {
            openNodeIds_.erase(doomed->getId());
            if (renombrando == doomed) renombrando = nullptr;
            if (editor && comandos)
                comandos->ejecutar(
                    std::make_unique<BorrarObjetoComando>(editor, doomed, scene));
        }
    }

    if (objetoAPegar) {
        GameObject* fuente = objetoAPegar;
        objetoAPegar = nullptr;
        GameObject* destino = padreDePegado;
        padreDePegado = nullptr;
        if (editor && scene && scene->contains(fuente)) {
            if (!destino || !scene->contains(destino)) destino = nullptr;
            // Pegar sobre si mismo o sobre un descendiente colgaria el
            // duplicado de su propio subarbol: en ese caso va a la raiz.
            if (destino && (destino == fuente || esDescendiente(destino, fuente)))
                destino = nullptr;
            // Sin tocar la seleccion: el clon no se selecciona para que el
            // proximo Ctrl+V caiga en el mismo destino y nunca se anide.
            // Por el gestor: Ctrl+Z deshace el pegado.
            if (GestorComandos* comandos = editor->getGestorComandos())
                comandos->ejecutar(std::make_unique<DuplicarObjetoComando>(
                    editor, fuente, destino, scene));
            // Cortar es mover: tras pegar se borra el original y se vacia.
            // Tambien por el gestor: el corte completo se deshace en dos
            // Ctrl+Z (borrado y duplicado).
            if (cortePendiente) {
                openNodeIds_.erase(fuente->getId());
                if (renombrando == fuente) renombrando = nullptr;
                if (GestorComandos* comandos = editor->getGestorComandos())
                    comandos->ejecutar(std::make_unique<BorrarObjetoComando>(
                        editor, fuente, scene));
                objetoCopiado = nullptr;
                cortePendiente = false;
            }
        }
    }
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
        GameObject* seleccionado = editor->getSelectedObject();
        if (!seleccionado || seleccionado == scene->getRoot()) return;
        objetoCopiado = seleccionado;
        cortePendiente =
            ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_X);
    }
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_V)) {
        if (!objetoCopiado || !scene->contains(objetoCopiado)) {
            objetoCopiado = nullptr;
            cortePendiente = false;
            return;
        }
        // Pegar con un objeto seleccionado entra como su hijo; sin seleccion
        // (clic en el vacio deselecciona) entra a la raiz. Diferido como el
        // resto: mutar el arbol aca invalidaria el recorrido.
        objetoAPegar = objetoCopiado;
        padreDePegado = editor->getSelectedObject();
    }
}
