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
// Pruebas headless del catalogo de componentes: es la tabla unica que declara,
// por componente, su dimension (2D/3D), sus requisitos, su creador y su panel.
// De ella dependen tanto ComponentFactory (carga de escenas/prefabs) como el
// menu "agregar componente" del inspector, asi que se verifica que:
//   - todo descriptor este completo (nombre, etiqueta y creador),
//   - no haya nombres repetidos,
//   - ComponentFactory cree desde el catalogo, tolerando el prefijo de MSVC y
//     el alias retrocompatible,
//   - los tipos desconocidos y los requisitos incumplidos devuelvan nullptr,
//   - el filtro por dimension y los submenus sean los esperados.
//
// Patron de autoria (ver Skills): CHECK definido en este archivo, sin
// dependencias de GUI, y salida final "OK/FALLOS: N comprobaciones".

#include <iostream>
#include <memory>
#include <string>

#include "../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Animador2D.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Tilemap.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Nucleo/CatalogoComponentes.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Colliders/CubeCollider.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Colliders/EsfereCollider.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfaceComponent.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfazGrafica.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Nucleo/ComponentFactory.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Scripting/Script.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Sombras/Sombras.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h"
#include "../FunshiEngineGL/src/Objetos/GameObject.h"
#include "../FunshiEngineGL/src/Objetos/GameObjectFactory.h"
#include "../FunshiEngineGL/src/Objetos/PortapapelesComponente.h"
#include "../FunshiEngineGL/src/Herramientas/TypeUtils.h"
#include <btBulletDynamicsCommon.h>
#include <cmath>
#include <thread>
#include <typeinfo>
#include <vector>

int total = 0;
int fallos = 0;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        ++total;                                                               \
        if (!(cond)) {                                                         \
            ++fallos;                                                          \
            std::cout << "  [FALLO] " << msg << std::endl;                     \
        }                                                                      \
    } while (0)

// Todo descriptor tiene los datos minimos para poder usarse desde la fabrica y
// desde el menu; los nombres son la clave de busqueda, asi que no se repiten.
void catalogoCompleto() {
    const auto& descriptores = CatalogoComponentes::instancia().descriptores();
    CHECK(!descriptores.empty(), "el catalogo tiene componentes registrados");

    bool todosConNombre = true;
    bool todosConEtiqueta = true;
    bool todosConCreador = true;
    for (const DescriptorComponente& d : descriptores) {
        if (d.nombre.empty()) todosConNombre = false;
        if (d.etiqueta.empty()) todosConEtiqueta = false;
        if (!d.crear) todosConCreador = false;
    }
    CHECK(todosConNombre, "todo descriptor tiene nombre");
    CHECK(todosConEtiqueta, "todo descriptor tiene etiqueta");
    CHECK(todosConCreador, "todo descriptor tiene creador");

    // Nombre visible traducible: cada componente tiene su Texto propio (no el
    // de respaldo) y la etiqueta es ese texto en el idioma base.
    bool todosConTexto = true;
    bool etiquetaEsElTextoBase = true;
    for (const DescriptorComponente& d : descriptores) {
        if (d.texto == Localizacion::Texto::Componente) todosConTexto = false;
        if (d.etiqueta != Localizacion::texto(0, d.texto)) etiquetaEsElTextoBase = false;
    }
    CHECK(todosConTexto, "todo descriptor tiene su nombre traducible");
    CHECK(etiquetaEsElTextoBase, "la etiqueta es el nombre en el idioma base");
    const DescriptorComponente* camara = CatalogoComponentes::instancia().buscar("CameraComponent");
    CHECK(camara && std::string(Localizacion::texto(1, camara->texto)) == "Camera",
          "el nombre visible no es el del tipo de C++ (CameraComponent -> Camera)");

    bool sinRepetidos = true;
    for (std::size_t i = 0; i < descriptores.size() && sinRepetidos; ++i) {
        for (std::size_t j = i + 1; j < descriptores.size(); ++j) {
            if (descriptores[i].nombre == descriptores[j].nombre) {
                sinRepetidos = false;
                break;
            }
        }
    }
    CHECK(sinRepetidos, "los nombres del catalogo son unicos");
}

// ComponentFactory::create() debe resolver todo tipo registrado, tolerar el
// prefijo que anteponia MSVC y el alias "Camera" -> "CameraComponent", y
// devolver nullptr ante un tipo ausente o un requisito incumplido.
void factoryCreaDesdeCatalogo() {
    auto obj = GameObjectFactory::createSimpleObject(nullptr);

    auto transform = ComponentFactory::create("Transform", *obj);
    CHECK(dynamic_cast<Transform*>(transform.get()) != nullptr,
          "factory crea Transform desde el catalogo");

    auto camara = ComponentFactory::create("Camera", *obj);
    CHECK(dynamic_cast<CameraComponent*>(camara.get()) != nullptr,
          "factory resuelve el alias Camera -> CameraComponent");

    auto conPrefijo = ComponentFactory::create("class Transform", *obj);
    CHECK(dynamic_cast<Transform*>(conPrefijo.get()) != nullptr,
          "factory tolera el prefijo 'class ' de MSVC");

    auto desconocido = ComponentFactory::create("NoExiste", *obj);
    CHECK(desconocido == nullptr, "un tipo desconocido no crea nada");

    // Entity siembra un Transform en el constructor, asi que el requisito del
    // colisionador se cumple ya en un objeto recien creado.
    auto collider = ComponentFactory::create("EsfereCollider", *obj);
    CHECK(dynamic_cast<EsfereCollider*>(collider.get()) != nullptr,
          "un colisionador con Transform se crea");

    auto rigidBodySinCollider = ComponentFactory::create("RigidBody", *obj);
    CHECK(rigidBodySinCollider == nullptr,
          "un RigidBody sin Collider no se crea");

    obj->addComponent(std::move(collider));
    auto rigidBody = ComponentFactory::create("RigidBody", *obj);
    CHECK(dynamic_cast<RigidBody*>(rigidBody.get()) != nullptr,
          "un RigidBody con Collider se crea");
}

// El filtro por dimension distingue lo propio del plano de lo propio de la
// profundidad y deja en "ambas" lo transversal.
void filtroDimensiones() {
    const auto& cat = CatalogoComponentes::instancia();

    const DescriptorComponente* transform = cat.buscar("Transform");
    CHECK(transform != nullptr, "Transform esta en el catalogo");
    CHECK(dimensionesIncluyen(transform->dimensiones, DimensionProyecto::DosD),
          "Transform aplica a 2D");
    CHECK(dimensionesIncluyen(transform->dimensiones, DimensionProyecto::TresD),
          "Transform aplica a 3D");

    const DescriptorComponente* modelo = cat.buscar("Model");
    CHECK(modelo != nullptr, "Model esta en el catalogo");
    CHECK(!dimensionesIncluyen(modelo->dimensiones, DimensionProyecto::DosD),
          "Model no se ofrece en 2D");
    CHECK(dimensionesIncluyen(modelo->dimensiones, DimensionProyecto::TresD),
          "Model si se ofrece en 3D");

    const DescriptorComponente* sprite = cat.buscar("SpriteRenderer");
    CHECK(sprite != nullptr, "SpriteRenderer esta en el catalogo");
    CHECK(dimensionesIncluyen(sprite->dimensiones, DimensionProyecto::DosD),
          "SpriteRenderer se ofrece en 2D");

    // Los colisionadores de volumen (esfera/cubo) y el RigidBody se reutilizan
    // en 2D restringiendo el cuerpo al plano; la malla sigue siendo solo 3D.
    const DescriptorComponente* collider = cat.buscar("EsfereCollider");
    CHECK(collider != nullptr, "EsfereCollider esta en el catalogo");
    CHECK(dimensionesIncluyen(collider->dimensiones, DimensionProyecto::DosD),
          "el colisionador de esfera se ofrece en 2D");
    CHECK(collider->submenu == "Add Collider",
          "los colisionadores se agrupan en su submenu");
    CHECK(collider->textoSubmenu == Localizacion::Texto::SubmenuColisionadores,
          "el submenu de colisionadores tiene nombre traducible");

    const DescriptorComponente* cubo = cat.buscar("CubeCollider");
    CHECK(cubo != nullptr &&
              dimensionesIncluyen(cubo->dimensiones, DimensionProyecto::DosD),
          "el colisionador de cubo se ofrece en 2D");

    const DescriptorComponente* malla = cat.buscar("MallaCollider");
    CHECK(malla != nullptr &&
              !dimensionesIncluyen(malla->dimensiones, DimensionProyecto::DosD),
          "el colisionador de malla sigue siendo solo 3D");

    const DescriptorComponente* body = cat.buscar("RigidBody");
    CHECK(body != nullptr &&
              dimensionesIncluyen(body->dimensiones, DimensionProyecto::DosD),
          "el RigidBody se ofrece en 2D");
}

// El modo 2D reutiliza el freeze por ejes del RigidBody: bloquea la posicion Z
// y las rotaciones X/Y sin pisar los freeze que el usuario ya haya fijado.
void restricciones2D() {
    auto obj = GameObjectFactory::createSimpleObject(nullptr);
    obj->addComponent(ComponentFactory::create("EsfereCollider", *obj));
    obj->addComponent(ComponentFactory::create("RigidBody", *obj));
    RigidBody* rb = obj->getComponent<RigidBody>();
    CHECK(rb != nullptr, "el objeto tiene RigidBody");

    // Freeze propio del usuario en un eje fuera del plano: debe sobrevivir.
    rb->fijarFreezePosicion(true, false, false);
    rb->fijarRestricciones2D();

    CHECK(rb->posicionCongelada(2), "2D bloquea la posicion Z");
    CHECK(rb->rotacionCongelada(0) && rb->rotacionCongelada(1),
          "2D bloquea las rotaciones X e Y");
    CHECK(rb->posicionCongelada(0),
          "2D conserva el freeze de posicion X que fijo el usuario");
    CHECK(!rb->rotacionCongelada(2), "2D deja libre la rotacion Z");

    // Un cuerpo nace sin ser sensor; el flag se puede alternar.
    CHECK(!rb->esSensor(), "un RigidBody no es sensor por defecto");
    rb->fijarSensor(true);
    CHECK(rb->esSensor(), "el RigidBody queda como sensor");
    rb->fijarSensor(false);
    CHECK(!rb->esSensor(), "el RigidBody deja de ser sensor");
}

// El requisito del catalogo coincide con el del creador: el Transform que
// siembra Entity lo cumple; el Collider que pide RigidBody hay que agregarlo.
void requisitos() {
    auto obj = GameObjectFactory::createSimpleObject(nullptr);

    const DescriptorComponente* collider =
        CatalogoComponentes::instancia().buscar("EsfereCollider");
    CHECK(collider != nullptr && collider->prerequisito != nullptr,
          "el colisionador declara su requisito");
    CHECK(collider->prerequisito(*obj),
          "el Transform sembrado por Entity cumple el requisito del colisionador");

    const DescriptorComponente* rigidBody =
        CatalogoComponentes::instancia().buscar("RigidBody");
    CHECK(rigidBody != nullptr && rigidBody->prerequisito != nullptr,
          "el RigidBody declara su requisito");
    CHECK(!rigidBody->prerequisito(*obj),
          "sin Collider el requisito del RigidBody no se cumple");

    obj->addComponent(ComponentFactory::create("EsfereCollider", *obj));
    CHECK(rigidBody->prerequisito(*obj),
          "con Collider el requisito del RigidBody se cumple");
}

// El animador es propio del plano, exige un SpriteRenderer hermano y su
// onUpdate recorre la grilla escribiendo la region UV del sprite.
void animador2D() {
    const auto& cat = CatalogoComponentes::instancia();
    const DescriptorComponente* anim = cat.buscar("Animador2D");
    CHECK(anim != nullptr, "Animador2D esta en el catalogo");
    CHECK(dimensionesIncluyen(anim->dimensiones, DimensionProyecto::DosD),
          "Animador2D aplica a 2D");
    CHECK(!dimensionesIncluyen(anim->dimensiones, DimensionProyecto::TresD),
          "Animador2D no se ofrece en 3D");

    auto sinSprite = GameObjectFactory::createSimpleObject(nullptr);
    CHECK(anim->prerequisito != nullptr && !anim->prerequisito(*sinSprite),
          "sin SpriteRenderer el requisito del Animador2D no se cumple");
    CHECK(ComponentFactory::create("Animador2D", *sinSprite) == nullptr,
          "sin SpriteRenderer el Animador2D no se crea");

    auto obj = GameObjectFactory::createSimpleObject(nullptr);
    obj->addComponent(ComponentFactory::create("SpriteRenderer", *obj));
    CHECK(anim->prerequisito(*obj),
          "con SpriteRenderer el requisito del Animador2D se cumple");
    obj->addComponent(ComponentFactory::create("Animador2D", *obj));

    Animador2D* a = obj->getComponent<Animador2D>();
    SpriteRenderer* s = obj->getComponent<SpriteRenderer>();
    CHECK(a != nullptr && s != nullptr, "el objeto tiene Animador2D y sprite");

    a->setColumnas(2);
    a->setFilas(2);
    a->setFps(1.0f);
    a->setPrimerFrame(0);
    a->setUltimoFrame(-1);
    CHECK(a->getTotalFrames() == 4, "la grilla 2x2 tiene 4 fotogramas");

    // Primer fotograma: esquina superior izquierda de la planilla.
    a->onUpdate(*obj, 0.0f);
    CHECK(s->getUvRect()[0] == 0.0f && s->getUvRect()[1] == 0.0f &&
              s->getUvRect()[2] == 0.5f && s->getUvRect()[3] == 0.5f,
          "el primer fotograma recorta la esquina 0,0");

    // Un paso de 1/fps avanza una celda (fila 0, columna 1).
    a->onUpdate(*obj, 1.0f);
    CHECK(s->getUvRect()[0] == 0.5f && s->getUvRect()[1] == 0.0f,
          "el segundo fotograma recorta la columna 1");

    // Bucle: tras el ultimo vuelve al primero.
    a->onUpdate(*obj, 1.0f);
    a->onUpdate(*obj, 1.0f);
    CHECK(s->getUvRect()[0] == 0.5f && s->getUvRect()[1] == 0.5f,
          "el cuarto fotograma recorta la esquina 1,1");
    a->onUpdate(*obj, 1.0f);
    CHECK(s->getUvRect()[0] == 0.0f && s->getUvRect()[1] == 0.0f,
          "con bucle, tras el ultimo vuelve al primero");

    // Sin bucle, se detiene en el ultimo fotograma.
    a->setBucle(false);
    a->reiniciar();
    a->onUpdate(*obj, 1.0f);
    a->onUpdate(*obj, 1.0f);
    a->onUpdate(*obj, 1.0f);
    a->onUpdate(*obj, 1.0f);
    CHECK(s->getUvRect()[0] == 0.5f && s->getUvRect()[1] == 0.5f,
          "sin bucle la animacion se detiene en el ultimo fotograma");
}

// Las sombras se agregan al objeto de la luz: sin luz no se crean, y con luz
// se crean. El componente es propio (no una propiedad de Light) porque el
// formato binario de los componentes no tiene versionado.
void sombras() {
    const auto& cat = CatalogoComponentes::instancia();
    const DescriptorComponente* sombras = cat.buscar("Sombras");
    CHECK(sombras != nullptr, "Sombras esta en el catalogo");
    CHECK(dimensionesIncluyen(sombras->dimensiones, DimensionProyecto::TresD),
          "Sombras se ofrece en 3D");
    CHECK(!dimensionesIncluyen(sombras->dimensiones, DimensionProyecto::DosD),
          "Sombras no se ofrece en 2D");

    auto sinLuz = GameObjectFactory::createSimpleObject(nullptr);
    CHECK(sombras->prerequisito != nullptr && !sombras->prerequisito(*sinLuz),
          "sin luz el requisito de Sombras no se cumple");
    CHECK(ComponentFactory::create("Sombras", *sinLuz) == nullptr,
          "sin luz el componente de sombras no se crea");

    auto conLuz = GameObjectFactory::createSimpleObject(nullptr);
    conLuz->addComponent(ComponentFactory::create("Light", *conLuz));
    CHECK(sombras->prerequisito(*conLuz),
          "con luz el requisito de Sombras se cumple");
    auto creado = ComponentFactory::create("Sombras", *conLuz);
    auto* componente = dynamic_cast<Sombras*>(creado.get());
    CHECK(componente != nullptr, "con luz el componente de sombras se crea");
    CHECK(componente && componente->getResolucion() > 0,
          "el componente de sombras nace con mapa");
}

// Las propiedades de la escena viven solo en la raiz: el menu "Agregar
// componente" no las ofrece, pero la carga de una escena si las crea.
void propiedadesEscenaSoloEnRaiz() {
    const auto& cat = CatalogoComponentes::instancia();
    const DescriptorComponente* props = cat.buscar("PropiedadesEscena");
    CHECK(props != nullptr, "las propiedades de la escena estan en el catalogo");
    CHECK(props && props->soloRaiz, "las propiedades de la escena son solo de la raiz");
    int soloRaiz = 0;
    for (const DescriptorComponente& d : cat.descriptores())
        if (d.soloRaiz) ++soloRaiz;
    CHECK(soloRaiz == 1, "ningun otro componente queda fuera del menu");
    auto raiz = GameObjectFactory::createSimpleObject(nullptr);
    CHECK(ComponentFactory::create("PropiedadesEscena", *raiz) != nullptr,
          "la carga de una escena puede crear sus propiedades");
}

void unicidadComponentesYColliders() {
    const auto& cat = CatalogoComponentes::instancia();
    auto contar = [](GameObject& obj, const std::string& tipo) {
        int n = 0;
        ListaDE<Component*>* comps = obj.getComponents();
        if (!comps || comps->isEmpty()) return 0;
        for (auto* p = comps->first(); p; p = (p != comps->last()) ? comps->next(p) : nullptr) {
            if (p->getElement() && nombreSimpleTipo(typeid(*p->getElement())) == tipo) ++n;
        }
        return n;
    };

    // Solo Script, InterfaceComponent, InterfazGrafica y EfectoPantalla (varios
    // efectos en el mismo objeto o zona) permiten multiples.
    for (const DescriptorComponente& d : cat.descriptores()) {
        const bool esperado = d.nombre == "Script" ||
                              d.nombre == "InterfaceComponent" ||
                              d.nombre == "InterfazGrafica" ||
                              d.nombre == "EfectoPantalla";
        CHECK(d.permiteMultiples == esperado,
              "permiteMultiples coincide con la politica para " + d.nombre);
    }

    auto obj = GameObjectFactory::createSimpleObject(nullptr);
    CHECK(obj->addComponent(ComponentFactory::create("Tilemap", *obj)),
          "Entity::addComponent devuelve true al agregar el primer Tilemap");
    CHECK(!cat.puedeAgregar(*obj, "Tilemap"), "no permite agregar un segundo Tilemap");
    CHECK(!obj->addComponent(ComponentFactory::create("Tilemap", *obj)),
          "Entity::addComponent devuelve false al rechazar el segundo Tilemap");
    CHECK(contar(*obj, "Tilemap") == 1, "Entity::addComponent rechaza el segundo Tilemap");
    CHECK(!obj->addComponent(std::unique_ptr<Component>()),
          "Entity::addComponent devuelve false con un componente nulo");
    Component* tilemapPropio = obj->getComponentByName("Tilemap");
    CHECK(tilemapPropio && !obj->addComponent(tilemapPropio) &&
              obj->getComponentByName("Tilemap") == tilemapPropio &&
              contar(*obj, "Tilemap") == 1,
          "Entity::addComponent con un puntero que ya tiene no lo toca");

    // Multiples Script e interfaces si estan permitidos.
    obj->addComponent(ComponentFactory::create("Script", *obj));
    CHECK(obj->addComponent(ComponentFactory::create("Script", *obj)),
          "Entity::addComponent devuelve true con un segundo Script");
    CHECK(contar(*obj, "Script") == 2, "un objeto admite multiples Script");

    obj->addComponent(ComponentFactory::create("InterfaceComponent", *obj));
    obj->addComponent(ComponentFactory::create("InterfaceComponent", *obj));
    CHECK(contar(*obj, "InterfaceComponent") == 2,
          "un objeto admite multiples InterfaceComponent");

    obj->addComponent(ComponentFactory::create("InterfazGrafica", *obj));
    obj->addComponent(ComponentFactory::create("InterfazGrafica", *obj));
    CHECK(contar(*obj, "InterfazGrafica") == 2,
          "un objeto admite multiples InterfazGrafica");

    // A lo sumo un Collider total (ni repetido ni combinado con otro Collider).
    obj->addComponent(ComponentFactory::create("CubeCollider", *obj));
    CHECK(!cat.puedeAgregar(*obj, "CubeCollider"),
          "no permite un segundo CubeCollider");
    CHECK(!cat.puedeAgregar(*obj, "EsfereCollider"),
          "no permite agregar EsfereCollider si ya existe CubeCollider");
    CHECK(!cat.puedeAgregar(*obj, "TilemapCollider"),
          "no permite agregar TilemapCollider si ya existe CubeCollider");
    CHECK(!obj->addComponent(ComponentFactory::create("EsfereCollider", *obj)),
          "Entity::addComponent devuelve false al rechazar un segundo Collider");
    CHECK(contar(*obj, "CubeCollider") == 1 && contar(*obj, "EsfereCollider") == 0,
          "Entity::addComponent rechaza un segundo Collider de otro tipo");

    // Radio dinamico: setRadio invalida y reconstruye la shape de inmediato.
    auto objEsfera = GameObjectFactory::createSimpleObject(nullptr);
    objEsfera->addComponent(ComponentFactory::create("EsfereCollider", *objEsfera));
    auto* esfera = objEsfera->getComponent<EsfereCollider>();
    CHECK(esfera != nullptr, "objeto de prueba tiene EsfereCollider");
    if (esfera) {
        auto* s1 = dynamic_cast<btSphereShape*>(esfera->getCollisionShape());
        CHECK(s1 != nullptr && std::fabs(s1->getRadius() - 5.0f) < 1e-3f,
              "shape inicial de esfera tiene radio 5");
        esfera->setRadio(2.25f);
        auto* s2 = dynamic_cast<btSphereShape*>(esfera->getCollisionShape());
        CHECK(s2 != nullptr && std::fabs(s2->getRadius() - 2.25f) < 1e-3f,
              "setRadio actualiza la shape de EsfereCollider al instante");
    }
}

void portapapelesCopiarYPegarComponentes() {
    auto& clip = PortapapelesComponente::instancia();
    clip.limpiar();

    auto origen = GameObjectFactory::createSimpleObject(nullptr);
    origen->getComponent<Transform>()->setTranslatef(10.0f, 20.0f, 30.0f);
    origen->addComponent(ComponentFactory::create("CubeCollider", *origen));
    auto* colOrigen = origen->getComponent<CubeCollider>();
    colOrigen->setRadio(3.5f);
    colOrigen->setVisibleEnEscena(true);

    CHECK(clip.copiar(*colOrigen), "copiar CubeCollider al portapapeles");
    CHECK(clip.tieneDatos() && clip.tipo() == "CubeCollider",
          "el portapapeles registra tipo y bytes del componente");

    auto destino = GameObjectFactory::createSimpleObject(nullptr);
    destino->getComponent<Transform>()->setTranslatef(50.0f, 60.0f, 70.0f);
    CHECK(clip.puedePegarComoNuevo(*destino),
          "destino sin collider puede pegar CubeCollider como nuevo");
    auto copia = clip.crearCopiaPara(*destino);
    CHECK(copia != nullptr, "crearCopiaPara instancia el CubeCollider");
    destino->addComponent(std::move(copia));

    auto* colDestino = destino->getComponent<CubeCollider>();
    CHECK(colDestino != nullptr && std::fabs(colDestino->getRadio() - 3.5f) < 1e-3f &&
              colDestino->estaVisibleEnEscena(),
          "pegar CubeCollider conserva radio y visibilidad");
    const float* posDestino = destino->getComponent<Transform>()->getTranslatef();
    CHECK(std::fabs(posDestino[0] - 50.0f) < 1e-3f &&
              std::fabs(posDestino[1] - 60.0f) < 1e-3f &&
              std::fabs(posDestino[2] - 70.0f) < 1e-3f,
          "pegar un Collider no sobrescribe el Transform del objeto destino");

    // No se puede pegar como nuevo una segunda vez, pero si pegar valores.
    CHECK(!clip.puedePegarComoNuevo(*destino),
          "no permite pegar un segundo Collider como nuevo en destino");
    colOrigen->setRadio(7.25f);
    CHECK(clip.copiar(*colOrigen), "recopiar CubeCollider con radio 7.25");
    CHECK(clip.pegarValoresEn(*colDestino, *destino),
          "pegar valores sobrescribe el CubeCollider existente");
    CHECK(std::fabs(colDestino->getRadio() - 7.25f) < 1e-3f,
          "el radio del CubeCollider destino quedo actualizado a 7.25");

    // Script si permite pegar varias veces como nuevo.
    auto scriptOrig = std::make_unique<Script>();
    scriptOrig->setNombreComponente("JugadorControl");
    scriptOrig->setDllPath("Scripts/Jugador.cpp");
    Script* sPtr = scriptOrig.get();
    origen->addComponent(std::move(scriptOrig));
    CHECK(clip.copiar(*sPtr), "copiar Script al portapapeles");
    CHECK(clip.puedePegarComoNuevo(*destino), "primer pegado de Script permitido");
    destino->addComponent(clip.crearCopiaPara(*destino));
    CHECK(clip.puedePegarComoNuevo(*destino), "segundo pegado de Script permitido");
    destino->addComponent(clip.crearCopiaPara(*destino));
    int scriptsEnDestino = 0;
    for (auto* p = destino->getComponents()->first(); p;
         p = (p != destino->getComponents()->last()) ? destino->getComponents()->next(p) : nullptr) {
        if (auto* sc = dynamic_cast<Script*>(p->getElement())) {
            if (sc->getNombreComponente() == "JugadorControl") ++scriptsEnDestino;
        }
    }
    CHECK(scriptsEnDestino == 2, "pegar Script dos veces crea dos copias independientes");

    // PropiedadesEscena (soloRaiz) no se copia al portapapeles.
    auto props = ComponentFactory::create("PropiedadesEscena", *origen);
    CHECK(props != nullptr && !clip.copiar(*props),
          "PropiedadesEscena (soloRaiz) no se puede copiar");
    clip.limpiar();
}

// Nombre persistido de cada tipo del catalogo (I4): es el que el serializer
// escribe en FOB2 y el que hasComponent/getComponentByName comparan. Se fija
// la lista completa, byte a byte, para que ningun cambio en el calculo del
// nombre (cache, normalizacion) altere lo que se guarda.
void nombresPersistidosDelCatalogo() {
    static const char* const kEsperados[] = {
        "Transform", "Color", "CameraComponent", "Material", "Materiales",
        "Light", "Model", "Grid", "Skybox", "PropiedadesEscena", "Terreno",
        "Sombras", "SpriteRenderer", "Animador2D", "Tilemap", "EsfereCollider",
        "CubeCollider", "CapsuleCollider", "MallaCollider", "TilemapCollider",
        "TerrenoCollider", "RigidBody", "Script", "AudioSource", "Musica",
        "EmisorParticulas", "EfectoPantalla", "AnimadorTransform",
        "AnimadorEsqueletico", "SocketHueso", "InterfaceComponent",
        "InterfazGrafica", "Canvas", "RectTransformUI", "ImagenUI", "PanelUI",
        "TextoUI", "BotonUI", "GrupoUI", "DeslizadorUI", "CasillaUI",
        "DesplegableUI",
    };
    const std::size_t cantidadEsperada = sizeof(kEsperados) / sizeof(kEsperados[0]);
    const auto& descriptores = CatalogoComponentes::instancia().descriptores();
    CHECK(descriptores.size() == cantidadEsperada,
          "el catalogo tiene la cantidad de tipos fijada");

    // Objeto que cumple todos los requisitos de creacion (luz, sprite,
    // tilemap, terreno, collider y canvas). Vive mas que los objetos de cada
    // tipo porque algunos componentes guardan punteros a el.
    auto proveedor = GameObjectFactory::createSimpleObject(nullptr);
    for (const char* requisito :
         {"Light", "SpriteRenderer", "Tilemap", "Terreno", "EsfereCollider", "Canvas"}) {
        proveedor->addComponent(ComponentFactory::create(requisito, *proveedor));
    }

    std::vector<const std::type_info*> tipos;
    for (std::size_t i = 0; i < descriptores.size(); ++i) {
        const DescriptorComponente& d = descriptores[i];
        const std::string esperado = i < cantidadEsperada ? kEsperados[i] : "";
        CHECK(d.nombre == esperado, "nombre del catalogo fijado: " + d.nombre);

        std::unique_ptr<Component> componente = d.crear(*proveedor);
        CHECK(componente != nullptr, "el catalogo crea " + d.nombre);
        if (!componente) continue;
        Component* crudo = componente.get();
        tipos.push_back(&typeid(*crudo));

        const std::string simple = nombreSimpleTipo(typeid(*crudo));
        CHECK(simple == esperado, "nombre persistido byte a byte de " + d.nombre);
        CHECK(simple == demangle(typeid(*crudo).name()),
              "el nombre simple coincide con el demangle de " + d.nombre);
        CHECK(nombreSimpleTipo(typeid(*crudo)) == simple,
              "el nombre simple es estable entre llamadas para " + d.nombre);
        CHECK(&nombreSimpleTipo(typeid(*crudo)) == &nombreSimpleTipo(typeid(*crudo)),
              "el nombre simple sale de la cache sin copiarse para " + d.nombre);
        CHECK(nombreSimpleTipo(std::string(typeid(*crudo).name())) == simple,
              "el nombre simple por type_info y por nombre crudo coinciden para " +
                  d.nombre);

        // Transform ya viene sembrado en el objeto nuevo.
        auto objeto = GameObjectFactory::createSimpleObject(nullptr);
        Component* buscado = crudo;
        if (d.nombre == "Transform") {
            buscado = objeto->getComponent<Transform>();
        } else {
            objeto->addComponent(std::move(componente));
        }
        CHECK(objeto->hasComponent(d.nombre), "hasComponent por nombre simple: " + d.nombre);
        CHECK(objeto->getComponentByName(d.nombre) == buscado,
              "getComponentByName devuelve el componente: " + d.nombre);
        const GameObject& constante = *objeto;
        CHECK(constante.getComponentByName(d.nombre) == buscado,
              "getComponentByName const devuelve el componente: " + d.nombre);
        CHECK(!objeto->hasComponent("class " + d.nombre),
              "hasComponent no acepta el prefijo de class-key: " + d.nombre);
        CHECK(objeto->getComponentByName("::" + d.nombre) == nullptr,
              "getComponentByName compara el nombre exacto: " + d.nombre);
    }
    CHECK(tipos.size() == cantidadEsperada, "se crearon todos los tipos del catalogo");

    auto vacio = GameObjectFactory::createSimpleObject(nullptr);
    CHECK(!vacio->hasComponent("Light"), "hasComponent es falso sin el componente");
    CHECK(vacio->getComponentByName("") == nullptr,
          "getComponentByName con nombre vacio no encuentra nada");

    // Consultas concurrentes desde otros hilos (exportacion, tareas de
    // scripts): todos ven el mismo nombre para cada tipo.
    std::vector<std::thread> hilos;
    std::vector<int> errores(4, 0);
    for (int h = 0; h < 4; ++h) {
        hilos.emplace_back([&tipos, &errores, h] {
            for (int vuelta = 0; vuelta < 200; ++vuelta) {
                for (std::size_t i = 0; i < tipos.size(); ++i) {
                    if (nombreSimpleTipo(*tipos[i]) != kEsperados[i]) ++errores[h];
                }
            }
        });
    }
    for (std::thread& hilo : hilos) hilo.join();
    bool sinErrores = true;
    for (int e : errores) sinErrores = sinErrores && e == 0;
    CHECK(sinErrores, "el nombre simple es el mismo desde varios hilos");
}

int main() {
    catalogoCompleto();
    propiedadesEscenaSoloEnRaiz();
    factoryCreaDesdeCatalogo();
    filtroDimensiones();
    requisitos();
    restricciones2D();
    animador2D();
    sombras();
    unicidadComponentesYColliders();
    portapapelesCopiarYPegarComponentes();
    nombresPersistidosDelCatalogo();

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
