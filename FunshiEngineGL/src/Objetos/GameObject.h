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
#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H

#include <cfloat>
#include <memory>
#include <cstddef>
#include <string>
#include <string_view>

#include "../Herramientas/TypeUtils.h"
#include "ObjetoHandle.h"
#include "Componentes/Escena/Transform.h"
#include "../Estructuras/Comparable.h"
#include "../Entity/Entity.h"

// El objeto del dominio no conoce los componentes concretos: solo los declara
// para poder apuntarlos. Quien los usa incluye su propia cabecera (y el
// CatalogoComponentes es quien los crea por nombre).
class Color;

class GameObject : public Comparable<GameObject>, public Entity {
protected:
    bool state = true;
    int id = 0;
    int tam = 1;
    std::string tag_ = "Untagged";
    bool dirty_ = false;  // Para autosave de escena
    ObjetoHandle handleRuntime_{};
public:
    explicit GameObject(Entity* origin);
    GameObject();
    ~GameObject() override;

    static constexpr std::size_t kLargoNombreLegacy = 25;
    static constexpr std::size_t kMaxNombre = 256;

    char inputName[kMaxNombre] = "";
    color auxColor = {0.0f, 0.0f, 0.0f, 1.0f};

    const char* getName() const noexcept { return inputName; }
    bool setName(std::string_view nuevoNombre);

    int compareTo(GameObject* other) override;
    float distanciaA(GameObject* other);
    void setId(int id);
    void setState(bool state);
    void setTam(int tam);
    void setColor(color cor);
    const float* getColor(float*& arr, int tam);
    Color* getColor();
    int getId();
    bool getState();
    bool estaActivoEnJerarquia() const noexcept;
    int getTam();
    const std::string& getTag() const noexcept { return tag_; }
    void setTag(std::string tag);
    // Contador global que sube cada vez que cambia el tag de algun GameObject,
    // permitiendo indices O(1) por etiqueta en SceneRegistry sin costo extra.
    static std::uint64_t revisionEtiquetas() noexcept;
    ObjetoHandle getHandle() const noexcept { return handleRuntime_; }

    // Dirty tracking: indica si el objeto ha cambiado desde el último
    // guardado, para que scene.autosave sepa qué objetos persistir.
    bool isDirty() const noexcept { return dirty_; }
    void setDirty(bool sucio) { dirty_ = sucio; }

    // El dibujado no es responsabilidad de la entidad: SceneRenderer recorre la
    // escena y dibuja cada Modelos3D con MeshRenderer (VBO/VAO + shader). Asi
    // la entidad no necesita conocer la capa de Rendering.

protected:
    // Atributos propios del objeto de juego (id, nombre, estado, tam y tag):
    // los escribe el objeto porque su formato es parte del binario de escena.
    std::uint32_t serializeFlags() const override;
    void serializeLocalAtributes() override;
    void deserializeLocalAtributes() override;

public:
    virtual void update(float deltaTime);
    bool saveEntity(std::string filename) override;
    bool loadEntity(std::string filename) override;
    // Escriben y leen el mismo binario que saveEntity/loadEntity con una
    // ruta (los bytes de ObjectN<id>.db) en un flujo ya abierto, por ejemplo
    // en memoria. saveEntity devuelve false si el flujo queda en fallo;
    // loadEntity, si el flujo no esta en buen estado al empezar.
    bool saveEntity(std::ostream& salida);
    bool loadEntity(std::istream& entrada);
};

#endif
