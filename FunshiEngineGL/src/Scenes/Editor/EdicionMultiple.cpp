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
#include "EdicionMultiple.h"

#include <algorithm>
#include <iterator>

#include "../../Comandos/IComando.h"
#include "../../Herramientas/TypeUtils.h"
#include "../../Inspeccion/PropiedadesComponentes.h"
#include "../../Objetos/Componentes/Scripting/Script.h"
#include "../../Objetos/GameObject.h"

namespace EdicionMultiple {

using MotorInspeccion::CatalogoPropiedades;
using MotorInspeccion::DefPropiedad;

std::string clave(Component& componente) {
    std::string tipo = nombreSimpleTipo(typeid(componente));
    if (auto* script = dynamic_cast<Script*>(&componente)) tipo += ":" + script->getPath();
    return tipo;
}

std::string tipoDeClave(const std::string& clave) {
    return clave.substr(0, clave.find(':'));
}

namespace {

template <typename F>
void recorrer(GameObject& objeto, F&& f) {
    ListaDE<Component*>* lista = objeto.getComponents();
    if (!lista || lista->isEmpty()) return;
    for (Position<Component*>* p = lista->first(); p != nullptr;
         p = p != lista->last() ? lista->next(p) : nullptr) {
        if (Component* c = p->getElement()) {
            if (f(*c)) return;
        }
    }
}

}  // namespace

Component* buscar(GameObject& objeto, const std::string& buscada) {
    Component* encontrado = nullptr;
    recorrer(objeto, [&](Component& c) {
        if (clave(c) != buscada) return false;
        encontrado = &c;
        return true;
    });
    return encontrado;
}

std::vector<std::string> clavesComunes(const std::vector<GameObject*>& objetos) {
    std::vector<std::string> comunes;
    if (objetos.empty() || !objetos.front()) return comunes;
    recorrer(*objetos.front(), [&](Component& c) {
        const std::string k = clave(c);
        if (std::find(comunes.begin(), comunes.end(), k) != comunes.end()) return false;
        const bool enTodos = std::all_of(objetos.begin() + 1, objetos.end(), [&](GameObject* o) {
            return o && buscar(*o, k) != nullptr;
        });
        if (enTodos) comunes.push_back(k);
        return false;
    });
    return comunes;
}

bool tieneVariables(const std::string& k) {
    const auto* defs = CatalogoPropiedades::instancia().de(tipoDeClave(k));
    return defs && !defs->empty();
}

Valores leer(Component& componente, const std::string& k) {
    Valores valores;
    const auto* defs = CatalogoPropiedades::instancia().de(tipoDeClave(k));
    if (!defs) return valores;
    valores.reserve(defs->size());
    for (const DefPropiedad& d : *defs)
        if (d.leer) valores.emplace_back(d.nombre, d.leer(&componente));
    return valores;
}

namespace {

bool escribirEn(GameObject& objeto, const std::string& k, const std::string& variable,
                const std::string& valor) {
    Component* c = buscar(objeto, k);
    const DefPropiedad* d = CatalogoPropiedades::instancia().buscar(tipoDeClave(k), variable);
    if (!c || !d || !d->escribir) return false;
    std::string error;
    return d->escribir(c, valor, error);
}

class ComandoReplica : public IComando {
public:
    ComandoReplica(std::vector<Replicador::Escritura> escrituras, Replicador::Localizar localizar,
                   Replicador::AlEscribir alEscribir)
        : escrituras_(std::move(escrituras)), localizar_(std::move(localizar)),
          alEscribir_(std::move(alEscribir)) {}

    void ejecutar() override {
        for (const auto& e : escrituras_) aplicar(e, e.final);
    }
    void deshacer() override {
        for (auto it = escrituras_.rbegin(); it != escrituras_.rend(); ++it)
            aplicar(*it, it->original);
    }
    std::string descripcion() const override { return "Editar varios objetos"; }

private:
    void aplicar(const Replicador::Escritura& e, const std::string& valor) {
        GameObject* o = localizar_ ? localizar_(e.idObjeto) : nullptr;
        if (o && escribirEn(*o, e.clave, e.variable, valor) && alEscribir_) alEscribir_(*o);
    }

    std::vector<Replicador::Escritura> escrituras_;
    Replicador::Localizar localizar_;
    Replicador::AlEscribir alEscribir_;
};

}  // namespace

void Replicador::antes(Component& primario, const std::string& k) {
    clave_ = k;
    foto_ = leer(primario, k);
}

std::size_t Replicador::despues(Component& primario, const std::vector<GameObject*>& otros,
                                const AlEscribir& alEscribir) {
    const Valores ahora = leer(primario, clave_);
    std::size_t cambios = 0;
    for (std::size_t i = 0; i < ahora.size() && i < foto_.size(); ++i) {
        if (ahora[i].second == foto_[i].second) continue;
        ++cambios;
        const std::string& variable = ahora[i].first;
        for (GameObject* o : otros) {
            if (!o) continue;
            Component* c = buscar(*o, clave_);
            const DefPropiedad* d =
                CatalogoPropiedades::instancia().buscar(tipoDeClave(clave_), variable);
            if (!c || !d || !d->leer) continue;
            const int id = o->getId();
            auto it = std::find_if(escrituras_.begin(), escrituras_.end(), [&](const Escritura& e) {
                return e.idObjeto == id && e.clave == clave_ && e.variable == variable;
            });
            if (it == escrituras_.end()) {
                escrituras_.push_back({id, clave_, variable, d->leer(c), ahora[i].second});
                it = std::prev(escrituras_.end());
            } else {
                it->final = ahora[i].second;
            }
            if (escribirEn(*o, clave_, variable, ahora[i].second) && alEscribir) alEscribir(*o);
        }
    }
    foto_ = ahora;
    return cambios;
}

std::unique_ptr<IComando> Replicador::cerrar(Localizar localizar, AlEscribir alEscribir) {
    if (escrituras_.empty()) return nullptr;
    auto comando = std::make_unique<ComandoReplica>(std::move(escrituras_), std::move(localizar),
                                                    std::move(alEscribir));
    escrituras_.clear();
    return comando;
}

}  // namespace EdicionMultiple
