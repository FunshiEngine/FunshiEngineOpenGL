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
#include "CatalogoComponentes.h"

#include "../Juego2D/Animador2D.h"
#include "../Audio/AudioSource.h"
#include "../Escena/CameraComponent.h"
#include "../Render/Color.h"
#include "../Efectos/AnimadorEsqueletico.h"
#include "../Efectos/AnimadorTransform.h"
#include "../Efectos/EfectoPantalla.h"
#include "../Efectos/EmisorParticulas.h"
#include "../Efectos/SocketHueso.h"
#include "../Colliders/CapsuleCollider.h"
#include "../Colliders/CubeCollider.h"
#include "../Colliders/EsfereCollider.h"
#include "../Colliders/MallaCollider.h"
#include "../Colliders/TerrenoCollider.h"
#include "../Colliders/TilemapCollider.h"
#include "../Escena/Grid.h"
#include "../Interfaz/InterfaceComponent.h"
#include "../Escena/Light.h"
#include "../Render/Material.h"
#include "../Render/Materiales.h"
#include "../Render/Model.h"
#include "../Audio/Musica.h"
#include "../RigidBody/RigidBody.h"
#include "../Scripting/Script.h"
#include "../Render/Skybox.h"
#include "../Escena/PropiedadesEscena.h"
#include "../Sombras/Sombras.h"
#include "../Render/SpriteRenderer.h"
#include "../Juego2D/Tilemap.h"
#include "../Terreno/Terreno.h"
#include "../Escena/Transform.h"
#include "../Interfaz/InterfazGrafica.h"
#include "../Interfaz/CanvasUI.h"
#include "../../GameObject.h"

#include "../../../Herramientas/TypeUtils.h"

#include "../../../GUI/ObjetosGUI/SettingsComponent.h"
#include "../../../GUI/ObjetosGUI/Animador2D/SettingsAnimador2D.h"
#include "../../../GUI/ObjetosGUI/Audio/SettingsAudioSource.h"
#include "../../../GUI/ObjetosGUI/Audio/SettingsMusica.h"
#include "../../../GUI/ObjetosGUI/Camera/SettingsCamera.h"
#include "../../../GUI/ObjetosGUI/Color/SettingsColor.h"
#include "../../../GUI/ObjetosGUI/Colliders/SettingsColliderCapsula.h"
#include "../../../GUI/ObjetosGUI/Colliders/SettingsColliderCubo.h"
#include "../../../GUI/ObjetosGUI/Colliders/SettingsColliderEsfera.h"
#include "../../../GUI/ObjetosGUI/Colliders/SettingsColliderMalla.h"
#include "../../../GUI/ObjetosGUI/Colliders/SettingsColliderTerreno.h"
#include "../../../GUI/ObjetosGUI/Colliders/SettingsColliderTilemap.h"
#include "../../../GUI/ObjetosGUI/Grid/SettingsGrid.h"
#include "../../../GUI/ObjetosGUI/Interface/SettingsInterface.h"
#include "../../../GUI/ObjetosGUI/Particulas/SettingsAnimadorEsqueletico.h"
#include "../../../GUI/ObjetosGUI/Particulas/SettingsAnimadorTransform.h"
#include "../../../GUI/ObjetosGUI/Particulas/SettingsSocketHueso.h"
#include "../../../GUI/ObjetosGUI/Efectos/SettingsEfectoPantalla.h"
#include "../../../GUI/ObjetosGUI/Particulas/SettingsEmisorParticulas.h"
#include "../../../GUI/ObjetosGUI/Light/SettingsLight.h"
#include "../../../GUI/ObjetosGUI/Material/SettingsMaterial.h"
#include "../../../GUI/ObjetosGUI/Materiales/SettingsMateriales.h"
#include "../../../GUI/ObjetosGUI/Model/SettingsModel.h"
#include "../../../GUI/ObjetosGUI/RigidBody/SettingsRigidBody.h"
#include "../../../GUI/ObjetosGUI/Script/SettingsScript.h"
#include "../../../GUI/ObjetosGUI/Skybox/SettingsSkybox.h"
#include "../../../GUI/ObjetosGUI/Escena/SettingsPropiedadesEscena.h"
#include "../../../GUI/ObjetosGUI/Sombras/SettingsSombras.h"
#include "../../../GUI/ObjetosGUI/Sprite/SettingsSpriteRenderer.h"
#include "../../../GUI/ObjetosGUI/Terreno/SettingsTerreno.h"
#include "../../../GUI/ObjetosGUI/Tilemap/SettingsTilemap.h"
#include "../../../GUI/ObjetosGUI/Transform/SettingsTransform.h"
#include "../../../GUI/ObjetosGUI/Interfaz/SettingsInterfazGrafica.h"
#include "../../../GUI/ObjetosGUI/Interfaz/SettingsCanvasUI.h"

namespace {

constexpr const char* kSubmenuColliders = "Add Collider";
constexpr const char* kSubmenuInterfaz = "Add UI";

// Iconos de componente (ruta relativa a la carpeta de imagenes del motor).
// Los dibuja el inspector a la izquierda del nombre del componente. El icono
// se deriva del tipo de componente, no se serializa: el nombre del tipo ya es
// el dato que se guarda en la escena.
constexpr const char* kIconoTransform =
    "GUI-Image/Component-Image/Transform/comp-transform-white.png";
constexpr const char* kIconoGenerico =
    "GUI-Image/Component-Image/comp-empty-white.png";
constexpr const char* kIconoCamara =
    "GUI-Image/Component-Image/Camara/camera-white.png";
constexpr const char* kIconoMaterial =
    "GUI-Image/Component-Image/Material/material-white.png";
constexpr const char* kIconoLuz =
    "GUI-Image/Component-Image/Iluminacion/comp-light-directional-white.png";
constexpr const char* kIconoModelo =
    "GUI-Image/Component-Image/Model/model-white.png";
constexpr const char* kIconoPropiedadesEscena =
    "GUI-Image/Component-Image/Escena/scene-settings-white.png";
constexpr const char* kIconoSkybox =
    "GUI-Image/Component-Image/Skybox/skybox-white.png";
constexpr const char* kIconoSprite =
    "GUI-Image/Component-Image/Sprite/sprite-white.png";
constexpr const char* kIconoAnimacion =
    "GUI-Image/Component-Image/animation-white.png";
constexpr const char* kIconoTerreno =
    "GUI-Image/Component-Image/terrain-white.png";
constexpr const char* kIconoTilemap =
    "GUI-Image/Component-Image/tilemap-white.png";
constexpr const char* kIconoColliderEsfera =
    "GUI-Image/Component-Image/Fisicas/comp-collider-sphere-white.png";
constexpr const char* kIconoColliderCubo =
    "GUI-Image/Component-Image/Fisicas/comp-collider-box-white.png";
constexpr const char* kIconoColliderMalla =
    "GUI-Image/Component-Image/Fisicas/comp-collider-mesh-white.png";
constexpr const char* kIconoColliderTilemap =
    "GUI-Image/Component-Image/Fisicas/comp-collider-box-white.png";
constexpr const char* kIconoRigidBody =
    "GUI-Image/Component-Image/Fisicas/comp-rigidbody-white.png";
constexpr const char* kIconoScript =
    "GUI-Image/Component-Image/Scripts/script-white.png";
constexpr const char* kIconoAudio =
    "GUI-Image/Component-Image/Sonidos/audio-white.png";
constexpr const char* kIconoMusica =
    "GUI-Image/Component-Image/Sonidos/audio-white.png";
constexpr const char* kIconoInterfaz =
    "GUI-Image/Component-Image/Interfaces/ui-white.png";
// El HUD nativo (widgets del motor) es un lienzo de pantalla: por eso usa el
// icono de canvas y no el de la interfaz web.
constexpr const char* kIconoInterfazNativa =
    "GUI-Image/Component-Image/comp-canvas-white.png";
constexpr const char* kIconoCanvas =
    "GUI-Image/Component-Image/comp-canvas-white.png";
constexpr const char* kIconoRectUI =
    "GUI-Image/Component-Image/comp-rect-transform-white.png";
constexpr const char* kIconoImagenUI =
    "GUI-Image/Component-Image/Sprite/sprite-white.png";
constexpr const char* kIconoPanelUI =
    "GUI-Image/Component-Image/Interfaces/ui-white.png";
constexpr const char* kIconoTextoUI =
    "GUI-Image/Component-Image/Interfaces/comp-ui-text-white.png";
constexpr const char* kIconoBotonUI =
    "GUI-Image/Component-Image/Interfaces/comp-ui-button-white.png";

} // namespace

CatalogoComponentes::CatalogoComponentes() {
    using Creador = std::function<std::unique_ptr<Component>(GameObject&)>;
    using CreadorPanel = std::function<std::unique_ptr<SettingsComponent>(
        Component*, GameObject*, const ContextoPanel&)>;

    using Localizacion::Texto;
    auto add = [this](std::string nombre, Texto texto,
                      DimensionesComponente dim, std::string submenu,
                      std::string icono, Creador crear, CreadorPanel panel,
                      std::function<bool(GameObject&)> prereq = nullptr,
                      std::string alias = std::string(),
                      std::string requisito = std::string()) {
        DescriptorComponente d;
        d.nombre = std::move(nombre);
        d.texto = texto;
        d.etiqueta = Localizacion::texto(0, texto);
        d.alias = std::move(alias);
        d.dimensiones = dim;
        d.submenu = std::move(submenu);
        if (d.submenu == kSubmenuColliders) d.textoSubmenu = Texto::SubmenuColisionadores;
        if (d.submenu == kSubmenuInterfaz) d.textoSubmenu = Texto::SubmenuInterfazUI;
        d.icono = std::move(icono);
        d.prerequisito = std::move(prereq);
        d.requisito = std::move(requisito);
        d.crear = std::move(crear);
        d.crearPanel = std::move(panel);
        items_.push_back(std::move(d));
    };

    // Nucleo: presentes en cualquier dimension.
    add("Transform", Texto::CompTransform, DimensionesComponente::Ambas, "",
        kIconoTransform,
        [](GameObject&) { return std::unique_ptr<Component>(new Transform()); },
        [](Component* c, GameObject* o, const ContextoPanel& ctx) {
            auto* s = new SettingsTransform(dynamic_cast<Transform*>(c), o);
            s->setDimension(ctx.dimension);
            return std::unique_ptr<SettingsComponent>(s);
        });
    add("Color", Texto::CompColor, DimensionesComponente::Ambas, "",
        kIconoGenerico,
        [](GameObject&) { return std::unique_ptr<Component>(new Color()); },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(new SettingsColor(o));
        });
    add("CameraComponent", Texto::CompCamara, DimensionesComponente::Ambas, "",
        kIconoCamara,
        [](GameObject&) {
            return std::unique_ptr<Component>(new CameraComponent());
        },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            auto* s = new SettingsCamera(o);
            s->setDimension(ctx.dimension);
            return std::unique_ptr<SettingsComponent>(s);
        },
        nullptr, "Camera");

    // Render 3D: solo tienen sentido con profundidad.
    add("Material", Texto::CompMaterial, DimensionesComponente::TresD, "",
        kIconoMaterial,
        [](GameObject&) { return std::unique_ptr<Component>(new Material()); },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            return std::unique_ptr<SettingsComponent>(
                new SettingsMaterial(o, ctx.preview));
        });
    // Materiales por region: cada parte de la malla (la cara de un cubo, la
    // parte de un personaje) puede llevar su propio material.
    add("Materiales", Texto::CompMateriales, DimensionesComponente::TresD, "",
        kIconoMaterial,
        [](GameObject&) { return std::unique_ptr<Component>(new Materiales()); },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            return std::unique_ptr<SettingsComponent>(
                new SettingsMateriales(o, ctx.editor, ctx.preview));
        });
    add("Light", Texto::CompLuz, DimensionesComponente::TresD, "",
        kIconoLuz,
        [](GameObject&) { return std::unique_ptr<Component>(new Light()); },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(new SettingsLight(o));
        });
    add("Model", Texto::CompModelo, DimensionesComponente::TresD, "",
        kIconoModelo,
        [](GameObject&) { return std::unique_ptr<Component>(new Model()); },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(new SettingsModel(o));
        });
    add("Grid", Texto::CompGrilla, DimensionesComponente::TresD, "",
        kIconoGenerico,
        [](GameObject&) { return std::unique_ptr<Component>(new Grid()); },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(new SettingsGrid(o));
        });
    add("Skybox", Texto::CompSkybox, DimensionesComponente::TresD, "",
        kIconoSkybox,
        [](GameObject&) { return std::unique_ptr<Component>(new Skybox()); },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            return std::unique_ptr<SettingsComponent>(new SettingsSkybox(o, ctx.editor));
        });
    // Propiedades de la escena: solo en la raiz, nunca desde el menu.
    add("PropiedadesEscena", Texto::CompPropiedadesEscena,
        DimensionesComponente::Ambas, "", kIconoPropiedadesEscena,
        [](GameObject&) {
            return std::unique_ptr<Component>(new PropiedadesEscena());
        },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            return std::unique_ptr<SettingsComponent>(
                new SettingsPropiedadesEscena(o, ctx.editor, ctx.dimension));
        });
    items_.back().soloRaiz = true;
    // Terreno: alturas, pintura y huecos en un .ftern del proyecto.
    add("Terreno", Texto::CompTerreno, DimensionesComponente::TresD, "",
        kIconoTerreno,
        [](GameObject&) { return std::unique_ptr<Component>(new Terreno()); },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            return std::unique_ptr<SettingsComponent>(new SettingsTerreno(o, ctx.editor));
        });
    // Sombras: se agrega al objeto de la luz, asi que sin luz no tiene sentido.
    add("Sombras", Texto::CompSombras, DimensionesComponente::TresD, "",
        kIconoGenerico,
        [](GameObject& o) -> std::unique_ptr<Component> {
            if (!o.getComponent<Light>()) return nullptr;
            return std::unique_ptr<Component>(new Sombras());
        },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(new SettingsSombras(o));
        },
        [](GameObject& o) { return o.getComponent<Light>() != nullptr; },
        "", "necesita una Light");

    // Render 2D: el sprite se puede usar en ambas; el animador es propio del
    // plano.
    add("SpriteRenderer", Texto::CompSprite, DimensionesComponente::Ambas, "",
        kIconoSprite,
        [](GameObject&) {
            return std::unique_ptr<Component>(new SpriteRenderer());
        },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(
                new SettingsSpriteRenderer(o));
        });
    add("Animador2D", Texto::CompAnimador2D, DimensionesComponente::DosD, "",
        kIconoAnimacion,
        [](GameObject& o) -> std::unique_ptr<Component> {
            if (!o.getComponent<SpriteRenderer>()) return nullptr;
            return std::unique_ptr<Component>(new Animador2D());
        },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(
                new SettingsAnimador2D(o));
        },
        [](GameObject& o) {
            return o.getComponent<SpriteRenderer>() != nullptr;
        },
        "", "necesita un SpriteRenderer");
    add("Tilemap", Texto::CompTilemap, DimensionesComponente::DosD, "",
        kIconoTilemap,
        [](GameObject&) { return std::unique_ptr<Component>(new Tilemap()); },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            return std::unique_ptr<SettingsComponent>(new SettingsTilemap(o, ctx.editor));
        });

    // Colision: requieren Transform y en el menu se agrupan en un submenu.
    auto exigeTransform = [](GameObject& o) {
        return o.getComponent<Transform>() != nullptr;
    };
    add("EsfereCollider", Texto::CompColisionadorEsfera, DimensionesComponente::Ambas,
        kSubmenuColliders,
        kIconoColliderEsfera,
        [](GameObject& o) -> std::unique_ptr<Component> {
            Transform* t = o.getComponent<Transform>();
            if (!t) return nullptr;
            return std::unique_ptr<Component>(new EsfereCollider(5.0f, t, &o));
        },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            auto* s = new SettingsColliderEsfera(o);
            s->setEditor(ctx.editor);
            return std::unique_ptr<SettingsComponent>(s);
        },
        exigeTransform, "", "necesita un Transform");
    items_.back().esCollider = true;
    add("CubeCollider", Texto::CompColisionadorCubo, DimensionesComponente::Ambas,
        kSubmenuColliders,
        kIconoColliderCubo,
        [](GameObject& o) -> std::unique_ptr<Component> {
            Transform* t = o.getComponent<Transform>();
            if (!t) return nullptr;
            return std::unique_ptr<Component>(new CubeCollider(5.0f, t, &o));
        },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            auto* s = new SettingsColliderCubo(o);
            s->setEditor(ctx.editor);
            return std::unique_ptr<SettingsComponent>(s);
        },
        exigeTransform, "", "necesita un Transform");
    items_.back().esCollider = true;
    add("CapsuleCollider", Texto::CompColisionadorCapsula, DimensionesComponente::TresD,
        kSubmenuColliders,
        kIconoColliderEsfera,
        [](GameObject& o) -> std::unique_ptr<Component> {
            Transform* t = o.getComponent<Transform>();
            if (!t) return nullptr;
            // Medidas de un personaje: 2 m de alto en total.
            return std::unique_ptr<Component>(new CapsuleCollider(0.5f, 1.0f, t, &o));
        },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            auto* s = new SettingsColliderCapsula(o);
            s->setEditor(ctx.editor);
            return std::unique_ptr<SettingsComponent>(s);
        },
        exigeTransform, "", "necesita un Transform");
    items_.back().esCollider = true;
    add("MallaCollider", Texto::CompColisionadorMalla, DimensionesComponente::TresD,
        kSubmenuColliders,
        kIconoColliderMalla,
        [](GameObject& o) -> std::unique_ptr<Component> {
            Transform* t = o.getComponent<Transform>();
            if (!t) return nullptr;
            return std::unique_ptr<Component>(new MallaCollider(5.0f, t, &o));
        },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            auto* s = new SettingsColliderMalla(o);
            s->setEditor(ctx.editor);
            return std::unique_ptr<SettingsComponent>(s);
        },
        exigeTransform, "", "necesita un Transform");
    items_.back().esCollider = true;
    add("TilemapCollider", Texto::CompColisionadorTilemap, DimensionesComponente::DosD,
        kSubmenuColliders,
        kIconoColliderTilemap,
        [](GameObject& o) -> std::unique_ptr<Component> {
            Transform* t = o.getComponent<Transform>();
            if (!t) return nullptr;
            return std::unique_ptr<Component>(new TilemapCollider(5.0f, t, &o));
        },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            auto* s = new SettingsColliderTilemap(o);
            s->setEditor(ctx.editor);
            return std::unique_ptr<SettingsComponent>(s);
        },
        [](GameObject& o) {
            return o.getComponent<Transform>() != nullptr &&
                   o.getComponent<Tilemap>() != nullptr;
        },
        "", "necesita un Transform y un Tilemap");
    items_.back().esCollider = true;
    add("TerrenoCollider", Texto::CompColisionadorTerreno, DimensionesComponente::TresD,
        kSubmenuColliders,
        kIconoColliderMalla,
        [](GameObject& o) -> std::unique_ptr<Component> {
            Transform* t = o.getComponent<Transform>();
            if (!t) return nullptr;
            return std::unique_ptr<Component>(new TerrenoCollider(5.0f, t, &o));
        },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            auto* s = new SettingsColliderTerreno(o);
            s->setEditor(ctx.editor);
            return std::unique_ptr<SettingsComponent>(s);
        },
        [](GameObject& o) {
            return o.getComponent<Transform>() != nullptr &&
                   o.getComponent<Terreno>() != nullptr;
        },
        "", "necesita un Transform y un Terreno");
    items_.back().esCollider = true;
    add("RigidBody", Texto::CompCuerpoRigido, DimensionesComponente::Ambas, "",
        kIconoRigidBody,
        [](GameObject& o) -> std::unique_ptr<Component> {
            Collider* col = o.getComponent<Collider>();
            if (!col) return nullptr;
            return std::unique_ptr<Component>(new RigidBody(col, 1.0f));
        },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            auto* s = new SettingsRigidBody(o);
            s->setEditor(ctx.editor);
            return std::unique_ptr<SettingsComponent>(s);
        },
        [](GameObject& o) { return o.getComponent<Collider>() != nullptr; },
        "", "necesita un Collider");

    // Script, audio e interfaz: disponibles en cualquier dimension.
    add("Script", Texto::CompScript, DimensionesComponente::Ambas, "",
        kIconoScript,
        [](GameObject&) { return std::unique_ptr<Component>(new Script()); },
        [](Component* c, GameObject*, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(
                new SettingsScript(dynamic_cast<Script*>(c)));
        });
    items_.back().permiteMultiples = true;
    add("AudioSource", Texto::CompFuenteAudio, DimensionesComponente::Ambas, "",
        kIconoAudio,
        [](GameObject&) {
            return std::unique_ptr<Component>(new AudioSource());
        },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            auto* s = new SettingsAudioSource(o);
            s->setAudioEngine(ctx.audio);
            return std::unique_ptr<SettingsComponent>(s);
        });
    add("Musica", Texto::CompMusica, DimensionesComponente::Ambas, "",
        kIconoMusica,
        [](GameObject&) {
            return std::unique_ptr<Component>(new Musica());
        },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            auto* s = new SettingsMusica(o);
            s->setAudioEngine(ctx.audio);
            return std::unique_ptr<SettingsComponent>(s);
        });
    // Emisor de particulas: funciona en cualquier dimension y no exige nada.
    add("EmisorParticulas", Texto::CompEmisorParticulas,
        DimensionesComponente::Ambas, "",
        kIconoGenerico,
        [](GameObject&) {
            return std::unique_ptr<Component>(new EmisorParticulas());
        },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(
                new SettingsEmisorParticulas(o));
        });
    // Efecto de pantalla (postproceso con un shader del proyecto): fijo en una
    // camara o en una zona del mundo. Un objeto puede tener varios.
    add("EfectoPantalla", Texto::CompEfectoPantalla, DimensionesComponente::Ambas, "",
        kIconoCamara,
        [](GameObject&) { return std::unique_ptr<Component>(new EfectoPantalla()); },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            return std::unique_ptr<SettingsComponent>(new SettingsEfectoPantalla(o, ctx.editor));
        });
    items_.back().permiteMultiples = true;
    // Animador de Transform (keyframes 3D/2D por clip JSON).
    add("AnimadorTransform", Texto::CompAnimadorTransform,
        DimensionesComponente::Ambas, "",
        kIconoAnimacion,
        [](GameObject&) {
            return std::unique_ptr<Component>(new AnimadorTransform());
        },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(
                new SettingsAnimadorTransform(o));
        });
    // Animador esqueletico (skinning GPU + clips importados con Assimp).
    add("AnimadorEsqueletico", Texto::CompAnimadorEsqueletico,
        DimensionesComponente::TresD, "",
        kIconoAnimacion,
        [](GameObject&) {
            return std::unique_ptr<Component>(new AnimadorEsqueletico());
        },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(
                new SettingsAnimadorEsqueletico(o));
        });
    // Socket de hueso (adjunta el Transform local a un hueso del padre).
    add("SocketHueso", Texto::CompSocketHueso,
        DimensionesComponente::TresD, "",
        kIconoAnimacion,
        [](GameObject&) {
            return std::unique_ptr<Component>(new SocketHueso());
        },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(
                new SettingsSocketHueso(o));
        });
    add("InterfaceComponent", Texto::CompInterfazHtml,
        DimensionesComponente::Ambas, "",
        kIconoInterfaz,
        [](GameObject&) {
            return std::unique_ptr<Component>(new InterfaceComponent());
        },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(new SettingsInterface(o));
        });
    items_.back().permiteMultiples = true;
    // Componente unificado que agrupa capas Nativa, Web y Kotlin UI.
    add("InterfazGrafica", Texto::CompInterfazGrafica,
        DimensionesComponente::Ambas, "",
        kIconoInterfazNativa,
        [](GameObject&) {
            return std::unique_ptr<Component>(new InterfazGrafica());
        },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(
                new SettingsInterfazGrafica(o));
        });
    items_.back().permiteMultiples = true;

    // Canvas: el objeto con Canvas es la raiz de una interfaz; sus elementos
    // son objetos hijos con un rectangulo y un componente visual.
    add("Canvas", Texto::CompCanvas, DimensionesComponente::Ambas, kSubmenuInterfaz,
        kIconoCanvas,
        [](GameObject&) { return std::unique_ptr<Component>(new Canvas()); },
        [](Component*, GameObject* o, const ContextoPanel& ctx) {
            return std::unique_ptr<SettingsComponent>(new SettingsCanvas(o, ctx.editor));
        });
    auto exigeCanvas = [](GameObject& o) { return canvasQueContiene(o) != nullptr; };
    const char* kRequisitoCanvas = "necesita un Canvas en el objeto o en uno de sus padres";
    add("RectTransformUI", Texto::CompRectTransformUI, DimensionesComponente::Ambas,
        kSubmenuInterfaz, kIconoRectUI,
        [](GameObject&) { return std::unique_ptr<Component>(new RectTransformUI()); },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(new SettingsRectTransformUI(o));
        },
        exigeCanvas, "", kRequisitoCanvas);
    add("ImagenUI", Texto::CompImagenUI, DimensionesComponente::Ambas, kSubmenuInterfaz,
        kIconoImagenUI,
        [](GameObject&) { return std::unique_ptr<Component>(new ImagenUI()); },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(new SettingsImagenUI(o));
        },
        exigeCanvas, "", kRequisitoCanvas);
    add("PanelUI", Texto::CompPanelUI, DimensionesComponente::Ambas, kSubmenuInterfaz,
        kIconoPanelUI,
        [](GameObject&) { return std::unique_ptr<Component>(new PanelUI()); },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(new SettingsPanelUI(o));
        },
        exigeCanvas, "", kRequisitoCanvas);
    add("TextoUI", Texto::CompTextoUI, DimensionesComponente::Ambas, kSubmenuInterfaz,
        kIconoTextoUI,
        [](GameObject&) { return std::unique_ptr<Component>(new TextoUI()); },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(new SettingsTextoUI(o));
        },
        exigeCanvas, "", kRequisitoCanvas);
    add("BotonUI", Texto::CompBotonUI, DimensionesComponente::Ambas, kSubmenuInterfaz,
        kIconoBotonUI,
        [](GameObject&) { return std::unique_ptr<Component>(new BotonUI()); },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(new SettingsBotonUI(o));
        },
        exigeCanvas, "", kRequisitoCanvas);
    add("GrupoUI", Texto::CompGrupoUI, DimensionesComponente::Ambas, kSubmenuInterfaz,
        kIconoPanelUI,
        [](GameObject&) { return std::unique_ptr<Component>(new GrupoUI()); },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(new SettingsGrupoUI(o));
        },
        exigeCanvas, "", kRequisitoCanvas);
    add("DeslizadorUI", Texto::CompDeslizadorUI, DimensionesComponente::Ambas, kSubmenuInterfaz,
        kIconoBotonUI,
        [](GameObject&) { return std::unique_ptr<Component>(new DeslizadorUI()); },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(new SettingsDeslizadorUI(o));
        },
        exigeCanvas, "", kRequisitoCanvas);
    add("CasillaUI", Texto::CompCasillaUI, DimensionesComponente::Ambas, kSubmenuInterfaz,
        kIconoBotonUI,
        [](GameObject&) { return std::unique_ptr<Component>(new CasillaUI()); },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(new SettingsCasillaUI(o));
        },
        exigeCanvas, "", kRequisitoCanvas);
    add("DesplegableUI", Texto::CompDesplegableUI, DimensionesComponente::Ambas, kSubmenuInterfaz,
        kIconoBotonUI,
        [](GameObject&) { return std::unique_ptr<Component>(new DesplegableUI()); },
        [](Component*, GameObject* o, const ContextoPanel&) {
            return std::unique_ptr<SettingsComponent>(new SettingsDesplegableUI(o));
        },
        exigeCanvas, "", kRequisitoCanvas);
}

const CatalogoComponentes& CatalogoComponentes::instancia() {
    static const CatalogoComponentes catalogo;
    return catalogo;
}

const DescriptorComponente* CatalogoComponentes::buscar(
    const std::string& nombre) const {
    // El nombre se normaliza al simple (sin namespace y sin el prefijo de
    // class-key de MSVC) para que el mismo tipo se encuentre con el nombre
    // que se persistio en otra plataforma.
    const std::string normalizado = nombreSimpleTipo(nombre);
    for (const DescriptorComponente& d : items_) {
        if (d.nombre == normalizado ||
            (!d.alias.empty() && d.alias == normalizado))
            return &d;
    }
    return nullptr;
}

bool CatalogoComponentes::puedeAgregar(const GameObject& objeto,
                                       const std::string& tipo) const {
    const std::string normalizado = nombreSimpleTipo(tipo);
    const DescriptorComponente* d = buscar(normalizado);
    if (!d) return !objeto.hasComponent(normalizado);
    if (d->permiteMultiples) return true;
    if (d->esCollider) return objeto.getComponent<Collider>() == nullptr;
    return !objeto.hasComponent(d->nombre);
}
