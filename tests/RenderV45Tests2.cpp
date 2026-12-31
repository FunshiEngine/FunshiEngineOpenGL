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
// Pruebas headless de render-v45-tests (segunda unidad):
//   - MeshRenderer: las banderas de textura (uUseTexture, uUseSpecularMap,
//     uUseEmissionMap, uUseNormalMap) quedan al final de cada dibujo con el
//     valor que corresponde al material y a la malla, y se suben una sola vez
//     por dibujo.
//   - PasadaSombras: el aviso del limite de proyectores sale solo cuando
//     cambia la cantidad de luces que quedan fuera, y las piezas instanciadas
//     se dibujan igual en cada cara y en cada cuadro.
//   - SceneRenderer: las camaras con "Vista previa" dibujan su vista previa en
//     un objetivo propio ademas de la pasada principal, solo cuando hay
//     interfaz del editor que la muestre.

#include "RenderV45TestsDetalle.h"

#include "../FunshiEngineGL/src/Assets/Imagenes/Image.h"
#include "../FunshiEngineGL/src/Assets/Imagenes/TextureManager.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.h"
#include "../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.h"

#include <sstream>

namespace {

std::shared_ptr<Image> imagenDePrueba() {
    auto img = std::make_shared<Image>();
    img->width = 1;
    img->height = 1;
    img->channels = 4;
    img->pixels = {255, 255, 255, 255};
    return img;
}

}  // namespace

void testBanderasTexturaPorDibujo() {
    BackendV45Falso backend;
    Rendering::GestorShaders gestor(backend);
    ResolvedorMateriales resolvedor;
    TextureManager texturas;
    texturas.putTexture("Texturas/difusa.png", imagenDePrueba());
    texturas.putTexture("Texturas/normal.png", imagenDePrueba());
    MeshRenderer renderer;
    renderer.setBackend(backend);
    renderer.setGestorShaders(&gestor);
    renderer.setResolvedorMateriales(&resolvedor);
    renderer.setTextureManager(&texturas);

    auto malla = crearTrianguloConNormales(1.0f, 0u);
    Material conTexturas;
    conTexturas.setDiffuseMapPath("Texturas/difusa.png");
    conTexturas.setNormalMapPath("Texturas/normal.png");
    Material sinTexturas;
    Material texturaFaltante;
    texturaFaltante.setDiffuseMapPath("Texturas/no_existe.png");

    const glm::mat4 id(1.0f);
    const glm::mat4 vista = glm::lookAt(glm::vec3(0, 0, 5), glm::vec3(0), glm::vec3(0, 1, 0));
    const glm::mat4 proj = glm::perspective(glm::radians(60.0f), 1.0f, 0.1f, 50.0f);
    auto dibujar = [&](const Material& material) {
        return renderer.renderMeshConMaterial(malla.get(), &material, glm::value_ptr(id),
                                              glm::value_ptr(vista), glm::value_ptr(proj));
    };
    auto banderas = [&](int difusa, int especular, int emision, int normal) {
        return backend.ultimoInt("uUseTexture") == difusa &&
               backend.ultimoInt("uUseSpecularMap") == especular &&
               backend.ultimoInt("uUseEmissionMap") == emision &&
               backend.ultimoInt("uUseNormalMap") == normal;
    };

    CHECK(dibujar(conTexturas), "dibuja el material con texturas");
    CHECK(banderas(1, 0, 0, 1),
          "con difusa y normal enlazadas quedan prendidas solo esas dos banderas");
    CHECK(backend.ultimoInt("uDiffuseTex") == 0 && backend.ultimoInt("uNormalTex") == 3,
          "los samplers apuntan a las unidades de la difusa (0) y la normal (3)");

    // Cada bandera se sube una vez por dibujo con su valor final: repetir el
    // mismo material no vuelve a subir ninguna (el programa ya las tiene).
    auto subidasBanderas = [&]() {
        return backend.subidasInt("uUseTexture") + backend.subidasInt("uUseSpecularMap") +
               backend.subidasInt("uUseEmissionMap") + backend.subidasInt("uUseNormalMap");
    };
    const int subidasAntes = subidasBanderas();
    for (int i = 0; i < 100; ++i) dibujar(conTexturas);
    CHECK(subidasBanderas() == subidasAntes,
          "100 dibujos con el mismo material no vuelven a subir las banderas");
    CHECK(banderas(1, 0, 0, 1), "las banderas siguen prendidas tras repetir el dibujo");

    CHECK(dibujar(sinTexturas), "dibuja el material sin texturas");
    CHECK(banderas(0, 0, 0, 0), "sin texturas todas las banderas quedan en 0");

    CHECK(dibujar(conTexturas), "vuelve a dibujar el material con texturas");
    CHECK(banderas(1, 0, 0, 1), "al volver al material con texturas se prenden otra vez");

    CHECK(dibujar(texturaFaltante), "dibuja un material con una textura que no existe");
    CHECK(banderas(0, 0, 0, 0),
          "una textura que no se puede cargar deja su bandera en 0");

    // Sin tangentes no hay mapa normal aunque el material lo tenga.
    malla->tangents.clear();
    CHECK(dibujar(conTexturas), "dibuja una malla sin tangentes");
    CHECK(banderas(1, 0, 0, 0), "sin tangentes la bandera del mapa normal queda en 0");
}

// El aviso de luces con sombra fuera del limite de mapas sale cuando cambia la
// cantidad que queda fuera, no en cada cuadro; tras volver a 0 se repite.
void testAvisoLimiteSombrasSoloAlCambiar() {
    BackendV45Falso backend;
    Rendering::GestorShaders gestor(backend);
    MeshRenderer meshRenderer;
    meshRenderer.setBackend(backend);
    meshRenderer.setGestorShaders(&gestor);
    Rendering::PasadaSombras pasada(backend);

    // Seis spots con sombra: con el limite de cuatro mapas quedan dos fuera.
    std::vector<std::unique_ptr<GameObject>> duenosObj;
    std::vector<GameObject*> duenosPtr;
    LightData luces[6] = {};
    for (int i = 0; i < 6; ++i) {
        auto o = GameObjectFactory::createSimpleObject(nullptr);
        auto s = std::make_unique<Sombras>();
        s->setActivado(true);
        s->setResolucion(256);
        o->addComponent(std::move(s));
        duenosPtr.push_back(o.get());
        duenosObj.push_back(std::move(o));
        luces[i].type = 2;  // Spot
        luces[i].worldPos[0] = static_cast<float>(i) * 3.0f;
        luces[i].direction[1] = -1.0f;
        luces[i].spotCutoffDegrees = 35.0f;
    }

    ListaDE<GameObject*> lista;
    Rendering::PasadaSombras::Entrada ent;
    ent.luces = luces;
    ent.duenos = duenosPtr.data();
    ent.objetos = &lista;
    ent.hayCamara = true;
    ent.frenteCamara = glm::vec3(0.0f, -1.0f, 0.0f);
    ent.framebufferAncho = 800;
    ent.framebufferAlto = 600;

    // Cuenta los avisos del limite que salen por std::cerr en un cuadro.
    auto avisosEnCuadro = [&](int cantidadLuces) {
        ent.cantidadLuces = cantidadLuces;
        std::ostringstream capturado;
        std::streambuf* anterior = std::cerr.rdbuf(capturado.rdbuf());
        pasada.ejecutar(ent, meshRenderer);
        std::cerr.rdbuf(anterior);
        const std::string texto = capturado.str();
        int avisos = 0;
        for (std::size_t pos = texto.find("por el limite de mapas"); pos != std::string::npos;
             pos = texto.find("por el limite de mapas", pos + 1))
            ++avisos;
        return avisos;
    };

    CHECK(avisosEnCuadro(6) == 1, "el primer cuadro con luces fuera avisa una vez");
    CHECK(avisosEnCuadro(6) == 0 && avisosEnCuadro(6) == 0,
          "los cuadros siguientes con las mismas luces fuera no repiten el aviso");
    CHECK(avisosEnCuadro(5) == 1, "si cambia la cantidad de luces fuera se avisa");
    CHECK(avisosEnCuadro(4) == 0, "sin luces fuera no hay aviso");
    CHECK(avisosEnCuadro(5) == 1,
          "al volver a pasar el limite despues de 0 se avisa otra vez");
    CHECK(pasada.proyectores().size() ==
              static_cast<std::size_t>(Rendering::kMaxProyectoresSombra),
          "el aviso no cambia la eleccion: siguen los cuatro proyectores");
}

// Las piezas que comparten malla se dibujan instanciadas en cada cara de cada
// luz, cuadro tras cuadro, y cuando dejan de estar no quedan grupos viejos
// que se vuelvan a dibujar.
void testSombrasInstanciadasEntreCuadros() {
    const ConfigRendimiento cfgOriginal = ConfigRendimiento::actual();
    ConfigRendimiento cfg = cfgOriginal;
    cfg.sombras.estaticasCacheadas = false;  // se redibuja en cada cuadro
    cfg.dibujado.instanciado = true;
    cfg.calidad.lod = false;
    ConfigRendimiento::actual() = cfg;

    BackendV45Falso backend;
    Rendering::GestorShaders gestor(backend);
    MeshRenderer meshRenderer;
    meshRenderer.setBackend(backend);
    meshRenderer.setGestorShaders(&gestor);
    Rendering::PasadaSombras pasada(backend);

    // Una direccional (un mapa) y una puntual (seis caras) con sombra.
    std::vector<std::unique_ptr<GameObject>> duenosObj;
    std::vector<GameObject*> duenosPtr;
    for (int i = 0; i < 2; ++i) {
        auto o = GameObjectFactory::createSimpleObject(nullptr);
        auto s = std::make_unique<Sombras>();
        s->setActivado(true);
        s->setResolucion(256);
        s->setRadio(20.0f);
        o->addComponent(std::move(s));
        duenosPtr.push_back(o.get());
        duenosObj.push_back(std::move(o));
    }
    LightData luces[2] = {};
    luces[0].type = 0;  // Direccional
    luces[0].direction[1] = -1.0f;
    luces[0].direction[2] = -0.3f;
    luces[1].type = 1;  // Puntual
    luces[1].worldPos[1] = 3.0f;

    // Tres piezas con la misma malla estatica (revision 0: se puede instanciar).
    auto malla = crearTrianguloConNormales(1.0f, 0u);
    std::vector<std::unique_ptr<GameObject>> piezas;
    for (int i = 0; i < 3; ++i) {
        auto obj = GameObjectFactory::createSimpleObject(nullptr);
        obj->getComponent<Transform>()->setTranslatef(static_cast<float>(i) * 2.0f - 2.0f,
                                                      0.0f, 0.0f);
        auto mod = std::make_unique<Model>();
        mod->asignarMallaDinamica(malla);
        obj->addComponent(std::move(mod));
        piezas.push_back(std::move(obj));
    }
    malla->revisionGeometria = 0u;

    ListaDE<GameObject*> lista;
    for (auto& p : piezas) lista.addLast(p.get());
    Rendering::PasadaSombras::Entrada ent;
    ent.luces = luces;
    ent.duenos = duenosPtr.data();
    ent.cantidadLuces = 2;
    ent.objetos = &lista;
    ent.hayCamara = true;
    ent.posicionCamara = glm::vec3(0.0f, 5.0f, 10.0f);
    ent.frenteCamara = glm::normalize(glm::vec3(0.0f, -0.4f, -1.0f));
    ent.framebufferAncho = 800;
    ent.framebufferAlto = 600;

    struct Cuadro {
        int mallas = 0;
        int instanciados = 0;
        int instancias = 0;
        int dibujos = 0;
    };
    auto cuadro = [&]() {
        const int instanciadosAntes = backend.dibujosInstanciados;
        const int instanciasAntes = backend.instanciasDibujadas;
        const int dibujosAntes = backend.mallasDibujadas;
        pasada.ejecutar(ent, meshRenderer);
        Cuadro c;
        c.mallas = pasada.mallasDibujadas();
        c.instanciados = backend.dibujosInstanciados - instanciadosAntes;
        c.instancias = backend.instanciasDibujadas - instanciasAntes;
        c.dibujos = backend.mallasDibujadas - dibujosAntes;
        return c;
    };

    const Cuadro primero = cuadro();
    CHECK(pasada.proyectores().size() == 2u, "las dos luces tienen mapa");
    CHECK(primero.instanciados >= 1 && primero.instancias >= 3 &&
              primero.instancias <= primero.mallas,
          "las piezas que comparten una cara se dibujan instanciadas");

    const Cuadro segundo = cuadro();
    CHECK(segundo.mallas == primero.mallas && segundo.instanciados == primero.instanciados &&
              segundo.instancias == primero.instancias && segundo.dibujos == primero.dibujos,
          "el cuadro siguiente dibuja exactamente lo mismo");

    // Con una sola pieza no hay grupo: se dibuja suelta y nada mas.
    lista.clear();
    lista.addLast(piezas[1].get());
    const Cuadro solo = cuadro();
    CHECK(solo.instanciados == 0, "con una pieza no hay dibujos instanciados");
    {
        // Referencia: una pasada nueva que solo vio la pieza sola.
        Rendering::PasadaSombras nueva(backend);
        const int dibujosAntes = backend.mallasDibujadas;
        nueva.ejecutar(ent, meshRenderer);
        CHECK(solo.mallas == nueva.mallasDibujadas() &&
                  solo.dibujos == backend.mallasDibujadas - dibujosAntes,
              "la pieza sola se dibuja igual que en una pasada que nunca vio las tres");
    }

    // Vuelven las tres: el grupo se arma de nuevo igual que al principio.
    lista.clear();
    for (auto& p : piezas) lista.addLast(p.get());
    const Cuadro otraVez = cuadro();
    CHECK(otraVez.mallas == primero.mallas && otraVez.instanciados == primero.instanciados &&
              otraVez.instancias == primero.instancias,
          "al volver las tres piezas se dibujan como en el primer cuadro");

    ConfigRendimiento::actual() = cfgOriginal;
}

// Una camara con "Vista previa" (pintar) dibuja la escena en su propio
// objetivo antes de la pasada principal, y el renderer lo deja listo para la
// ventana de la vista previa.
void testVistasPreviasDeCamarasQuePintan() {
    BackendV45Falso backend;
    Rendering::GestorShaders gestor(backend);
    SceneRenderer renderer(backend);
    renderer.setGestorShaders(&gestor);
    AssetManager assets;

    // Camara del ojo (fuera de la lista, como la del editor).
    auto ojo = GameObjectFactory::createSimpleObject(nullptr, "Ojo");
    ojo->getComponent<Transform>()->setTranslatef(0.0f, 0.0f, 5.0f);
    auto camOjo = std::make_unique<CameraComponent>();
    CameraComponent* pOjo = camOjo.get();
    pOjo->setUp(ojo.get());
    ojo->addComponent(std::move(camOjo));

    // Un triangulo delante de las dos camaras y una camara que pinta.
    auto pieza = GameObjectFactory::createSimpleObject(nullptr, "Pieza");
    auto mod = std::make_unique<Model>();
    mod->asignarMallaDinamica(crearTrianguloConNormales(1.0f, 0u));
    pieza->addComponent(std::move(mod));
    auto vigia = GameObjectFactory::createSimpleObject(nullptr, "Vigia");
    vigia->getComponent<Transform>()->setTranslatef(0.0f, 0.0f, 6.0f);
    auto camVigia = std::make_unique<CameraComponent>();
    camVigia->setPintar(true);
    vigia->addComponent(std::move(camVigia));

    ListaDE<GameObject*> objetos;
    objetos.addLast(pieza.get());
    objetos.addLast(vigia.get());

    SceneRenderer::FrameContext ctx;
    ctx.gameObjects = &objetos;
    ctx.assetManager = &assets;
    ctx.deltaTime = 1.0f / 60.0f;
    ctx.framebufferWidth = 64;
    ctx.framebufferHeight = 64;
    ctx.mostrarGrilla = false;
    ctx.mostrarVisualesDepuracion = false;

    Rendering::Estadisticas::global().reiniciar();
    const int dibujosAntes = backend.mallasDibujadas;
    const int enlacesAntes = backend.objetivosEnlazados;
    renderer.render(ctx, ojo.get(), pOjo);
    Rendering::Estadisticas::global().cerrarCuadro(1.0f);
    const int dibujosEditor = backend.mallasDibujadas - dibujosAntes;
    const auto statsEditor = Rendering::Estadisticas::global().ultimo();
    CHECK(renderer.viewportTargets().size() == 1u && renderer.viewportObjects().size() == 1u &&
              renderer.viewportObjects()[0] == vigia.get(),
          "la camara que pinta deja su vista previa lista para la ventana");
    CHECK(backend.objetivosEnlazados - enlacesAntes >= 1,
          "la vista previa se dibuja en su propio objetivo");
    CHECK(dibujosEditor == 2 && statsEditor.objetosDibujados == 2u,
          "la pieza se dibuja en la vista previa y en la pasada principal");

    // Juego exportado (sin interfaz del editor): nadie muestra la vista
    // previa, asi que no se dibuja; la pasada principal es la misma.
    ctx.hayInterfazEditor = false;
    Rendering::Estadisticas::global().reiniciar();
    const int dibujosAntesJuego = backend.mallasDibujadas;
    const int enlacesAntesJuego = backend.objetivosEnlazados;
    renderer.render(ctx, ojo.get(), pOjo);
    Rendering::Estadisticas::global().cerrarCuadro(1.0f);
    const auto statsJuego = Rendering::Estadisticas::global().ultimo();
    CHECK(renderer.viewportTargets().empty() && renderer.viewportObjects().empty(),
          "sin interfaz del editor no quedan vistas previas (se sueltan las anteriores)");
    CHECK(backend.objetivosEnlazados == enlacesAntesJuego,
          "sin interfaz del editor no se enlaza ningun objetivo de vista previa");
    CHECK(backend.mallasDibujadas - dibujosAntesJuego == 1 && statsJuego.objetosDibujados == 1u,
          "sin interfaz del editor la pieza se dibuja solo en la pasada principal");
    CHECK(statsJuego.objetosDibujados < statsEditor.objetosDibujados,
          "las estadisticas del cuadro ya no cuentan lo dibujado para la vista previa");

    // Con interfaz otra vez, la vista previa vuelve igual que al principio.
    ctx.hayInterfazEditor = true;
    const int dibujosVuelta = backend.mallasDibujadas;
    renderer.render(ctx, ojo.get(), pOjo);
    CHECK(renderer.viewportTargets().size() == 1u && renderer.viewportObjects()[0] == vigia.get() &&
              backend.mallasDibujadas - dibujosVuelta == dibujosEditor,
          "al volver la interfaz del editor la vista previa se dibuja como antes");

    // Sin camaras que pinten no hay vistas previas.
    vigia->getComponent<CameraComponent>()->setPintar(false);
    const int dibujosSinPintar = backend.mallasDibujadas;
    renderer.render(ctx, ojo.get(), pOjo);
    CHECK(renderer.viewportTargets().empty() && renderer.viewportObjects().empty(),
          "sin camaras que pinten no quedan vistas previas");
    CHECK(backend.mallasDibujadas - dibujosSinPintar == 1,
          "sin vistas previas la pieza se dibuja solo en la pasada principal");

    renderer.setGestorShaders(nullptr);
}
