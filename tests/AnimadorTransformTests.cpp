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
// Pruebas headless de ClipAnimacion y AnimadorTransform:
// interpolacion lineal/suave, round-trip JSON, serializacion binaria (FA31),
// catalogo, MotorInspeccion, TiposArchivo, reescritura de rutas y API de scripts.

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>

#include "Animacion/ClipAnimacion.h"
#include "Assets/Mallas/AssetManager.h"
#include "Assets/Tipos/TiposArchivo.h"
#include "Behaviour/ScriptGameObject.h"
#include "Configuracion/EditorConfig.h"
#include "Events/EventBus.h"
#include "Inspeccion/InspeccionEscena.h"
#include "Objetos/Componentes/Efectos/AnimadorTransform.h"
#include "Objetos/Componentes/Escena/Transform.h"
#include "Objetos/Componentes/Nucleo/CatalogoComponentes.h"
#include "Objetos/GameObject.h"
#include "Objetos/SimpleObject.h"
#include "Scenes/Editor/EditorController.h"
#include "Scenes/Registro/SceneRegistry.h"
#include "Scenes/Serializacion/RutasReescritura.h"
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

void probarInterpolacion() {
    ClipAnimacion clip;
    clip.nombre = "Flotar";
    clip.bucle = true;

    KeyframeTransform k0;
    k0.tiempo = 0.0f;
    k0.tienePosicion = true;
    k0.posicion[0] = 0.0f; k0.posicion[1] = 0.0f; k0.posicion[2] = 0.0f;
    k0.tieneRotacion = true;
    k0.rotacion[0] = 0.0f; k0.rotacion[1] = 0.0f; k0.rotacion[2] = 1.0f; k0.rotacion[3] = 0.0f;
    k0.tieneEscala = true;
    k0.escala[0] = 1.0f; k0.escala[1] = 1.0f; k0.escala[2] = 1.0f;
    k0.easing = EasingAnimacion::Lineal;

    KeyframeTransform k1;
    k1.tiempo = 2.0f;
    k1.tienePosicion = true;
    k1.posicion[0] = 10.0f; k1.posicion[1] = 4.0f; k1.posicion[2] = -2.0f;
    k1.tieneRotacion = true;
    k1.rotacion[0] = 90.0f; k1.rotacion[1] = 0.0f; k1.rotacion[2] = 1.0f; k1.rotacion[3] = 0.0f;
    k1.tieneEscala = true;
    k1.escala[0] = 3.0f; k1.escala[1] = 3.0f; k1.escala[2] = 3.0f;
    k1.easing = EasingAnimacion::Suave;

    KeyframeTransform k2;
    k2.tiempo = 4.0f;
    k2.tienePosicion = true;
    k2.posicion[0] = 20.0f; k2.posicion[1] = 4.0f; k2.posicion[2] = -2.0f;

    clip.keyframes = {k2, k0, k1};
    clip.ordenarKeyframes();
    CHECK(casi(clip.duracion(), 4.0f), "la duracion del clip es el ultimo keyframe");

    const PoseAnimacion medio = clip.evaluar(1.0f);
    CHECK(medio.tienePosicion && casi(medio.posicion[0], 5.0f) &&
              casi(medio.posicion[1], 2.0f) && casi(medio.posicion[2], -1.0f),
          "interpolacion lineal de posicion a t=0.5");
    CHECK(medio.tieneRotacion && casi(medio.rotacion[0], 45.0f, 0.1f) &&
              casi(medio.rotacion[2], 1.0f, 0.01f),
          "interpolacion slerp de rotacion 0->90 grados da 45 grados en t=0.5");
    CHECK(medio.tieneEscala && casi(medio.escala[0], 2.0f),
          "interpolacion lineal de escala a t=0.5");

    // Easing suave en el tramo [2, 4]: en t=2.5 (u=0.25), smoothstep(0.25) = 0.15625
    const PoseAnimacion suave = clip.evaluar(2.5f);
    CHECK(suave.tienePosicion && casi(suave.posicion[0], 10.0f + 10.0f * 0.15625f),
          "easing suave aplica smoothstep en lugar de lineal");
    // En t=2.5 no hay rotacion ni escala en k2 -> mantiene el ultimo keyframe con ese canal (k1)
    CHECK(suave.tieneEscala && casi(suave.escala[0], 3.0f),
          "un canal ausente en el ultimo keyframe conserva su valor previo");
}

void probarJsonYTiposArchivo() {
    TempPruebas::CarpetaPrueba dir("funshi_clip_json");
    const fs::path ruta = dir.ruta() / "Animaciones" / "puerta.anim.json";

    ClipAnimacion original;
    original.nombre = "AbrirPuerta";
    original.bucle = false;
    KeyframeTransform k0;
    k0.tiempo = 0.0f;
    k0.tienePosicion = true;
    k0.posicion[0] = 0.0f; k0.posicion[1] = 0.0f; k0.posicion[2] = 0.0f;
    k0.easing = EasingAnimacion::Suave;
    KeyframeTransform k1;
    k1.tiempo = 1.5f;
    k1.tienePosicion = true;
    k1.posicion[0] = 0.0f; k1.posicion[1] = 3.0f; k1.posicion[2] = 0.0f;
    original.keyframes = {k0, k1};

    std::string error;
    CHECK(guardarClipAJson(ruta.string(), original, error),
          "guardarClipAJson escribe el archivo .anim.json");
    CHECK(TiposArchivo::clasificar(ruta.string()) == TipoArchivo::ClipAnimacion,
          "TiposArchivo clasifica el .anim.json como ClipAnimacion");

    ClipAnimacion leido;
    CHECK(cargarClipDesdeJson(ruta.string(), leido, error),
          "cargarClipDesdeJson lee de vuelta el clip guardado");
    CHECK(leido.nombre == "AbrirPuerta" && !leido.bucle &&
              leido.keyframes.size() == 2 &&
              leido.keyframes[0].easing == EasingAnimacion::Suave &&
              casi(leido.keyframes[1].posicion[1], 3.0f),
          "el clip leido conserva nombre, bucle, easing y keyframes");

    const fs::path invalido = dir.ruta() / "malo.json";
    {
        std::ofstream f(invalido);
        f << "{ \"keyframes\": [ { \"tiempo\": -1.0 } ] }";
    }
    ClipAnimacion descartado;
    CHECK(!cargarClipDesdeJson(invalido.string(), descartado, error) &&
              !error.empty(),
          "un keyframe con tiempo negativo se rechaza con mensaje de error");
}

void probarComponenteYSerializacion() {
    TempPruebas::CarpetaPrueba dir("funshi_animador_comp");
    const fs::path raizAssets = dir.ruta() / "srcDemo";
    const fs::path rutaClip = raizAssets / "Animaciones" / "mover.anim.json";

    ClipAnimacion clip;
    clip.nombre = "Mover";
    clip.bucle = false;
    KeyframeTransform a;
    a.tiempo = 0.0f;
    a.tienePosicion = true;
    a.posicion[0] = 0.0f; a.posicion[1] = 0.0f; a.posicion[2] = 0.0f;
    KeyframeTransform b;
    b.tiempo = 1.0f;
    b.tienePosicion = true;
    b.posicion[0] = 4.0f; b.posicion[1] = 0.0f; b.posicion[2] = 0.0f;
    clip.keyframes = {a, b};
    std::string error;
    CHECK(guardarClipAJson(rutaClip.string(), clip, error),
          "se prepara clip de prueba en disco");

    EditorConfig::fijarRaizAssets(raizAssets.string());

    GameObject obj;
    auto anim = std::make_unique<AnimadorTransform>();
    AnimadorTransform* animPtr = anim.get();
    animPtr->setRutaClip(rutaClip.string());
    animPtr->setVelocidad(2.0f);
    animPtr->setBucle(false);
    obj.addComponent(std::move(anim));

    CHECK(animPtr->clip() != nullptr, "AnimadorTransform carga el clip desde disco");
    animPtr->onUpdate(obj, 0.25f);  // 0.25 * 2.0 = 0.5 s -> x = 2.0
    CHECK(casi(obj.getComponent<Transform>()->getTranslatef()[0], 2.0f),
          "onUpdate interpola el Transform segun deltaTime * velocidad");

    animPtr->onUpdate(obj, 0.5f);  // llega a 1.0 s (sin bucle -> se detiene en 4.0)
    CHECK(casi(obj.getComponent<Transform>()->getTranslatef()[0], 4.0f) &&
              !animPtr->reproduciendo(),
          "sin bucle el animador llega al final y detiene la reproduccion");

    // Round-trip binario con saveComponent/loadComponent
    const fs::path bin = dir.ruta() / "anim.bin";
    {
        std::ofstream out(bin, std::ios::binary);
        animPtr->saveComponent(&out);
    }
    AnimadorTransform cargado;
    {
        std::ifstream in(bin, std::ios::binary);
        cargado.loadComponent(&in);
    }
    CHECK(casi(cargado.velocidad(), 2.0f) && !cargado.bucle() &&
              !cargado.reproduciendo() &&
              // relativizarRuta conserva el separador nativo ('\\' en Windows).
              cargado.rutaClip() ==
                  (fs::path("Animaciones") / "mover.anim.json").string(),
          "la serializacion binaria FA31 persiste velocidad, flags y ruta relativa");

    // Control desde scripts C++ (API v15)
    const auto* api = MotorScript::tablaApi();
    CHECK(api->version >= 7, "ApiScriptGameObject expone version >= 7");
    CHECK(api->animadorReiniciar(&obj) &&
              casi(obj.getComponent<Transform>()->getTranslatef()[0], 0.0f),
          "animadorReiniciar vuelve a t=0 y aplica la pose inicial");
    CHECK(api->animadorReproducir(&obj) && animPtr->reproduciendo(),
          "animadorReproducir activa la reproduccion");
    CHECK(api->animadorPausar(&obj) && !animPtr->reproduciendo(),
          "animadorPausar pausa la reproduccion");
    CHECK(api->animadorClip(&obj, "Animaciones/mover.anim.json") &&
              animPtr->clip() != nullptr,
          "animadorClip recarga el clip por ruta relativa");

    EditorConfig::limpiarRaizAssets();
}

void probarCatalogoInspeccionYReescritura() {
    const auto& catalogo = CatalogoComponentes::instancia();
    CHECK(catalogo.buscar("AnimadorTransform") != nullptr,
          "AnimadorTransform esta registrado en CatalogoComponentes");

    SceneRegistry scene;
    AssetManager assets;
    EventBus events;
    EditorController editor(&scene, nullptr, &events, &assets);
    MotorInspeccion::InspeccionEscena api(&scene, &editor);

    int id = 0;
    std::string error;
    CHECK(api.crearObjeto("Plataforma", 0, id, error), "se crea objeto");
    CHECK(api.crearComponente(id, "AnimadorTransform", error),
          "MotorInspeccion crea AnimadorTransform");
    CHECK(api.asignarVariable(id, "AnimadorTransform", "clipPath",
                              "Animaciones/viejo.anim.json", error) &&
              api.asignarVariable(id, "AnimadorTransform", "speed", "1.5", error) &&
              api.asignarVariable(id, "AnimadorTransform", "loop", "false", error) &&
              api.asignarVariable(id, "AnimadorTransform", "playing", "false", error),
          "MotorInspeccion expone clipPath, speed, loop y playing");

    GameObject* obj = scene.getObjectByID(id);
    AnimadorTransform* anim = obj ? obj->getComponent<AnimadorTransform>() : nullptr;
    CHECK(anim && anim->rutaClip() == "Animaciones/viejo.anim.json" &&
              casi(anim->velocidad(), 1.5f) && !anim->bucle() &&
              !anim->reproduciendo(),
          "las propiedades asignadas por MotorInspeccion se reflejan en el componente");

    const int reescritas = RutasReescritura::reescribirEnEscena(
        scene.getGameObjects(), "Animaciones/viejo.anim.json",
        "Animaciones/nuevo.anim.json");
    CHECK(reescritas == 1 && anim &&
              anim->rutaClip() == "Animaciones/nuevo.anim.json",
          "RutasReescritura actualiza la ruta del clip en AnimadorTransform");
}

}  // namespace

int main() {
    probarInterpolacion();
    probarJsonYTiposArchivo();
    probarComponenteYSerializacion();
    probarCatalogoInspeccionYReescritura();

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
