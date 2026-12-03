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
// Pinceles del terreno sin editor: el registro de regiones que cambiaron, cada
// pincel, el rayo contra la superficie, el trazo con su parche para deshacer,
// el comando del historial y la colision que se rehace por region.

#include <btBulletDynamicsCommon.h>
#include <funshi_assets/TerrenoAsset.h>

#include <memory>
#include <numeric>
#include <vector>

#include "Comandos/GestorComandos.h"
#include "Comandos/Terreno/PincelTerrenoComando.h"
#include "Fisicas/FormaFisicaTerreno.h"
#include "Objetos/Componentes/Colliders/TerrenoCollider.h"
#include "Objetos/Componentes/Escena/Transform.h"
#include "Objetos/Componentes/Terreno/PincelTerreno.h"
#include "Objetos/Componentes/Terreno/Terreno.h"
#include "Objetos/GameObject.h"
#include "Objetos/GameObjectFactory.h"
#include "Scenes/Registro/SceneRegistry.h"
#include "TerrenoTestsDetalle.h"

namespace fs = std::filesystem;

namespace terreno_tests {
namespace {

bool igual(const RegionTerreno& r, int x0, int z0, int x1, int z1) {
    return r.x0 == x0 && r.z0 == z0 && r.x1 == x1 && r.z1 == z1;
}

void registro(const fs::path& dir) {
    Terreno t;
    t.crearPlano(65, 64.0f, 10.0f, 64.0f, 0.5f, (dir / "registro.ftern").string());
    const auto inicio = t.revisionAlturas();
    RegionTerreno r;
    check(t.regionDesde(MapaTerreno::Alturas, inicio, r) && r.vacia(),
          "sin cambios no hay region que rehacer");
    check(!t.regionDesde(MapaTerreno::Alturas, 0, r), "quien no vio nada rehace todo");

    t.marcarRegion(RegionTerreno{10, 10, 12, 12}, true, false, false);
    t.marcarRegion(RegionTerreno{20, 5, 21, 6}, true, false, false);
    check(t.regionDesde(MapaTerreno::Alturas, inicio, r) && igual(r, 10, 5, 21, 12),
          "la region junta los cambios que faltan ver");
    check(t.regionDesde(MapaTerreno::Alturas, inicio + 1, r) && igual(r, 20, 5, 21, 6),
          "quien vio el primer cambio solo rehace el segundo");
    check(t.regionDesde(MapaTerreno::Pintura, t.revisionPintura(), r) && r.vacia(),
          "un cambio de alturas no toca la pintura");
    check(t.tieneCambiosSinGuardar(), "un cambio por region queda sin guardar");

    const auto antes = t.revisionAlturas();
    t.marcarModificado(true, false, false);
    check(!t.regionDesde(MapaTerreno::Alturas, antes, r),
          "despues de un cambio completo se rehace todo");
    const auto despues = t.revisionAlturas();
    for (int i = 0; i < 300; ++i) t.marcarRegion(RegionTerreno{i % 64, 0, i % 64, 0}, true, false, false);
    check(!t.regionDesde(MapaTerreno::Alturas, despues, r),
          "un cambio que salio del registro obliga a rehacer todo");
    check(t.regionDesde(MapaTerreno::Alturas, t.revisionAlturas() - 3, r) && igual(r, 41, 0, 43, 0),
          "los cambios recientes siguen en el registro");
}

void pincelesAltura(const fs::path& dir) {
    Terreno t;
    t.crearPlano(129, 128.0f, 20.0f, 128.0f, 0.5f, (dir / "pinceles.ftern").string());
    check(casi(PincelTerreno::peso(0.0f, 0.5f), 1.0f) && casi(PincelTerreno::peso(0.4f, 0.5f), 1.0f) &&
              PincelTerreno::peso(1.0f, 0.5f) == 0.0f &&
              PincelTerreno::peso(0.6f, 0.5f) > PincelTerreno::peso(0.9f, 0.5f),
          "el peso es pleno hasta la dureza y cae hasta el borde");

    OpcionesPincelTerreno o;
    o.radio = 8.0f;
    o.fuerza = 1.0f;
    ToquePincelTerreno toque = PincelTerreno::aplicar(t, o, 64.0f, 64.0f, 0.1f);
    check(t.alturaEn(64.0f, 64.0f) > 10.4f, "subir levanta el centro");
    check(casi(t.alturaEn(84.0f, 64.0f), 10.0f, 0.01f), "subir no toca fuera del radio");
    check(!toque.alturas.vacia() && toque.alturas.x0 >= 55 && toque.alturas.x1 <= 73 &&
              toque.splat.vacia() && toque.huecos.vacia(),
          "el toque dice que vertices cambiaron");

    o.modo = ModoPincelTerreno::Bajar;
    PincelTerreno::aplicar(t, o, 30.0f, 30.0f, 0.1f);
    check(t.alturaEn(30.0f, 30.0f) < 9.6f, "bajar hunde el centro");

    o.modo = ModoPincelTerreno::Fijar;
    o.altura = 4.0f;
    for (int i = 0; i < 30; ++i) PincelTerreno::aplicar(t, o, 100.0f, 100.0f, 0.1f);
    check(casi(t.alturaEn(100.0f, 100.0f), 4.0f, 0.05f), "fijar lleva el centro a la altura pedida");
    check(casi(t.alturaEn(100.0f, 115.0f), 10.0f, 0.01f), "fijar no toca fuera del radio");

    // Un pico de un vertice: suavizar lo baja hacia sus vecinos.
    auto* d = t.datosEditables();
    d->heightmap[static_cast<std::size_t>(20 * 129 + 100)] = 65535;
    t.marcarModificado(true, false, false);
    o.modo = ModoPincelTerreno::Suavizar;
    o.radio = 3.0f;
    for (int i = 0; i < 5; ++i) PincelTerreno::aplicar(t, o, 100.0f, 20.0f, 0.1f);
    check(t.alturaEn(100.0f, 20.0f) < 12.0f, "suavizar baja un pico");

    // Rayo: de arriba hacia abajo cae sobre la superficie, tambien con la
    // direccion sin normalizar (la escala del objeto) y en diagonal.
    glm::vec3 p;
    check(PincelTerreno::cortarRayo(t, {64, 50, 64}, {0, -3, 0}, p) &&
              casi(p.y, t.alturaEn(64.0f, 64.0f), 0.01f) && casi(p.x, 64.0f),
          "el rayo vertical toca el terreno en su altura");
    check(PincelTerreno::cortarRayo(t, {-20, 40, 64}, {1, -0.5f, 0}, p) &&
              casi(p.y, t.alturaEn(p.x, p.z), 0.02f),
          "el rayo en diagonal toca la superficie");
    check(!PincelTerreno::cortarRayo(t, {64, 50, 64}, {0, 1, 0}, p), "un rayo hacia arriba no toca");
    check(!PincelTerreno::cortarRayo(t, {-50, 50, -50}, {0, -1, 0}, p),
          "un rayo fuera del terreno no toca");
}

void pincelesPinturaYHuecos(const fs::path& dir) {
    Terreno t;
    t.crearPlano(129, 128.0f, 20.0f, 128.0f, 0.5f, (dir / "pintura.ftern").string());
    OpcionesPincelTerreno o;
    o.modo = ModoPincelTerreno::Pintar;
    o.capa = 2;
    o.radio = 6.0f;
    o.fuerza = 1.0f;
    ToquePincelTerreno toque;
    for (int i = 0; i < 10; ++i) toque = PincelTerreno::aplicar(t, o, 30.0f, 30.0f, 0.1f);
    check(t.capaDominanteEn(30.0f, 30.0f) == 2, "pintar hace dominante la capa elegida");
    check(t.capaDominanteEn(100.0f, 100.0f) == 0, "pintar no toca fuera del radio");
    check(!toque.splat.vacia() && toque.alturas.vacia(), "pintar solo toca el splatmap");
    const auto& splat = t.datos()->splatmap;
    bool suma = true;
    for (std::size_t i = 0; i < splat.size(); i += 4)
        suma = suma && splat[i] + splat[i + 1] + splat[i + 2] + splat[i + 3] == 255;
    check(suma, "los pesos de cada texel siguen sumando 255");

    o.modo = ModoPincelTerreno::Hueco;
    o.radio = 3.0f;
    toque = PincelTerreno::aplicar(t, o, 90.0f, 90.0f, 0.016f);
    check(t.esHuecoEn(90.0f, 90.0f) && t.esHuecoEn(91.5f, 90.0f), "el pincel de hueco perfora el disco");
    check(!t.esHuecoEn(90.0f, 95.0f), "el hueco no pasa del radio");
    check(!toque.huecos.vacia() && toque.huecos.x0 >= 86 && toque.huecos.x1 <= 93,
          "el toque dice que celdas cambiaron");
    toque = PincelTerreno::aplicar(t, o, 90.0f, 90.0f, 0.016f);
    check(toque.vacio(), "repetir el hueco no cambia nada");
    o.modo = ModoPincelTerreno::Tapar;
    PincelTerreno::aplicar(t, o, 90.0f, 90.0f, 0.016f);
    check(!t.esHuecoEn(90.0f, 90.0f), "tapar cierra el hueco");
}

void trazoYDeshacer(const fs::path& dir) {
    SceneRegistry escena;
    auto objeto = GameObjectFactory::createSimpleObject(escena.getRoot(), "Terreno");
    auto componente = std::make_unique<Terreno>();
    Terreno* t = componente.get();
    t->crearPlano(65, 64.0f, 10.0f, 64.0f, 0.3f, (dir / "trazo.ftern").string());
    objeto->addComponent(std::move(componente));
    GameObject* enEscena = escena.createObject(std::move(objeto), nullptr);

    const auto alturas0 = t->datos()->heightmap;
    const auto splat0 = t->datos()->splatmap;
    const auto huecos0 = t->datos()->holemap;

    // Un trazo con tres pinceles distintos.
    TrazoTerreno trazo;
    trazo.empezar(*t);
    OpcionesPincelTerreno o;
    o.radio = 5.0f;
    // Rayo en diagonal hacia (20, z) antes de cambiar el suelo.
    const glm::vec3 origenRayo(-10.0f, 15.0f, 20.0f), dirRayo(1.0f, -0.4f, 0.0f);
    glm::vec3 antes, durante, actual;
    check(trazo.alturasIniciales() == nullptr &&
              PincelTerreno::cortarRayo(*t, origenRayo, dirRayo, antes, trazo.alturasIniciales()),
          "sin cambios de altura el trazo corta el terreno actual");
    for (int i = 0; i < 6; ++i) trazo.aplicar(*t, o, 20.0f + i, 20.0f, 0.05f);
    check(trazo.alturasIniciales() != nullptr &&
              PincelTerreno::cortarRayo(*t, origenRayo, dirRayo, durante, trazo.alturasIniciales()) &&
              glm::length(durante - antes) < 1e-3f,
          "durante el trazo el mismo rayo cae en el mismo punto aunque el suelo subio");
    check(PincelTerreno::cortarRayo(*t, origenRayo, dirRayo, actual) &&
              glm::length(actual - antes) > 0.05f,
          "contra el suelo ya subido el punto se correria");
    o.modo = ModoPincelTerreno::Pintar;
    o.capa = 1;
    trazo.aplicar(*t, o, 40.0f, 40.0f, 0.2f);
    o.modo = ModoPincelTerreno::Hueco;
    trazo.aplicar(*t, o, 50.0f, 10.0f, 0.016f);
    const auto alturas1 = t->datos()->heightmap;
    const auto splat1 = t->datos()->splatmap;
    const auto huecos1 = t->datos()->holemap;
    ParcheTerreno parche = trazo.terminar(*t);
    check(!trazo.activo() && !parche.alturas.vacio() && !parche.splat.vacio() && !parche.huecos.vacio(),
          "el trazo junta los tres mapas que toco");
    check(parche.bytes() < (alturas0.size() * 2 + splat0.size() + huecos0.size()) / 4,
          "el parche guarda solo la parte que cambio");

    GestorComandos comandos;
    comandos.ejecutar(std::make_unique<PincelTerrenoComando>(&escena, enEscena->getId(), parche));
    check(t->datos()->heightmap == alturas1, "ejecutar el trazo ya aplicado lo deja igual");
    comandos.deshacer();
    check(t->datos()->heightmap == alturas0 && t->datos()->splatmap == splat0 &&
              t->datos()->holemap == huecos0,
          "deshacer devuelve los tres mapas a como estaban");
    comandos.rehacer();
    check(t->datos()->heightmap == alturas1 && t->datos()->splatmap == splat1 &&
              t->datos()->holemap == huecos1,
          "rehacer vuelve a aplicar el trazo entero");

    // Un parche de otra resolucion no se aplica.
    parche.resolucion = 129;
    check(!aplicarParche(*t, parche, true), "un parche de otra resolucion no se aplica");
}

void colisionSigueAlPincel(const fs::path& dir) {
    auto obj = GameObjectFactory::createSimpleObject(nullptr);
    obj->addComponent(std::make_unique<Terreno>());
    Terreno* t = obj->getComponent<Terreno>();
    t->crearPlano(129, 128.0f, 10.0f, 128.0f, 0.5f, (dir / "colision.ftern").string());
    obj->addComponent(std::unique_ptr<Component>(
        new TerrenoCollider(1.0f, obj->getComponent<Transform>(), obj.get())));
    auto* col = obj->getComponent<TerrenoCollider>();
    check(col != nullptr && col->getCollisionShape() != nullptr, "el collider arma su forma");
    if (!col || !col->forma()) return;
    check(col->sincronizar() == TerrenoCollider::Sincronizacion::AlDia, "recien armada esta al dia");
    check(col->forma()->bloquesMalla() == 0, "sin huecos no hay bloques de malla");

    OpcionesPincelTerreno o;
    o.modo = ModoPincelTerreno::Hueco;
    o.radio = 3.0f;
    PincelTerreno::aplicar(*t, o, 20.0f, 20.0f, 0.016f);
    check(col->sincronizar() == TerrenoCollider::Sincronizacion::Region,
          "un hueco con el pincel rehace solo su region");
    check(col->forma()->bloquesMalla() == 1 && col->forma()->bloquesHeightfield() == 3,
          "el bloque perforado pasa a malla");
    check(col->sincronizar() == TerrenoCollider::Sincronizacion::AlDia, "despues queda al dia");

    t->marcarModificado(true, false, false);
    check(col->sincronizar() == TerrenoCollider::Sincronizacion::Completa,
          "un cambio completo pide recrear la forma");
}

}  // namespace

void pinceles(const fs::path& dir) {
    registro(dir);
    pincelesAltura(dir);
    pincelesPinturaYHuecos(dir);
    trazoYDeshacer(dir);
    colisionSigueAlPincel(dir);
}

}  // namespace terreno_tests
