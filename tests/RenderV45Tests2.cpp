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
//     cambia la cantidad de luces que quedan fuera.

#include "RenderV45TestsDetalle.h"

#include "../FunshiEngineGL/src/Assets/Imagenes/Image.h"
#include "../FunshiEngineGL/src/Assets/Imagenes/TextureManager.h"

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
