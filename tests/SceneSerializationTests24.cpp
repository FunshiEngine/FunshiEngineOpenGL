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
// Snapshot de Play: lo que se guarda al entrar en Play y lo que vuelve al
// pulsar Stop o Reset. El snapshot es el indice SceneBBDDObjetos.txt y un
// ObjectN<id>.db FOB2 por objeto, con la carpeta que arma el editor
// (<carpeta>/SceneBBDDObjetos.txt y <carpeta>/Scene/). Se fijan los bytes, la
// reasignacion de ids 0 en la escena viva al guardar y que la escena
// restaurada tiene los mismos objetos, jerarquia y componentes.
#include "SceneSerializationTestsDetalle.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Audio/Musica.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Grid.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h"
#include "../FunshiEngineGL/src/Scenes/GameScene.h"

#include <cstring>
#include <map>
#include <typeinfo>

namespace {

// Carpeta del snapshot con la misma forma que la del editor.
struct CarpetaSnapshot {
    TempPruebas::CarpetaPrueba carpeta;
    std::string binarios; // <carpeta>/Scene: prefijo de save() y semiPath de load()
    std::string indice;   // <carpeta>/SceneBBDDObjetos.txt

    explicit CarpetaSnapshot(const char* nombre) : carpeta(nombre) {
        std::error_code ec;
        fs::create_directories(carpeta.ruta() / "Scene", ec);
        binarios = (carpeta.ruta() / "Scene").string();
        indice = (carpeta.ruta() / "SceneBBDDObjetos.txt").string();
    }

    // Archivos del snapshot por ruta relativa ("SceneBBDDObjetos.txt",
    // "Scene/ObjectN3.db", ...) con sus bytes.
    std::map<std::string, std::string> leer() const {
        std::map<std::string, std::string> archivos;
        std::error_code ec;
        for (const auto& entrada : fs::recursive_directory_iterator(carpeta.ruta(), ec)) {
            if (!entrada.is_regular_file()) continue;
            std::ifstream in(entrada.path(), std::ios::binary);
            archivos[fs::relative(entrada.path(), carpeta.ruta()).generic_string()] =
                std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }
        return archivos;
    }
};

// Lo observable de un objeto restaurado: id, nombre, tag, estado, id del
// padre y los tipos de sus componentes en orden.
struct ResumenObjeto {
    int id = 0;
    std::string nombre;
    std::string tag;
    bool activo = true;
    int idPadre = -1;
    std::vector<std::string> componentes;

    bool operator==(const ResumenObjeto& otro) const {
        return id == otro.id && nombre == otro.nombre && tag == otro.tag &&
               activo == otro.activo && idPadre == otro.idPadre &&
               componentes == otro.componentes;
    }
};

void resumirDesde(Entity* nodo, std::vector<ResumenObjeto>& salida) {
    auto* objeto = dynamic_cast<GameObject*>(nodo);
    if (!objeto) return;
    ResumenObjeto r;
    r.id = objeto->getId();
    r.nombre = objeto->inputName;
    r.tag = objeto->getTag();
    r.activo = objeto->getState();
    auto* padre = dynamic_cast<GameObject*>(objeto->getParentEntity());
    r.idPadre = padre ? padre->getId() : -1;
    if (auto* lista = objeto->getComponents(); lista && !lista->isEmpty()) {
        for (auto* p = lista->first(); p != nullptr;
             p = (p != lista->last()) ? lista->next(p) : nullptr) {
            Component* c = p->getElement();
            r.componentes.push_back(c ? typeid(*c).name() : "");
        }
    }
    salida.push_back(std::move(r));
    for (Entity* hijo : nodo->getChildEntities()) resumirDesde(hijo, salida);
}

// Lo que deja una restauracion: los componentes vuelven en el orden en que se
// escriben, con RigidBody y PropiedadesEscena al final de cada objeto.
std::vector<ResumenObjeto> enOrdenDeEscritura(std::vector<ResumenObjeto> objetos) {
    const std::string rigido = typeid(RigidBody).name();
    for (ResumenObjeto& o : objetos) {
        std::stable_partition(o.componentes.begin(), o.componentes.end(),
                              [&](const std::string& tipo) {
                                  return tipo != rigido &&
                                         tipo.find("PropiedadesEscena") == std::string::npos;
                              });
    }
    return objetos;
}

// La escena en preorden desde la raiz.
std::vector<ResumenObjeto> resumir(SceneRegistry& registro) {
    std::vector<ResumenObjeto> salida;
    if (registro.getRoot()) resumirDesde(registro.getRoot(), salida);
    return salida;
}

GameObject* nuevoHijo(EditorController& editor, GameObject* padre, const char* nombre) {
    return editor.createGameObject(GameObjectFactory::createSimpleObject(padre, nombre), padre);
}

// Escena con varios tipos de componentes y cuatro niveles de jerarquia: un
// objeto inactivo, un nombre que no entra en los 25 bytes historicos (trailer
// NAM1), tags y un hijo que queda con id 0 (se reasigna al guardar).
// Devuelve ese hijo.
GameObject* armarEscenaDePlay(SceneRegistry& registro, EditorController& editor) {
    GameObject* raiz = registro.getRoot();

    GameObject* jugador = nuevoHijo(editor, raiz, "Jugador");
    jugador->setTag("jugador");
    jugador->getComponent<Transform>()->setTranslatef(1.5f, -2.0f, 3.25f);
    jugador->getComponent<Transform>()->setRotatef(30.0f, 0.0f, 1.0f, 0.0f);
    auto color = std::make_unique<Color>();
    color->setColor(0.2f, 0.6f, 0.9f);
    jugador->addComponent(std::move(color));
    auto audio = std::make_unique<AudioSource>();
    audio->setRutaClip("Audio/paso.wav");
    audio->setEspacial(true);
    jugador->addComponent(std::move(audio));
    auto script = std::make_unique<Script>();
    script->setDllPath("Scripts/Jugador.cpp");
    jugador->addComponent(std::move(script));

    GameObject* cuerpo = nuevoHijo(editor, jugador, "Cuerpo");
    auto esfera = std::make_unique<EsfereCollider>(0.75f, cuerpo->getComponent<Transform>(), cuerpo);
    EsfereCollider* pEsfera = esfera.get();
    editor.addComponent(cuerpo, std::move(esfera));
    auto rigido = std::make_unique<RigidBody>(pEsfera, 2.0f);
    rigido->fijarFreezePosicion(true, false, true);
    editor.addComponent(cuerpo, std::move(rigido));
    auto material = std::make_unique<Material>();
    material->setDiffuse(0.1f, 0.2f, 0.3f);
    material->setShininess(12.0f);
    cuerpo->addComponent(std::move(material));

    GameObject* ojo = nuevoHijo(editor, cuerpo, "OjoConUnNombreMasLargoQueVeinticincoBytes");
    ojo->setTag("camara");
    auto camara = std::make_unique<CameraComponent>();
    camara->setPintar(true);
    ojo->addComponent(std::move(camara));

    GameObject* chispas = nuevoHijo(editor, ojo, "Chispas");
    auto emisor = std::make_unique<EmisorParticulas>();
    emisor->setDireccion(0.0f, 1.0f, 0.0f);
    emisor->setTexturaParticula("Texturas/chispa.png");
    chispas->addComponent(std::move(emisor));

    GameObject* luz = nuevoHijo(editor, raiz, "Luz");
    auto foco = std::make_unique<Light>();
    foco->setDiffuse(0.4f, 0.5f, 0.6f);
    luz->addComponent(std::move(foco));
    auto musica = std::make_unique<Musica>();
    musica->anadirRuta("Audio/tema.ogg");
    luz->addComponent(std::move(musica));
    luz->setState(false);

    GameObject* hud = nuevoHijo(editor, raiz, "HUD");
    auto canvas = std::make_unique<Canvas>();
    canvas->datos().orden = 3;
    canvas->datos().factorFijo = 1.25f;
    hud->addComponent(std::move(canvas));
    auto sprite = std::make_unique<SpriteRenderer>();
    sprite->setFiltroCercano(true);
    hud->addComponent(std::move(sprite));

    GameObject* suelo = nuevoHijo(editor, raiz, "Suelo");
    auto caja = std::make_unique<CubeCollider>(4.0f, 0.5f, 4.0f,
                                               suelo->getComponent<Transform>(), suelo);
    editor.addComponent(suelo, std::move(caja));
    auto grilla = std::make_unique<Grid>();
    grilla->setTam(16.0f);
    suelo->addComponent(std::move(grilla));

    // Hijo con id 0: guardar el snapshot le asigna un id libre en la escena
    // viva antes de escribir su binario.
    GameObject* sinId = nuevoHijo(editor, hud, "SinId");
    sinId->setId(0);
    return sinId;
}

// Guarda la escena como lo hace el editor al entrar en Play, sin el aviso
// del id reasignado en la salida de la prueba. Devuelve lo que se aviso.
std::string guardarSnapshotEnDisco(SceneSerializer& serializador, const CarpetaSnapshot& dir) {
    std::ostringstream aviso;
    std::streambuf* previo = std::cerr.rdbuf(aviso.rdbuf());
    serializador.save(dir.binarios);
    std::cerr.rdbuf(previo);
    return aviso.str();
}

}  // namespace

void snapshotDePlayConBytesFijos() {
    SceneRegistry registro;
    EventBus eventos;
    AssetManager assets;
    EditorController editor(&registro, nullptr, &eventos, &assets);
    SceneSerializer serializador(&registro, &editor, &assets);
    GameObject* sinId = armarEscenaDePlay(registro, editor);

    // 1. Play: el snapshot se escribe y la escena viva queda sin hijos con
    //    id 0 (el hijo recibe un id libre y el indice por id lo encuentra).
    CarpetaSnapshot primero("funshi_snapshot_play_1");
    const std::string aviso = guardarSnapshotEnDisco(serializador, primero);
    CHECK(aviso.find("se reasigna id=") != std::string::npos,
          "guardar el snapshot avisa la reasignacion del hijo con id 0");
    CHECK(sinId->getId() != 0 && registro.getObjectByID(sinId->getId()) == sinId,
          "el hijo con id 0 recibe un id libre en la escena viva");
    const std::vector<ResumenObjeto> vivo = resumir(registro);
    CHECK(vivo.size() == 9u, "la escena tiene la raiz y 8 objetos: " << vivo.size());
    const std::vector<ResumenObjeto> esperado = enOrdenDeEscritura(vivo);

    const std::map<std::string, std::string> bytes = primero.leer();
    CHECK(GameScene::validarIndiceSnapshot(primero.indice, primero.binarios),
          "el snapshot escrito pasa la validacion del indice");
    const auto itIndice = bytes.find("SceneBBDDObjetos.txt");
    CHECK(itIndice != bytes.end() &&
              itIndice->second.rfind("# FUNSHI_SCENE_VERSION 2\nObjectN0.db\n=>\n", 0) == 0,
          "el indice empieza con la version y la raiz");
    std::size_t objetosFob2 = 0;
    for (const auto& [ruta, contenido] : bytes) {
        if (ruta.rfind("Scene/ObjectN", 0) != 0) continue;
        std::uint32_t magia = 0u;
        if (contenido.size() >= sizeof(magia))
            std::memcpy(&magia, contenido.data(), sizeof(magia));
        if (magia == 0x32424F46u) ++objetosFob2;
    }
    CHECK(objetosFob2 == vivo.size() && bytes.size() == vivo.size() + 1u,
          "el snapshot tiene el indice y un FOB2 por objeto: " << objetosFob2);

    // 2. Stop: la escena restaurada tiene los mismos objetos, ids, jerarquia,
    //    estado, tags y componentes que la escena viva al entrar en Play
    //    (los componentes en el orden en que se escriben).
    sinId = nullptr;
    CHECK(serializador.load(primero.indice, primero.binarios),
          "el snapshot se restaura completo");
    CHECK(resumir(registro) == esperado,
          "la escena restaurada es la que habia al entrar en Play");

    // 3. Un segundo Play sobre la escena restaurada escribe los mismos bytes.
    CarpetaSnapshot segundo("funshi_snapshot_play_2");
    guardarSnapshotEnDisco(serializador, segundo);
    CHECK(segundo.leer() == bytes,
          "volver a guardar la escena restaurada escribe los mismos bytes");

    // 4. Reset dos veces seguidas deja la misma escena.
    CHECK(serializador.load(segundo.indice, segundo.binarios) &&
              serializador.load(segundo.indice, segundo.binarios) &&
              resumir(registro) == esperado,
          "restaurar dos veces el mismo snapshot deja la misma escena");
}

// Binario sobre flujos: cada objeto escrito con saveEntity en un flujo en
// memoria tiene los mismos bytes que su ObjectN<id>.db, y leerlo desde el
// flujo deja el mismo objeto que leerlo desde el archivo.
void binarioDeObjetoEnFlujoIgualQueEnArchivo() {
    SceneRegistry registro;
    EventBus eventos;
    AssetManager assets;
    EditorController editor(&registro, nullptr, &eventos, &assets);
    GameObject* sinId = armarEscenaDePlay(registro, editor);
    sinId->setId(registro.reservarSiguienteId());

    TempPruebas::CarpetaPrueba carpeta("funshi_binario_flujo");
    const std::string dir = carpeta.ruta().string();
    std::size_t iguales = 0;
    std::size_t objetos = 0;
    std::vector<GameObject*> todos;
    std::vector<Entity*> pendientes{registro.getRoot()};
    while (!pendientes.empty()) {
        Entity* nodo = pendientes.back();
        pendientes.pop_back();
        if (auto* objeto = dynamic_cast<GameObject*>(nodo)) todos.push_back(objeto);
        for (Entity* hijo : nodo->getChildEntities()) pendientes.push_back(hijo);
    }
    for (GameObject* objeto : todos) {
        ++objetos;
        std::ostringstream enMemoria;
        const bool okMemoria = objeto->saveEntity(enMemoria);
        const bool okArchivo = objeto->saveEntity(dir);
        std::ifstream in(carpeta.ruta() / ("ObjectN" + std::to_string(objeto->getId()) + ".db"),
                         std::ios::binary);
        const std::string enDisco((std::istreambuf_iterator<char>(in)),
                                  std::istreambuf_iterator<char>());
        if (okMemoria && okArchivo && !enDisco.empty() && enMemoria.str() == enDisco)
            ++iguales;
    }
    CHECK(objetos == 9u && iguales == objetos,
          "cada objeto escribe en memoria los mismos bytes que en su .db: "
              << iguales << " de " << objetos);

    // Leer desde el flujo y desde el archivo deja el mismo objeto.
    GameObject* ojo = nullptr;
    for (GameObject* objeto : todos)
        if (std::string(objeto->getName()) == "OjoConUnNombreMasLargoQueVeinticincoBytes")
            ojo = objeto;
    CHECK(ojo != nullptr, "la escena tiene el objeto con nombre largo");
    if (ojo) {
        std::ostringstream bytes;
        CHECK(ojo->saveEntity(bytes), "el objeto con nombre largo se escribe en memoria");
        GameObject desdeArchivo;
        desdeArchivo.setId(ojo->getId());
        GameObject desdeFlujo;
        std::istringstream entrada(bytes.str());
        CHECK(desdeArchivo.loadEntity(dir) && desdeFlujo.loadEntity(entrada),
              "el objeto se lee desde el archivo y desde el flujo");
        std::ostringstream releidoArchivo;
        std::ostringstream releidoFlujo;
        CHECK(desdeArchivo.saveEntity(releidoArchivo) && desdeFlujo.saveEntity(releidoFlujo) &&
                  releidoFlujo.str() == releidoArchivo.str() &&
                  releidoFlujo.str() == bytes.str(),
              "leer desde el flujo deja el mismo objeto que leer desde el archivo");
        CHECK(desdeFlujo.getId() == ojo->getId() && desdeFlujo.getTag() == "camara" &&
                  std::string(desdeFlujo.getName()) == ojo->getName(),
              "el objeto leido del flujo conserva id, tag y nombre largo");
    }

    // Binario con flujo externo: sin ruta ni archivos, y lo suelta al cerrar.
    std::ostringstream salida;
    Binario escritura(salida);
    CHECK(escritura.getPath().empty() && escritura.ofOpenBinary() &&
              escritura.getSalida() == &salida && escritura.salidaAbierta() &&
              escritura.getOfBinariFile() == nullptr,
          "Binario escribe en el flujo externo sin abrir archivos");
    escritura.ofCloseBinary();
    CHECK(escritura.getSalida() == nullptr && !escritura.salidaAbierta(),
          "cerrar el Binario suelta el flujo externo");
    std::istringstream lectura("x");
    Binario binLectura(lectura);
    CHECK(binLectura.ifOpenBinary() && binLectura.getEntrada() == &lectura &&
              binLectura.getIfBinariFile() == nullptr,
          "Binario lee del flujo externo sin abrir archivos");
    binLectura.ifCloseBinary();
    CHECK(binLectura.getEntrada() == nullptr, "cerrar el Binario suelta el flujo de lectura");

    // Un flujo en fallo no se escribe ni se lee.
    std::ostringstream rota;
    rota.setstate(std::ios::badbit);
    GameObject cualquiera;
    CHECK(!cualquiera.saveEntity(rota) && rota.str().empty(),
          "saveEntity con un flujo en fallo devuelve false sin escribir");
    std::istringstream vacia;
    vacia.setstate(std::ios::failbit);
    CHECK(!cualquiera.loadEntity(vacia), "loadEntity con un flujo en fallo devuelve false");
}
