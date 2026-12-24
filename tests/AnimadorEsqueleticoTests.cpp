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
// Pruebas headless de animacion esqueletica:
// EvaluadorEsqueleto (jerarquia padre-hijo + blending entre clips),
// AnimadorEsqueletico (crossfade, serializacion FAS1), CatalogoComponentes,
// MotorInspeccion, shaders con skinning y API de scripts v16.

#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include <glm/gtc/matrix_transform.hpp>

#include "Animacion/Esqueleto.h"
#include "Animacion/EvaluadorEsqueleto.h"
#include "Assets/Mallas/AssetManager.h"
#include "Assets/Mallas/Mesh.h"
#include "Behaviour/ScriptGameObject.h"
#include "Events/EventBus.h"
#include "Inspeccion/InspeccionEscena.h"
#include "Objetos/Componentes/Efectos/AnimadorEsqueletico.h"
#include "Objetos/Componentes/Nucleo/CatalogoComponentes.h"
#include "Objetos/GameObject.h"
#include "Rendering/Shaders/ShaderMalla.h"
#include "Rendering/Shaders/ShaderSombras.h"
#include "Scenes/Editor/EditorController.h"
#include "Scenes/Registro/SceneRegistry.h"
#include "TempPruebas.h"

namespace fs = std::filesystem;

namespace {

int total = 0;
int fallos = 0;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        ++total;                                                               \
        if (!(cond)) {                                                         \
            ++fallos;                                                          \
            std::cerr << "  [FALLO] " << msg << std::endl;                     \
        }                                                                      \
    } while (0)

bool casi(float a, float b, float eps = 1e-3f) {
    return std::fabs(a - b) <= eps;
}

DatosEsqueleto crearEsqueletoDosHuesos() {
    DatosEsqueleto esq;
    esq.inversaRaizGlobal = glm::mat4(1.0f);

    // Hueso 0 ("Raiz") en origen; Hueso 1 ("Brazo") desplazado +2 en Y.
    Hueso h0{"Raiz", glm::mat4(1.0f)};
    Hueso h1{"Brazo", glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -2.0f, 0.0f))};
    esq.huesos = {h0, h1};
    esq.mapaHuesos["Raiz"] = 0;
    esq.mapaHuesos["Brazo"] = 1;

    NodoEsqueleto n0;
    n0.nombre = "Raiz";
    n0.transformLocal = glm::mat4(1.0f);
    n0.indiceHueso = 0;
    n0.indicePadre = -1;

    NodoEsqueleto n1;
    n1.nombre = "Brazo";
    n1.transformLocal = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 2.0f, 0.0f));
    n1.indiceHueso = 1;
    n1.indicePadre = 0;

    esq.nodos = {n0, n1};

    // Clip 0 ("Idle"): Raiz quieta en X=0..0
    ClipEsqueletico idle;
    idle.nombre = "Idle";
    idle.duracionTicks = 25.0f;
    idle.ticksPorSegundo = 25.0f;
    CanalHueso cIdle;
    cIdle.nombreNodo = "Raiz";
    cIdle.posiciones = {{0.0f, glm::vec3(0.0f, 0.0f, 0.0f)},
                        {25.0f, glm::vec3(0.0f, 0.0f, 0.0f)}};
    cIdle.rotaciones = {{0.0f, glm::quat(1.0f, 0.0f, 0.0f, 0.0f)}};
    cIdle.escalas = {{0.0f, glm::vec3(1.0f)}};
    idle.canales.push_back(cIdle);

    // Clip 1 ("Correr"): Raiz avanza X=0 -> X=4 en 1 segundo
    ClipEsqueletico correr;
    correr.nombre = "Correr";
    correr.duracionTicks = 25.0f;
    correr.ticksPorSegundo = 25.0f;
    CanalHueso cCorrer;
    cCorrer.nombreNodo = "Raiz";
    cCorrer.posiciones = {{0.0f, glm::vec3(0.0f, 0.0f, 0.0f)},
                          {25.0f, glm::vec3(4.0f, 0.0f, 0.0f)}};
    cCorrer.rotaciones = {{0.0f, glm::quat(1.0f, 0.0f, 0.0f, 0.0f)}};
    cCorrer.escalas = {{0.0f, glm::vec3(1.0f)}};
    correr.canales.push_back(cCorrer);

    // Clip 2 ("Desplazado"): Raiz fija en X=4 (ideal para probar blend 0.5 con Idle)
    ClipEsqueletico desplazado;
    desplazado.nombre = "Desplazado";
    desplazado.duracionTicks = 25.0f;
    desplazado.ticksPorSegundo = 25.0f;
    CanalHueso cDesp;
    cDesp.nombreNodo = "Raiz";
    cDesp.posiciones = {{0.0f, glm::vec3(4.0f, 0.0f, 0.0f)}};
    cDesp.rotaciones = {{0.0f, glm::quat(1.0f, 0.0f, 0.0f, 0.0f)}};
    cDesp.escalas = {{0.0f, glm::vec3(1.0f)}};
    desplazado.canales.push_back(cDesp);

    esq.clips = {idle, correr, desplazado};
    return esq;
}

void probarEvaluadorYBlend() {
    const DatosEsqueleto esq = crearEsqueletoDosHuesos();
    std::vector<glm::mat4> matrices;

    // 1. Pose de reposo: ambas matrices son identidad
    EvaluadorEsqueleto::evaluarPose(esq, -1, 0.0f, true, matrices);
    CHECK(matrices.size() == 2, "evaluarPose genera una matriz por hueso");
    const glm::vec4 vBind(0.0f, 2.0f, 0.0f, 1.0f);
    const glm::vec4 vReposo = matrices[1] * vBind;
    CHECK(casi(vReposo.x, 0.0f) && casi(vReposo.y, 2.0f) && casi(vReposo.z, 0.0f),
          "en pose de reposo el vertice del hueso hijo conserva su posicion");

    // 2. Clip "Correr" a t=0.5s: Raiz en X=2 -> el hijo hereda X=2
    EvaluadorEsqueleto::evaluarPose(esq, 1, 0.5f, true, matrices);
    const glm::vec4 vAnim = matrices[1] * vBind;
    CHECK(casi(vAnim.x, 2.0f) && casi(vAnim.y, 2.0f) && casi(vAnim.z, 0.0f),
          "el hueso hijo hereda la traslacion del padre en la jerarquia");

    // 3. Blend 0.5 entre Idle (X=0) y Desplazado (X=4) -> X=2
    EvaluadorEsqueleto::evaluarPoseConBlend(esq, 0, 0.0f, true, 2, 0.0f, true,
                                            0.5f, matrices);
    const glm::vec4 vBlend = matrices[0] * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    CHECK(casi(vBlend.x, 2.0f),
          "evaluarPoseConBlend al 50% interpola entre los dos clips");
}

void probarComponenteCrossfadeYSerializacion() {
    const DatosEsqueleto esq = crearEsqueletoDosHuesos();
    AnimadorEsqueletico anim;
    anim.setClipActivo("Idle");
    anim.evaluar(esq, 0.0f);
    CHECK(anim.tienePoseValida() && anim.matricesHuesos().size() == 2,
          "AnimadorEsqueletico genera matrices de huesos validas");

    // Crossfade de 1.0s hacia "Desplazado" (X=4): a 0.5s debe estar en X=2
    anim.reproducirClip("Desplazado", 1.0f, true);
    anim.evaluar(esq, 0.5f);
    const glm::vec4 posMedio =
        anim.matricesHuesos()[0] * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    CHECK(casi(posMedio.x, 2.0f),
          "crossfade a mitad de duracion produce pose intermedia");

    // Al completar el blend (otro 0.5s) llega a X=4
    anim.evaluar(esq, 0.5f);
    const glm::vec4 posFinal =
        anim.matricesHuesos()[0] * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    CHECK(casi(posFinal.x, 4.0f),
          "al terminar el crossfade manda el clip destino");

    // Serializacion binaria FAS1
    TempPruebas::CarpetaPrueba dir("funshi_anim_esqueletico");
    const fs::path bin = dir.ruta() / "esqueleto.bin";
    anim.setVelocidad(1.75f);
    anim.setDuracionBlend(0.35f);
    anim.setBucle(false);
    anim.setReproduciendo(false);
    {
        std::ofstream out(bin, std::ios::binary);
        anim.saveComponent(&out);
    }
    AnimadorEsqueletico cargado;
    {
        std::ifstream in(bin, std::ios::binary);
        cargado.loadComponent(&in);
    }
    CHECK(cargado.clipActivo() == "Desplazado" &&
              casi(cargado.velocidad(), 1.75f) &&
              casi(cargado.duracionBlend(), 0.35f) && !cargado.bucle() &&
              !cargado.reproduciendo(),
          "la serializacion binaria FAS1 persiste clip, velocidad, blend y flags");
}

void probarCatalogoInspeccionScriptsYShaders() {
    const auto* desc = CatalogoComponentes::instancia().buscar("AnimadorEsqueletico");
    CHECK(desc != nullptr && desc->dimensiones == DimensionesComponente::TresD,
          "AnimadorEsqueletico esta registrado en CatalogoComponentes (TresD)");

    SceneRegistry scene;
    AssetManager assets;
    EventBus events;
    EditorController editor(&scene, nullptr, &events, &assets);
    MotorInspeccion::InspeccionEscena insp(&scene, &editor);

    int id = 0;
    std::string error;
    CHECK(insp.crearObjeto("Personaje", 0, id, error), "se crea personaje");
    CHECK(insp.crearComponente(id, "AnimadorEsqueletico", error),
          "MotorInspeccion crea AnimadorEsqueletico");
    CHECK(insp.asignarVariable(id, "AnimadorEsqueletico", "clip", "Correr", error) &&
              insp.asignarVariable(id, "AnimadorEsqueletico", "speed", "1.25", error) &&
              insp.asignarVariable(id, "AnimadorEsqueletico", "blendDuration", "0.3", error) &&
              insp.asignarVariable(id, "AnimadorEsqueletico", "loop", "false", error) &&
              insp.asignarVariable(id, "AnimadorEsqueletico", "playing", "false", error),
          "MotorInspeccion expone clip, speed, blendDuration, loop y playing");

    GameObject* obj = scene.getObjectByID(id);
    AnimadorEsqueletico* anim =
        obj ? obj->getComponent<AnimadorEsqueletico>() : nullptr;
    CHECK(anim && anim->clipActivo() == "Correr" && casi(anim->velocidad(), 1.25f) &&
              casi(anim->duracionBlend(), 0.3f) && !anim->bucle() &&
              !anim->reproduciendo(),
          "los valores de MotorInspeccion se aplican al AnimadorEsqueletico");

    const auto* api = MotorScript::tablaApi();
    CHECK(api->version >= 8 && MotorScript::versionRuntimeScript >= 16,
          "API de scripts expone version >= 8 (runtime >= 16)");
    CHECK(api->esqueletoReproducirClip(obj, "Idle", 0.25f, true) &&
              anim->clipActivo() == "Idle" && anim->bucle() && anim->reproduciendo(),
          "esqueletoReproducirClip cambia el clip y activa reproduccion");
    CHECK(api->esqueletoFijarVelocidad(obj, 2.0f) && casi(anim->velocidad(), 2.0f),
          "esqueletoFijarVelocidad actualiza la velocidad");
    CHECK(api->esqueletoPausar(obj) && !anim->reproduciendo(),
          "esqueletoPausar detiene la reproduccion");
    CHECK(api->esqueletoReanudar(obj) && anim->reproduciendo(),
          "esqueletoReanudar retoma la reproduccion");

    CHECK(std::strstr(kDefaultVertexShader, "uUseSkinning") != nullptr &&
              std::strstr(kDefaultVertexShader, "uBones[MAX_BONES]") != nullptr,
          "el vertex shader de mallas incluye skinning GPU");
    CHECK(std::strstr(kDepthVertexShader, "uUseSkinning") != nullptr &&
              std::strstr(kDepthCuboVertexShader, "uUseSkinning") != nullptr,
          "los vertex shaders de sombras incluyen skinning GPU");
}

}  // namespace

// Animacion fuera de camara: cuanto tiempo evalua el animador segun el modo.
void probarRitmoFueraDeCamara() {
    using Modo = ConfigRendimiento::AnimacionFueraDeCamara;
    {
        RitmoFueraDeCamara r;
        CHECK(r.paso(false, 0.25f, Modo::Normal) == 0.25f, "Ritmo: en modo normal siempre evalua");
        CHECK(r.paso(true, 0.25f, Modo::Pausar) == 0.25f, "Ritmo: visible siempre evalua");
    }
    {
        RitmoFueraDeCamara r;
        bool evaluo = false;
        for (int i = 0; i < 3; ++i) evaluo |= r.paso(false, 0.25f, Modo::Reducir) >= 0.0f;
        CHECK(!evaluo, "Ritmo: reducido fuera de camara no evalua en los primeros 3 cuadros");
        CHECK(r.paso(false, 0.25f, Modo::Reducir) == 1.0f,
              "Ritmo: al cuarto cuadro evalua con el tiempo acumulado");
    }
    {
        RitmoFueraDeCamara r;
        bool evaluo = false;
        for (int i = 0; i < 10; ++i) evaluo |= r.paso(false, 0.25f, Modo::Pausar) >= 0.0f;
        CHECK(!evaluo, "Ritmo: en pausa fuera de camara no evalua");
        CHECK(r.paso(true, 0.25f, Modo::Pausar) == 2.75f,
              "Ritmo: al volver a verse se pone al dia con todo lo pendiente");
        CHECK(r.paso(true, 0.25f, Modo::Pausar) == 0.25f, "Ritmo: despues sigue normal");
    }
}

int main() {
    probarRitmoFueraDeCamara();
    probarEvaluadorYBlend();
    probarComponenteCrossfadeYSerializacion();
    probarCatalogoInspeccionScriptsYShaders();

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
