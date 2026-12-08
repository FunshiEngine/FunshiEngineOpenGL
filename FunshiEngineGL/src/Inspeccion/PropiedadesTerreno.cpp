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
// Propiedades de la lista de capas del Terreno para la API y la CLI:
// layerCount (cantidad) y layers (la lista entera en JSON).

#include <nlohmann/json.hpp>

#include "PropiedadesComponentesDetalle.h"

namespace MotorInspeccion {

namespace {

using nlohmann::json;

json capasAJson(const Terreno& t) {
    json lista = json::array();
    for (const CapaTerreno& c : t.capas())
        lista.push_back({{"name", c.nombre},
                         {"color", {c.color[0], c.color[1], c.color[2]}},
                         {"texture", c.rutaTextura},
                         {"textureSize", c.tamanoTextura},
                         {"normalMap", c.rutaNormal},
                         {"normalStrength", c.fuerzaNormal},
                         {"antiTiling", c.antiTiling}});
    return lista;
}

// Interpreta la lista. Cada capa puede omitir campos: toma los de la capa que
// ya esta en ese lugar (o los de una capa nueva).
bool capasDesdeJson(const std::string& texto, const Terreno& t, std::vector<CapaTerreno>& capas,
                    std::string& error) {
    const json lista = json::parse(texto, nullptr, false);
    if (lista.is_discarded() || !lista.is_array()) {
        error = "Se esperaba una lista JSON de capas";
        return false;
    }
    if (lista.empty() || lista.size() > static_cast<std::size_t>(Terreno::kCapasMax)) {
        error = "La lista tiene que tener entre 1 y " + std::to_string(Terreno::kCapasMax) +
                " capas";
        return false;
    }
    capas.clear();
    for (std::size_t i = 0; i < lista.size(); ++i) {
        const json& j = lista[i];
        if (!j.is_object()) {
            error = "La capa " + std::to_string(i) + " no es un objeto";
            return false;
        }
        CapaTerreno c = i < t.capas().size() ? t.capas()[i] : t.capaNueva();
        if (j.contains("name") && j["name"].is_string()) c.nombre = j["name"].get<std::string>();
        if (j.contains("color")) {
            const json& col = j["color"];
            if (!col.is_array() || col.size() != 3 ||
                !std::all_of(col.begin(), col.end(), [](const json& v) { return v.is_number(); })) {
                error = "El color de la capa " + std::to_string(i) + " debe ser [r, g, b]";
                return false;
            }
            for (int k = 0; k < 3; ++k) c.color[k] = col[static_cast<std::size_t>(k)].get<float>();
        }
        if (j.contains("texture") && j["texture"].is_string())
            c.rutaTextura = j["texture"].get<std::string>();
        if (j.contains("textureSize") && j["textureSize"].is_number())
            c.tamanoTextura = j["textureSize"].get<float>();
        if (j.contains("normalMap") && j["normalMap"].is_string())
            c.rutaNormal = j["normalMap"].get<std::string>();
        if (j.contains("normalStrength") && j["normalStrength"].is_number())
            c.fuerzaNormal = j["normalStrength"].get<float>();
        if (j.contains("antiTiling") && j["antiTiling"].is_boolean())
            c.antiTiling = j["antiTiling"].get<bool>();
        capas.push_back(std::move(c));
    }
    return true;
}

}  // namespace

std::vector<DefPropiedad> propiedadesCapasTerreno() {
    std::vector<DefPropiedad> props;
    props.push_back(propiedadEntera<Terreno>(
        "layerCount", "Cantidad de capas de pintura",
        [](Terreno* t) { return t->cantidadCapas(); },
        [](Terreno* t, int v) { t->setCantidadCapas(v); }));
    props.push_back(propiedadFlotante<Terreno>(
        "blendContrast", "Contraste de mezcla por altura",
        [](Terreno* t) { return t->getContrasteMezcla(); },
        [](Terreno* t, float v) { t->setContrasteMezcla(v); }));

    DefPropiedad capas;
    capas.nombre = "layers";
    capas.etiqueta =
        "Capas de pintura (JSON: [{\"name\", \"color\": [r, g, b], \"texture\", \"textureSize\"}])";
    capas.tipo = TipoValor::Texto;
    capas.leer = [](void* c) { return capasAJson(*static_cast<Terreno*>(c)).dump(); };
    capas.validar = [](const std::string& texto, std::string& error) {
        Terreno vacio;
        std::vector<CapaTerreno> lista;
        return capasDesdeJson(texto, vacio, lista, error);
    };
    capas.escribir = [](void* c, const std::string& texto, std::string& error) {
        auto* t = static_cast<Terreno*>(c);
        std::vector<CapaTerreno> lista;
        if (!capasDesdeJson(texto, *t, lista, error)) return false;
        // La cantidad primero (las que sobran se quitan con su pintura), despues
        // los datos de cada una.
        t->setCantidadCapas(static_cast<int>(lista.size()));
        for (int i = 0; i < static_cast<int>(lista.size()); ++i) {
            const CapaTerreno& capa = lista[static_cast<std::size_t>(i)];
            t->setCapaNombre(i, capa.nombre);
            t->setCapaColor(i, capa.color[0], capa.color[1], capa.color[2]);
            t->setCapaTextura(i, capa.rutaTextura);
            t->setCapaTamanoTextura(i, capa.tamanoTextura);
            t->setCapaNormal(i, capa.rutaNormal);
            t->setCapaFuerzaNormal(i, capa.fuerzaNormal);
            t->setCapaAntiTiling(i, capa.antiTiling);
        }
        return true;
    };
    props.push_back(std::move(capas));
    return props;
}

}  // namespace MotorInspeccion
