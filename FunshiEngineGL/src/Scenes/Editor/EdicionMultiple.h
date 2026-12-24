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
#ifndef EDICION_MULTIPLE_H
#define EDICION_MULTIPLE_H

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class Component;
class GameObject;
class IComando;

// Edicion de varios objetos seleccionados desde el Inspector: que
// componentes comparten y como se copia a los demas lo que se edita en el
// panel del objeto principal. Sin ImGui: el Inspector solo llama antes() y
// despues() alrededor de cada panel y cerrar() cuando se suelta el control.
namespace EdicionMultiple {

// Identifica "el mismo componente" en objetos distintos: el nombre del tipo
// y, en un Script, tambien su archivo (dos scripts distintos no son el mismo).
std::string clave(Component& componente);
// Tipo del catalogo de una clave ("Script:ruta" -> "Script").
std::string tipoDeClave(const std::string& clave);
// Primer componente del objeto con esa clave (nullptr si no tiene).
Component* buscar(GameObject& objeto, const std::string& clave);
// Claves que tienen todos los objetos, en el orden del primero.
std::vector<std::string> clavesComunes(const std::vector<GameObject*>& objetos);
// true si el catalogo de variables conoce el tipo (sus cambios se replican).
bool tieneVariables(const std::string& clave);

using Valores = std::vector<std::pair<std::string, std::string>>;
// Variables del catalogo del componente, en texto (vacio si no las tiene).
Valores leer(Component& componente, const std::string& clave);

// Copia en los demas objetos lo que cambia en el componente del principal.
class Replicador {
public:
    using Localizar = std::function<GameObject*(int)>;
    using AlEscribir = std::function<void(GameObject&)>;

    // Foto del componente del principal antes de dibujar su panel.
    void antes(Component& primario, const std::string& clave);
    // Compara con la foto y escribe lo que cambio en el mismo componente de
    // los otros objetos. Devuelve cuantas variables cambiaron.
    std::size_t despues(Component& primario, const std::vector<GameObject*>& otros,
                        const AlEscribir& alEscribir);
    bool hayPendiente() const noexcept { return !escrituras_.empty(); }
    // Comando (ya aplicado) que deshace y rehace lo replicado desde el
    // primer cambio; vacia lo pendiente. Busca los objetos por id al usarse.
    std::unique_ptr<IComando> cerrar(Localizar localizar, AlEscribir alEscribir);
    void descartar() noexcept { escrituras_.clear(); }

    struct Escritura {
        int idObjeto = -1;
        std::string clave;
        std::string variable;
        std::string original;
        std::string final;
    };
    const std::vector<Escritura>& escrituras() const noexcept { return escrituras_; }

private:
    std::string clave_;
    Valores foto_;
    std::vector<Escritura> escrituras_;
};

}  // namespace EdicionMultiple

#endif
