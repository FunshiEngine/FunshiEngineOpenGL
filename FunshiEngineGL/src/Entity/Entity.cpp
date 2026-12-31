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
#include "EntityDetalle.h"
#include "../Objetos/Componentes/Efectos/SocketHueso.h"

Entity::Entity()
    : components(std::make_unique<ListaDE<Component*>>()) {
    auto transform = std::make_unique<Transform>();
    components->addLast(transform.get());
    componentOwners.push_back(std::move(transform));
}

Entity::Entity(Entity* origin)
    : components(std::make_unique<ListaDE<Component*>>()),
      parentEntity(origin),
      transformOrigin(origin != nullptr ? origin->getComponent<Transform>() : nullptr) {
    auto transform = std::make_unique<Transform>();
    components->addLast(transform.get());
    componentOwners.push_back(std::move(transform));
    if (parentEntity) {
        parentEntity->childEntities.push_back(this);
    }
}

Entity::~Entity() {
    if (parentEntity) {
        auto& sibs = parentEntity->childEntities;
        sibs.erase(std::remove(sibs.begin(), sibs.end(), this), sibs.end());
        parentEntity = nullptr;
    }
    for (auto* child : childEntities) {
        if (child) {
            child->parentEntity = nullptr;
            child->transformOrigin = nullptr;
        }
    }
    childEntities.clear();
    clearComponents();
}

void Entity::clearComponents() {
    if (components) components->clear();
    // El indice se vacia antes de destruir los componentes: una consulta
    // desde un destructor ve la lista ya vacia.
    invalidarConsultasPorTipo();
    componentOwners.clear();
    socketsHueso_ = 0;
}

Binario* Entity::getMyBinario() { return myBinario.get(); }

void Entity::setOriginTransform(Transform* newOriginTransform) {
    ownedTransformOrigin.reset();
    transformOrigin = newOriginTransform;
}

void Entity::setParentEntity(Entity* parent) {
    if (parentEntity == parent) return;
    if (parentEntity) {
        auto& sibs = parentEntity->childEntities;
        sibs.erase(std::remove(sibs.begin(), sibs.end(), this), sibs.end());
    }
    parentEntity = parent;
    if (parentEntity) {
        parentEntity->childEntities.push_back(this);
        setOriginTransform(parentEntity->getComponent<Transform>());
    } else {
        setOriginTransform(nullptr);
    }
}

bool Entity::addComponent(Component* component) {
    // Un puntero crudo puede ser uno que la entidad ya tiene: se deja como
    // esta en lugar de tomar una segunda posesion.
    if (component && components->isElement(component)) return false;
    return addComponent(std::unique_ptr<Component>(component));
}

bool Entity::addComponent(
    std::unique_ptr<Component> component)
{
    // Un componente que llega en un unique_ptr no puede estar ya en la lista
    // (la entidad es duena de los suyos): no hace falta buscarlo.
    if (!component)
        return false;

    // Solo Script, InterfaceComponent e InterfazGrafica admiten multiples
    // instancias por objeto. Los derivados de Collider son mutuamente
    // exclusivos (maximo uno por objeto) y el resto de componentes es unico
    // por tipo.
    const std::string& tipo = nombreSimpleTipo(typeid(*component));
    const DescriptorComponente* desc =
        CatalogoComponentes::instancia().buscar(tipo);
    const bool esCollider =
        (desc && desc->esCollider) ||
        dynamic_cast<Collider*>(component.get()) != nullptr;
    if (esCollider) {
        if (getComponent<Collider>() != nullptr) return false;
    } else if (!desc || !desc->permiteMultiples) {
        if (hasComponent(desc ? desc->nombre : tipo)) return false;
    }

    Component* rawComponent = component.get();

    componentOwners.emplace_back(
        std::move(component)
    );

    components->addLast(rawComponent);
    invalidarConsultasPorTipo();
    if (dynamic_cast<SocketHueso*>(rawComponent)) ++socketsHueso_;
    return true;
}

void Entity::deleteComponent(Component* component) {

    if (component == nullptr ||
        !components ||
        !components->isElement(component))
        return;

    components->deleteByElement(component);
    // Antes de destruir el componente: una consulta desde su destructor ya
    // no lo encuentra.
    invalidarConsultasPorTipo();
    if (dynamic_cast<SocketHueso*>(component)) --socketsHueso_;

    componentOwners.erase(
        std::remove_if(
            componentOwners.begin(),
            componentOwners.end(),
            [component](
                const std::unique_ptr<Component>& owned)
            {
                return owned.get() == component;
            }
        ),
        componentOwners.end()
    );
}

std::unique_ptr<Component> Entity::extractComponent(Component* component) {
    if (component == nullptr || !components ||
        !components->isElement(component))
        return nullptr;

    components->deleteByElement(component);
    invalidarConsultasPorTipo();
    if (dynamic_cast<SocketHueso*>(component)) --socketsHueso_;

    for (auto it = componentOwners.begin(); it != componentOwners.end();
         ++it) {
        if (it->get() == component) {
            auto result = std::move(*it);
            componentOwners.erase(it);
            return result;
        }
    }
    return nullptr;
}

Component* Entity::getComponentByName(const std::string& typeName) {
    return const_cast<Component*>(
        static_cast<const Entity*>(this)->getComponentByName(typeName));
}

const Component* Entity::getComponentByName(const std::string& typeName) const {
    if (!components || components->isEmpty()) return nullptr;
    Position<Component*>* position = components->first();
    while (position != nullptr) {
        const Component* comp = position->getElement();
        // El nombre simple sale de la cache por tipo: sin demangle ni copia
        // por componente.
        if (comp && nombreSimpleTipo(typeid(*comp)) == typeName) return comp;
        position = (position != components->last())
                       ? components->next(position)
                       : nullptr;
    }
    return nullptr;
}

bool Entity::hasComponent(const std::string& typeName) const {
    return getComponentByName(typeName) != nullptr;
}

ListaDE<Component*>* Entity::getComponents() {
    return components.get();
}
