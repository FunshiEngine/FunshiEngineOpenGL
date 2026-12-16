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
#include "ClonadorObjetos.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <typeinfo>

#include "GameObject.h"
#include "Componentes/Render/Model.h"
#include "SimpleObject.h"
#include "Componentes/Nucleo/ComponentFactory.h"
#include "Componentes/Escena/Transform.h"
#include "../Herramientas/TypeUtils.h"
#include "../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"

namespace {

std::unique_ptr<Component> clonarComponenteInterno(Component* origen,
                                                   GameObject& destino,
                                                   bool permitirTransform) {
    if (!origen) return nullptr;
    const std::string tipo = nombreSimpleTipo(typeid(*origen));
    if (tipo == "Transform" && !permitirTransform) return nullptr;

    namespace fs = std::filesystem;
    static int contadorClon = 0;
    const fs::path temporal =
        fs::temp_directory_path() /
        ("funshi_clon_" + std::to_string(++contadorClon) + ".bin");
    {
        std::ofstream salida(temporal, std::ios::binary);
        if (!salida) return nullptr;
        origen->saveComponent(&salida);
        if (!salida) return nullptr;
    }
    std::ifstream entrada(temporal, std::ios::binary);
    if (!entrada) {
        std::error_code ec;
        fs::remove(temporal, ec);
        return nullptr;
    }

    std::unique_ptr<Component> resultado;
    if (tipo == "Transform") {
        // El objeto ya nace con su Transform (lo pone Entity): se copian los
        // datos sobre el existente en vez de agregar un segundo.
        if (Transform* t = destino.getComponent<Transform>()) {
            t->loadComponent(&entrada);
            if (entrada) t->onLoaded(destino);
        }
    } else if (std::unique_ptr<Component> nuevo =
                   ComponentFactory::create(tipo, destino)) {
        nuevo->loadComponent(&entrada);
        if (entrada) {
            nuevo->onLoaded(destino);
            resultado = std::move(nuevo);
        }
    } else {
        std::cerr << "[clon] componente sin fabrica: " << tipo << std::endl;
    }
    std::error_code ec;
    fs::remove(temporal, ec);
    return resultado;
}

bool copiarComponente(GameObject* destino, Component* origen) {
    if (!destino || !origen) return false;
    const std::string tipo = nombreSimpleTipo(typeid(*origen));
    if (tipo == "Transform") {
        clonarComponenteInterno(origen, *destino, true);
        return destino->getComponent<Transform>() != nullptr;
    }
    std::unique_ptr<Component> nuevo =
        clonarComponenteInterno(origen, *destino, false);
    if (!nuevo) return false;
    destino->addComponent(std::move(nuevo));
    return true;
}

void clonarNodo(GameObject* original, GameObject* padre,
                std::vector<std::string>& tomados,
                std::vector<std::pair<std::unique_ptr<GameObject>, GameObject*>>& salida) {
    std::unique_ptr<GameObject> copia = std::make_unique<GameObject>();
    copia->setTag(original->getTag());
    copia->setState(original->getState());
    const std::string unico =
        ClonadorObjetos::nombreLibre(original->inputName, tomados);
    std::snprintf(copia->inputName, sizeof(copia->inputName), "%s",
                  unico.c_str());
    if (ListaDE<Component*>* comps = original->getComponents()) {
        if (!comps->isEmpty()) {
            for (auto* nodo = comps->first(); nodo;
                 nodo = (nodo != comps->last()) ? comps->next(nodo)
                                                : nullptr) {
                if (Component* c = nodo->getElement())
                    copiarComponente(copia.get(), c);
            }
        }
    }
    GameObject* crudo = copia.get();
    salida.emplace_back(std::move(copia), padre);
    for (Entity* hijo : original->getChildEntities()) {
        if (GameObject* hijoObjeto = dynamic_cast<GameObject*>(hijo))
            clonarNodo(hijoObjeto, crudo, tomados, salida);
    }
}

} // namespace

std::string ClonadorObjetos::nombreLibre(const std::string& base,
                                         std::vector<std::string>& tomados) {
    if (base.empty()) return "";
    std::string candidato = base;
    int sufijo = 1;
    for (;;) {
        bool libre = true;
        for (const std::string& tomado : tomados) {
            if (tomado == candidato) {
                libre = false;
                break;
            }
        }
        if (libre) break;
        candidato = base + " " + std::to_string(sufijo++);
    }
    tomados.push_back(candidato);
    return candidato;
}

std::unique_ptr<Component> ClonadorObjetos::clonarComponente(
    Component* origen, GameObject& destino) {
    return clonarComponenteInterno(origen, destino, false);
}

std::vector<std::pair<std::unique_ptr<GameObject>, GameObject*>>
ClonadorObjetos::clonar(GameObject* original, GameObject* padre,
                        std::vector<std::string> tomados) {
    std::vector<std::pair<std::unique_ptr<GameObject>, GameObject*>> salida;
    if (!original) return salida;
    clonarNodo(original, padre, tomados, salida);
    return salida;
}
