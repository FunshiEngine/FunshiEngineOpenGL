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
#include "ScriptGameObjectDetalle.h"
#include "../Diagnosticos/RegistroDiagnosticos.h"
#include "../Objetos/Componentes/Efectos/SocketHueso.h"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace MotorScript {

namespace ScriptGameObjectDetalle {

// ============================================================================
// ScriptServices (v3): audio + busqueda (nombre/id/etiqueta) + teclado. Implementado aqui para que
// el modulo de scripts no enlace contra Audio/Scenes: GameScene inyecta los
// punteros crudos (AudioEngine*, SceneRegistry*, InputScripts*) en
// inyectarServiciosScript() y esta TU los envuelve en la tabla.
// ============================================================================

AudioEngine* g_audio = nullptr;
SceneRegistry* g_escena = nullptr;
InputScripts* g_input = nullptr;
PhysicsEngine* g_fisica = nullptr;
EditorController* g_editor = nullptr;
EstadoInterfaces* g_interfaces = nullptr;
SistemaParticulas* g_particulas = nullptr;
bool (*g_fijarCamara)(void* contexto, GameObject* camara) = nullptr;
void* g_contextoCamara = nullptr;
ScriptAudioHandles g_sonidosScript;
std::vector<AltaPendiente> altasPendientes_;
std::vector<ComponentePendiente> componentesPendientes_;
std::vector<BajaPendiente> bajasPendientes_;

}  // namespace ScriptGameObjectDetalle
using namespace ScriptGameObjectDetalle;

}  // namespace MotorScript

namespace MotorScript {

namespace {

float posicionEje(const void* objeto, int eje) {
    const GameObject* o = static_cast<const GameObject*>(objeto);
    if (!o) return 0.0f;
    GameObject* obj = const_cast<GameObject*>(o);
    Transform* transform = obj->getComponent<Transform>();
    return transform ? transform->getTranslatef()[eje] : 0.0f;
}

// Acceso seguro al transform del objeto (repetido en varios helpers v2).
Transform* transformDe(void* objeto) {
    GameObject* o = static_cast<GameObject*>(objeto);
    return o ? o->getComponent<Transform>() : nullptr;
}

void sincronizarFisicaSubarbol(Entity* raiz) {
    if (!raiz) return;
    if (RigidBody* body = raiz->getComponent<RigidBody>()) {
        body->syncGameObjectToPhysics(false);
    }
    for (Entity* hijo : raiz->getChildEntities()) {
        sincronizarFisicaSubarbol(hijo);
    }
}

void fijarPosicion(void* objeto, float x, float y, float z) {
    Transform* t = transformDe(objeto);
    if (!t) return;
    const float* actual = t->getTranslatef();
    if (std::fabs(actual[0] - x) < 1e-6f && std::fabs(actual[1] - y) < 1e-6f &&
        std::fabs(actual[2] - z) < 1e-6f) {
        return;
    }
    t->setTranslatef(x, y, z);
    if (GameObject* owner = static_cast<GameObject*>(objeto))
        sincronizarFisicaSubarbol(owner);
}

void fijarEscala(void* objeto, float x, float y, float z) {
    Transform* t = transformDe(objeto);
    if (!t) return;
    const float* actual = t->getScalef();
    if (std::fabs(actual[0] - x) < 1e-6f && std::fabs(actual[1] - y) < 1e-6f &&
        std::fabs(actual[2] - z) < 1e-6f) {
        return;
    }
    t->setScalef(x, y, z);
    if (GameObject* owner = static_cast<GameObject*>(objeto))
        sincronizarFisicaSubarbol(owner);
}

void fijarRotacionEjes(void* objeto, float angulo, float x, float y, float z) {
    Transform* t = transformDe(objeto);
    if (!t) return;
    const float grados = angulo * 57.29577951308232f;
    const float* actual = t->getRotatef();
    if (std::fabs(actual[0] - grados) < 1e-5f && std::fabs(actual[1] - x) < 1e-6f &&
        std::fabs(actual[2] - y) < 1e-6f && std::fabs(actual[3] - z) < 1e-6f) {
        return;
    }
    t->setRotatef(grados, x, y, z);
    if (GameObject* owner = static_cast<GameObject*>(objeto))
        sincronizarFisicaSubarbol(owner);
}

void fijarRotacionCuaternionObjeto(void* objeto, float x, float y, float z,
                                   float w) {
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) ||
        !std::isfinite(w)) {
        return;
    }
    const float norma = std::sqrt(x * x + y * y + z * z + w * w);
    if (norma < 1e-6f) {
        fijarRotacionEjes(objeto, 0.0f, 0.0f, 1.0f, 0.0f);
        return;
    }
    x /= norma;
    y /= norma;
    z /= norma;
    w /= norma;
    if (w < -1.0f) w = -1.0f;
    if (w > 1.0f) w = 1.0f;
    const float angulo = 2.0f * std::acos(w);
    const float s = std::sqrt(std::max(0.0f, 1.0f - w * w));
    if (s < 1e-5f || angulo < 1e-5f) {
        fijarRotacionEjes(objeto, 0.0f, 0.0f, 1.0f, 0.0f);
    } else {
        fijarRotacionEjes(objeto, angulo, x / s, y / s, z / s);
    }
}

void fijarRotacionEulerObjeto(void* objeto, float pitchRad, float yawRad,
                              float rollRad) {
    if (!std::isfinite(pitchRad) || !std::isfinite(yawRad) ||
        !std::isfinite(rollRad)) {
        return;
    }
    const float cp = std::cos(pitchRad * 0.5f), sp = std::sin(pitchRad * 0.5f);
    const float cy = std::cos(yawRad * 0.5f), sy = std::sin(yawRad * 0.5f);
    const float cr = std::cos(rollRad * 0.5f), sr = std::sin(rollRad * 0.5f);
    // Orden intrinseco Y-X-Z: q = qYaw * qPitch * qRoll
    const float w = cy * cp * cr + sy * sp * sr;
    const float x = cy * sp * cr + sy * cp * sr;
    const float y = sy * cp * cr - cy * sp * sr;
    const float z = cy * cp * sr - sy * sp * cr;
    fijarRotacionCuaternionObjeto(objeto, x, y, z, w);
}

bool fijarVelocidadHorizontal(void* objeto, float x, float z) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    RigidBody* body = owner ? owner->getComponent<RigidBody>() : nullptr;
    return body ? body->fijarVelocidadHorizontal(x, z) : false;
}

bool saltar(void* objeto, float velocidad) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    RigidBody* body = owner ? owner->getComponent<RigidBody>() : nullptr;
    return body ? body->saltar(velocidad) : false;
}

// Acceso al cuerpo fisico (nulo si el objeto no tiene RigidBody). Patron
// comun de todos los helpers v5 de fisica.
RigidBody* cuerpoDe(const void* objeto) {
    const GameObject* owner = static_cast<const GameObject*>(objeto);
    GameObject* mutable_ = const_cast<GameObject*>(owner);
    return mutable_ ? mutable_->getComponent<RigidBody>() : nullptr;
}

float masaObjeto(const void* objeto) {
    RigidBody* body = cuerpoDe(objeto);
    return body ? body->masa() : 0.0f;
}

bool fijarMasaObjeto(void* objeto, float masa) {
    RigidBody* body = cuerpoDe(objeto);
    return body ? body->fijarMasa(masa) : false;
}

bool usaGravedadObjeto(const void* objeto) {
    RigidBody* body = cuerpoDe(objeto);
    return body ? body->usaGravedad() : false;
}

bool fijarUsoGravedadObjeto(void* objeto, bool usar) {
    RigidBody* body = cuerpoDe(objeto);
    if (!body) return false;
    body->fijarUsoGravedad(usar);
    return true;
}

float escalaGravedadObjeto(const void* objeto) {
    RigidBody* body = cuerpoDe(objeto);
    return body ? body->escalaGravedad() : 0.0f;
}

bool fijarEscalaGravedadObjeto(void* objeto, float escala) {
    RigidBody* body = cuerpoDe(objeto);
    return body ? body->fijarEscalaGravedad(escala) : false;
}

float friccionObjeto(const void* objeto) {
    RigidBody* body = cuerpoDe(objeto);
    return body ? body->friccion() : 0.0f;
}

bool fijarFriccionObjeto(void* objeto, float friccion) {
    RigidBody* body = cuerpoDe(objeto);
    return body ? body->fijarFriccion(friccion) : false;
}

bool freezeEje(const void* objeto, int eje, bool rotacion) {
    RigidBody* body = cuerpoDe(objeto);
    if (!body) return false;
    return rotacion ? body->rotacionCongelada(eje)
                    : body->posicionCongelada(eje);
}

bool fijarFreeze(void* objeto, bool x, bool y, bool z, bool rotacion) {
    RigidBody* body = cuerpoDe(objeto);
    if (!body) return false;
    if (rotacion)
        body->fijarFreezeRotacion(x, y, z);
    else
        body->fijarFreezePosicion(x, y, z);
    return true;
}

const char* etiquetaObjeto(const void* objeto) {
    const GameObject* owner = static_cast<const GameObject*>(objeto);
    return owner ? owner->getTag().c_str() : "";
}

bool tieneEtiqueta(const void* objeto, const char* etiqueta) {
    if (!etiqueta || !*etiqueta) return false;
    const GameObject* owner = static_cast<const GameObject*>(objeto);
    return owner && owner->getTag() == etiqueta;
}

void* objetoDeCollider(const void* collider) {
    const Collider* c = static_cast<const Collider*>(collider);
    return c ? c->getOwner() : nullptr;
}

// Getters v2: leen el estado canonico del componente. Transform mantiene dos
// copias (objectX [privado, usado por el render/gizmo] y arrX [publico,
// sincronizado en set/load]); getTranslatef()/getScalef()/getRotatef()
// devuelven las arr* ya sincronizadas.
float rotacionEje(void* objeto, int indice) {
    Transform* t = transformDe(objeto);
    if (!t) return 0.0f;
    const float valor = t->getRotatef()[indice];
    return indice == 0 ? valor * 0.017453292519943295f : valor;
}

float escalaEje(void* objeto, int indice) {
    Transform* t = transformDe(objeto);
    return t ? t->getScalef()[indice] : 1.0f;
}

void imprimirConsola(const char* texto) {
    if (!texto) return;
    // Sin std::endl: con la salida redirigida al log, vaciar el bufer en cada
    // linea cuesta una escritura al disco por llamada. La terminacion por
    // excepcion no capturada vacia std::cout antes de abortar.
    std::cout << "[script] " << texto << '\n';
    EventoDiagnostico evento;
    evento.nivel = NivelDiagnostico::Informacion;
    evento.modulo = "Script";
    evento.mensaje = texto;
    RegistroDiagnosticos::global().registrar(std::move(evento));
}

EmisorParticulas* emisorDe(const void* objeto) {
    GameObject* owner = const_cast<GameObject*>(static_cast<const GameObject*>(objeto));
    return owner ? owner->getComponent<EmisorParticulas>() : nullptr;
}

bool emisorActivoObjeto(const void* objeto) {
    EmisorParticulas* emisor = emisorDe(objeto);
    return emisor ? emisor->activa() : false;
}

bool emisorEstablecerActivoObjeto(void* objeto, bool activo) {
    EmisorParticulas* emisor = emisorDe(objeto);
    if (!emisor) return false;
    emisor->setActiva(activo);
    return true;
}

bool emisorFijarTasaObjeto(void* objeto, int cantidadPorSegundo) {
    EmisorParticulas* emisor = emisorDe(objeto);
    if (!emisor) return false;
    emisor->parametros().cantidadPorSegundo =
        cantidadPorSegundo < 0 ? 0 : cantidadPorSegundo;
    return true;
}

bool emisorEmitirRafagaObjeto(void* objeto, int cantidad) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    if (!owner || !g_particulas || cantidad <= 0) return false;
    EmisorParticulas* emisor = owner->getComponent<EmisorParticulas>();
    if (!emisor) return false;
    Transform* global = owner->getGlobalTransform();
    if (!global) return false;
    return emisor->emitirRafaga(*g_particulas, global->getTranslatef(),
                                cantidad, global->getRotatef()) > 0;
}

Animador2D* animador2DDe(void* objeto) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    return owner ? owner->getComponent<Animador2D>() : nullptr;
}

bool animador2DFijarRangoObjeto(void* objeto, int primerFrame, int ultimoFrame,
                                float fps, bool bucle) {
    Animador2D* anim = animador2DDe(objeto);
    if (!anim) return false;
    if (!std::isfinite(fps) || fps <= 0.0f) return false;
    anim->setPrimerFrame(primerFrame < 0 ? 0 : primerFrame);
    anim->setUltimoFrame(ultimoFrame);
    anim->setFps(fps);
    anim->setBucle(bucle);
    if (GameObject* owner = static_cast<GameObject*>(objeto))
        anim->aplicarFrameActual(*owner);
    return true;
}

bool animador2DReproducirObjeto(void* objeto, bool reproduciendo) {
    Animador2D* anim = animador2DDe(objeto);
    if (!anim) return false;
    anim->setReproduciendo(reproduciendo);
    if (GameObject* owner = static_cast<GameObject*>(objeto))
        anim->aplicarFrameActual(*owner);
    return true;
}

bool animador2DReiniciarObjeto(void* objeto) {
    Animador2D* anim = animador2DDe(objeto);
    if (!anim) return false;
    anim->reiniciar();
    if (GameObject* owner = static_cast<GameObject*>(objeto))
        anim->aplicarFrameActual(*owner);
    return true;
}

bool spriteFijarTinteObjeto(void* objeto, float r, float g, float b, float a) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    SpriteRenderer* sprite = owner ? owner->getComponent<SpriteRenderer>() : nullptr;
    if (!sprite || !std::isfinite(r) || !std::isfinite(g) ||
        !std::isfinite(b) || !std::isfinite(a))
        return false;
    sprite->setTint(r, g, b, a);
    return true;
}

bool spriteFijarFlipXObjeto(void* objeto, bool flip) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    SpriteRenderer* sprite = owner ? owner->getComponent<SpriteRenderer>() : nullptr;
    if (!sprite) return false;
    sprite->setFlipX(flip);
    return true;
}

bool spriteFijarTexturaObjeto(void* objeto, const char* ruta) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    SpriteRenderer* sprite = owner ? owner->getComponent<SpriteRenderer>() : nullptr;
    if (!sprite || !ruta) return false;
    sprite->setRutaTextura(ruta[0] ? EditorConfig::absolutizarRuta(ruta) : std::string());
    return true;
}

bool estaActivoObjeto(const void* objeto) {
    const GameObject* owner = static_cast<const GameObject*>(objeto);
    return owner ? owner->estaActivoEnJerarquia() : false;
}

void propagarDuenoActivoRigidBodies(GameObject* nodo) {
    if (!nodo) return;
    if (RigidBody* body = nodo->getComponent<RigidBody>())
        body->setDuenoActivo(nodo->estaActivoEnJerarquia());
    for (Entity* e : nodo->getChildEntities()) {
        if (auto* hijo = dynamic_cast<GameObject*>(e)) {
            propagarDuenoActivoRigidBodies(hijo);
        }
    }
}

void fijarActivoObjeto(void* objeto, bool activo) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    if (!owner) return;
    owner->setState(activo);
    propagarDuenoActivoRigidBodies(owner);
}

bool materialFijarDifusoObjeto(void* objeto, float r, float g, float b) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    Material* material = owner ? owner->getComponent<Material>() : nullptr;
    if (!material || !std::isfinite(r) || !std::isfinite(g) || !std::isfinite(b))
        return false;
    material->setDiffuse(r, g, b);
    return true;
}

bool materialFijarEmisionObjeto(void* objeto, float r, float g, float b) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    Material* material = owner ? owner->getComponent<Material>() : nullptr;
    if (!material || !std::isfinite(r) || !std::isfinite(g) || !std::isfinite(b))
        return false;
    material->setEmission(r, g, b);
    return true;
}

AnimadorTransform* animadorTransformDe(void* objeto) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    return owner ? owner->getComponent<AnimadorTransform>() : nullptr;
}

bool animadorClipObjeto(void* objeto, const char* rutaClip) {
    AnimadorTransform* anim = animadorTransformDe(objeto);
    if (!anim || !rutaClip) return false;
    anim->setRutaClip(rutaClip);
    return anim->clip() != nullptr || rutaClip[0] == '\0';
}

bool animadorReproducirObjeto(void* objeto) {
    AnimadorTransform* anim = animadorTransformDe(objeto);
    if (!anim) return false;
    anim->setReproduciendo(true);
    return true;
}

bool animadorPausarObjeto(void* objeto) {
    AnimadorTransform* anim = animadorTransformDe(objeto);
    if (!anim) return false;
    anim->setReproduciendo(false);
    return true;
}

bool animadorReiniciarObjeto(void* objeto) {
    AnimadorTransform* anim = animadorTransformDe(objeto);
    if (!anim) return false;
    anim->reiniciar();
    if (GameObject* owner = static_cast<GameObject*>(objeto))
        anim->aplicarPoseActual(*owner);
    return true;
}

AnimadorEsqueletico* animadorEsqueleticoDe(void* objeto) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    return owner ? owner->getComponent<AnimadorEsqueletico>() : nullptr;
}

bool esqueletoReproducirClipObjeto(void* objeto, const char* nombreClip,
                                   float duracionBlend, bool bucle) {
    AnimadorEsqueletico* anim = animadorEsqueleticoDe(objeto);
    if (!anim || !nombreClip) return false;
    anim->reproducirClip(nombreClip, duracionBlend, bucle);
    return true;
}

bool esqueletoFijarVelocidadObjeto(void* objeto, float velocidad) {
    AnimadorEsqueletico* anim = animadorEsqueleticoDe(objeto);
    if (!anim || !std::isfinite(velocidad) || velocidad < 0.0f) return false;
    anim->setVelocidad(velocidad);
    return true;
}

bool esqueletoPausarObjeto(void* objeto) {
    AnimadorEsqueletico* anim = animadorEsqueleticoDe(objeto);
    if (!anim) return false;
    anim->setReproduciendo(false);
    return true;
}

bool esqueletoReanudarObjeto(void* objeto) {
    AnimadorEsqueletico* anim = animadorEsqueleticoDe(objeto);
    if (!anim) return false;
    anim->setReproduciendo(true);
    return true;
}

bool camaraFijarFovObjeto(void* objeto, float fovGrados) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o || !std::isfinite(fovGrados)) return false;
    CameraComponent* cam = o->getComponent<CameraComponent>();
    if (!cam) return false;
    if (fovGrados < 5.0f) fovGrados = 5.0f;
    if (fovGrados > 140.0f) fovGrados = 140.0f;
    cam->setFov(fovGrados);
    return true;
}

float camaraObtenerFovObjeto(const void* objeto) {
    const GameObject* o = static_cast<const GameObject*>(objeto);
    if (!o) return 45.0f;
    CameraComponent* cam = const_cast<GameObject*>(o)->getComponent<CameraComponent>();
    return cam ? cam->getFov() : 45.0f;
}

bool camaraFijarNearPlaneObjeto(void* objeto, float nearPlane) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o || !std::isfinite(nearPlane)) return false;
    CameraComponent* cam = o->getComponent<CameraComponent>();
    if (!cam) return false;
    if (nearPlane < 0.001f) nearPlane = 0.001f;
    if (nearPlane > 50.0f) nearPlane = 50.0f;
    cam->setNearPlane(nearPlane);
    return true;
}

float camaraObtenerNearPlaneObjeto(const void* objeto) {
    const GameObject* o = static_cast<const GameObject*>(objeto);
    if (!o) return 0.1f;
    CameraComponent* cam = const_cast<GameObject*>(o)->getComponent<CameraComponent>();
    return cam ? cam->getNearPlane() : 0.1f;
}

bool modeloFijarCapaDibujoObjeto(void* objeto, int capa) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o) return false;
    Model* modelo = o->getComponent<Model>();
    if (!modelo) return false;
    const int c = capa < 0 ? 0 : (capa > 2 ? 2 : capa);
    modelo->setCapaDibujo(static_cast<std::uint8_t>(c));
    return true;
}

int modeloObtenerCapaDibujoObjeto(const void* objeto) {
    const GameObject* o = static_cast<const GameObject*>(objeto);
    if (!o) return 0;
    Model* modelo = const_cast<GameObject*>(o)->getComponent<Model>();
    return modelo ? static_cast<int>(modelo->capaDibujo()) : 0;
}

bool camaraFijarNearPrimerPlanoObjeto(void* objeto, float nearPlane) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o || !std::isfinite(nearPlane)) return false;
    CameraComponent* cam = o->getComponent<CameraComponent>();
    if (!cam) return false;
    cam->setNearPrimerPlano(nearPlane);
    return true;
}

float camaraObtenerNearPrimerPlanoObjeto(const void* objeto) {
    const GameObject* o = static_cast<const GameObject*>(objeto);
    if (!o) return 0.005f;
    CameraComponent* cam = const_cast<GameObject*>(o)->getComponent<CameraComponent>();
    return cam ? cam->getNearPrimerPlano() : 0.005f;
}

bool camaraFijarFovPrimerPlanoObjeto(void* objeto, float fovGrados) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o || !std::isfinite(fovGrados)) return false;
    CameraComponent* cam = o->getComponent<CameraComponent>();
    if (!cam) return false;
    cam->setFovPrimerPlano(fovGrados);
    return true;
}

float camaraObtenerFovPrimerPlanoObjeto(const void* objeto) {
    const GameObject* o = static_cast<const GameObject*>(objeto);
    if (!o) return 60.0f;
    CameraComponent* cam = const_cast<GameObject*>(o)->getComponent<CameraComponent>();
    return cam ? cam->getFovPrimerPlano() : 60.0f;
}

void fijarEtiquetaObjeto(void* objeto, const char* etiqueta) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o) return;
    o->setTag(etiqueta ? std::string(etiqueta) : std::string());
}

bool rigidBodyFijarActivoObjeto(void* objeto, bool activo) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o) return false;
    RigidBody* rb = o->getComponent<RigidBody>();
    if (!rb) return false;
    rb->setActivo(activo);
    return true;
}

bool rigidBodyEstaActivoObjeto(const void* objeto) {
    const GameObject* o = static_cast<const GameObject*>(objeto);
    if (!o) return false;
    RigidBody* rb = const_cast<GameObject*>(o)->getComponent<RigidBody>();
    return rb ? rb->estaActivo() : false;
}

bool materialRegionFijarDifusoObjeto(void* objeto, const char* region,
                                     float r, float g, float b) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o || !region) return false;
    Materiales* mats = o->getComponent<Materiales>();
    if (!mats) return false;
    Material* m = mats->materialDe(region);
    if (!m) return false;
    m->setDiffuse(r, g, b);
    return true;
}

bool materialRegionFijarEmisionObjeto(void* objeto, const char* region,
                                      float r, float g, float b) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o || !region) return false;
    Materiales* mats = o->getComponent<Materiales>();
    if (!mats) return false;
    Material* m = mats->materialDe(region);
    if (!m) return false;
    m->setEmission(r, g, b);
    return true;
}

bool terrenoYMundoALocal(const void* objeto, float wx, float wz,
                         const Terreno*& terrenoOut, glm::mat4& modeloOut,
                         glm::vec3& localOut) {
    const GameObject* o = static_cast<const GameObject*>(objeto);
    if (!o || !std::isfinite(wx) || !std::isfinite(wz)) return false;
    GameObject* mut = const_cast<GameObject*>(o);
    const Terreno* terreno = mut->getComponent<Terreno>();
    if (!terreno || !terreno->tieneDatos()) return false;
    float mat[16];
    if (Transform* tr = mut->getGlobalTransform()) {
        buildMatrixFromTransform(tr, mat);
        modeloOut = glm::make_mat4(mat);
    } else {
        modeloOut = glm::mat4(1.0f);
    }
    const float det = glm::determinant(modeloOut);
    if (!std::isfinite(det) || std::fabs(det) < 1e-8f) return false;
    const glm::mat4 inv = glm::inverse(modeloOut);
    localOut = glm::vec3(inv * glm::vec4(wx, 0.0f, wz, 1.0f));
    terrenoOut = terreno;
    return true;
}

float terrenoObtenerAlturaObjeto(const void* objeto, float x, float z) {
    const Terreno* terreno = nullptr;
    glm::mat4 modelo(1.0f);
    glm::vec3 local(0.0f);
    if (!terrenoYMundoALocal(objeto, x, z, terreno, modelo, local)) return 0.0f;
    const float hLocal = terreno->alturaEn(local.x, local.z);
    const glm::vec3 mundo = glm::vec3(modelo * glm::vec4(local.x, hLocal, local.z, 1.0f));
    return mundo.y;
}

bool terrenoObtenerNormalObjeto(const void* objeto, float x, float z,
                                float* outNx, float* outNy, float* outNz) {
    const Terreno* terreno = nullptr;
    glm::mat4 modelo(1.0f);
    glm::vec3 local(0.0f);
    if (!terrenoYMundoALocal(objeto, x, z, terreno, modelo, local)) return false;
    const auto nL = terreno->normalEn(local.x, local.z);
    const glm::mat3 matNormal = glm::transpose(glm::inverse(glm::mat3(modelo)));
    glm::vec3 nW = matNormal * glm::vec3(nL[0], nL[1], nL[2]);
    const float len = glm::length(nW);
    if (len > 1e-6f) nW /= len;
    else nW = glm::vec3(0.0f, 1.0f, 0.0f);
    if (outNx) *outNx = nW.x;
    if (outNy) *outNy = nW.y;
    if (outNz) *outNz = nW.z;
    return true;
}

bool terrenoEsHuecoObjeto(const void* objeto, float x, float z) {
    const Terreno* terreno = nullptr;
    glm::mat4 modelo(1.0f);
    glm::vec3 local(0.0f);
    if (!terrenoYMundoALocal(objeto, x, z, terreno, modelo, local)) return false;
    return terreno->esHuecoEn(local.x, local.z);
}

int terrenoObtenerCapaDominanteObjeto(const void* objeto, float x, float z) {
    const Terreno* terreno = nullptr;
    glm::mat4 modelo(1.0f);
    glm::vec3 local(0.0f);
    if (!terrenoYMundoALocal(objeto, x, z, terreno, modelo, local)) return -1;
    return terreno->capaDominanteEn(local.x, local.z);
}

bool animSetBoolObjeto(void* objeto, const char* parametro, bool valor) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    if (!owner || !parametro || !parametro[0]) return false;
    bool aplicado = false;
    if (auto* a = owner->getComponent<Animador2D>()) {
        a->setParamBool(parametro, valor);
        aplicado = true;
    }
    if (auto* a = owner->getComponent<AnimadorTransform>()) {
        a->setParamBool(parametro, valor);
        aplicado = true;
    }
    if (auto* a = owner->getComponent<AnimadorEsqueletico>()) {
        a->setParamBool(parametro, valor);
        aplicado = true;
    }
    return aplicado;
}

bool animSetIntObjeto(void* objeto, const char* parametro, int valor) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    if (!owner || !parametro || !parametro[0]) return false;
    bool aplicado = false;
    if (auto* a = owner->getComponent<Animador2D>()) {
        a->setParamInt(parametro, valor);
        aplicado = true;
    }
    if (auto* a = owner->getComponent<AnimadorTransform>()) {
        a->setParamInt(parametro, valor);
        aplicado = true;
    }
    if (auto* a = owner->getComponent<AnimadorEsqueletico>()) {
        a->setParamInt(parametro, valor);
        aplicado = true;
    }
    return aplicado;
}

bool animSetFloatObjeto(void* objeto, const char* parametro, float valor) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    if (!owner || !parametro || !parametro[0] || !std::isfinite(valor))
        return false;
    bool aplicado = false;
    if (auto* a = owner->getComponent<Animador2D>()) {
        a->setParamFloat(parametro, valor);
        aplicado = true;
    }
    if (auto* a = owner->getComponent<AnimadorTransform>()) {
        a->setParamFloat(parametro, valor);
        aplicado = true;
    }
    if (auto* a = owner->getComponent<AnimadorEsqueletico>()) {
        a->setParamFloat(parametro, valor);
        aplicado = true;
    }
    return aplicado;
}

bool animTriggerObjeto(void* objeto, const char* parametro) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    if (!owner || !parametro || !parametro[0]) return false;
    bool aplicado = false;
    if (auto* a = owner->getComponent<Animador2D>()) {
        a->dispararTrigger(parametro);
        aplicado = true;
    }
    if (auto* a = owner->getComponent<AnimadorTransform>()) {
        a->dispararTrigger(parametro);
        aplicado = true;
    }
    if (auto* a = owner->getComponent<AnimadorEsqueletico>()) {
        a->dispararTrigger(parametro);
        aplicado = true;
    }
    return aplicado;
}

const char* animEstadoActualObjeto(const void* objeto) {
    thread_local std::string buffer;
    buffer.clear();
    const GameObject* owner = static_cast<const GameObject*>(objeto);
    if (!owner) return "";
    auto* mut = const_cast<GameObject*>(owner);
    if (auto* a = mut->getComponent<Animador2D>(); a && a->grafo()) {
        buffer = a->nombreEstadoActual();
        return buffer.c_str();
    }
    if (auto* a = mut->getComponent<AnimadorTransform>(); a && a->grafo()) {
        buffer = a->nombreEstadoActual();
        return buffer.c_str();
    }
    if (auto* a = mut->getComponent<AnimadorEsqueletico>(); a && a->grafo()) {
        buffer = a->nombreEstadoActual();
        return buffer.c_str();
    }
    return "";
}

}  // namespace


// Entradas de la tabla con nombre (el guardia de hilo necesita una funcion).
namespace {
auto tablaApi_PosicionX(const void* o) { return posicionEje(o, 0); }
auto tablaApi_PosicionY(const void* o) { return posicionEje(o, 1); }
auto tablaApi_PosicionZ(const void* o) { return posicionEje(o, 2); }
auto tablaApi_RotacionAngulo(const void* o) { return rotacionEje(const_cast<void*>(o), 0); }
auto tablaApi_RotacionEjeX(const void* o) { return rotacionEje(const_cast<void*>(o), 1); }
auto tablaApi_RotacionEjeY(const void* o) { return rotacionEje(const_cast<void*>(o), 2); }
auto tablaApi_RotacionEjeZ(const void* o) { return rotacionEje(const_cast<void*>(o), 3); }
float posicionGlobalEje(const void* objeto, int eje) {
    const GameObject* o = static_cast<const GameObject*>(objeto);
    if (!o) return 0.0f;
    Transform* global = const_cast<GameObject*>(o)->getGlobalTransform();
    return global ? global->getTranslatef()[eje] : 0.0f;
}

float tablaApi_PosicionGlobalX(const void* o) { return posicionGlobalEje(o, 0); }
float tablaApi_PosicionGlobalY(const void* o) { return posicionGlobalEje(o, 1); }
float tablaApi_PosicionGlobalZ(const void* o) { return posicionGlobalEje(o, 2); }

void adelanteGlobalObjeto(const void* objeto, float* outX, float* outY, float* outZ) {
    float fx = 0.0f, fy = 0.0f, fz = -1.0f;
    if (const GameObject* o = static_cast<const GameObject*>(objeto)) {
        if (Transform* global = const_cast<GameObject*>(o)->getGlobalTransform()) {
            float mArr[16];
            buildMatrixFromTransform(global, mArr);
            const glm::mat4 m = glm::make_mat4(mArr);
            glm::vec3 fwd = glm::mat3(m) * glm::vec3(0.0f, 0.0f, -1.0f);
            const float len = glm::length(fwd);
            if (len > 1e-6f) {
                fwd /= len;
                fx = fwd.x; fy = fwd.y; fz = fwd.z;
            }
        }
    }
    if (outX) *outX = fx;
    if (outY) *outY = fy;
    if (outZ) *outZ = fz;
}

bool emisorFijarDireccionObjeto(void* objeto, float x, float y, float z) {
    EmisorParticulas* emisor = emisorDe(objeto);
    if (!emisor) return false;
    emisor->setDireccion(x, y, z);
    return true;
}

bool socketFijarHuesoObjeto(void* objeto, const char* nombreHueso) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    if (!owner) return false;
    SocketHueso* socket = owner->getComponent<SocketHueso>();
    if (!socket) return false;
    socket->setNombreHueso(nombreHueso ? nombreHueso : "");
    return true;
}

bool esqueletoPosicionHuesoObjeto(const void* objeto, const char* nombreHueso,
                                  float* outX, float* outY, float* outZ) {
    const GameObject* o = static_cast<const GameObject*>(objeto);
    if (!o || !nombreHueso || !nombreHueso[0]) return false;
    GameObject* mut = const_cast<GameObject*>(o);
    AnimadorEsqueletico* anim = mut->getComponent<AnimadorEsqueletico>();
    if (!anim) return false;
    glm::mat4 mHueso(1.0f);
    if (!anim->obtenerMatrizHueso(nombreHueso, mHueso)) return false;
    glm::mat4 mMundo(1.0f);
    if (Transform* global = mut->getGlobalTransform()) {
        float mArr[16];
        buildMatrixFromTransform(global, mArr);
        mMundo = glm::make_mat4(mArr);
    }
    const glm::vec4 pos = mMundo * (mHueso * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
    if (outX) *outX = pos.x;
    if (outY) *outY = pos.y;
    if (outZ) *outZ = pos.z;
    return true;
}

bool esqueletoTransformHuesoObjeto(const void* objeto, const char* nombreHueso,
                                   float* outPos3, float* outQuat4) {
    const GameObject* o = static_cast<const GameObject*>(objeto);
    if (!o || !nombreHueso || !nombreHueso[0]) return false;
    GameObject* mut = const_cast<GameObject*>(o);
    AnimadorEsqueletico* anim = mut->getComponent<AnimadorEsqueletico>();
    if (!anim) return false;
    glm::mat4 mHueso(1.0f);
    if (!anim->obtenerMatrizHueso(nombreHueso, mHueso)) return false;
    glm::mat4 mMundo(1.0f);
    if (Transform* global = mut->getGlobalTransform()) {
        float mArr[16];
        buildMatrixFromTransform(global, mArr);
        mMundo = glm::make_mat4(mArr);
    }
    const glm::mat4 mTotal = mMundo * mHueso;
    if (outPos3) {
        outPos3[0] = mTotal[3].x;
        outPos3[1] = mTotal[3].y;
        outPos3[2] = mTotal[3].z;
    }
    if (outQuat4) {
        glm::vec3 c0(mTotal[0]);
        glm::vec3 c1(mTotal[1]);
        glm::vec3 c2(mTotal[2]);
        const float l0 = glm::length(c0);
        const float l1 = glm::length(c1);
        const float l2 = glm::length(c2);
        if (l0 > 1e-6f) c0 /= l0;
        if (l1 > 1e-6f) c1 /= l1;
        if (l2 > 1e-6f) c2 /= l2;
        const glm::quat q = glm::normalize(glm::quat_cast(glm::mat3(c0, c1, c2)));
        outQuat4[0] = q.x;
        outQuat4[1] = q.y;
        outQuat4[2] = q.z;
        outQuat4[3] = q.w;
    }
    return true;
}

bool animadorFijarIgnorarRootMotionObjeto(void* objeto, bool ignorar) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o) return false;
    AnimadorEsqueletico* anim = o->getComponent<AnimadorEsqueletico>();
    if (!anim) return false;
    anim->setIgnorarRootMotion(ignorar);
    return true;
}

bool animadorIgnoraRootMotionObjeto(const void* objeto) {
    const GameObject* o = static_cast<const GameObject*>(objeto);
    if (!o) return false;
    const AnimadorEsqueletico* anim =
        const_cast<GameObject*>(o)->getComponent<AnimadorEsqueletico>();
    return anim && anim->ignorarRootMotion();
}

bool animadorFijarHuesosOcultosObjeto(void* objeto, const char* listaComas) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o) return false;
    AnimadorEsqueletico* anim = o->getComponent<AnimadorEsqueletico>();
    if (!anim) return false;
    anim->setHuesosOcultos(listaComas ? std::string(listaComas) : std::string());
    return true;
}

bool animadorFijarOcultarHuesosEnSombrasObjeto(void* objeto, bool ocultar) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o) return false;
    AnimadorEsqueletico* anim = o->getComponent<AnimadorEsqueletico>();
    if (!anim) return false;
    anim->setOcultarHuesosEnSombras(ocultar);
    return true;
}

auto tablaApi_EscalaX(const void* o) { return escalaEje(const_cast<void*>(o), 0); }
auto tablaApi_EscalaY(const void* o) { return escalaEje(const_cast<void*>(o), 1); }
auto tablaApi_EscalaZ(const void* o) { return escalaEje(const_cast<void*>(o), 2); }
auto tablaApi_PosicionCongelada(const void* o, int eje) { return freezeEje(o, eje, false); }
auto tablaApi_FijarFreezePosicion(void* o, bool x, bool y, bool z) {
            return fijarFreeze(o, x, y, z, false);
        }
auto tablaApi_RotacionCongelada(const void* o, int eje) { return freezeEje(o, eje, true); }
auto tablaApi_FijarFreezeRotacion(void* o, bool x, bool y, bool z) {
            return fijarFreeze(o, x, y, z, true);
        }

bool modeloBoundsLocalObjeto(const void* objeto,
                             float* minX, float* minY, float* minZ,
                             float* maxX, float* maxY, float* maxZ) {
    const GameObject* owner = static_cast<const GameObject*>(objeto);
    if (!owner) return false;
    Model* model = const_cast<GameObject*>(owner)->getComponent<Model>();
    if (!model) return false;
    vec3 mn, mx;
    if (!model->getBoundingBox(mn, mx)) return false;
    if (minX) *minX = mn.x;
    if (minY) *minY = mn.y;
    if (minZ) *minZ = mn.z;
    if (maxX) *maxX = mx.x;
    if (maxY) *maxY = mx.y;
    if (maxZ) *maxZ = mx.z;
    return true;
}

bool rigidBodyAplicarImpulsoObjeto(void* objeto, float x, float y, float z) {
    RigidBody* body = cuerpoDe(objeto);
    return body ? body->aplicarImpulso(x, y, z) : false;
}

bool rigidBodyAplicarImpulsoEnPuntoObjeto(void* objeto,
                                          float ix, float iy, float iz,
                                          float px, float py, float pz) {
    RigidBody* body = cuerpoDe(objeto);
    return body ? body->aplicarImpulsoEnPunto(ix, iy, iz, px, py, pz) : false;
}

bool rigidBodyAplicarTorqueObjeto(void* objeto, float x, float y, float z) {
    RigidBody* body = cuerpoDe(objeto);
    return body ? body->aplicarTorque(x, y, z) : false;
}

bool rigidBodyFijarVelocidadLinealObjeto(void* objeto, float x, float y, float z) {
    RigidBody* body = cuerpoDe(objeto);
    return body ? body->fijarVelocidadLineal(x, y, z) : false;
}

bool rigidBodyObtenerVelocidadLinealObjeto(const void* objeto,
                                           float* outX, float* outY, float* outZ) {
    RigidBody* body = cuerpoDe(objeto);
    return body ? body->obtenerVelocidadLineal(outX, outY, outZ) : false;
}

bool rigidBodyFijarVelocidadAngularObjeto(void* objeto, float x, float y, float z) {
    RigidBody* body = cuerpoDe(objeto);
    return body ? body->fijarVelocidadAngular(x, y, z) : false;
}

bool rigidBodyObtenerVelocidadAngularObjeto(const void* objeto,
                                            float* outX, float* outY, float* outZ) {
    RigidBody* body = cuerpoDe(objeto);
    return body ? body->obtenerVelocidadAngular(outX, outY, outZ) : false;
}

bool materialFijarOpacidadObjeto(void* objeto, float opacidad) {
    GameObject* o = static_cast<GameObject*>(objeto);
    Material* material = o ? o->getComponent<Material>() : nullptr;
    if (!material || !std::isfinite(opacidad)) return false;
    material->setOpacidad(opacidad);
    return true;
}

bool materialFijarModoTransparenciaObjeto(void* objeto, int modo, float umbralRecorte) {
    GameObject* o = static_cast<GameObject*>(objeto);
    Material* material = o ? o->getComponent<Material>() : nullptr;
    if (!material || modo < 0 || modo > 2 || !std::isfinite(umbralRecorte)) return false;
    material->setModoTransparencia(static_cast<IMaterial::ModoTransparencia>(modo));
    material->setUmbralRecorteAlfa(umbralRecorte);
    return true;
}

bool materialFijarUvOffsetObjeto(void* objeto, float u, float v) {
    GameObject* o = static_cast<GameObject*>(objeto);
    Material* material = o ? o->getComponent<Material>() : nullptr;
    if (!material || !std::isfinite(u) || !std::isfinite(v)) return false;
    material->setUvOffset(u, v);
    return true;
}

bool materialFijarUvScaleObjeto(void* objeto, float u, float v) {
    GameObject* o = static_cast<GameObject*>(objeto);
    Material* material = o ? o->getComponent<Material>() : nullptr;
    if (!material || !std::isfinite(u) || !std::isfinite(v)) return false;
    material->setUvScale(u, v);
    return true;
}

bool materialFijarShaderObjeto(void* objeto, const char* rutaFragment, const char* rutaVertex) {
    GameObject* o = static_cast<GameObject*>(objeto);
    Material* material = o ? o->getComponent<Material>() : nullptr;
    if (!material) return false;
    const std::string frag = (rutaFragment && rutaFragment[0])
                                 ? EditorConfig::absolutizarRuta(rutaFragment)
                                 : std::string();
    const std::string vert = (rutaVertex && rutaVertex[0])
                                 ? EditorConfig::absolutizarRuta(rutaVertex)
                                 : std::string();
    material->setShaderFragmentPath(frag);
    material->setShaderVertexPath(vert);
    return true;
}

bool materialRegionFijarOpacidadObjeto(void* objeto, const char* region, float opacidad) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o || !region || !std::isfinite(opacidad)) return false;
    Materiales* mats = o->getComponent<Materiales>();
    Material* m = mats ? mats->materialDe(region) : nullptr;
    if (!m) return false;
    m->setOpacidad(opacidad);
    return true;
}

bool materialRegionFijarUvOffsetObjeto(void* objeto, const char* region, float u, float v) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o || !region || !std::isfinite(u) || !std::isfinite(v)) return false;
    Materiales* mats = o->getComponent<Materiales>();
    Material* m = mats ? mats->materialDe(region) : nullptr;
    if (!m) return false;
    m->setUvOffset(u, v);
    return true;
}

bool materialRegionFijarUvScaleObjeto(void* objeto, const char* region, float u, float v) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o || !region || !std::isfinite(u) || !std::isfinite(v)) return false;
    Materiales* mats = o->getComponent<Materiales>();
    Material* m = mats ? mats->materialDe(region) : nullptr;
    if (!m) return false;
    m->setUvScale(u, v);
    return true;
}

int modeloCantidadVerticesObjeto(const void* objeto) {
    const GameObject* o = static_cast<const GameObject*>(objeto);
    if (!o) return 0;
    const Model* model = const_cast<GameObject*>(o)->getComponent<Model>();
    return model ? static_cast<int>(model->cantidadVertices()) : 0;
}

int modeloLeerVerticesObjeto(const void* objeto, float* outXyz, int maxVertices) {
    const GameObject* o = static_cast<const GameObject*>(objeto);
    if (!o || !outXyz || maxVertices <= 0) return 0;
    const Model* model = const_cast<GameObject*>(o)->getComponent<Model>();
    if (!model) return 0;
    return static_cast<int>(model->leerVertices(outXyz, static_cast<std::size_t>(maxVertices)));
}

bool modeloActualizarVerticesObjeto(void* objeto, const float* xyz, int cantidadVertices,
                                    bool recalcularNormales) {
    GameObject* o = static_cast<GameObject*>(objeto);
    if (!o || !xyz || cantidadVertices <= 0) return false;
    Model* model = o->getComponent<Model>();
    if (!model) return false;
    return model->actualizarVerticesDinamicos(
        xyz, static_cast<std::size_t>(cantidadVertices), recalcularNormales);
}
}  // namespace

const ApiScriptGameObject* tablaApi() {
    static const ApiScriptGameObject tabla = {
        /* --- v1 --- */
        /* .nombre        = */ SOLO_HILO_PRINCIPAL(nombreDelObjeto),
        /* .posicionX     = */ SOLO_HILO_PRINCIPAL(tablaApi_PosicionX),
        /* .posicionY     = */ SOLO_HILO_PRINCIPAL(tablaApi_PosicionY),
        /* .posicionZ     = */ SOLO_HILO_PRINCIPAL(tablaApi_PosicionZ),
        /* .fijarPosicion = */ SOLO_HILO_PRINCIPAL(fijarPosicion),
        /* .fijarEscala   = */ SOLO_HILO_PRINCIPAL(fijarEscala),
        /* .fijarRotacionEjes = */ SOLO_HILO_PRINCIPAL(fijarRotacionEjes),
        /* .imprimirConsola   = */ imprimirConsola,  // se puede usar desde cualquier hilo
        /* --- v2 --- */
        /* .rotacionAngulo = */ SOLO_HILO_PRINCIPAL(tablaApi_RotacionAngulo),
        /* .rotacionEjeX   = */ SOLO_HILO_PRINCIPAL(tablaApi_RotacionEjeX),
        /* .rotacionEjeY   = */ SOLO_HILO_PRINCIPAL(tablaApi_RotacionEjeY),
        /* .rotacionEjeZ   = */ SOLO_HILO_PRINCIPAL(tablaApi_RotacionEjeZ),
        /* .escalaX        = */ SOLO_HILO_PRINCIPAL(tablaApi_EscalaX),
        /* .escalaY        = */ SOLO_HILO_PRINCIPAL(tablaApi_EscalaY),
        /* .escalaZ        = */ SOLO_HILO_PRINCIPAL(tablaApi_EscalaZ),
        /* .fijarVelocidadHorizontal = */ SOLO_HILO_PRINCIPAL(fijarVelocidadHorizontal),
        /* .saltar         = */ SOLO_HILO_PRINCIPAL(saltar),
        /* .etiqueta       = */ SOLO_HILO_PRINCIPAL(etiquetaObjeto),
        /* .tieneEtiqueta  = */ SOLO_HILO_PRINCIPAL(tieneEtiqueta),
        /* .objetoDeCollider = */ SOLO_HILO_PRINCIPAL(objetoDeCollider),
        /* .masa           = */ SOLO_HILO_PRINCIPAL(masaObjeto),
        /* .fijarMasa      = */ SOLO_HILO_PRINCIPAL(fijarMasaObjeto),
        /* .usaGravedad    = */ SOLO_HILO_PRINCIPAL(usaGravedadObjeto),
        /* .fijarUsoGravedad = */ SOLO_HILO_PRINCIPAL(fijarUsoGravedadObjeto),
        /* .escalaGravedad = */ SOLO_HILO_PRINCIPAL(escalaGravedadObjeto),
        /* .fijarEscalaGravedad = */ SOLO_HILO_PRINCIPAL(fijarEscalaGravedadObjeto),
        /* .friccion       = */ SOLO_HILO_PRINCIPAL(friccionObjeto),
        /* .fijarFriccion  = */ SOLO_HILO_PRINCIPAL(fijarFriccionObjeto),
        /* .posicionCongelada = */
        SOLO_HILO_PRINCIPAL(tablaApi_PosicionCongelada),
        /* .fijarFreezePosicion = */
        SOLO_HILO_PRINCIPAL(tablaApi_FijarFreezePosicion),
        /* .rotacionCongelada = */
        SOLO_HILO_PRINCIPAL(tablaApi_RotacionCongelada),
        /* .fijarFreezeRotacion = */
        SOLO_HILO_PRINCIPAL(tablaApi_FijarFreezeRotacion),
        /* --- v6 (runtime v14) --- */
        /* .emisorActivo = */ SOLO_HILO_PRINCIPAL(emisorActivoObjeto),
        /* .emisorEstablecerActivo = */ SOLO_HILO_PRINCIPAL(emisorEstablecerActivoObjeto),
        /* .emisorFijarTasa = */ SOLO_HILO_PRINCIPAL(emisorFijarTasaObjeto),
        /* .emisorEmitirRafaga = */ SOLO_HILO_PRINCIPAL(emisorEmitirRafagaObjeto),
        /* .animador2DFijarRango = */ SOLO_HILO_PRINCIPAL(animador2DFijarRangoObjeto),
        /* .animador2DReproducir = */ SOLO_HILO_PRINCIPAL(animador2DReproducirObjeto),
        /* .animador2DReiniciar = */ SOLO_HILO_PRINCIPAL(animador2DReiniciarObjeto),
        /* .spriteFijarTinte = */ SOLO_HILO_PRINCIPAL(spriteFijarTinteObjeto),
        /* .spriteFijarFlipX = */ SOLO_HILO_PRINCIPAL(spriteFijarFlipXObjeto),
        /* .estaActivo = */ SOLO_HILO_PRINCIPAL(estaActivoObjeto),
        /* .fijarActivo = */ SOLO_HILO_PRINCIPAL(fijarActivoObjeto),
        /* .materialFijarDifuso = */ SOLO_HILO_PRINCIPAL(materialFijarDifusoObjeto),
        /* .materialFijarEmision = */ SOLO_HILO_PRINCIPAL(materialFijarEmisionObjeto),
        /* --- v7 (runtime v15) --- */
        /* .animadorClip = */ SOLO_HILO_PRINCIPAL(animadorClipObjeto),
        /* .animadorReproducir = */ SOLO_HILO_PRINCIPAL(animadorReproducirObjeto),
        /* .animadorPausar = */ SOLO_HILO_PRINCIPAL(animadorPausarObjeto),
        /* .animadorReiniciar = */ SOLO_HILO_PRINCIPAL(animadorReiniciarObjeto),
        /* --- v8 (runtime v16) --- */
        /* .esqueletoReproducirClip = */ SOLO_HILO_PRINCIPAL(esqueletoReproducirClipObjeto),
        /* .esqueletoFijarVelocidad = */ SOLO_HILO_PRINCIPAL(esqueletoFijarVelocidadObjeto),
        /* .esqueletoPausar = */ SOLO_HILO_PRINCIPAL(esqueletoPausarObjeto),
        /* .esqueletoReanudar = */ SOLO_HILO_PRINCIPAL(esqueletoReanudarObjeto),
        /* --- v9 (runtime v17) --- */
        /* .camaraFijarFov = */ SOLO_HILO_PRINCIPAL(camaraFijarFovObjeto),
        /* .camaraObtenerFov = */ SOLO_HILO_PRINCIPAL(camaraObtenerFovObjeto),
        /* --- v10 (runtime v18) --- */
        /* .materialRegionFijarDifuso = */ SOLO_HILO_PRINCIPAL(materialRegionFijarDifusoObjeto),
        /* .materialRegionFijarEmision = */ SOLO_HILO_PRINCIPAL(materialRegionFijarEmisionObjeto),
        /* --- v11 (runtime v20) --- */
        /* .terrenoObtenerAltura = */ SOLO_HILO_PRINCIPAL(terrenoObtenerAlturaObjeto),
        /* .terrenoObtenerNormal = */ SOLO_HILO_PRINCIPAL(terrenoObtenerNormalObjeto),
        /* .terrenoEsHueco = */ SOLO_HILO_PRINCIPAL(terrenoEsHuecoObjeto),
        /* .terrenoObtenerCapaDominante = */ SOLO_HILO_PRINCIPAL(terrenoObtenerCapaDominanteObjeto),
        /* .spriteFijarTextura = */ SOLO_HILO_PRINCIPAL(spriteFijarTexturaObjeto),
        /* --- v12 (runtime v28) --- */
        /* .animSetBool = */ SOLO_HILO_PRINCIPAL(animSetBoolObjeto),
        /* .animSetInt = */ SOLO_HILO_PRINCIPAL(animSetIntObjeto),
        /* .animSetFloat = */ SOLO_HILO_PRINCIPAL(animSetFloatObjeto),
        /* .animTrigger = */ SOLO_HILO_PRINCIPAL(animTriggerObjeto),
        /* .animEstadoActual = */ SOLO_HILO_PRINCIPAL(animEstadoActualObjeto),
        /* --- v13 (runtime v36) --- */
        /* .fijarRotacionEuler = */ SOLO_HILO_PRINCIPAL(fijarRotacionEulerObjeto),
        /* .fijarRotacionCuaternion = */ SOLO_HILO_PRINCIPAL(fijarRotacionCuaternionObjeto),
        /* .camaraFijarNearPlane = */ SOLO_HILO_PRINCIPAL(camaraFijarNearPlaneObjeto),
        /* .camaraObtenerNearPlane = */ SOLO_HILO_PRINCIPAL(camaraObtenerNearPlaneObjeto),
        /* --- v14 (runtime v37) --- */
        /* .modeloFijarCapaDibujo = */ SOLO_HILO_PRINCIPAL(modeloFijarCapaDibujoObjeto),
        /* .modeloObtenerCapaDibujo = */ SOLO_HILO_PRINCIPAL(modeloObtenerCapaDibujoObjeto),
        /* .camaraFijarNearPrimerPlano = */ SOLO_HILO_PRINCIPAL(camaraFijarNearPrimerPlanoObjeto),
        /* .camaraObtenerNearPrimerPlano = */ SOLO_HILO_PRINCIPAL(camaraObtenerNearPrimerPlanoObjeto),
        /* .camaraFijarFovPrimerPlano = */ SOLO_HILO_PRINCIPAL(camaraFijarFovPrimerPlanoObjeto),
        /* .camaraObtenerFovPrimerPlano = */ SOLO_HILO_PRINCIPAL(camaraObtenerFovPrimerPlanoObjeto),
        /* --- v15 (runtime v38) --- */
        /* .fijarEtiqueta = */ SOLO_HILO_PRINCIPAL(fijarEtiquetaObjeto),
        /* .rigidBodyFijarActivo = */ SOLO_HILO_PRINCIPAL(rigidBodyFijarActivoObjeto),
        /* .rigidBodyEstaActivo = */ SOLO_HILO_PRINCIPAL(rigidBodyEstaActivoObjeto),
        /* --- v16 (runtime v39) --- */
        /* .posicionGlobalX = */ SOLO_HILO_PRINCIPAL(tablaApi_PosicionGlobalX),
        /* .posicionGlobalY = */ SOLO_HILO_PRINCIPAL(tablaApi_PosicionGlobalY),
        /* .posicionGlobalZ = */ SOLO_HILO_PRINCIPAL(tablaApi_PosicionGlobalZ),
        /* .adelanteGlobal = */ SOLO_HILO_PRINCIPAL(adelanteGlobalObjeto),
        /* .emisorFijarDireccion = */ SOLO_HILO_PRINCIPAL(emisorFijarDireccionObjeto),
        /* .socketFijarHueso = */ SOLO_HILO_PRINCIPAL(socketFijarHuesoObjeto),
        /* .esqueletoPosicionHueso = */ SOLO_HILO_PRINCIPAL(esqueletoPosicionHuesoObjeto),
        /* --- v17 (runtime v40) --- */
        /* .modeloBoundsLocal = */ SOLO_HILO_PRINCIPAL(modeloBoundsLocalObjeto),
        /* .rigidBodyAplicarImpulso = */ SOLO_HILO_PRINCIPAL(rigidBodyAplicarImpulsoObjeto),
        /* .rigidBodyAplicarImpulsoEnPunto = */ SOLO_HILO_PRINCIPAL(rigidBodyAplicarImpulsoEnPuntoObjeto),
        /* .rigidBodyAplicarTorque = */ SOLO_HILO_PRINCIPAL(rigidBodyAplicarTorqueObjeto),
        /* .rigidBodyFijarVelocidadLineal = */ SOLO_HILO_PRINCIPAL(rigidBodyFijarVelocidadLinealObjeto),
        /* .rigidBodyObtenerVelocidadLineal = */ SOLO_HILO_PRINCIPAL(rigidBodyObtenerVelocidadLinealObjeto),
        /* .rigidBodyFijarVelocidadAngular = */ SOLO_HILO_PRINCIPAL(rigidBodyFijarVelocidadAngularObjeto),
        /* .rigidBodyObtenerVelocidadAngular = */ SOLO_HILO_PRINCIPAL(rigidBodyObtenerVelocidadAngularObjeto),
        /* --- v18 (runtime v41) --- */
        /* .esqueletoTransformHueso = */ SOLO_HILO_PRINCIPAL(esqueletoTransformHuesoObjeto),
        /* .animadorFijarIgnorarRootMotion = */ SOLO_HILO_PRINCIPAL(animadorFijarIgnorarRootMotionObjeto),
        /* .animadorIgnoraRootMotion = */ SOLO_HILO_PRINCIPAL(animadorIgnoraRootMotionObjeto),
        /* .animadorFijarHuesosOcultos = */ SOLO_HILO_PRINCIPAL(animadorFijarHuesosOcultosObjeto),
        /* .animadorFijarOcultarHuesosEnSombras = */ SOLO_HILO_PRINCIPAL(animadorFijarOcultarHuesosEnSombrasObjeto),
        /* --- v19 (runtime v45) --- */
        /* .materialFijarOpacidad = */ SOLO_HILO_PRINCIPAL(materialFijarOpacidadObjeto),
        /* .materialFijarModoTransparencia = */ SOLO_HILO_PRINCIPAL(materialFijarModoTransparenciaObjeto),
        /* .materialFijarUvOffset = */ SOLO_HILO_PRINCIPAL(materialFijarUvOffsetObjeto),
        /* .materialFijarUvScale = */ SOLO_HILO_PRINCIPAL(materialFijarUvScaleObjeto),
        /* .materialFijarShader = */ SOLO_HILO_PRINCIPAL(materialFijarShaderObjeto),
        /* .materialRegionFijarOpacidad = */ SOLO_HILO_PRINCIPAL(materialRegionFijarOpacidadObjeto),
        /* .materialRegionFijarUvOffset = */ SOLO_HILO_PRINCIPAL(materialRegionFijarUvOffsetObjeto),
        /* .materialRegionFijarUvScale = */ SOLO_HILO_PRINCIPAL(materialRegionFijarUvScaleObjeto),
        /* .modeloCantidadVertices = */ SOLO_HILO_PRINCIPAL(modeloCantidadVerticesObjeto),
        /* .modeloLeerVertices = */ SOLO_HILO_PRINCIPAL(modeloLeerVerticesObjeto),
        /* .modeloActualizarVertices = */ SOLO_HILO_PRINCIPAL(modeloActualizarVerticesObjeto),
        /* .version        = */ 19,
    };
    return &tabla;
}

}  // namespace MotorScript
