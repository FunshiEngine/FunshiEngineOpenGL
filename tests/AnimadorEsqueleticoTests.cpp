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

#include <algorithm>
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

void probarRootMotionMascaraHuesosYApiV18() {
    // Esqueleto de 3 huesos: cadera (raiz con root-motion) -> pecho -> cabeza
    DatosEsqueleto esq;
    esq.huesos.push_back({"cadera", glm::mat4(1.0f)});
    esq.huesos.push_back({"pecho", glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -1.0f, 0.0f))});
    esq.huesos.push_back({"cabeza", glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -1.6f, 0.0f))});
    esq.mapaHuesos = {{"cadera", 0}, {"pecho", 1}, {"cabeza", 2}};

    NodoEsqueleto nRoot;
    nRoot.nombre = "RootNode";
    nRoot.indiceHueso = -1;
    nRoot.indicePadre = -1;
    esq.nodos.push_back(nRoot);

    NodoEsqueleto nCad;
    nCad.nombre = "cadera";
    nCad.transformLocal = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.9f, 0.0f));
    nCad.indiceHueso = 0;
    nCad.indicePadre = 0;
    esq.nodos.push_back(nCad);

    NodoEsqueleto nPecho;
    nPecho.nombre = "pecho";
    nPecho.transformLocal = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.4f, 0.0f));
    nPecho.indiceHueso = 1;
    nPecho.indicePadre = 1;
    esq.nodos.push_back(nPecho);

    NodoEsqueleto nCab;
    nCab.nombre = "cabeza";
    nCab.transformLocal = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.3f, 0.0f));
    nCab.indiceHueso = 2;
    nCab.indicePadre = 2;
    esq.nodos.push_back(nCab);

    ClipEsqueletico clip;
    clip.nombre = "saltar_valla";
    clip.duracionTicks = 10.0f;
    clip.ticksPorSegundo = 10.0f;
    CanalHueso chCad;
    chCad.nombreNodo = "cadera";
    chCad.posiciones = {{0.0f, {0.0f, 0.9f, 0.0f}}, {10.0f, {0.0f, 1.5f, 2.4f}}};
    chCad.rotaciones = {{0.0f, glm::quat(1, 0, 0, 0)}, {10.0f, glm::quat(1, 0, 0, 0)}};
    chCad.escalas = {{0.0f, {1, 1, 1}}, {10.0f, {1, 1, 1}}};
    clip.canales.push_back(chCad);
    CanalHueso chPecho;
    chPecho.nombreNodo = "pecho";
    chPecho.posiciones = {{0.0f, {0.0f, 0.4f, 0.0f}}, {10.0f, {0.0f, 0.5f, 0.2f}}};
    chPecho.rotaciones = {{0.0f, glm::quat(1, 0, 0, 0)}, {10.0f, glm::quat(1, 0, 0, 0)}};
    chPecho.escalas = {{0.0f, {1, 1, 1}}, {10.0f, {1, 1, 1}}};
    clip.canales.push_back(chPecho);
    esq.clips.push_back(clip);

    // 1) Sin ignorarRootMotion, cadera se desplaza a Z=2.4
    std::vector<glm::mat4> matsCon, globCon;
    EvaluadorEsqueleto::evaluarPose(esq, 0, 1.0f, false, matsCon, &globCon, false);
    CHECK(casi(globCon[0][3].z, 2.4f) && casi(globCon[0][3].y, 1.5f),
          "sin ignorarRootMotion cadera se desplaza a (0,1.5,2.4)");

    // 2) Con ignorarRootMotion, cadera se queda en su bind pose (0,0.9,0), pecho sigue animando (+0.2 Z)
    std::vector<glm::mat4> matsSin, globSin;
    EvaluadorEsqueleto::evaluarPose(esq, 0, 1.0f, false, matsSin, &globSin, true);
    CHECK(casi(globSin[0][3].z, 0.0f) && casi(globSin[0][3].y, 0.9f),
          "con ignorarRootMotion cadera mantiene traslacion base");
    CHECK(casi(globSin[1][3].z, 0.2f) && casi(globSin[1][3].y, 1.4f),
          "con ignorarRootMotion los huesos hijos siguen animandose");

    // 3) Mascara de huesos ocultos + sombras completas + FAS3 round-trip
    AnimadorEsqueletico anim;
    anim.setClipActivo("saltar_valla");
    anim.setBucle(false);
    anim.setIgnorarRootMotion(true);
    anim.setHuesosOcultos("pecho");  // debe ocultar pecho y su hijo cabeza
    anim.setOcultarHuesosEnSombras(false);
    anim.evaluar(esq, 1.0f);

    CHECK(anim.matricesHuesos().size() == 3 && anim.matricesHuesosSombras().size() == 3,
          "matricesHuesos y matricesHuesosSombras tienen 3 huesos");
    // Pecho y cabeza colapsados a escala 0 anclados en su pivote (col0..2 = 0, col3 = pivote)
    const glm::mat4& mCabCam = anim.matricesHuesos()[2];
    const glm::mat4& mCabSomb = anim.matricesHuesosSombras()[2];
    CHECK(casi(glm::length(glm::vec3(mCabCam[0])), 0.0f) &&
              casi(glm::length(glm::vec3(mCabCam[1])), 0.0f) &&
              casi(mCabCam[3].y, 1.7f),
          "hueso oculto (y descendiente) colapsa a escala 0 en su pivote");
    CHECK(casi(glm::length(glm::vec3(mCabSomb[0])), 1.0f),
          "matricesHuesosSombras preserva el hueso completo si ocultarHuesosEnSombras=false");

    anim.setOcultarHuesosEnSombras(true);
    CHECK(casi(glm::length(glm::vec3(anim.matricesHuesosSombras()[2][0])), 0.0f),
          "matricesHuesosSombras oculta el hueso si ocultarHuesosEnSombras=true");

    // Serializacion FAS3 round-trip
    TempPruebas::CarpetaPrueba dirFas3("funshi_anim_fas3");
    const fs::path tmpFile = dirFas3.ruta() / "anim_fas3_test.bin";
    {
        std::ofstream out(tmpFile, std::ios::binary);
        anim.saveComponent(&out);
    }
    AnimadorEsqueletico leido;
    {
        std::ifstream in(tmpFile, std::ios::binary);
        leido.loadComponent(&in);
    }
    CHECK(leido.ignorarRootMotion() && leido.ocultarHuesosEnSombras() &&
              leido.huesosOcultosTexto() == "pecho",
          "serializacion FAS3 conserva ignoreRootMotion, hiddenBones y hideBonesInShadows");

    // 4) API de scripts v18 + MotorInspeccion
    SceneRegistry scene;
    EventBus bus;
    EditorController editor(&scene, nullptr, &bus, nullptr);
    MotorInspeccion::InspeccionEscena insp(&scene, &editor);
    int id = 0;
    std::string err;
    CHECK(insp.crearObjeto("JugadorFPS", 0, id, err) &&
              insp.crearComponente(id, "AnimadorEsqueletico", err),
          "crea objeto con AnimadorEsqueletico para prueba v18");
    CHECK(insp.asignarVariable(id, "AnimadorEsqueletico", "ignoreRootMotion", "true", err) &&
              insp.asignarVariable(id, "AnimadorEsqueletico", "hiddenBones", "cabeza, cuello", err) &&
              insp.asignarVariable(id, "AnimadorEsqueletico", "hideBonesInShadows", "true", err),
          "MotorInspeccion asigna ignoreRootMotion, hiddenBones y hideBonesInShadows");

    GameObject* go = scene.getObjectByID(id);
    AnimadorEsqueletico* aObj = go ? go->getComponent<AnimadorEsqueletico>() : nullptr;
    CHECK(aObj && aObj->ignorarRootMotion() && aObj->huesosOcultosTexto() == "cabeza,cuello" &&
              aObj->ocultarHuesosEnSombras(),
          "propiedades v3 aplicadas desde MotorInspeccion");

    const auto* api = MotorScript::tablaApi();
    CHECK(api->version >= 18 && MotorScript::versionRuntimeScript >= 41,
          "ApiScriptGameObject expone version >= 18 (runtime >= 41)");
    CHECK(api->animadorIgnoraRootMotion(go) &&
              api->animadorFijarIgnorarRootMotion(go, false) &&
              !api->animadorIgnoraRootMotion(go),
          "API v18 controla ignorarRootMotion");
    CHECK(api->animadorFijarHuesosOcultos(go, "cabeza") &&
              aObj->huesosOcultosTexto() == "cabeza" &&
              api->animadorFijarOcultarHuesosEnSombras(go, false) &&
              !aObj->ocultarHuesosEnSombras(),
          "API v18 controla huesosOcultos y ocultarHuesosEnSombras");

    aObj->setClipActivo("saltar_valla");
    aObj->setBucle(false);
    aObj->setIgnorarRootMotion(true);
    aObj->evaluar(esq, 1.0f);
    float pos[3] = {}, quat[4] = {};
    CHECK(api->esqueletoTransformHueso(go, "pecho", pos, quat) &&
              casi(pos[1], 1.4f) && casi(pos[2], 0.2f) && casi(quat[3], 1.0f),
          "API v18 esqueletoTransformHueso devuelve posicion y cuaternion mundial");
}


unsigned semillaEsqueleto = 99u;
float azarEsq() {
    semillaEsqueleto = semillaEsqueleto * 1664525u + 1013904223u;
    return static_cast<float>(semillaEsqueleto >> 8) / 16777216.0f;
}

std::string nombreHuesoGrande(int i) {
    return "mixamorig:HuesoDePrueba_" + std::to_string(i);
}

// Esqueleto de `numHuesos` huesos con nombres largos, jerarquia al azar y tres
// clips con claves de distinta cantidad, tiempos repetidos, un canal con
// claves desordenadas, un canal repetido y nodos sin canal.
DatosEsqueleto crearEsqueletoGrande(int numHuesos, unsigned semilla) {
    semillaEsqueleto = semilla;
    DatosEsqueleto esq;
    esq.inversaRaizGlobal = glm::translate(glm::mat4(1.0f), glm::vec3(0.1f, 0.0f, 0.0f));
    NodoEsqueleto raiz;
    raiz.nombre = "RootNode";
    esq.nodos.push_back(raiz);
    for (int i = 0; i < numHuesos; ++i) {
        const std::string nombre = nombreHuesoGrande(i);
        esq.huesos.push_back(
            {nombre, glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -0.1f * i, 0.0f))});
        esq.mapaHuesos[nombre] = i;
        NodoEsqueleto n;
        n.nombre = nombre;
        n.indiceHueso = i;
        n.indicePadre = i == 0 ? 0 : 1 + static_cast<int>(azarEsq() * static_cast<float>(i));
        n.transformLocal = glm::translate(glm::mat4(1.0f), glm::vec3(azarEsq(), 0.2f, 0.0f)) *
                           glm::mat4_cast(glm::normalize(glm::quat(1.0f, azarEsq(), 0.0f, azarEsq())));
        esq.nodos.push_back(n);
    }
    const char* nombresClip[] = {"Idle", "Correr", "Saltar"};
    for (int c = 0; c < 3; ++c) {
        ClipEsqueletico clip;
        clip.nombre = nombresClip[c];
        clip.duracionTicks = 30.0f;
        clip.ticksPorSegundo = c == 2 ? 24.0f : 30.0f;
        for (int i = 0; i < numHuesos; ++i) {
            if (azarEsq() < 0.1f) continue;  // nodo sin canal en este clip
            CanalHueso ch;
            ch.nombreNodo = nombreHuesoGrande(i);
            const int claves = 1 + static_cast<int>(azarEsq() * 40.0f);
            float t = 0.0f;
            for (int k = 0; k < claves; ++k) {
                if (azarEsq() > 0.2f) t += 30.0f / static_cast<float>(claves);
                const glm::vec3 v(azarEsq(), azarEsq(), azarEsq());
                ch.posiciones.push_back({t, v});
                if (k % 3 != 2)
                    ch.rotaciones.push_back(
                        {t, glm::normalize(glm::quat(1.0f, v.x, v.y, v.z))});
                if (k % 4 == 0) ch.escalas.push_back({t, glm::vec3(1.0f) + v * 0.1f});
            }
            if (i == 5 && ch.posiciones.size() > 3) {
                std::swap(ch.posiciones[1].tiempo, ch.posiciones[ch.posiciones.size() - 2].tiempo);
                std::swap(ch.rotaciones.front().tiempo, ch.rotaciones.back().tiempo);
            }
            clip.canales.push_back(ch);
        }
        if (!clip.canales.empty()) {
            CanalHueso repetido = clip.canales.front();
            for (ClaveVec3& k : repetido.posiciones) k.valor *= 2.0f;
            clip.canales.push_back(repetido);
        }
        esq.clips.push_back(clip);
    }
    return esq;
}

bool mismasMatrices(const std::vector<glm::mat4>& a, const std::vector<glm::mat4>& b) {
    return a.size() == b.size() &&
           (a.empty() || std::memcmp(a.data(), b.data(), a.size() * sizeof(glm::mat4)) == 0);
}

// Pose que debe dejar el animador sin blend activo: la del evaluador sobre el
// clip y el tiempo actuales, con los huesos ocultos (y sus descendientes)
// colapsados en su pivote.
void poseEsperada(const DatosEsqueleto& esq, const AnimadorEsqueletico& anim,
                  std::vector<glm::mat4>& camara, std::vector<glm::mat4>& completas,
                  std::vector<glm::mat4>& globales) {
    int idx = -1;
    if (!esq.clips.empty()) {
        idx = anim.clipActivo().empty() ? 0 : esq.buscarClip(anim.clipActivo());
        if (idx < 0) idx = 0;
    }
    EvaluadorEsqueleto::evaluarPose(esq, idx, anim.tiempoActual(), anim.bucle(), completas,
                                    &globales, anim.ignorarRootMotion());
    camara = completas;
    if (anim.huesosOcultos().empty()) return;
    std::vector<bool> oculto(esq.nodos.size(), false);
    for (std::size_t i = 0; i < esq.nodos.size(); ++i) {
        const NodoEsqueleto& n = esq.nodos[i];
        const bool padre = n.indicePadre >= 0 && static_cast<std::size_t>(n.indicePadre) < i &&
                           oculto[static_cast<std::size_t>(n.indicePadre)];
        oculto[i] = padre || std::find(anim.huesosOcultos().begin(), anim.huesosOcultos().end(),
                                       n.nombre) != anim.huesosOcultos().end();
        if (oculto[i] && n.indiceHueso >= 0 &&
            static_cast<std::size_t>(n.indiceHueso) < camara.size()) {
            glm::mat4 c(0.0f);
            c[3] = glm::vec4(glm::vec3(globales[static_cast<std::size_t>(n.indiceHueso)][3]), 1.0f);
            camara[static_cast<std::size_t>(n.indiceHueso)] = c;
        }
    }
}

// Compara la pose del animador con la esperada: matrices de camara, de
// sombras y la matriz de un hueso pedida por nombre.
bool poseCoincide(const DatosEsqueleto& esq, const AnimadorEsqueletico& anim) {
    std::vector<glm::mat4> camara, completas, globales;
    poseEsperada(esq, anim, camara, completas, globales);
    const std::vector<glm::mat4>& sombras =
        anim.ocultarHuesosEnSombras() ? camara : completas;
    if (!mismasMatrices(anim.matricesHuesos(), camara) ||
        !mismasMatrices(anim.matricesHuesosSombras(), sombras))
        return false;
    for (const auto& kv : esq.mapaHuesos) {
        glm::mat4 m(0.0f);
        if (!anim.obtenerMatrizHueso(kv.first, m) ||
            std::memcmp(&m, &globales[static_cast<std::size_t>(kv.second)], sizeof(m)) != 0)
            return false;
    }
    return true;
}

// Animador de 65 huesos a lo largo de varios cuadros: clips en bucle y sin
// bucle, root motion, huesos ocultos que cambian, crossfade y cambio de
// esqueleto. Cada cuadro sin blend coincide al bit con el evaluador.
void probarAnimadorGrandeContraEvaluador() {
    const DatosEsqueleto esqA = crearEsqueletoGrande(65, 11u);
    const DatosEsqueleto esqB = crearEsqueletoGrande(40, 23u);
    AnimadorEsqueletico anim;
    int cuadros = 0;
    int discrepancias = 0;
    auto correr = [&](const DatosEsqueleto& esq, int n, float dt) {
        for (int i = 0; i < n; ++i) {
            anim.evaluar(esq, dt);
            ++cuadros;
            if (!poseCoincide(esq, anim)) ++discrepancias;
        }
    };
    anim.setClipActivo("Correr");
    correr(esqA, 40, 1.0f / 30.0f);
    anim.setIgnorarRootMotion(true);
    correr(esqA, 10, 1.0f / 60.0f);
    anim.setHuesosOcultos(nombreHuesoGrande(7) + "," + nombreHuesoGrande(30));
    correr(esqA, 10, 1.0f / 60.0f);
    anim.setOcultarHuesosEnSombras(true);
    correr(esqA, 5, 1.0f / 60.0f);
    anim.setHuesosOcultos(nombreHuesoGrande(2));
    correr(esqA, 5, 1.0f / 60.0f);
    anim.setClipActivo("NoExiste");
    correr(esqA, 3, 0.1f);
    anim.setClipActivo("");
    correr(esqA, 3, 0.1f);
    anim.reproducirClip("Saltar", 0.25f, false);
    for (int i = 0; i < 10; ++i) anim.evaluar(esqA, 1.0f / 30.0f);
    correr(esqA, 60, 1.0f / 30.0f);
    CHECK(!anim.reproduciendo(), "el clip sin bucle termina");
    anim.reproducirClip("Idle", 0.0f, true);
    correr(esqB, 8, 1.0f / 30.0f);
    anim.setHuesosOcultos(std::vector<std::string>{});
    correr(esqB, 4, 1.0f / 30.0f);
    correr(esqA, 4, 1.0f / 30.0f);
    anim.setIgnorarRootMotion(false);
    correr(esqA, 4, 0.5f);
    CHECK(cuadros > 150 && discrepancias == 0,
          "el animador de 65 huesos coincide al bit con el evaluador cuadro a cuadro");
}


// Las mismas operaciones sobre dos animadores, uno evaluado con la referencia
// al esqueleto y otro con el esqueleto compartido (que conserva sus datos
// derivados), dan la misma pose al bit en cada cuadro, blends incluidos.
void probarEsqueletoConservadoIgualQueSinConservar() {
    auto esqA = std::make_shared<const DatosEsqueleto>(crearEsqueletoGrande(65, 11u));
    auto esqB = std::make_shared<const DatosEsqueleto>(crearEsqueletoGrande(40, 23u));
    AnimadorEsqueletico sinConservar;
    AnimadorEsqueletico conservado;
    int cuadros = 0;
    int discrepancias = 0;
    auto mismaPose = [&](const DatosEsqueleto& esq) {
        if (!mismasMatrices(sinConservar.matricesHuesos(), conservado.matricesHuesos()) ||
            !mismasMatrices(sinConservar.matricesHuesosSombras(),
                            conservado.matricesHuesosSombras()))
            return false;
        for (const auto& kv : esq.mapaHuesos) {
            glm::mat4 a(0.0f), b(1.0f);
            if (sinConservar.obtenerMatrizHueso(kv.first, a) !=
                    conservado.obtenerMatrizHueso(kv.first, b) ||
                std::memcmp(&a, &b, sizeof(a)) != 0)
                return false;
        }
        return true;
    };
    auto ambos = [&](auto&& op) {
        op(sinConservar);
        op(conservado);
    };
    auto correr = [&](const std::shared_ptr<const DatosEsqueleto>& esq, int n, float dt) {
        for (int i = 0; i < n; ++i) {
            sinConservar.evaluar(*esq, dt);
            conservado.evaluar(esq, dt);
            ++cuadros;
            if (!mismaPose(*esq)) ++discrepancias;
        }
    };
    ambos([](AnimadorEsqueletico& a) { a.setClipActivo("Correr"); });
    correr(esqA, 20, 1.0f / 30.0f);
    ambos([](AnimadorEsqueletico& a) { a.reproducirClip("Idle", 0.3f, true); });
    correr(esqA, 15, 1.0f / 30.0f);
    ambos([](AnimadorEsqueletico& a) {
        a.setIgnorarRootMotion(true);
        a.setHuesosOcultos(nombreHuesoGrande(4) + ";" + nombreHuesoGrande(12));
    });
    correr(esqA, 10, 1.0f / 30.0f);
    ambos([](AnimadorEsqueletico& a) { a.reproducirClip("Saltar", 0.2f, false); });
    correr(esqA, 40, 1.0f / 30.0f);
    correr(esqB, 5, 1.0f / 30.0f);
    ambos([](AnimadorEsqueletico& a) {
        a.setHuesosOcultos(std::vector<std::string>{nombreHuesoGrande(1)});
        a.reproducirClip("Correr", 0.4f, true);
    });
    correr(esqB, 10, 1.0f / 30.0f);
    correr(esqA, 10, 1.0f / 30.0f);
    ambos([](AnimadorEsqueletico& a) { a.setClipActivo("NoExiste"); });
    correr(esqA, 3, 1.0f / 30.0f);

    // Cargar un payload con otra lista de huesos ocultos rehace la mascara.
    TempPruebas::CarpetaPrueba dir("funshi_anim_conservado");
    const fs::path bin = dir.ruta() / "anim.bin";
    {
        AnimadorEsqueletico otro;
        otro.setClipActivo("Idle");
        otro.setHuesosOcultos(nombreHuesoGrande(20));
        std::ofstream out(bin, std::ios::binary);
        otro.saveComponent(&out);
    }
    ambos([&](AnimadorEsqueletico& a) {
        std::ifstream in(bin, std::ios::binary);
        a.loadComponent(&in);
    });
    correr(esqA, 5, 1.0f / 30.0f);
    CHECK(cuadros > 100 && discrepancias == 0,
          "con el esqueleto conservado la pose es la misma al bit que sin conservar");
    CHECK(poseCoincide(*esqA, conservado),
          "la pose conservada coincide con el evaluador despues de cargar el componente");
}

// Un esqueleto nuevo en la direccion de uno destruido, o un puntero distinto
// con el mismo dueño, no reutiliza los datos derivados del anterior.
void probarEsqueletoNuevoEnLaMismaDireccion() {
    alignas(DatosEsqueleto) unsigned char memoria[sizeof(DatosEsqueleto)];
    const auto destruir = [](const DatosEsqueleto* p) { p->~DatosEsqueleto(); };

    AnimadorEsqueletico anim;
    anim.setClipActivo("Correr");
    anim.setHuesosOcultos(nombreHuesoGrande(3));
    anim.setIgnorarRootMotion(true);
    {
        std::shared_ptr<const DatosEsqueleto> primero(
            new (memoria) DatosEsqueleto(crearEsqueletoGrande(65, 11u)), destruir);
        anim.evaluar(primero, 0.1f);
        CHECK(poseCoincide(*primero, anim), "el primer esqueleto se evalua bien");
    }
    std::shared_ptr<const DatosEsqueleto> segundo(
        new (memoria) DatosEsqueleto(crearEsqueletoGrande(30, 77u)), destruir);
    CHECK(static_cast<const void*>(segundo.get()) == static_cast<const void*>(memoria),
          "el segundo esqueleto ocupa la direccion del primero");
    anim.evaluar(segundo, 0.1f);
    CHECK(poseCoincide(*segundo, anim),
          "un esqueleto nuevo en la misma direccion recalcula sus datos derivados");

    struct Par {
        DatosEsqueleto a;
        DatosEsqueleto b;
    };
    auto par = std::make_shared<Par>(Par{crearEsqueletoGrande(20, 5u), crearEsqueletoGrande(25, 6u)});
    std::shared_ptr<const DatosEsqueleto> alias(par, &par->a);
    anim.evaluar(alias, 0.1f);
    CHECK(poseCoincide(par->a, anim), "un esqueleto con dueño compartido se evalua bien");
    alias = std::shared_ptr<const DatosEsqueleto>(par, &par->b);
    anim.evaluar(alias, 0.1f);
    CHECK(poseCoincide(par->b, anim),
          "otro esqueleto del mismo dueño recalcula sus datos derivados");
    anim.evaluar(std::shared_ptr<const DatosEsqueleto>(), 0.1f);
    CHECK(poseCoincide(par->b, anim), "un esqueleto nulo no cambia la pose");
}

// El evaluador con cache da lo mismo que sin cache, con y sin blend, y una
// cache vaciada con reiniciar() sirve para otro esqueleto.
void probarEvaluadorConCache() {
    const DatosEsqueleto esqA = crearEsqueletoGrande(65, 11u);
    const DatosEsqueleto esqB = crearEsqueletoGrande(40, 23u);
    EvaluadorEsqueleto::CacheEsqueleto cache;
    EvaluadorEsqueleto::Memoria memoria;
    std::vector<glm::mat4> m1, g1, m2, g2;
    bool iguales = true;
    for (int i = 0; i < 30; ++i) {
        const float t = 0.07f * static_cast<float>(i);
        const int clip = i % 4 - 1;
        const bool raiz = (i % 3) == 0;
        EvaluadorEsqueleto::evaluarPose(esqA, clip, t, true, m1, &g1, raiz);
        EvaluadorEsqueleto::evaluarPose(esqA, clip, t, true, m2, &g2, raiz, &memoria, &cache);
        iguales = iguales && mismasMatrices(m1, m2) && mismasMatrices(g1, g2);
        EvaluadorEsqueleto::evaluarPoseConBlend(esqA, (i + 1) % 3, t, i % 2 == 0, clip, t * 0.5f,
                                                true, 0.1f * static_cast<float>(i % 11), m1, &g1, raiz);
        EvaluadorEsqueleto::evaluarPoseConBlend(esqA, (i + 1) % 3, t, i % 2 == 0, clip, t * 0.5f,
                                                true, 0.1f * static_cast<float>(i % 11), m2, &g2, raiz,
                                                &memoria, &cache);
        iguales = iguales && mismasMatrices(m1, m2) && mismasMatrices(g1, g2);
    }
    cache.reiniciar();
    EvaluadorEsqueleto::evaluarPose(esqB, 1, 0.3f, true, m1, &g1, true);
    EvaluadorEsqueleto::evaluarPose(esqB, 1, 0.3f, true, m2, &g2, true, &memoria, &cache);
    iguales = iguales && mismasMatrices(m1, m2) && mismasMatrices(g1, g2);
    CHECK(iguales, "el evaluador con cache da la misma pose al bit que sin cache");
}


// Claves de un canal muestreadas justo en sus tiempos, entre ellos y fuera
// del rango: con la cache (busqueda binaria en claves ordenadas) el resultado
// es el mismo al bit que sin cache (busqueda lineal), con tiempos repetidos,
// claves desordenadas y un tiempo NaN.
void probarMuestreoDeClavesConCache() {
    DatosEsqueleto esq = crearEsqueletoDosHuesos();
    ClipEsqueletico clip;
    clip.nombre = "Claves";
    clip.duracionTicks = 20.0f;
    clip.ticksPorSegundo = 1.0f;
    const float tiempos[] = {0.0f, 2.0f, 2.0f, 2.0f, 5.0f, 7.5f, 7.5f, 11.0f, 16.0f, 16.0f, 19.0f};
    for (int variante = 0; variante < 3; ++variante) {
        CanalHueso canal;
        canal.nombreNodo = variante == 0 ? "Raiz" : "Brazo";
        for (std::size_t k = 0; k < sizeof(tiempos) / sizeof(tiempos[0]); ++k) {
            const glm::vec3 v(static_cast<float>(k), static_cast<float>(variante), 1.0f);
            canal.posiciones.push_back({tiempos[k], v});
            canal.rotaciones.push_back({tiempos[k], glm::normalize(glm::quat(1.0f, v.x * 0.1f, 0.0f, 0.0f))});
            canal.escalas.push_back({tiempos[k], glm::vec3(1.0f) + v * 0.01f});
        }
        if (variante == 1) std::swap(canal.posiciones[2].tiempo, canal.posiciones[7].tiempo);
        if (variante == 2) canal.rotaciones[4].tiempo = std::nanf("");
        if (variante == 2) clip.canales.push_back(canal);
        else clip.canales.insert(clip.canales.begin(), canal);
    }
    esq.clips.push_back(clip);
    const int indiceClip = static_cast<int>(esq.clips.size()) - 1;

    EvaluadorEsqueleto::CacheEsqueleto cache;
    EvaluadorEsqueleto::Memoria memoria;
    std::vector<glm::mat4> m1, g1, m2, g2;
    bool iguales = true;
    int muestras = 0;
    for (float t = -1.0f; t <= 21.0f; t += 0.25f) {
        EvaluadorEsqueleto::evaluarPose(esq, indiceClip, t, false, m1, &g1);
        EvaluadorEsqueleto::evaluarPose(esq, indiceClip, t, false, m2, &g2, false, &memoria, &cache);
        iguales = iguales && mismasMatrices(m1, m2) && mismasMatrices(g1, g2);
        ++muestras;
    }
    for (const float t : tiempos) {
        EvaluadorEsqueleto::evaluarPose(esq, indiceClip, t, false, m1, &g1);
        EvaluadorEsqueleto::evaluarPose(esq, indiceClip, t, false, m2, &g2, false, &memoria, &cache);
        iguales = iguales && mismasMatrices(m1, m2) && mismasMatrices(g1, g2);
        ++muestras;
    }
    CHECK(muestras > 90 && iguales,
          "muestrear claves con cache da lo mismo que sin cache en tiempos exactos y empates");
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

// Mismo resultado al reutilizar el animador y los vectores de salida entre
// esqueletos distintos que con un animador o vectores nuevos; con canales
// repetidos para el mismo nodo manda el ultimo del clip.
void probarReutilizacionEntreEsqueletos() {
    const DatosEsqueleto esqA = crearEsqueletoDosHuesos();
    DatosEsqueleto esqB = crearEsqueletoDosHuesos();
    esqB.huesos.push_back({"Cola", glm::mat4(1.0f)});
    esqB.mapaHuesos["Cola"] = 2;
    NodoEsqueleto nCola;
    nCola.nombre = "Cola";
    nCola.transformLocal = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    nCola.indiceHueso = 2;
    nCola.indicePadre = 0;
    esqB.nodos.push_back(nCola);
    CanalHueso cCola;
    cCola.nombreNodo = "Cola";
    cCola.posiciones = {{0.0f, glm::vec3(0.0f, 0.0f, -1.0f)},
                        {25.0f, glm::vec3(0.0f, 0.0f, -3.0f)}};
    esqB.clips[1].canales.push_back(cCola);

    auto igualesMatrices = [](const std::vector<glm::mat4>& a,
                              const std::vector<glm::mat4>& b) {
        if (a.size() != b.size()) return false;
        for (std::size_t i = 0; i < a.size(); ++i)
            if (a[i] != b[i]) return false;
        return true;
    };

    AnimadorEsqueletico reutilizado;
    reutilizado.setClipActivo("Correr");
    reutilizado.evaluar(esqA, 0.5f);
    glm::mat4 m(0.0f);
    CHECK(reutilizado.obtenerMatrizHueso("Brazo", m) &&
              !reutilizado.obtenerMatrizHueso("Cola", m),
          "el mapa de huesos es el del esqueleto evaluado");

    reutilizado.evaluar(esqB, 0.0f);
    AnimadorEsqueletico nuevoB;
    nuevoB.setClipActivo("Correr");
    nuevoB.evaluar(esqB, 0.5f);
    CHECK(igualesMatrices(reutilizado.matricesHuesos(), nuevoB.matricesHuesos()),
          "al cambiar de esqueleto la pose es la de un animador nuevo");
    glm::mat4 mReutilizado(0.0f), mNuevo(1.0f);
    CHECK(reutilizado.obtenerMatrizHueso("Cola", mReutilizado) &&
              nuevoB.obtenerMatrizHueso("Cola", mNuevo) && mReutilizado == mNuevo,
          "al cambiar de esqueleto el mapa de huesos se renueva");

    reutilizado.evaluar(esqA, 0.0f);
    AnimadorEsqueletico nuevoA;
    nuevoA.setClipActivo("Correr");
    nuevoA.evaluar(esqA, 0.5f);
    CHECK(igualesMatrices(reutilizado.matricesHuesos(), nuevoA.matricesHuesos()) &&
              !reutilizado.obtenerMatrizHueso("Cola", m),
          "al volver al primer esqueleto la pose y el mapa son los de ese esqueleto");

    // Evaluador con los mismos vectores de salida para esqueletos y clips
    // distintos, con y sin blend.
    std::vector<glm::mat4> mats, glob;
    std::vector<glm::mat4> matsNuevo, globNuevo;
    EvaluadorEsqueleto::evaluarPose(esqB, 1, 0.5f, true, mats, &glob);
    EvaluadorEsqueleto::evaluarPoseConBlend(esqA, 0, 0.2f, true, 1, 0.6f, true,
                                            0.5f, mats, &glob);
    EvaluadorEsqueleto::evaluarPoseConBlend(esqA, 0, 0.2f, true, 1, 0.6f, true,
                                            0.5f, matsNuevo, &globNuevo);
    CHECK(igualesMatrices(mats, matsNuevo) && igualesMatrices(glob, globNuevo),
          "evaluar con blend sobre vectores usados da lo mismo que sobre vectores nuevos");
    EvaluadorEsqueleto::evaluarPose(esqB, 1, 0.5f, true, mats, &glob);
    matsNuevo.clear();
    globNuevo.clear();
    EvaluadorEsqueleto::evaluarPose(esqB, 1, 0.5f, true, matsNuevo, &globNuevo);
    CHECK(mats.size() == 3 && igualesMatrices(mats, matsNuevo) &&
              igualesMatrices(glob, globNuevo),
          "evaluar sobre vectores usados da lo mismo que sobre vectores nuevos");

    // Dos canales para el mismo nodo: manda el ultimo del clip.
    DatosEsqueleto repetido = crearEsqueletoDosHuesos();
    CanalHueso segundo = repetido.clips[0].canales[0];
    segundo.posiciones = {{0.0f, glm::vec3(3.0f, 0.0f, 0.0f)}};
    repetido.clips[0].canales.push_back(segundo);
    EvaluadorEsqueleto::evaluarPose(repetido, 0, 0.0f, true, mats, &glob);
    CHECK(casi(glob[0][3].x, 3.0f), "con canales repetidos manda el ultimo");
    EvaluadorEsqueleto::evaluarPoseConBlend(repetido, 0, 0.0f, true, 2, 0.0f, true,
                                            0.5f, mats, &glob);
    CHECK(casi(glob[0][3].x, 3.5f),
          "con canales repetidos el blend usa el ultimo canal del clip");
}

int main() {
    probarRitmoFueraDeCamara();
    probarEvaluadorYBlend();
    probarComponenteCrossfadeYSerializacion();
    probarCatalogoInspeccionScriptsYShaders();
    probarRootMotionMascaraHuesosYApiV18();
    probarReutilizacionEntreEsqueletos();
    probarAnimadorGrandeContraEvaluador();
    probarEsqueletoConservadoIgualQueSinConservar();
    probarEsqueletoNuevoEnLaMismaDireccion();
    probarEvaluadorConCache();
    probarMuestreoDeClavesConCache();

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
