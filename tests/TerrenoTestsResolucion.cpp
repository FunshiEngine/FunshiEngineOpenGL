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
// Cantidad de vertices de un terreno ya creado: remuestrear conserva la forma,
// la pintura y los huecos; el deshacer y la propiedad resolution.

#include <cstdint>
#include <funshi_assets/TerrenoAsset.h>
#include <memory>
#include "Comandos/GestorComandos.h"
#include "Comandos/Terreno/ResolucionTerrenoComando.h"
#include "Inspeccion/PropiedadesComponentes.h"
#include "Objetos/Componentes/Terreno/Terreno.h"
#include "Objetos/GameObject.h"
#include "Objetos/GameObjectFactory.h"
#include "Scenes/Registro/SceneRegistry.h"
#include "TerrenoTestsDetalle.h"

namespace fs = std::filesystem;

namespace terreno_tests {
namespace {

constexpr float kLado = 64.0f;
constexpr float kAlto = 10.0f;

// Plano de 65 vertices con una rampa en x (el bilineal la reproduce exacta),
// un hueco en la celda (10, 10) y la capa 2 en la mitad z > 32.
void prepararRampa(Terreno& t, const fs::path& ruta) {
    t.crearPlano(65, kLado, kAlto, kLado, 0.5f, ruta.string());
    auto& d = *t.datosEditables();
    for (int z = 0; z < d.resolucion; ++z)
        for (int x = 0; x < d.resolucion; ++x)
            d.heightmap[static_cast<std::size_t>(z * d.resolucion + x)] =
                static_cast<std::uint16_t>(65535.0f * static_cast<float>(x) / 64.0f + 0.5f);
    d.holemap[static_cast<std::size_t>(10 * 64 + 10)] = 0u;
    const auto canales = static_cast<std::size_t>(d.canalesSplat);
    for (int z = d.resolucionSplat / 2; z < d.resolucionSplat; ++z)
        for (int x = 0; x < d.resolucionSplat; ++x) {
            std::uint8_t* texel =
                &d.splatmap[static_cast<std::size_t>(z * d.resolucionSplat + x) * canales];
            texel[0] = 0u;
            texel[2] = 255u;
        }
    t.marcarModificado(true, true, true);
}

void formaPinturaYHuecos(const fs::path& dir) {
    Terreno t;
    prepararRampa(t, dir / "vertices.ftern");
    const auto splat = t.datos()->splatmap;
    const auto revision = t.revisionAlturas();

    check(t.cambiarResolucion(129) && t.resolucion() == 129, "se sube de 65 a 129 vertices");
    check(casi(t.alturaEn(20.0f, 7.0f), kAlto * 20.0f / kLado, 0.01f) &&
              casi(t.alturaEn(51.5f, 40.0f), kAlto * 51.5f / kLado, 0.01f),
          "subir los vertices conserva la forma");
    check(t.datos()->splatmap == splat && t.capaDominanteEn(30.0f, 50.0f) == 2 &&
              t.capaDominanteEn(30.0f, 10.0f) == 0,
          "subir los vertices conserva la pintura");
    check(t.esHuecoEn(10.5f, 10.5f) && !t.esHuecoEn(12.5f, 10.5f),
          "subir los vertices conserva el hueco en su lugar");
    check(t.revisionAlturas() != revision && t.tieneCambiosSinGuardar(),
          "el cambio avisa al renderer y queda sin guardar");

    check(t.cambiarResolucion(33) && t.resolucion() == 33 &&
              casi(t.alturaEn(32.0f, 32.0f), kAlto * 0.5f, 0.01f),
          "se baja a 33 vertices");

    check(!t.cambiarResolucion(100) && t.resolucion() == 33 && !t.getUltimoError().empty(),
          "una cantidad que no es 2^n + 1 se rechaza sin tocar los datos");
    Terreno vacio;
    check(!vacio.cambiarResolucion(129), "sin datos no hay nada que cambiar");
}

void deshacerVertices(const fs::path& dir) {
    SceneRegistry escena;
    auto objeto = GameObjectFactory::createSimpleObject(escena.getRoot(), "Terreno");
    auto componente = std::make_unique<Terreno>();
    Terreno* t = componente.get();
    prepararRampa(*t, dir / "deshacer-vertices.ftern");
    objeto->addComponent(std::move(componente));
    GameObject* enEscena = escena.createObject(std::move(objeto), nullptr);
    const auto alturas0 = t->datos()->heightmap;
    const auto huecos0 = t->datos()->holemap;

    GestorComandos comandos;
    auto antes = t->copiaDatos();
    t->cambiarResolucion(33);
    comandos.ejecutar(std::make_unique<ResolucionTerrenoComando>(
        &escena, enEscena->getId(), std::move(antes), t->copiaDatos(), "Vertices"));
    check(t->resolucion() == 33, "el comando ya esta aplicado");
    comandos.deshacer();
    check(t->resolucion() == 65 && t->datos()->heightmap == alturas0 &&
              t->datos()->holemap == huecos0,
          "deshacer devuelve los vertices y el detalle de antes");
    comandos.rehacer();
    check(t->resolucion() == 33, "rehacer vuelve a bajarlos");
}

void propiedadResolucion(const fs::path& dir) {
    const auto* prop =
        MotorInspeccion::CatalogoPropiedades::instancia().buscar("Terreno", "resolution");
    check(prop != nullptr, "el Terreno expone resolution");
    if (!prop) return;
    Terreno t;
    t.crearPlano(65, kLado, kAlto, kLado, 0.5f, (dir / "propiedad-vertices.ftern").string());
    std::string error;
    check(prop->escribir(&t, "257", error) && t.resolucion() == 257 && prop->leer(&t) == "257",
          "resolution cambia los vertices");
}

}  // namespace

void vertices(const fs::path& dir) {
    formaPinturaYHuecos(dir);
    deshacerVertices(dir);
    propiedadResolucion(dir);
}

}  // namespace terreno_tests
