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
#include "CambioPanel.h"

#include <memory>
#include <utility>

#include "../../Comandos/GestorComandos.h"
#include "../../Comandos/IComando.h"
#include "../../Objetos/GameObject.h"
#include "../../Scenes/Editor/EditorController.h"
#include "../../Scenes/Registro/SceneRegistry.h"

namespace CambioPanel {

namespace {

class ComandoFuncion : public IComando {
public:
    ComandoFuncion(std::string descripcion, std::function<void()> hacer,
                   std::function<void()> deshacer)
        : descripcion_(std::move(descripcion)), hacer_(std::move(hacer)),
          deshacer_(std::move(deshacer)) {}
    void ejecutar() override {
        if (hacer_) hacer_();
    }
    void deshacer() override {
        if (deshacer_) deshacer_();
    }
    std::string descripcion() const override { return descripcion_; }

private:
    std::string descripcion_;
    std::function<void()> hacer_;
    std::function<void()> deshacer_;
};

bool tieneComponente(GameObject* objeto, Component* componente) {
    ListaDE<Component*>* lista = objeto ? objeto->getComponents() : nullptr;
    if (!lista || lista->isEmpty()) return false;
    for (Position<Component*>* p = lista->first(); p != nullptr;
         p = p != lista->last() ? lista->next(p) : nullptr) {
        if (p->getElement() == componente) return true;
    }
    return false;
}

}  // namespace

void ejecutar(EditorController* editor, std::string descripcion, std::function<void()> hacer,
              std::function<void()> deshacer) {
    GestorComandos* gestor = editor ? editor->getGestorComandos() : nullptr;
    if (!gestor) {
        if (hacer) hacer();
        return;
    }
    gestor->ejecutar(std::make_unique<ComandoFuncion>(std::move(descripcion), std::move(hacer),
                                                      std::move(deshacer)));
}

std::function<Component*()> localizador(EditorController* editor, GameObject* objeto,
                                        Component* componente,
                                        std::function<Component*(GameObject*)> tipoDe) {
    SceneRegistry* escena = editor ? editor->getScene() : nullptr;
    const int id = objeto ? objeto->getId() : 0;
    return [escena, id, objeto, componente, tipoDe]() -> Component* {
        GameObject* actual = objeto;
        if (escena && id > 0) actual = escena->getObjectByID(id);
        if (!actual) return nullptr;
        if (tieneComponente(actual, componente)) return componente;
        return tipoDe ? tipoDe(actual) : nullptr;
    };
}

}  // namespace CambioPanel
