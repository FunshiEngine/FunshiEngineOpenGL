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
// Capas de pintura sin cupo fijo: agregar y quitar capas con su pintura, la
// escena y el .ftern con mas de 4 canales, el deshacer y la propiedad JSON.

#include <funshi_assets/TerrenoAsset.h>
#include <fstream>
#include <memory>
#include <vector>
#include "Comandos/GestorComandos.h"
#include "Comandos/Terreno/CapasTerrenoComando.h"
#include "Inspeccion/PropiedadesComponentes.h"
#include "Objetos/Componentes/Terreno/PincelTerreno.h"
#include "Objetos/Componentes/Terreno/Terreno.h"
#include "Objetos/GameObject.h"
#include "Objetos/GameObjectFactory.h"
#include "Scenes/Registro/SceneRegistry.h"
#include "TerrenoTestsDetalle.h"

namespace fs = std::filesystem;

namespace terreno_tests {
namespace {

// Todos los texels suman 255 entre las capas que existen.
bool sumanTodos(const Terreno& t) {
    const auto& d = *t.datos();
    const auto canales = static_cast<std::size_t>(d.canalesSplat);
    for (std::size_t i = 0; i < d.splatmap.size(); i += canales) {
        int suma = 0;
        for (int c = 0; c < t.cantidadCapas(); ++c) suma += d.splatmap[i + static_cast<std::size_t>(c)];
        if (suma != 255) return false;
    }
    return true;
}

void pintar(Terreno& t, int capa, float x, float z) {
    OpcionesPincelTerreno o;
    o.modo = ModoPincelTerreno::Pintar;
    o.capa = capa;
    o.radio = 6.0f;
    o.fuerza = 1.0f;
    o.dureza = 0.9f;
    for (int i = 0; i < 20; ++i) PincelTerreno::aplicar(t, o, x, z, 0.2f);
}

void listaYCanales(const fs::path& dir) {
    Terreno t;
    check(t.cantidadCapas() == Terreno::kCapasIniciales, "un terreno nuevo tiene las 4 capas");
    check(t.crearPlano(65, 64.0f, 10.0f, 64.0f, 0.5f, (dir / "capas.ftern").string()) &&
              t.datos()->canalesSplat == 4,
          "con 4 capas el splatmap tiene 4 canales");

    for (int i = 0; i < 3; ++i) t.agregarCapa(t.capaNueva());
    check(t.cantidadCapas() == 7 && t.datos()->canalesSplat == 8,
          "con 7 capas el splatmap pasa a 8 canales");
    check(t.capa(4).nombre == "Capa 5" && t.capa(6).nombre == "Capa 7",
          "las capas nuevas se nombran en orden");
    check(t.capaDominanteEn(32.0f, 32.0f) == 0 && sumanTodos(t),
          "agregar capas no cambia la pintura");

    pintar(t, 5, 20.0f, 20.0f);
    check(t.capaDominanteEn(20.0f, 20.0f) == 5 && sumanTodos(t),
          "se puede pintar una capa mas alla de la cuarta");
    t.setCapaNombre(5, "Barro");
    t.setCapaColor(5, 0.4f, 0.3f, 0.2f);

    // La escena guarda la lista entera y el .ftern los 8 canales (v2).
    const std::string escena = (dir / "capas.bin").string();
    {
        std::ofstream f(escena, std::ios::binary);
        t.saveComponent(&f);
    }
    Terreno leido;
    {
        std::ifstream f(escena, std::ios::binary);
        leido.loadComponent(&f);
    }
    check(leido.cantidadCapas() == 7 && leido.capa(5).nombre == "Barro" &&
              casi(leido.capa(5).color[0], 0.4f),
          "la escena guarda cantidad, nombres y colores de las capas");
    check(leido.cargarDatos(leido.getRutaDatos()) && leido.datos()->canalesSplat == 8 &&
              leido.capaDominanteEn(20.0f, 20.0f) == 5,
          "el .ftern guardado conserva la pintura de las capas extra");

    // Quitar una capa anterior corre los indices; quitar la pintada reparte
    // su peso entre las demas.
    check(t.quitarCapa(1) && t.cantidadCapas() == 6 && t.capa(4).nombre == "Barro" &&
              t.capaDominanteEn(20.0f, 20.0f) == 4 && sumanTodos(t),
          "quitar una capa corre las siguientes con su pintura");
    check(t.quitarCapa(4) && t.capaDominanteEn(20.0f, 20.0f) == 0 && sumanTodos(t),
          "quitar la capa pintada devuelve el peso a las otras");
    t.setCantidadCapas(3);
    check(t.cantidadCapas() == 3 && t.datos()->canalesSplat == 4 && sumanTodos(t),
          "con menos capas el splatmap vuelve a 4 canales");
    t.setCantidadCapas(1);
    check(!t.quitarCapa(0) && t.cantidadCapas() == 1, "la ultima capa no se quita");

    // Un .ftern de 4 canales en una escena con mas capas se agranda al leerlo.
    Terreno muchas;
    muchas.setCantidadCapas(9);
    check(muchas.cargarDatos((dir / "plano4.ftern").string()) == false,
          "sin archivo no hay datos");
    Terreno cuatro;
    cuatro.crearPlano(33, 32.0f, 5.0f, 32.0f, 0.5f, (dir / "plano4.ftern").string());
    check(muchas.cargarDatos((dir / "plano4.ftern").string()) &&
              muchas.datos()->canalesSplat == 12 && sumanTodos(muchas),
          "un .ftern de 4 canales se agranda a las capas de la escena");
}

void deshacerCapas(const fs::path& dir) {
    SceneRegistry escena;
    auto objeto = GameObjectFactory::createSimpleObject(escena.getRoot(), "Terreno");
    auto componente = std::make_unique<Terreno>();
    Terreno* t = componente.get();
    t->crearPlano(65, 64.0f, 10.0f, 64.0f, 0.5f, (dir / "deshacer-capas.ftern").string());
    objeto->addComponent(std::move(componente));
    GameObject* enEscena = escena.createObject(std::move(objeto), nullptr);
    pintar(*t, 2, 30.0f, 30.0f);
    const auto splat0 = t->datos()->splatmap;

    GestorComandos comandos;
    EstadoCapasTerreno antes = t->estadoCapas(true);
    t->quitarCapa(2);
    comandos.ejecutar(std::make_unique<CapasTerrenoComando>(
        &escena, enEscena->getId(), std::move(antes), t->estadoCapas(true), "Quitar capa"));
    check(t->cantidadCapas() == 3 && t->capaDominanteEn(30.0f, 30.0f) != 2,
          "el comando de quitar ya esta aplicado");
    comandos.deshacer();
    check(t->cantidadCapas() == 4 && t->capa(2).nombre == "Arena" &&
              t->datos()->splatmap == splat0,
          "deshacer devuelve la capa con su pintura");
    comandos.rehacer();
    check(t->cantidadCapas() == 3 && t->capa(2).nombre == "Nieve", "rehacer la vuelve a quitar");
    comandos.deshacer();

    // Un trazo de pintura hecho con 4 canales no se pega sobre 8.
    TrazoTerreno trazo;
    trazo.empezar(*t);
    OpcionesPincelTerreno o;
    o.modo = ModoPincelTerreno::Pintar;
    o.capa = 1;
    trazo.aplicar(*t, o, 10.0f, 10.0f, 0.2f);
    ParcheTerreno parche = trazo.terminar(*t);
    for (int i = 0; i < 2; ++i) t->agregarCapa(t->capaNueva());
    check(!parche.splat.vacio() && parche.splat.canales == 4 && !aplicarParche(*t, parche, true),
          "un parche de pintura con otros canales no se aplica");
}

void propiedadJson() {
    const auto& catalogo = MotorInspeccion::CatalogoPropiedades::instancia();
    const auto* capas = catalogo.buscar("Terreno", "layers");
    const auto* cantidad = catalogo.buscar("Terreno", "layerCount");
    check(capas && cantidad, "el Terreno expone layers y layerCount");
    if (!capas || !cantidad) return;
    Terreno t;
    std::string error;
    check(capas->escribir(&t,
                          R"([{"name":"Pasto"},{"name":"Lava","color":[1,0.2,0]},)"
                          R"({"name":"Hielo","textureSize":3}])",
                          error) &&
              t.cantidadCapas() == 3 && t.capa(1).nombre == "Lava" &&
              casi(t.capa(1).color[1], 0.2f) && casi(t.capa(2).tamanoTextura, 3.0f),
          "layers reemplaza la lista desde JSON");
    check(capas->leer(&t).find("\"Lava\"") != std::string::npos, "layers se lee como JSON");
    check(!capas->validar("{\"no\":1}", error) && !capas->validar("[]", error),
          "layers rechaza lo que no es una lista de capas");
    check(cantidad->escribir(&t, "6", error) && t.cantidadCapas() == 6,
          "layerCount agrega capas");

    const auto* contraste = catalogo.buscar("Terreno", "blendContrast");
    check(contraste != nullptr && contraste->escribir(&t, "3.5", error) &&
              casi(t.getContrasteMezcla(), 3.5f),
          "blendContrast se lee y escribe por inspeccion");
    check(capas->escribir(&t,
                          R"([{"name":"Roca","normalMap":"Texturas/roca_n.png","normalStrength":1.4,"antiTiling":true}])",
                          error) &&
              t.cantidadCapas() == 1 && t.capa(0).rutaNormal == "Texturas/roca_n.png" &&
              casi(t.capa(0).fuerzaNormal, 1.4f) && t.capa(0).antiTiling,
          "layers soporta normalMap, normalStrength y antiTiling en JSON");
}

void serializacionV3CapasAvanzadas(const fs::path& dir) {
    Terreno t;
    const std::string ftern = (dir / "capas_v3.ftern").string();
    check(t.crearPlano(33, 32.0f, 10.0f, 32.0f, 0.5f, ftern), "crea terreno para serializacion v3");
    t.setContrasteMezcla(4.25f);
    t.setCapaNormal(0, (dir / "pasto_normal.png").string());
    t.setCapaFuerzaNormal(0, 1.6f);
    t.setCapaAntiTiling(0, true);

    const std::string escena = (dir / "terreno_v3.bin").string();
    {
        std::ofstream out(escena, std::ios::binary);
        t.saveComponent(&out);
    }
    Terreno leido;
    {
        std::ifstream in(escena, std::ios::binary);
        leido.loadComponent(&in);
    }
    check(casi(leido.getContrasteMezcla(), 4.25f), "v3 persiste contrasteMezcla");
    check(leido.capa(0).rutaNormal == (dir / "pasto_normal.png").string() &&
              casi(leido.capa(0).fuerzaNormal, 1.6f) && leido.capa(0).antiTiling,
          "v3 persiste rutaNormal, fuerzaNormal y antiTiling por capa");
}

}  // namespace

void capas(const fs::path& dir) {
    listaYCanales(dir);
    deshacerCapas(dir);
    propiedadJson();
    serializacionV3CapasAvanzadas(dir);
}

}  // namespace terreno_tests
