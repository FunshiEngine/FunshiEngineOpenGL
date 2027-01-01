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
#ifndef VISTAS_COMPONENTES_H
#define VISTAS_COMPONENTES_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <typeinfo>
#include <vector>

#include "../../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"

class Component;
class GameObject;

// Un componente de la escena junto con el objeto que lo lleva.
struct ParComponente {
    GameObject* objeto = nullptr;
    Component* componente = nullptr;
};

// Vistas por tipo de componente de una escena. Para cada tipo pedido guarda
// una lista densa de pares (objeto, componente) con todos los componentes que
// son de ese tipo o derivan de el, en el orden de la vista plana de la escena
// (preorden del arbol, sin la raiz) y, dentro de un objeto, en el orden de
// insercion de sus componentes. Un objeto con varios componentes del tipo
// aparece una vez por componente.
//
// Las vistas recuerdan la revision de la escena con la que se armaron. Al
// pedir una con otra revision se rearman todas las vistas conocidas en una
// sola pasada por los objetos; un tipo pedido por primera vez con la misma
// revision arma solo su vista. La lista que devuelve obtener() es valida
// hasta la siguiente llamada que la rearme: quien la recorre no puede
// modificar la escena en medio del recorrido.
class VistasComponentes {
public:
    // Devuelve true si el componente es del tipo de la vista.
    using Filtro = bool (*)(const Component*);

    // Revision de la escena: la estructura (altas, bajas y reparentados) y
    // las altas y bajas de componentes de los objetos registrados.
    struct Revision {
        std::uint64_t estructura = 0u;
        std::uint64_t componentes = 0u;
        bool operator==(const Revision& otra) const noexcept {
            return estructura == otra.estructura && componentes == otra.componentes;
        }
    };

    // Vista del tipo 'tipo' armada sobre 'objetos' (la vista plana ya al
    // dia), rearmada antes si la escena cambio.
    const std::vector<ParComponente>& obtener(const std::type_info& tipo, Filtro filtro,
                                              ListaDE<GameObject*>& objetos,
                                              Revision revision);

    // Pasadas de armado hechas desde que se creo el objeto.
    std::uint64_t reconstrucciones() const noexcept { return reconstrucciones_; }

private:
    struct Vista {
        const std::type_info* tipo = nullptr;
        Filtro filtro = nullptr;
        std::vector<ParComponente> pares;
    };
    // Vistas en las que entra cada tipo concreto de componente visto, para
    // no repetir el filtro por componente. 'evaluadas' es cuantas vistas (las
    // primeras) ya se probaron con ese tipo.
    struct TipoConcreto {
        const std::type_info* tipo = nullptr;
        std::vector<std::uint32_t> vistas;
        std::size_t evaluadas = 0u;
    };
    // Cada vista vive en su propio bloque: pedir un tipo nuevo no mueve las
    // listas de los tipos que ya se estan usando.
    std::vector<std::unique_ptr<Vista>> vistas_;
    std::vector<TipoConcreto> tipos_;
    Revision revision_;
    bool armadas_ = false;
    std::uint64_t reconstrucciones_ = 0u;

    const TipoConcreto& clasificar(const Component& componente);
    // Recorre los componentes de los objetos en orden y llama a 'f' con el
    // objeto, el componente y su tipo concreto clasificado.
    template <typename F>
    void recorrer(ListaDE<GameObject*>& objetos, F&& f);
};

#endif
