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
#include "VistasComponentes.h"

#include "../../Objetos/GameObject.h"

const std::vector<ParComponente>& VistasComponentes::obtener(const std::type_info& tipo,
                                                             Filtro filtro,
                                                             ListaDE<GameObject*>& objetos,
                                                             Revision revision) {
    Vista* vista = nullptr;
    for (const std::unique_ptr<Vista>& candidata : vistas_) {
        if (*candidata->tipo == tipo) {
            vista = candidata.get();
            break;
        }
    }
    if (!vista) {
        vistas_.push_back(std::make_unique<Vista>());
        vista = vistas_.back().get();
        vista->tipo = &tipo;
        vista->filtro = filtro;
    }
    if (!vista->armada || !(vista->revision == revision)) {
        armar(*vista, objetos);
        vista->revision = revision;
        vista->armada = true;
        ++reconstrucciones_;
    }
    return vista->pares;
}

void VistasComponentes::armar(Vista& vista, ListaDE<GameObject*>& objetos) {
    vista.pares.clear();
    if (objetos.isEmpty()) return;
    Position<GameObject*>* pos = objetos.first();
    while (pos) {
        GameObject* objeto = pos->getElement();
        ListaDE<Component*>* lista = objeto ? objeto->getComponents() : nullptr;
        if (lista && !lista->isEmpty()) {
            Position<Component*>* posComp = lista->first();
            while (posComp) {
                Component* componente = posComp->getElement();
                if (componente && vista.filtro(componente))
                    vista.pares.push_back({objeto, componente});
                posComp = (posComp != lista->last()) ? lista->next(posComp) : nullptr;
            }
        }
        pos = (pos != objetos.last()) ? objetos.next(pos) : nullptr;
    }
}
