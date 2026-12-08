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
std::vector<GameObject*> bajasPendientes_;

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

void fijarPosicion(void* objeto, float x, float y, float z) {
    if (Transform* t = transformDe(objeto)) t->setTranslatef(x, y, z);
    GameObject* owner = static_cast<GameObject*>(objeto);
    if (owner) {
        if (RigidBody* body = owner->getComponent<RigidBody>())
            body->syncGameObjectToPhysics(false);
    }
}

void fijarEscala(void* objeto, float x, float y, float z) {
    if (Transform* t = transformDe(objeto)) t->setScalef(x, y, z);
}

void fijarRotacionEjes(void* objeto, float angulo, float x, float y, float z) {
    if (Transform* t = transformDe(objeto))
        t->setRotatef(angulo * 57.29577951308232f, x, y, z);
    GameObject* owner = static_cast<GameObject*>(objeto);
    if (owner) {
        if (RigidBody* body = owner->getComponent<RigidBody>())
            body->syncGameObjectToPhysics(false);
    }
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
    if (texto) std::cout << "[script] " << texto << std::endl;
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
                                cantidad) > 0;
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

void fijarActivoObjeto(void* objeto, bool activo) {
    GameObject* owner = static_cast<GameObject*>(objeto);
    if (!owner) return;
    owner->setState(activo);
    if (RigidBody* body = owner->getComponent<RigidBody>())
        body->setDuenoActivo(owner->estaActivoEnJerarquia());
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

}  // namespace

const ApiScriptGameObject* tablaApi() {
    static const ApiScriptGameObject tabla = {
        /* --- v1 --- */
        /* .nombre        = */ nombreDelObjeto,
        /* .posicionX     = */ [](const void* o) { return posicionEje(o, 0); },
        /* .posicionY     = */ [](const void* o) { return posicionEje(o, 1); },
        /* .posicionZ     = */ [](const void* o) { return posicionEje(o, 2); },
        /* .fijarPosicion = */ fijarPosicion,
        /* .fijarEscala   = */ fijarEscala,
        /* .fijarRotacionEjes = */ fijarRotacionEjes,
        /* .imprimirConsola   = */ imprimirConsola,
        /* --- v2 --- */
        /* .rotacionAngulo = */ [](const void* o) { return rotacionEje(const_cast<void*>(o), 0); },
        /* .rotacionEjeX   = */ [](const void* o) { return rotacionEje(const_cast<void*>(o), 1); },
        /* .rotacionEjeY   = */ [](const void* o) { return rotacionEje(const_cast<void*>(o), 2); },
        /* .rotacionEjeZ   = */ [](const void* o) { return rotacionEje(const_cast<void*>(o), 3); },
        /* .escalaX        = */ [](const void* o) { return escalaEje(const_cast<void*>(o), 0); },
        /* .escalaY        = */ [](const void* o) { return escalaEje(const_cast<void*>(o), 1); },
        /* .escalaZ        = */ [](const void* o) { return escalaEje(const_cast<void*>(o), 2); },
        /* .fijarVelocidadHorizontal = */ fijarVelocidadHorizontal,
        /* .saltar         = */ saltar,
        /* .etiqueta       = */ etiquetaObjeto,
        /* .tieneEtiqueta  = */ tieneEtiqueta,
        /* .objetoDeCollider = */ objetoDeCollider,
        /* .masa           = */ masaObjeto,
        /* .fijarMasa      = */ fijarMasaObjeto,
        /* .usaGravedad    = */ usaGravedadObjeto,
        /* .fijarUsoGravedad = */ fijarUsoGravedadObjeto,
        /* .escalaGravedad = */ escalaGravedadObjeto,
        /* .fijarEscalaGravedad = */ fijarEscalaGravedadObjeto,
        /* .friccion       = */ friccionObjeto,
        /* .fijarFriccion  = */ fijarFriccionObjeto,
        /* .posicionCongelada = */
        [](const void* o, int eje) { return freezeEje(o, eje, false); },
        /* .fijarFreezePosicion = */
        [](void* o, bool x, bool y, bool z) {
            return fijarFreeze(o, x, y, z, false);
        },
        /* .rotacionCongelada = */
        [](const void* o, int eje) { return freezeEje(o, eje, true); },
        /* .fijarFreezeRotacion = */
        [](void* o, bool x, bool y, bool z) {
            return fijarFreeze(o, x, y, z, true);
        },
        /* --- v6 (runtime v14) --- */
        /* .emisorActivo = */ emisorActivoObjeto,
        /* .emisorEstablecerActivo = */ emisorEstablecerActivoObjeto,
        /* .emisorFijarTasa = */ emisorFijarTasaObjeto,
        /* .emisorEmitirRafaga = */ emisorEmitirRafagaObjeto,
        /* .animador2DFijarRango = */ animador2DFijarRangoObjeto,
        /* .animador2DReproducir = */ animador2DReproducirObjeto,
        /* .animador2DReiniciar = */ animador2DReiniciarObjeto,
        /* .spriteFijarTinte = */ spriteFijarTinteObjeto,
        /* .spriteFijarFlipX = */ spriteFijarFlipXObjeto,
        /* .estaActivo = */ estaActivoObjeto,
        /* .fijarActivo = */ fijarActivoObjeto,
        /* .materialFijarDifuso = */ materialFijarDifusoObjeto,
        /* .materialFijarEmision = */ materialFijarEmisionObjeto,
        /* --- v7 (runtime v15) --- */
        /* .animadorClip = */ animadorClipObjeto,
        /* .animadorReproducir = */ animadorReproducirObjeto,
        /* .animadorPausar = */ animadorPausarObjeto,
        /* .animadorReiniciar = */ animadorReiniciarObjeto,
        /* --- v8 (runtime v16) --- */
        /* .esqueletoReproducirClip = */ esqueletoReproducirClipObjeto,
        /* .esqueletoFijarVelocidad = */ esqueletoFijarVelocidadObjeto,
        /* .esqueletoPausar = */ esqueletoPausarObjeto,
        /* .esqueletoReanudar = */ esqueletoReanudarObjeto,
        /* --- v9 (runtime v17) --- */
        /* .camaraFijarFov = */ camaraFijarFovObjeto,
        /* .camaraObtenerFov = */ camaraObtenerFovObjeto,
        /* --- v10 (runtime v18) --- */
        /* .materialRegionFijarDifuso = */ materialRegionFijarDifusoObjeto,
        /* .materialRegionFijarEmision = */ materialRegionFijarEmisionObjeto,
        /* --- v11 (runtime v20) --- */
        /* .terrenoObtenerAltura = */ terrenoObtenerAlturaObjeto,
        /* .terrenoObtenerNormal = */ terrenoObtenerNormalObjeto,
        /* .terrenoEsHueco = */ terrenoEsHuecoObjeto,
        /* .terrenoObtenerCapaDominante = */ terrenoObtenerCapaDominanteObjeto,
        /* .spriteFijarTextura = */ spriteFijarTexturaObjeto,
        /* .version        = */ 11,
    };
    return &tabla;
}

}  // namespace MotorScript
