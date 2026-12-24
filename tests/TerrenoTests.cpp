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
// Pruebas del terreno sin contexto grafico: la grilla y el quadtree CDLOD, el
// componente Terreno (datos .ftern, consultas y escena) y la forma de
// colision por bloques con Bullet (heightfield, malla con huecos y caida de
// una esfera sobre el terreno y a traves de un hueco).

#include <btBulletDynamicsCommon.h>
#include <funshi_assets/TerrenoAsset.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <initializer_list>
#include <fstream>
#include <vector>

#include <glm/gtc/matrix_transform.hpp>

#include "Behaviour/ScriptGameObject.h"
#include "Fisicas/FormaFisicaTerreno.h"
#include "Objetos/Componentes/Escena/Transform.h"
#include "Objetos/Componentes/Interfaz/CanvasUI.h"
#include "Objetos/Componentes/Juego2D/Animador2D.h"
#include "Objetos/Componentes/Render/SpriteRenderer.h"
#include "Objetos/Componentes/Terreno/Terreno.h"
#include "Objetos/SimpleObject.h"
#include "Rendering/Terreno/QuadtreeTerreno.h"
#include "Scenes/Registro/SceneRegistry.h"
#include "TerrenoTestsDetalle.h"

namespace fs = std::filesystem;
namespace fa = funshi::assets;
using namespace Rendering::Cdlod;

using namespace terreno_tests;

namespace {

// Heightmap de prueba: una loma suave, en 16 bits.
std::vector<std::uint16_t> loma(int res) {
    std::vector<std::uint16_t> h(static_cast<std::size_t>(res * res));
    for (int z = 0; z < res; ++z)
        for (int x = 0; x < res; ++x) {
            const float u = static_cast<float>(x) / (res - 1) - 0.5f;
            const float v = static_cast<float>(z) / (res - 1) - 0.5f;
            const float t = std::max(0.0f, 1.0f - 2.0f * std::sqrt(u * u + v * v));
            h[static_cast<std::size_t>(z * res + x)] = static_cast<std::uint16_t>(t * 60000.0f);
        }
    return h;
}

// Cuenta cuantas veces cubre la seleccion cada celda del heightmap.
std::vector<int> cobertura(const std::vector<NodoSeleccionado>& sel, int celdas) {
    std::vector<int> veces(static_cast<std::size_t>(celdas * celdas), 0);
    for (const NodoSeleccionado& n : sel) {
        int x0 = n.x0, z0 = n.z0, lado = n.tamano;
        if (n.cuadrante >= 0) {
            lado /= 2;
            x0 += (n.cuadrante & 1) * lado;
            z0 += (n.cuadrante >> 1) * lado;
        }
        for (int z = z0; z < z0 + lado; ++z)
            for (int x = x0; x < x0 + lado; ++x) ++veces[static_cast<std::size_t>(z * celdas + x)];
    }
    return veces;
}

void grilla() {
    std::vector<float> pos;
    std::vector<unsigned int> idx;
    construirGrilla(pos, idx);
    check(pos.size() == static_cast<std::size_t>((kCeldasGrilla + 1) * (kCeldasGrilla + 1) * 3),
          "la grilla tiene (N+1)^2 vertices");
    check(idx.size() == static_cast<std::size_t>(kCeldasGrilla * kCeldasGrilla * 6),
          "la grilla tiene 2 triangulos por celda");
    unsigned int inicio = 0, cantidad = 0, siguiente = 0;
    for (int q = 0; q < 4; ++q) {
        rangoCuadrante(q, inicio, cantidad);
        check(inicio == siguiente, "los cuadrantes son contiguos");
        // Todos los vertices del cuadrante caen en su cuarto de la grilla.
        bool dentro = true;
        for (unsigned int i = inicio; i < inicio + cantidad; ++i) {
            const float x = pos[idx[i] * 3], z = pos[idx[i] * 3 + 2];
            const float x0 = (q & 1) * 0.5f, z0 = (q >> 1) * 0.5f;
            dentro = dentro && x >= x0 - 1e-6f && x <= x0 + 0.5f + 1e-6f && z >= z0 - 1e-6f &&
                     z <= z0 + 0.5f + 1e-6f;
        }
        check(dentro, "cada cuadrante dibuja solo su cuarto");
        siguiente = inicio + cantidad;
    }
    rangoCuadrante(-1, inicio, cantidad);
    check(inicio == 0 && cantidad == idx.size(), "el cuadrante -1 es la grilla entera");
    bool arriba = true;
    for (std::size_t t = 0; t < idx.size(); t += 3) {
        const float* a = &pos[idx[t] * 3];
        const float* b = &pos[idx[t + 1] * 3];
        const float* c = &pos[idx[t + 2] * 3];
        // Componente y de (b - a) x (c - a): positiva si el triangulo es
        // antihorario visto desde arriba.
        const float ny = (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2]);
        arriba = arriba && ny > 0.0f;
    }
    check(arriba, "los triangulos de la grilla miran hacia +Y");
}

void quadtree() {
    QuadtreeTerreno q;
    check(!q.construir(100, loma(100), 60.0f, 1.0f, 1.0f), "rechaza resoluciones que no son 2^n+1");
    check(!q.construir(17, loma(17), 60.0f, 1.0f, 1.0f), "rechaza menos celdas que la grilla");
    const int res = 257, celdas = 256;
    auto alturas = loma(res);
    check(q.construir(res, alturas, 60.0f, 1.0f, 1.0f), "construye un 257");
    check(q.niveles() == 4, "257 tiene 4 niveles (32, 64, 128, 256 celdas)");

    const glm::vec3 camaras[] = {{128, 30, 128}, {0, 5, 0}, {255, 2, 3}, {128, 2000, 128},
                                 {-500, 10, -500}};
    for (const glm::vec3& cam : camaras) {
        ParametrosSeleccion p;
        p.camara = cam;
        std::vector<NodoSeleccionado> sel;
        q.seleccionar(p, sel);
        const auto veces = cobertura(sel, celdas);
        check(std::all_of(veces.begin(), veces.end(), [](int v) { return v == 1; }),
              "sin frustum la seleccion cubre cada celda exactamente una vez");
    }

    // Cerca de la camara se dibuja el nivel 0; lejos, niveles mas gruesos.
    ParametrosSeleccion p;
    p.camara = glm::vec3(0.0f, 1.0f, 0.0f);
    std::vector<NodoSeleccionado> sel;
    q.seleccionar(p, sel);
    int nivelCerca = 99, nivelLejos = -1;
    for (const NodoSeleccionado& n : sel) {
        if (n.x0 == 0 && n.z0 == 0 && n.cuadrante <= 0) nivelCerca = std::min(nivelCerca, n.nivel);
        if (n.x0 + n.tamano == celdas && n.z0 + n.tamano == celdas)
            nivelLejos = std::max(nivelLejos, n.nivel);
    }
    check(nivelCerca == 0, "junto a la camara el nivel es 0");
    check(nivelLejos >= 2, "en la esquina opuesta el nivel es grueso");
    check(sel.size() < 64, "la seleccion usa pocos nodos");

    // Frustum: solo la mitad x >= 128 queda adentro.
    p.usarFrustum = true;
    p.planos[0] = glm::vec4(1, 0, 0, -128);
    for (int i = 1; i < 6; ++i) p.planos[i] = glm::vec4(0, 0, 0, 1);
    q.seleccionar(p, sel);
    const auto veces = cobertura(sel, celdas);
    bool mitad = true;
    for (int z = 0; z < celdas; ++z)
        for (int x = 128; x < celdas; ++x) mitad = mitad && veces[static_cast<std::size_t>(z * celdas + x)] == 1;
    check(mitad, "con frustum la parte visible queda cubierta");
    check(std::none_of(sel.begin(), sel.end(),
                       [](const NodoSeleccionado& n) {
                           const int lado = n.cuadrante >= 0 ? n.tamano / 2 : n.tamano;
                           const int x0 = n.x0 + (n.cuadrante >= 0 ? (n.cuadrante & 1) * lado : 0);
                           return x0 + lado <= 127;
                       }),
          "no se dibuja nada que quede entero fuera del frustum");

    // Rangos y morph.
    const float base = q.rangoBaseMinimo();
    check(base > 0.0f && casi(q.rango(1, 0.0f), 2.0f * base), "cada nivel dobla el alcance");
    check(casi(q.rango(0, 1.0f), base), "un rango menor al minimo se sube al minimo");
    float ini = 0, fin = 0;
    q.morph(0, 0.0f, ini, fin);
    check(ini > 0.0f && ini < fin && casi(fin, base), "el morph del nivel 0 termina en su alcance");
    q.morph(q.niveles() - 1, 0.0f, ini, fin);
    check(ini > 1.0e20f, "el nivel mas alto no se desliza");

    // Actualizar una region da los mismos limites que reconstruir todo.
    for (int z = 10; z <= 20; ++z)
        for (int x = 200; x <= 210; ++x) alturas[static_cast<std::size_t>(z * res + x)] = 65535;
    q.actualizarRegion(200, 10, 210, 20, alturas);
    QuadtreeTerreno completo;
    completo.construir(res, alturas, 60.0f, 1.0f, 1.0f);
    bool iguales = true;
    for (int k = 0; k < q.niveles(); ++k) {
        const int lado = kCeldasGrilla << k;
        for (int z0 = 0; z0 < celdas; z0 += lado)
            for (int x0 = 0; x0 < celdas; x0 += lado) {
                glm::vec3 a0, a1, b0, b1;
                q.cajaNodo(k, x0, z0, a0, a1);
                completo.cajaNodo(k, x0, z0, b0, b1);
                iguales = iguales && casi(a0.y, b0.y) && casi(a1.y, b1.y);
            }
    }
    check(iguales, "actualizarRegion deja los limites de una reconstruccion completa");
}

void componente(const fs::path& dir) {
    const std::string ruta = (dir / "plano.ftern").string();
    Terreno t;
    check(!t.tieneDatos() && t.alturaEn(1, 1) == 0.0f, "sin datos no hay alturas");
    check(!t.crearPlano(100, 64, 10, 64, 0.5f, ruta), "crearPlano rechaza una resolucion invalida");
    check(t.crearPlano(65, 64.0f, 10.0f, 32.0f, 0.5f, ruta), "crea un plano");
    check(t.tieneDatos() && t.resolucion() == 65, "el plano tiene datos");
    check(casi(t.alturaEn(10.0f, 10.0f), 5.0f, 0.01f), "la altura del plano es la pedida");
    check(casi(t.alturaEn(-50.0f, 500.0f), 5.0f, 0.01f), "fuera del terreno vale el borde");
    const auto n = t.normalEn(30.0f, 15.0f);
    check(casi(n[1], 1.0f), "la normal del plano apunta hacia arriba");
    check(t.capaDominanteEn(3.0f, 3.0f) == 0, "el plano esta pintado con la primera capa");

    // Un hueco en la celda (10, 5).
    auto* datos = t.datosEditables();
    datos->holemap[static_cast<std::size_t>(5 * 64 + 10)] = 0;
    const auto revision = t.revisionHuecos();
    t.marcarModificado(false, false, true);
    check(t.revisionHuecos() != revision && t.tieneCambiosSinGuardar(), "marcar sube la revision");
    check(t.esHuecoEn(10.5f, 2.75f), "la celda marcada es un hueco");
    check(!t.esHuecoEn(20.0f, 20.0f), "las demas celdas no");

    // La escena guarda la ruta, las capas y la distancia, y el .ftern se
    // guarda con el hueco.
    t.setCapaColor(2, 0.1f, 0.2f, 0.3f);
    t.setCapaTamanoTextura(1, 3.5f);
    t.setDistanciaDetalle(77.0f);
    const std::string escena = (dir / "escena.bin").string();
    {
        std::ofstream f(escena, std::ios::binary);
        t.saveComponent(&f);
    }
    check(!t.tieneCambiosSinGuardar(), "guardar la escena guarda el .ftern");
    Terreno leido;
    {
        std::ifstream f(escena, std::ios::binary);
        leido.loadComponent(&f);
    }
    check(leido.getRutaDatos() == ruta, "la ruta del .ftern vuelve igual");
    check(casi(leido.capa(2).color[2], 0.3f) && casi(leido.capa(1).tamanoTextura, 3.5f),
          "las capas vuelven iguales");
    check(casi(leido.getDistanciaDetalle(), 77.0f), "la distancia de detalle vuelve igual");
    check(leido.cargarDatos(leido.getRutaDatos()) && leido.esHuecoEn(10.5f, 2.75f),
          "el .ftern guardado conserva el hueco");

    // Generado: los datos salen de FunshiEngineAssets.
    fa::ParametrosGeneracionTerreno p;
    fa::cargarPresetTerreno("colinas", p);
    p.resolucion = 65;
    p.gotasHidraulicas = 500;
    Terreno g;
    check(g.generar(p, (dir / "colinas.ftern").string()), "genera un terreno procedural");
    check(g.resolucion() == 65 && g.alto() > 0.0f, "el generado tiene medidas");
    const int capa = g.capaDominanteEn(g.ancho() * 0.5f, g.largo() * 0.5f);
    check(capa >= 0 && capa < g.cantidadCapas(), "el generado esta pintado");
}

// Forma estatica de un terreno en un mundo de Bullet y una esfera que cae.
struct Mundo {
    btDefaultCollisionConfiguration config;
    btCollisionDispatcher dispatcher{&config};
    btDbvtBroadphase broadphase;
    btSequentialImpulseConstraintSolver solver;
    btDiscreteDynamicsWorld world{&dispatcher, &broadphase, &solver, &config};
    std::vector<std::unique_ptr<btRigidBody>> cuerpos;
    std::unique_ptr<btSphereShape> esfera = std::make_unique<btSphereShape>(0.5f);
    std::vector<std::unique_ptr<btDefaultMotionState>> estados;

    Mundo() { world.setGravity(btVector3(0, -9.8f, 0)); }
    ~Mundo() {
        for (auto& c : cuerpos) world.removeRigidBody(c.get());
    }
    btRigidBody* agregar(btCollisionShape* forma, float masa, const btVector3& pos) {
        btTransform t;
        t.setIdentity();
        t.setOrigin(pos);
        estados.push_back(std::make_unique<btDefaultMotionState>(t));
        btVector3 inercia(0, 0, 0);
        if (masa > 0) forma->calculateLocalInertia(masa, inercia);
        cuerpos.push_back(std::make_unique<btRigidBody>(
            btRigidBody::btRigidBodyConstructionInfo(masa, estados.back().get(), forma, inercia)));
        world.addRigidBody(cuerpos.back().get());
        return cuerpos.back().get();
    }
    float caer(const btVector3& desde) {
        btRigidBody* b = agregar(esfera.get(), 1.0f, desde);
        for (int i = 0; i < 240; ++i) world.stepSimulation(1.0f / 60.0f, 1);
        return b->getCenterOfMassPosition().y();
    }
};

void colision() {
    // 128 x 128 celdas de 1 unidad, plano a altura 5, bloques de 64.
    fa::DatosTerrenoAsset d;
    d.resolucion = 129;
    d.tamanoMundo[0] = 128.0f;
    d.tamanoMundo[1] = 10.0f;
    d.tamanoMundo[2] = 128.0f;
    d.tamanoChunk = 64;
    d.heightmap.assign(129 * 129, 32768);
    d.holemap.assign(128 * 128, 255);
    // Bloque (0, 0): un hueco de 20 x 20 celdas. Bloque (1, 1): todo hueco.
    for (int z = 20; z < 40; ++z)
        for (int x = 20; x < 40; ++x) d.holemap[static_cast<std::size_t>(z * 128 + x)] = 0;
    for (int z = 64; z < 128; ++z)
        for (int x = 64; x < 128; ++x) d.holemap[static_cast<std::size_t>(z * 128 + x)] = 0;

    FormaFisicaTerreno forma;
    auto compuesta = forma.construir(d);
    check(forma.bloquesPorLado() == 2, "128 celdas en bloques de 64 son 2 x 2");
    check(forma.bloquesHeightfield() == 2 && forma.bloquesMalla() == 1 &&
              forma.bloquesVacios() == 1,
          "heightfield sin huecos, malla con huecos y nada si es todo hueco");
    check(compuesta->getNumChildShapes() == 3, "la compuesta tiene un hijo por bloque no vacio");

    const float alturaPlano = 32768.0f / 65535.0f * 10.0f;
    {
        Mundo m;
        m.agregar(compuesta.get(), 0.0f, btVector3(0, 0, 0));
        check(casi(m.caer(btVector3(100.0f, 12.0f, 10.0f)), alturaPlano + 0.5f, 0.05f),
              "la esfera se apoya en un bloque heightfield");
        check(casi(m.caer(btVector3(10.0f, 12.0f, 50.0f)), alturaPlano + 0.5f, 0.05f),
              "la esfera se apoya en la parte solida de un bloque con huecos");
        check(m.caer(btVector3(30.0f, 12.0f, 30.0f)) < alturaPlano - 5.0f,
              "la esfera cae por el hueco");
        check(m.caer(btVector3(100.0f, 12.0f, 100.0f)) < alturaPlano - 5.0f,
              "la esfera cae por el bloque todo hueco");
    }

    // Tapar el hueco del bloque (0, 0) y rehacer solo esa region.
    for (int z = 20; z < 40; ++z)
        for (int x = 20; x < 40; ++x) d.holemap[static_cast<std::size_t>(z * 128 + x)] = 255;
    forma.reconstruirRegion(*compuesta, d, 20, 20, 39, 39);
    check(forma.bloquesHeightfield() == 3 && forma.bloquesMalla() == 0,
          "al tapar el hueco el bloque vuelve a ser heightfield");
    {
        Mundo m;
        m.agregar(compuesta.get(), 0.0f, btVector3(0, 0, 0));
        check(casi(m.caer(btVector3(30.0f, 12.0f, 30.0f)), alturaPlano + 0.5f, 0.05f),
              "despues de rehacer la region la esfera ya no cae");
    }

    // Con escala (la del Transform): el bloque rehecho tambien escala.
    compuesta->setLocalScaling(btVector3(2.0f, 1.0f, 2.0f));
    d.holemap[0] = 0;
    forma.reconstruirRegion(*compuesta, d, 0, 0, 0, 0);
    {
        Mundo m;
        m.agregar(compuesta.get(), 0.0f, btVector3(0, 0, 0));
        check(casi(m.caer(btVector3(200.0f, 12.0f, 60.0f)), alturaPlano + 0.5f, 0.05f),
              "con escala la esfera se apoya en el terreno estirado");
        check(casi(m.caer(btVector3(60.0f, 12.0f, 60.0f)), alturaPlano + 0.5f, 0.05f),
              "el bloque rehecho con escala sigue en su lugar");
    }
}

// Colision con menos detalle que el dibujo: 256 celdas de 1/8 de unidad
// (32 x 32 unidades) con paso 4 son 64 celdas de 0,5.
void colisionSimplificada() {
    fa::DatosTerrenoAsset d;
    d.resolucion = 257;
    d.tamanoMundo[0] = 32.0f;
    d.tamanoMundo[1] = 10.0f;
    d.tamanoMundo[2] = 32.0f;
    d.tamanoChunk = 16;
    d.heightmap.assign(257 * 257, 32768);
    d.holemap.assign(256 * 256, 255);
    check(FormaFisicaTerreno::pasoSimplificado(d) == 4, "celdas de 0,125 con paso 4 llegan a 0,5");
    fa::DatosTerrenoAsset grueso = d;
    grueso.tamanoMundo[0] = grueso.tamanoMundo[2] = 256.0f;
    check(FormaFisicaTerreno::pasoSimplificado(grueso) == 1, "celdas de 1 unidad no se simplifican");
    fa::DatosTerrenoAsset fino = d;
    fino.tamanoMundo[0] = fino.tamanoMundo[2] = 2.0f;
    check(FormaFisicaTerreno::pasoSimplificado(fino) == 16, "el paso no pasa de 16");

    // Hueco de 24 x 24 celdas finas (3 x 3 m: un bloque entero y parte de sus 8 vecinos) y media celda gruesa
    // perforada (no alcanza la mayoria).
    for (int z = 60; z < 84; ++z)
        for (int x = 60; x < 84; ++x) d.holemap[static_cast<std::size_t>(z * 256 + x)] = 0;
    for (int z = 200; z < 202; ++z)
        for (int x = 200; x < 204; ++x) d.holemap[static_cast<std::size_t>(z * 256 + x)] = 0;

    FormaFisicaTerreno forma;
    auto compuesta = forma.construir(d, 0, 4);
    check(forma.paso() == 4 && forma.bloquesPorLado() == 16 && forma.tamanoChunk() == 4,
          "los bloques cubren lo mismo que sin simplificar: 16 celdas del terreno, 4 gruesas");
    check(forma.bloquesVacios() == 1 && forma.bloquesMalla() == 8 && forma.bloquesHeightfield() == 247,
          "el hueco grande vacia un bloque y perfora sus 8 vecinos (el medio hueco no cuenta)");
    const float alturaPlano = 32768.0f / 65535.0f * 10.0f;
    {
        Mundo m;
        m.agregar(compuesta.get(), 0.0f, btVector3(0, 0, 0));
        check(casi(m.caer(btVector3(25.0f, 12.0f, 25.0f)), alturaPlano + 0.5f, 0.05f),
              "la esfera se apoya en el terreno simplificado a la misma altura");
        check(m.caer(btVector3(9.0f, 12.0f, 9.0f)) < alturaPlano - 5.0f,
              "la esfera cae por el hueco grande");
        check(casi(m.caer(btVector3(25.25f, 12.0f, 25.1f)), alturaPlano + 0.5f, 0.05f),
              "un hueco de menos de media celda gruesa no perfora la colision");
    }

    // Una loma: la colision gruesa coincide con la fina en los vertices que
    // comparten. Rehacer una region dada en celdas finas.
    for (int z = 0; z <= 256; ++z)
        for (int x = 0; x <= 256; ++x)
            d.heightmap[static_cast<std::size_t>(z * 257 + x)] =
                static_cast<std::uint16_t>(20000 + x * 100);
    for (int z = 60; z < 84; ++z)
        for (int x = 60; x < 84; ++x) d.holemap[static_cast<std::size_t>(z * 256 + x)] = 255;
    forma.reconstruirRegion(*compuesta, d, 0, 0, 255, 255);
    check(forma.bloquesMalla() == 0 && forma.bloquesHeightfield() == 256,
          "al tapar el hueco y rehacer, todo vuelve a ser heightfield");
    {
        Mundo m;
        m.agregar(compuesta.get(), 0.0f, btVector3(0, 0, 0));
        btCollisionWorld::ClosestRayResultCallback rayo(btVector3(16.0f, 50.0f, 16.0f),
                                                        btVector3(16.0f, -50.0f, 16.0f));
        m.world.rayTest(btVector3(16.0f, 50.0f, 16.0f), btVector3(16.0f, -50.0f, 16.0f), rayo);
        check(rayo.hasHit() && casi(rayo.m_hitPointWorld.y(), d.alturaMundo(128, 128), 0.01f),
              "en un vertice compartido la altura gruesa es la fina");
    }
}

// Seleccion para el mapa de sombra: los nodos se eligen con el volumen de la
// luz (aqui una ortografica que mira desde arriba la mitad x < 128) y la
// camara de la vista lejos. Cubre esa mitad sin huecos ni solapes y no dibuja
// lo que la luz no ve.
void seleccionSombra() {
    QuadtreeTerreno q;
    const int res = 257, celdas = 256;
    check(q.construir(res, loma(res), 60.0f, 1.0f, 1.0f), "construye el terreno para la sombra");
    const glm::mat4 vista = glm::lookAt(glm::vec3(64.0f, 500.0f, 128.0f),
                                        glm::vec3(64.0f, 0.0f, 128.0f), glm::vec3(0, 0, -1));
    const glm::mat4 luz = glm::ortho(-64.0f, 64.0f, -128.0f, 128.0f, 1.0f, 1000.0f) * vista;
    ParametrosSeleccion p;
    // Camara sobre la zona iluminada: nodos finos cerca, asi la seleccion
    // sigue de cerca el borde del volumen (un nodo que lo toca va entero).
    p.camara = glm::vec3(64.0f, 40.0f, 128.0f);
    p.usarFrustum = true;
    QuadtreeTerreno::extraerPlanos(luz, p.planos);
    std::vector<NodoSeleccionado> sel;
    q.seleccionar(p, sel);
    const auto veces = cobertura(sel, celdas);
    bool mitadCubierta = true, otraVacia = true;
    for (int z = 0; z < celdas; ++z)
        for (int x = 0; x < celdas; ++x) {
            const int v = veces[static_cast<std::size_t>(z * celdas + x)];
            if (x < 128) mitadCubierta = mitadCubierta && v == 1;
            if (x >= 192) otraVacia = otraVacia && v == 0;
        }
    check(mitadCubierta, "la sombra cubre una vez cada celda que ve la luz");
    check(otraVacia, "la sombra no dibuja lo que la luz no ve");
}

void apiScriptsTerreno(const fs::path& dir) {
    const auto* api = MotorScript::tablaApi();
    check(api != nullptr && api->version >= 11 && MotorScript::versionRuntimeScript >= 20,
          "tablaApi expone consultas de terreno en v11 / runtime v20");

    SimpleObject obj;
    obj.getComponent<Transform>()->setTranslatef(10.0f, 3.0f, -5.0f);
    obj.getComponent<Transform>()->setScalef(2.0f, 2.0f, 2.0f);
    auto* t = new Terreno();
    obj.addComponent(std::unique_ptr<Component>(t));
    const std::string ruta = (dir / "script_terreno.ftern").string();
    check(t->crearPlano(33, 32.0f, 10.0f, 32.0f, 0.5f, ruta), "crea plano para prueba de scripts");
    // Marcamos un hueco en la celda local (4, 4) -> en mundo: x = 10 + 4.5*2 = 19, z = -5 + 4.5*2 = 4.
    t->datosEditables()->holemap[static_cast<std::size_t>(4 * 32 + 4)] = 0u;
    t->marcarModificado(false, false, true);

    // Altura local = 5.0; con traslacion Y=3 y escala Y=2 -> altura mundial = 3 + 5*2 = 13.0.
    const float hMundo = api->terrenoObtenerAltura(&obj, 20.0f, 5.0f);
    check(casi(hMundo, 13.0f, 0.05f), "terrenoObtenerAltura aplica transform mundial del Terreno");

    float nx = 0.0f, ny = 0.0f, nz = 0.0f;
    check(api->terrenoObtenerNormal(&obj, 20.0f, 5.0f, &nx, &ny, &nz) &&
              casi(nx, 0.0f, 0.02f) && casi(ny, 1.0f, 0.02f) && casi(nz, 0.0f, 0.02f),
          "terrenoObtenerNormal devuelve normal unitaria mundial en plano");

    check(api->terrenoEsHueco(&obj, 19.0f, 4.0f) && !api->terrenoEsHueco(&obj, 30.0f, 15.0f),
          "terrenoEsHueco distingue celdas con hueco en espacio mundo");

    check(api->terrenoObtenerCapaDominante(&obj, 20.0f, 5.0f) == 0,
          "terrenoObtenerCapaDominante devuelve la capa 0 en terreno plano");

    // Objeto sin Terreno: respuestas seguras por defecto.
    SimpleObject sinTerreno;
    check(casi(api->terrenoObtenerAltura(&sinTerreno, 0.0f, 0.0f), 0.0f) &&
              !api->terrenoObtenerNormal(&sinTerreno, 0.0f, 0.0f, &nx, &ny, &nz) &&
              !api->terrenoEsHueco(&sinTerreno, 0.0f, 0.0f) &&
              api->terrenoObtenerCapaDominante(&sinTerreno, 0.0f, 0.0f) == -1,
          "consultas de terreno son seguras en objetos sin componente Terreno");
}

void apiScriptsV20YAnimador2D() {
    const auto* api = MotorScript::tablaApi();
    const auto* srv = MotorScript::tablaServicios();
    check(srv != nullptr && srv->version >= 15,
          "tablaServicios expone servicios v15");

    // 1. Animador2D pausado aplica uvRect del frameActual en onLoaded/onUpdate/fijarRango.
    {
        SimpleObject spriteObj;
        auto* sr = new SpriteRenderer();
        auto* anim = new Animador2D();
        anim->setColumnas(4);
        anim->setFilas(2);
        anim->setPrimerFrame(2);
        anim->setUltimoFrame(5);
        anim->setReproduciendo(false);
        spriteObj.addComponent(std::unique_ptr<Component>(sr));
        spriteObj.addComponent(std::unique_ptr<Component>(anim));

        anim->onLoaded(spriteObj);
        check(casi(sr->getUvRect()[0], 0.5f, 1e-4f) && casi(sr->getUvRect()[2], 0.75f, 1e-4f),
              "Animador2D pausado aplica uvRect inicial al cargar");

        anim->onUpdate(spriteObj, 0.5f);
        check(anim->getFrameActual() == 2 && casi(sr->getUvRect()[0], 0.5f, 1e-4f),
              "Animador2D pausado mantiene frame y uvRect en onUpdate");

        check(api->animador2DFijarRango(&spriteObj, 0, 1, 12.0f, true) &&
                  casi(sr->getUvRect()[0], 0.0f, 1e-4f) && casi(sr->getUvRect()[2], 0.25f, 1e-4f),
              "animador2DFijarRango actualiza uvRect inmediatamente aunque este pausado");

        check(api->spriteFijarTextura(&spriteObj, "Sprites/heroe.png") &&
                  sr->getRutaTextura().find("Sprites/heroe.png") != std::string::npos,
              "spriteFijarTextura cambia la textura del SpriteRenderer");
    }

    // 2. Consultas multiples, distancia y listado de widgets de HUD nativo.
    {
        SceneRegistry reg;
        auto a = std::make_unique<SimpleObject>();
        std::snprintf(a->inputName, sizeof(a->inputName), "Enemigo");
        a->setTag("hostil");
        a->getComponent<Transform>()->setTranslatef(0.0f, 0.0f, 0.0f);
        GameObject* ptrA = reg.createObject(std::move(a));

        auto b = std::make_unique<SimpleObject>();
        std::snprintf(b->inputName, sizeof(b->inputName), "Enemigo");
        b->setTag("hostil");
        b->getComponent<Transform>()->setTranslatef(3.0f, 4.0f, 0.0f);
        GameObject* ptrB = reg.createObject(std::move(b));

        auto hud = std::make_unique<SimpleObject>();
        std::snprintf(hud->inputName, sizeof(hud->inputName), "HUD");
        hud->addComponent(std::make_unique<Canvas>());
        GameObject* hudPtr = reg.createObject(std::move(hud));
        for (const char* nombre : {"lbl_vida", "btn_salir"}) {
            GameObject* elemento =
                reg.createObject(std::make_unique<SimpleObject>(), hudPtr);
            std::snprintf(elemento->inputName, sizeof(elemento->inputName),
                          "%s", nombre);
            elemento->addComponent(std::make_unique<RectTransformUI>());
        }

        MotorScript::inyectarServiciosScript(nullptr, &reg, nullptr);

        void* encontrados[4] = {};
        const int nTag = srv->objetosPorEtiqueta("hostil", encontrados, 4);
        check(nTag == 2 && encontrados[0] == ptrA && encontrados[1] == ptrB,
              "objetosPorEtiqueta devuelve todos los objetos coincidentes");

        void* unoSolo[1] = {};
        const int nNom = srv->objetosPorNombre("Enemigo", unoSolo, 1);
        check(nNom == 2 && unoSolo[0] == ptrA,
              "objetosPorNombre respeta maxCantidad y retorna total real");

        check(casi(srv->distanciaEntreObjetos(ptrA, ptrB), 5.0f, 1e-4f),
              "distanciaEntreObjetos calcula distancia euclidea 3D");

        void* h = srv->interfazNativaDeObjeto("HUD");
        const char* lista = srv->interfazNativaListarWidgets(h);
        check(lista != nullptr && std::string(lista) == "lbl_vida\nbtn_salir",
              "interfazNativaListarWidgets devuelve los IDs separados por salto de linea");

        MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr);
    }
}

}  // namespace

int main() {
    const fs::path dir = fs::temp_directory_path() / "funshi-terreno-tests";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);

    grilla();
    quadtree();
    seleccionSombra();
    componente(dir);
    colision();
    colisionSimplificada();
    pinceles(dir);
    capas(dir);
    vertices(dir);
    apiScriptsTerreno(dir);
    apiScriptsV20YAnimador2D();

    fs::remove_all(dir, ec);
    std::printf("terreno-tests: %d/%d ok\n", total - fallos, total);
    return fallos == 0 ? 0 : 1;
}
