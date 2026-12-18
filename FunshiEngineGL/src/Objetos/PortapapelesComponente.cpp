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
#include "PortapapelesComponente.h"

#include <atomic>
#include <filesystem>
#include <fstream>
#include <typeinfo>

#include "GameObject.h"
#include "Componentes/Colliders/Collider.h"
#include "Componentes/Escena/Transform.h"
#include "Componentes/Nucleo/CatalogoComponentes.h"
#include "Componentes/Nucleo/Component.h"
#include "Componentes/Nucleo/ComponentFactory.h"
#include "../Herramientas/TypeUtils.h"

namespace {

namespace fs = std::filesystem;

struct EstadoTransform {
    bool valido = false;
    float pos[3] = {0.0f, 0.0f, 0.0f};
    float rot[4] = {0.0f, 0.0f, 1.0f, 0.0f};
    float esc[3] = {1.0f, 1.0f, 1.0f};
    bool childsFreeze = false;
    bool gizmoHabilitado = true;
};

EstadoTransform guardarTransform(const Transform* t) {
    EstadoTransform s;
    if (!t) return s;
    s.valido = true;
    const float* p = const_cast<Transform*>(t)->getTranslatef();
    const float* r = const_cast<Transform*>(t)->getRotatef();
    const float* e = const_cast<Transform*>(t)->getScalef();
    for (int i = 0; i < 3; ++i) s.pos[i] = p[i];
    for (int i = 0; i < 4; ++i) s.rot[i] = r[i];
    for (int i = 0; i < 3; ++i) s.esc[i] = e[i];
    s.childsFreeze = t->childsFreeze;
    s.gizmoHabilitado = t->gizmoHabilitado;
    return s;
}

void restaurarTransform(Transform* t, const EstadoTransform& s) {
    if (!t || !s.valido) return;
    t->setTranslatef(s.pos[0], s.pos[1], s.pos[2]);
    t->setRotatef(s.rot[0], s.rot[1], s.rot[2], s.rot[3]);
    t->setScalef(s.esc[0], s.esc[1], s.esc[2]);
    t->childsFreeze = s.childsFreeze;
    t->gizmoHabilitado = s.gizmoHabilitado;
}

fs::path rutaTemporalUnica() {
    static std::atomic<unsigned long long> contador{0};
    return fs::temp_directory_path() /
           ("funshi_comp_clip_" + std::to_string(++contador) + ".bin");
}

std::string tipoCanonico(const std::string& tipoCrudo) {
    const std::string simple = nombreSimpleTipo(tipoCrudo);
    if (const DescriptorComponente* d =
            CatalogoComponentes::instancia().buscar(simple)) {
        return d->nombre;
    }
    return simple;
}

} // namespace

PortapapelesComponente& PortapapelesComponente::instancia() {
    static PortapapelesComponente clip;
    return clip;
}

void PortapapelesComponente::limpiar() {
    tipo_.clear();
    bytes_.clear();
}

bool PortapapelesComponente::capturarBytes(Component& componente,
                                           std::vector<char>& salida) {
    salida.clear();
    const fs::path temporal = rutaTemporalUnica();
    {
        std::ofstream out(temporal, std::ios::binary);
        if (!out) return false;
        componente.saveComponent(&out);
        if (!out) {
            out.close();
            std::error_code ec;
            fs::remove(temporal, ec);
            return false;
        }
    }
    std::ifstream in(temporal, std::ios::binary | std::ios::ate);
    if (!in) {
        std::error_code ec;
        fs::remove(temporal, ec);
        return false;
    }
    const std::streamsize tam = in.tellg();
    if (tam < 0) {
        in.close();
        std::error_code ec;
        fs::remove(temporal, ec);
        return false;
    }
    salida.resize(static_cast<std::size_t>(tam));
    in.seekg(0, std::ios::beg);
    if (tam > 0 && !in.read(salida.data(), tam)) {
        salida.clear();
        in.close();
        std::error_code ec;
        fs::remove(temporal, ec);
        return false;
    }
    in.close();
    std::error_code ec;
    fs::remove(temporal, ec);
    return !salida.empty();
}

bool PortapapelesComponente::aplicarBytes(Component& componente,
                                          GameObject& destino,
                                          const std::vector<char>& datos) {
    if (datos.empty()) return false;
    const fs::path temporal = rutaTemporalUnica();
    {
        std::ofstream out(temporal, std::ios::binary);
        if (!out) return false;
        out.write(datos.data(), static_cast<std::streamsize>(datos.size()));
        if (!out) {
            out.close();
            std::error_code ec;
            fs::remove(temporal, ec);
            return false;
        }
    }
    // Collider::deserializeComponent deserializa transformOfDadObject; se
    // preserva el Transform de la entidad destino para mantener su pose actual.
    const bool esCollider = dynamic_cast<Collider*>(&componente) != nullptr;
    Transform* transformDestino =
        esCollider ? destino.getComponent<Transform>() : nullptr;
    const EstadoTransform backupTransform = guardarTransform(transformDestino);

    bool ok = false;
    {
        std::ifstream in(temporal, std::ios::binary);
        if (in) {
            componente.loadComponent(&in);
            ok = !in.fail() && !in.bad();
            if (ok) {
                if (esCollider) restaurarTransform(transformDestino, backupTransform);
                componente.onLoaded(destino);
            } else if (esCollider) {
                restaurarTransform(transformDestino, backupTransform);
            }
        }
    }
    std::error_code ec;
    fs::remove(temporal, ec);
    return ok;
}

bool PortapapelesComponente::copiar(Component& componente) {
    const std::string tipo = tipoCanonico(demangle(typeid(componente).name()));
    const DescriptorComponente* d = CatalogoComponentes::instancia().buscar(tipo);
    if (d && d->soloRaiz) return false;

    std::vector<char> captura;
    if (!capturarBytes(componente, captura)) return false;
    tipo_ = tipo;
    bytes_ = std::move(captura);
    return true;
}

bool PortapapelesComponente::puedePegarComoNuevo(const GameObject& destino) const {
    if (!tieneDatos()) return false;
    const DescriptorComponente* d = CatalogoComponentes::instancia().buscar(tipo_);
    if (!d || d->soloRaiz || !d->crear) return false;
    if (!CatalogoComponentes::instancia().puedeAgregar(destino, d->nombre)) return false;
    if (d->prerequisito && !d->prerequisito(const_cast<GameObject&>(destino))) return false;
    return true;
}

bool PortapapelesComponente::coincideTipo(const Component& destinoComp) const {
    if (!tieneDatos()) return false;
    return tipoCanonico(demangle(typeid(destinoComp).name())) == tipo_;
}

std::unique_ptr<Component> PortapapelesComponente::crearCopiaPara(
    GameObject& destino) const {
    if (!puedePegarComoNuevo(destino)) return nullptr;
    std::unique_ptr<Component> nuevo = ComponentFactory::create(tipo_, destino);
    if (!nuevo) return nullptr;
    if (!aplicarBytes(*nuevo, destino, bytes_)) return nullptr;
    return nuevo;
}

bool PortapapelesComponente::pegarValoresEn(Component& destinoComp,
                                            GameObject& destinoObj) const {
    if (!coincideTipo(destinoComp)) return false;
    return aplicarBytes(destinoComp, destinoObj, bytes_);
}
