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

// Banco de pruebas de fisica (no es una prueba: no se registra en ctest ni lo
// compila la CI). Mide el costo por cuadro de los casos tipicos para decidir
// que optimizar. Compilar en Release:
//   cmake --build <build> --target banco-fisica && <build>/banco-fisica
#include <btBulletDynamicsCommon.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include "../FunshiEngineGL/src/Fisicas/BulletPhysicsAdapter.h"
#include "../FunshiEngineGL/src/Fisicas/CascoConvexo.h"
#include "../FunshiEngineGL/src/Fisicas/DetectorColisionesSinCuerpo.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Colliders/CubeCollider.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Colliders/EsfereCollider.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.h"
#include "../FunshiEngineGL/src/Objetos/GameObject.h"

namespace {

using Reloj = std::chrono::steady_clock;

double ms(Reloj::duration d) {
    return std::chrono::duration<double, std::milli>(d).count();
}

struct Escena {
    std::vector<std::unique_ptr<GameObject>> objetos;
    std::vector<RigidBody*> cuerpos;
    ListaDE<GameObject*> lista;
    BulletPhysicsAdapter fisica;
    DetectorColisionesSinCuerpo detector;
    bool conDetector = false;

    GameObject* crear(float x, float y, float z) {
        objetos.push_back(std::make_unique<GameObject>());
        GameObject* o = objetos.back().get();
        o->getComponent<Transform>()->setTranslatef(x, y, z);
        lista.addLast(o);
        return o;
    }
    void cubo(float x, float y, float z, float masa, float lado = 0.5f) {
        GameObject* o = crear(x, y, z);
        Transform* t = o->getComponent<Transform>();
        auto col = std::make_unique<CubeCollider>(lado, lado, lado, t, o);
        Collider* c = col.get();
        o->addComponent(std::move(col));
        auto rb = std::make_unique<RigidBody>(c, masa);
        RigidBody* r = rb.get();
        o->addComponent(std::move(rb));
        fisica.addRigidBody(r);
        cuerpos.push_back(r);
    }
    void sensor(float x, float y, float z) {
        GameObject* o = crear(x, y, z);
        o->addComponent(std::make_unique<EsfereCollider>(0.5f, o->getComponent<Transform>(), o));
        conDetector = true;
    }
    ~Escena() {
        for (RigidBody* r : cuerpos) fisica.removeRigidBody(r);
    }
};

void medir(const char* nombre, Escena& e, int cuadros) {
    double paso = 0, sync = 0, sensores = 0, peor = 0;
    std::size_t eventos = 0;
    for (int i = 0; i < cuadros; ++i) {
        const auto t0 = Reloj::now();
        e.fisica.stepSimulation(1.0f / 60.0f);
        eventos += e.fisica.tomarEventosContacto().size();
        const auto t1 = Reloj::now();
        for (RigidBody* r : e.cuerpos) r->syncPhysicsToGameObject();
        const auto t2 = Reloj::now();
        if (e.conDetector) eventos += e.detector.detectar(&e.lista).size();
        const auto t3 = Reloj::now();
        paso += ms(t1 - t0);
        sync += ms(t2 - t1);
        sensores += ms(t3 - t2);
        if (ms(t3 - t0) > peor) peor = ms(t3 - t0);
    }
    const EstadisticasMundoFisico est = e.fisica.estadisticas();
    std::printf("%-34s paso %7.3f  sync %6.3f  sensores %7.3f  peor %7.2f ms | activos %5d "
                "dormidos %5d pares %6d eventos/cuadro %7.1f\n",
                nombre, paso / cuadros, sync / cuadros, sensores / cuadros, peor,
                est.cuerposActivos, est.cuerposDormidos, est.paresFaseAncha,
                static_cast<double>(eventos) / cuadros);
}

// Vertices como los de un modelo importado: esfera UV con la costura y los
// polos duplicados (otra UV/normal) y una capa interior (piezas por dentro).
std::vector<vec3> verticesDeModelo() {
    std::vector<vec3> v;
    const int anillos = 32, segmentos = 64;
    for (int capa = 0; capa < 2; ++capa) {
        const float radio = capa == 0 ? 0.5f : 0.3f;
        for (int a = 0; a <= anillos; ++a) {
            const float fi = 3.14159265f * a / anillos;
            for (int s = 0; s <= segmentos; ++s) {
                const float te = 6.28318531f * s / segmentos;
                v.push_back({radio * std::sin(fi) * std::cos(te), radio * std::cos(fi),
                             radio * std::sin(fi) * std::sin(te)});
            }
        }
    }
    return v;
}

// Cascos de MallaCollider: N cuerpos cayendo y apilandose sobre una caja.
void medirCascos(const char* nombre, std::unique_ptr<btConvexHullShape> forma, int n,
                 int cuadros) {
    btDefaultCollisionConfiguration config;
    btCollisionDispatcher dispatcher(&config);
    btDbvtBroadphase broadphase;
    btSequentialImpulseConstraintSolver solver;
    btDiscreteDynamicsWorld mundo(&dispatcher, &broadphase, &solver, &config);
    mundo.setGravity(btVector3(0, -9.8f, 0));
    btBoxShape piso(btVector3(50, 0.5f, 50));
    btRigidBody suelo(btRigidBody::btRigidBodyConstructionInfo(0, nullptr, &piso));
    mundo.addRigidBody(&suelo);
    std::vector<std::unique_ptr<btDefaultMotionState>> estados;
    std::vector<std::unique_ptr<btRigidBody>> cuerpos;
    btVector3 inercia;
    forma->calculateLocalInertia(1.0f, inercia);
    for (int i = 0; i < n; ++i) {
        btTransform t;
        t.setIdentity();
        t.setOrigin(btVector3((i % 10) * 1.1f, 1.0f + (i / 100) * 1.1f, ((i / 10) % 10) * 1.1f));
        estados.push_back(std::make_unique<btDefaultMotionState>(t));
        cuerpos.push_back(std::make_unique<btRigidBody>(
            btRigidBody::btRigidBodyConstructionInfo(1.0f, estados.back().get(), forma.get(),
                                                     inercia)));
        mundo.addRigidBody(cuerpos.back().get());
    }
    double total = 0;
    for (int i = 0; i < cuadros; ++i) {
        const auto t0 = Reloj::now();
        mundo.stepSimulation(1.0f / 60.0f, 8, 1.0f / 60.0f);
        total += ms(Reloj::now() - t0);
    }
    std::printf("%-34s paso %7.3f ms | puntos del casco %d\n", nombre, total / cuadros,
                forma->getNumPoints());
    for (auto& c : cuerpos) mundo.removeRigidBody(c.get());
    mundo.removeRigidBody(&suelo);
}

}  // namespace

int main(int argc, char** argv) {
    const int escala = argc > 1 ? std::max(1, std::atoi(argv[1])) : 1;
    const int cuadros = 300;
    std::printf("Banco de fisica: %d cuadros de 1/60 s, escala %d\n", cuadros, escala);
    {
        Escena e;
        const int lado = 10 * escala;
        for (int x = 0; x < lado; ++x)
            for (int z = 0; z < lado; ++z)
                for (int y = 0; y < 10; ++y) e.cubo(x * 2.0f, 5.0f + y * 2.0f, z * 2.0f, 1.0f);
        medir(("caida (" + std::to_string(e.cuerpos.size()) + " cajas)").c_str(), e, cuadros);
    }
    {
        Escena e;
        for (int torre = 0; torre < 20 * escala; ++torre)
            for (int y = 0; y < 10; ++y) e.cubo(torre * 3.0f, -0.5f + y * 1.0f, 0.0f, 1.0f);
        medir(("pila (" + std::to_string(e.cuerpos.size()) + " cajas)").c_str(), e, cuadros);
    }
    {
        Escena e;
        const int lado = 50 * escala;
        for (int x = 0; x < lado; ++x)
            for (int z = 0; z < lado; ++z) e.cubo(x * 1.0f, -0.5f, z * 1.0f, 0.0f);
        for (int i = 0; i < 200; ++i) e.cubo((i % 20) * 2.0f, 3.0f + (i / 20) * 2.0f, 5.0f, 1.0f);
        medir(("estaticos (" + std::to_string(e.cuerpos.size()) + " cuerpos)").c_str(), e,
              cuadros);
    }
    {
        Escena e;
        const int n = 1000 * escala;
        for (int i = 0; i < n; ++i) e.sensor((i % 40) * 3.0f, 1.0f, (i / 40) * 3.0f);
        for (int i = 0; i < 100; ++i) e.cubo((i % 10) * 6.0f, 4.0f, (i / 10) * 6.0f, 1.0f);
        medir(("sensores (" + std::to_string(n) + " + 100 cajas)").c_str(), e, cuadros);
    }
    {
        // Como antes: todos los vertices del modelo en el casco.
        const std::vector<vec3> v = verticesDeModelo();
        const int n = 300 * escala;
        auto todos = std::make_unique<btConvexHullShape>();
        for (const vec3& p : v) todos->addPoint(btVector3(p.x, p.y, p.z), false);
        todos->recalcLocalAabb();
        medirCascos(("cascos, todos los vertices (" + std::to_string(n) + ")").c_str(),
                    std::move(todos), n, cuadros);
        medirCascos(("cascos, optimizado (" + std::to_string(n) + ")").c_str(),
                    Fisicas::crearCascoConvexo(v, false), n, cuadros);
        medirCascos(("cascos, simplificado (" + std::to_string(n) + ")").c_str(),
                    Fisicas::crearCascoConvexo(v, true), n, cuadros);
    }
    return 0;
}
