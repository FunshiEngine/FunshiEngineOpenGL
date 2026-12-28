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
#ifndef RIGIDBODY_H
#define RIGIDBODY_H
#include <cstdint>
#include <memory>
#include <vector>
#include "../Colliders/Collider.h"
#include "../../../Fisicas/IPhysicsBackend.h"

// El cuerpo fisico de bullet se usa por puntero; el include pesado de bullet
// solo lo necesita RigidBody.cpp. El class-key de cada tipo es el de su
// definicion en bullet: MSVC lo incluye en el nombre del simbolo, asi que un
// "class" aqui y un "struct" alla rompen el enlazado.
class btRigidBody;
class btCompoundShape;
struct btDefaultMotionState;

// RAII: es duenio de su btRigidBody y su btDefaultMotionState. createRigidBody
// es reentrante (descarta el cuerpo anterior antes de recrearlo).
class RigidBody : public Component {
private:
    std::unique_ptr<btRigidBody> rigidBody;
    std::unique_ptr<btDefaultMotionState> motionState;
    std::unique_ptr<btCompoundShape> compoundShape_;
    std::vector<Collider*> subColliders_;
    Collider* collider = nullptr;
    float mass = 1.0f;
    // Guarda la posicion y rotacion para serializar
    float pos[3];
    float rot[4]; // quaternion x,y,z,w
    // Ultima escritura de syncPhysicsToGameObject: si la pose del cuerpo, el
    // offset del collider y el transform del dueno siguen iguales, volver a
    // calcular daria lo mismo y se saltea (estaticos y dormidos, sobre todo).
    struct UltimaSincronizacion {
        bool valida = false;
        float cuerpo[16] = {};
        float offset[10] = {};
        float escrito[7] = {};
    } ultimaSync_;
    bool activo = true;
    // Estado efectivo del GameObject dueno en la jerarquia (runtime, no se
    // serializa). Permite suspender el cuerpo fisico cuando el objeto o un
    // ancestro se desactiva sin sobrescribir el flag propio del componente.
    bool duenoActivo = true;
    bool enSuelo = false;
    // Respuesta a la gravedad por cuerpo: si no usa, el mundo no lo acelera;
    // si usa, se acelera con la gravedad del mundo por este factor (1 = igual
    // que el mundo, 0 = flota, 2 = cae el doble). Se aplica con
    // btRigidBody::setGravity, sin reescribir la integracion de Bullet.
    bool usarGravedad = true;
    float escalaGrav = 1.0f;
    // Friccion de contacto (btCollisionObject::setFriction). 0 = desliza.
    float friccionCuerpo = 0.5f;
    // Freeze por ejes (estilo Unity): cada eje de posicion/rotacion bloqueado
    // se fija con linearFactor/angularFactor en cero.
    bool freezePos[3] = {false, false, false};
    bool freezeRot[3] = {false, false, false};
    // Sensor/trigger: el cuerpo detecta contactos (se reportan como eventos de
    // colision) pero no genera respuesta fisica: el otro cuerpo lo atraviesa.
    bool sensor = false;
    // v4 (se guarda en v4 solo si alguno no es el de por defecto):
    // capa de colision (0..31), CCD (0 apagado, 1 siempre, 2 automatico) y
    // si el cuerpo puede dormir cuando queda quieto.
    std::uint8_t capa = 0;
    std::uint8_t ccd = 0;
    bool puedeDormir = true;
    // Ultima gravedad del mundo conocida (la empuja el backend al registrar
    // el cuerpo y al cambiar la gravedad global). No se serializa: el mundo
    // la repone al cargar la escena.
    float gravedadMundo[3] = {0.0f, kGravedadPorDefectoY, 0.0f};
    // Marcador de AABB desactualizada en el broadphase de Bullet (p. ej. tras
    // mover o rotar un cuerpo estatico desde script).
    bool aabbSucia_ = false;

    void serializeComponent(std::ofstream* fileNamePathContentObject) override;
    void deserializeComponent(std::ifstream* fileNamePathContentObject) override;
    // Lee el estado del cuerpo del archivo; el hook crea despues el cuerpo
    // fisico con esos datos.
    void leerEstado(std::ifstream* fileNamePathContentObject);
    // Empuja friccion, freeze y gravedad a la instancia Bullet actual.
    void aplicarPropiedades();

public:
    RigidBody(Collider* collider, float mass);
    ~RigidBody();

    void createRigidBody();

    // Deja al cuerpo inerte sin su collider: null al puntero (todas las
    // sync/creacion ya lo tienen guardado) y destruye el btRigidBody y su
    // motion state (reentrante). Llamar SIEMPRE con el cuerpo ya fuera del
    // mundo de fisica (removeRigidBody): resetear un btRigidBody registrado
    // dejaria un puntero colgante en la broadphase.
    void detachCollider();
    // Reemplaza el collider asociado de forma segura (descarta y recrea el btRigidBody).
    // Llamar con el cuerpo fuera del mundo de fisica si ya estaba registrado.
    void setCollider(Collider* nuevoCollider);

    // ALTERAR EL DAD TRANSFORM
    void syncPhysicsToGameObject();

    // Empuja el Transform del GameObject (collider+padre) hacia el cuerpo
    // fisico. Se usa cuando el gizmo mueve/rota/escala el objeto para que la
    // simulacion parta de la posicion visual del editor.
    void syncGameObjectToPhysics(bool restablecerVelocidades = true);
    bool estaActivo() const { return activo; }
    void setActivo(bool activo);
    void setDuenoActivo(bool activo);
    bool estaSimulacionActiva() const { return activo && duenoActivo; }
    bool fijarVelocidadHorizontal(float x, float z);
    bool saltar(float velocidad);
    // Dinamica 3D nativa (solo cuerpos dinamicos con masaEfectiva() > 0 y activos).
    bool aplicarImpulso(float x, float y, float z);
    bool aplicarImpulsoEnPunto(float ix, float iy, float iz,
                               float px, float py, float pz);
    bool aplicarTorque(float x, float y, float z);
    bool fijarVelocidadLineal(float x, float y, float z);
    bool obtenerVelocidadLineal(float* outX, float* outY, float* outZ) const;
    bool fijarVelocidadAngular(float x, float y, float z);
    bool obtenerVelocidadAngular(float* outX, float* outY, float* outZ) const;
    void actualizarEstadoSuelo(bool apoyado) { enSuelo = apoyado; }
    // Masa (0 = estatico). Recalcula inercia sobre la shape actual.
    float masa() const { return mass; }
    // Masa con la que se simula: 0 (estatico) si el collider no admite
    // moverse, como el de un terreno; si no, la masa configurada.
    float masaEfectiva() const;
    bool fijarMasa(float masa);
    // Gravedad por cuerpo (ver campos): sin ella el cuerpo no cae.
    bool usaGravedad() const { return usarGravedad; }
    void fijarUsoGravedad(bool usar);
    float escalaGravedad() const { return escalaGrav; }
    bool fijarEscalaGravedad(float escala);
    // Friccion de contacto (0 = desliza).
    float friccion() const { return friccionCuerpo; }
    bool fijarFriccion(float friccion);
    // Freeze por ejes: eje 0 = X, 1 = Y, 2 = Z.
    bool posicionCongelada(int eje) const;
    void fijarFreezePosicion(bool x, bool y, bool z);
    bool rotacionCongelada(int eje) const;
    void fijarFreezeRotacion(bool x, bool y, bool z);
    // Modo 2D: restringe el cuerpo al plano XY reutilizando el freeze por ejes
    // (posicion Z y rotacion X/Y bloqueadas). Aditivo: no borra los freeze ya
    // fijados en los demas ejes. Lo aplica el editor al registrar el cuerpo en
    // un proyecto 2D.
    void fijarRestricciones2D();
    // Sensor/trigger (ver campo): detecta sin respuesta fisica.
    bool esSensor() const { return sensor; }
    void fijarSensor(bool esSensor);
    // Capas de colision (Rendimiento.json: fisica.capas y fisica.noChocan).
    int capaColision() const { return capa; }
    void fijarCapaColision(int nuevaCapa);
    enum ModoCcd : std::uint8_t { CcdApagado = 0, CcdSiempre = 1, CcdAutomatico = 2 };
    int modoCcd() const { return ccd; }
    void fijarModoCcd(int modo);
    bool puedeDormirCuerpo() const { return puedeDormir; }
    void fijarPuedeDormir(bool puede);
    // Sube cada vez que algun cuerpo cambia de capa: el mundo vuelve a
    // filtrar sus pares.
    static std::uint64_t revisionCapas();
    // La llama el backend con la gravedad vigente del mundo (al registrar el
    // cuerpo y al cambiar la gravedad global). Cachea y aplica.
    void aplicarGravedadMundo(float x, float y, float z);

    btRigidBody* getRigidBody() { return rigidBody.get(); }
    Collider* getCollider() const { return collider; }
    bool esCompuesto() const noexcept { return compoundShape_ != nullptr && subColliders_.size() > 1; }
    Collider* colliderDeSubShape(int indice) const noexcept {
        if (indice >= 0 && static_cast<std::size_t>(indice) < subColliders_.size() &&
            subColliders_[static_cast<std::size_t>(indice)]) {
            return subColliders_[static_cast<std::size_t>(indice)];
        }
        return collider;
    }
    void actualizarSubShapesCompuestas();
    bool consumirAabbSucia() noexcept {
        const bool sucia = aabbSucia_;
        aabbSucia_ = false;
        return sucia;
    }
};
#endif