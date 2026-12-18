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
#ifndef EVENT_BUS_H
#define EVENT_BUS_H

#include <cstddef>
#include <functional>
#include <map>
#include <memory>

#include "../Objetos/ObjetoHandle.h"

enum class SceneEventType {
    ObjectCreated,
    ObjectDeleted,
    ObjectReparented,
    ComponentChanged,
    SceneCleared,
    ObjectSelected,
    ComponentStructureChanged
};

// Evento de escena sin punteros crudos: identifica objetos mediante handles
// inmutables de runtime y aporta una instantanea del ID persistente.
struct SceneEvent {
    SceneEventType type;
    ObjetoHandle object{};
    ObjetoHandle relatedObject{};
    int objectId = -1;
};

class EventBus {
private:
    using Callback = std::function<void(const SceneEvent&)>;
    struct Entrada {
        Callback callback;
        bool activa = true;
    };

    std::map<std::size_t, std::shared_ptr<Entrada>> listeners_;
    std::size_t nextToken_ = 1u;
    int profundidadEmision_ = 0;

public:
    static constexpr int kMaxProfundidadEmision = 16;

    EventBus() = default;
    ~EventBus() = default;

    EventBus(const EventBus&) = delete;
    EventBus& operator=(const EventBus&) = delete;

    std::size_t subscribe(Callback callback);
    void unsubscribe(std::size_t token);
    void publish(const SceneEvent& event);
};

#endif
