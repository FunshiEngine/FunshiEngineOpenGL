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

#include <algorithm>

#include "../../Objetos/GameObject.h"

const VistasComponentes::TipoConcreto& VistasComponentes::clasificar(
    const Component& componente) {
    const std::type_info& tipo = typeid(componente);
    TipoConcreto* encontrado = nullptr;
    for (TipoConcreto& candidato : tipos_) {
        if (candidato.tipo == &tipo || *candidato.tipo == tipo) {
            encontrado = &candidato;
            break;
        }
    }
    if (!encontrado) {
        tipos_.push_back(TipoConcreto{&tipo, {}, 0u});
        encontrado = &tipos_.back();
    }
    // El filtro de cada vista depende solo del tipo concreto: se prueba una
    // vez por tipo y por vista.
    for (std::size_t i = encontrado->evaluadas; i < vistas_.size(); ++i) {
        if (vistas_[i]->filtro(&componente))
            encontrado->vistas.push_back(static_cast<std::uint32_t>(i));
    }
    encontrado->evaluadas = vistas_.size();
    return *encontrado;
}

template <typename F>
void VistasComponentes::recorrer(ListaDE<GameObject*>& objetos, F&& f) {
    if (objetos.isEmpty()) return;
    Position<GameObject*>* pos = objetos.first();
    while (pos) {
        GameObject* objeto = pos->getElement();
        ListaDE<Component*>* lista = objeto ? objeto->getComponents() : nullptr;
        if (lista && !lista->isEmpty()) {
            Position<Component*>* posComp = lista->first();
            while (posComp) {
                Component* componente = posComp->getElement();
                if (componente) f(objeto, componente, clasificar(*componente));
                posComp = (posComp != lista->last()) ? lista->next(posComp) : nullptr;
            }
        }
        pos = (pos != objetos.last()) ? objetos.next(pos) : nullptr;
    }
}

const std::vector<ParComponente>& VistasComponentes::obtener(const std::type_info& tipo,
                                                             Filtro filtro,
                                                             ListaDE<GameObject*>& objetos,
                                                             Revision revision) {
    std::uint32_t indice = 0u;
    while (indice < vistas_.size() && *vistas_[indice]->tipo != tipo) ++indice;
    const bool nueva = indice == vistas_.size();
    if (nueva) {
        vistas_.push_back(std::make_unique<Vista>());
        vistas_.back()->tipo = &tipo;
        vistas_.back()->filtro = filtro;
    }

    if (!armadas_ || !(revision_ == revision)) {
        // La escena cambio: se rearman todas las vistas en una pasada.
        for (const std::unique_ptr<Vista>& vista : vistas_) vista->pares.clear();
        recorrer(objetos, [this](GameObject* objeto, Component* componente,
                                 const TipoConcreto& concreto) {
            for (std::uint32_t i : concreto.vistas)
                vistas_[i]->pares.push_back({objeto, componente});
        });
        revision_ = revision;
        armadas_ = true;
        ++reconstrucciones_;
    } else if (nueva) {
        // Misma escena y un tipo nuevo: solo se arma su vista; las demas
        // siguen intactas (alguien puede estar recorriendolas).
        std::vector<ParComponente>& pares = vistas_[indice]->pares;
        recorrer(objetos, [&pares, indice](GameObject* objeto, Component* componente,
                                           const TipoConcreto& concreto) {
            if (std::find(concreto.vistas.begin(), concreto.vistas.end(), indice) !=
                concreto.vistas.end())
                pares.push_back({objeto, componente});
        });
        ++reconstrucciones_;
    }
    return vistas_[indice]->pares;
}
