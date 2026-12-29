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
// Descarte de objetos de la pasada de escena: planos de la camara, caja en
// el mundo, distancia y tamano minimo en pantalla.
#include "SombrasTestsDetalle.h"
#include "../FunshiEngineGL/src/Rendering/Escena/DescarteObjetos.h"
#include "../FunshiEngineGL/src/Rendering/Escena/OrdenDibujo.h"
#include "../FunshiEngineGL/src/Rendering/Sombras/CacheSombras.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/IMaterial.h"

#include <algorithm>
#include <string>

#include <glm/gtc/matrix_transform.hpp>

using namespace SombrasTestsDetalle;
using Rendering::DescarteObjetos;
using Rendering::MotivoDescarte;
using Rendering::ReglasDescarte;

namespace {

// Camara en (0, 0, 10) mirando a -Z, 60 grados, 16:9, de 0,1 a 100.
const glm::mat4 kVista = glm::lookAt(glm::vec3(0.f, 0.f, 10.f), glm::vec3(0.f), glm::vec3(0.f, 1.f, 0.f));
const glm::mat4 kProyeccion = glm::perspective(glm::radians(60.f), 16.f / 9.f, 0.1f, 100.f);

bool descarta(const DescarteObjetos& d, const glm::vec3& mn, const glm::vec3& mx,
              MotivoDescarte* motivo = nullptr) {
    MotivoDescarte m = MotivoDescarte::Cantidad;
    const bool r = d.descartar(mn, mx, m);
    if (motivo) *motivo = m;
    return r;
}

}  // namespace

void testFrustumDeLaCamara() {
    ReglasDescarte reglas;
    reglas.distancia = false;
    const DescarteObjetos d(kVista, kProyeccion, 720, reglas);
    MotivoDescarte m;
    CHECK(!descarta(d, glm::vec3(-1.f), glm::vec3(1.f)), "la caja frente a la camara se dibuja");
    CHECK(descarta(d, glm::vec3(-1.f, -1.f, 20.f), glm::vec3(1.f, 1.f, 22.f), &m) &&
              m == MotivoDescarte::Frustum,
          "la caja detras de la camara se descarta por frustum");
    CHECK(descarta(d, glm::vec3(40.f, -1.f, -1.f), glm::vec3(42.f, 1.f, 1.f)),
          "la caja muy a la derecha se descarta");
    CHECK(descarta(d, glm::vec3(-1.f, -1.f, -200.f), glm::vec3(1.f, 1.f, -150.f)),
          "la caja pasado el plano lejano se descarta");
    CHECK(!descarta(d, glm::vec3(-50.f, -1.f, -1.f), glm::vec3(50.f, 1.f, 1.f)),
          "la caja que cruza todo el campo se dibuja");
    CHECK(!descarta(d, glm::vec3(-1.f, -1.f, 9.f), glm::vec3(1.f, 1.f, 11.f)),
          "la caja que envuelve a la camara se dibuja");
    ReglasDescarte apagado;
    apagado.frustum = false;
    apagado.distancia = false;
    const DescarteObjetos sin(kVista, kProyeccion, 720, apagado);
    CHECK(!descarta(sin, glm::vec3(-1.f, -1.f, 20.f), glm::vec3(1.f, 1.f, 22.f)),
          "con el descarte apagado no se descarta nada");
}

void testCajaEnElMundo() {
    glm::vec3 mn, mx;
    Rendering::cajaEnMundo(glm::mat4(1.f), glm::vec3(-1.f), glm::vec3(1.f), mn, mx);
    CHECK(cercaDe(mn, glm::vec3(-1.f)) && cercaDe(mx, glm::vec3(1.f)), "identidad: la misma caja");
    const glm::mat4 m = glm::translate(glm::mat4(1.f), glm::vec3(5.f, 0.f, 0.f)) *
                        glm::rotate(glm::mat4(1.f), glm::radians(45.f), glm::vec3(0.f, 1.f, 0.f)) *
                        glm::scale(glm::mat4(1.f), glm::vec3(2.f, 1.f, 1.f));
    Rendering::cajaEnMundo(m, glm::vec3(-1.f), glm::vec3(1.f), mn, mx);
    const float e = 3.f * std::sqrt(0.5f);  // (2 + 1) * cos 45
    CHECK(cercaDe(mn, glm::vec3(5.f - e, -1.f, -e), 1e-4f) &&
              cercaDe(mx, glm::vec3(5.f + e, 1.f, e), 1e-4f),
          "rotada y escalada: la caja envuelve las 8 esquinas");
    const glm::mat4 espejo = glm::scale(glm::mat4(1.f), glm::vec3(-1.f, 1.f, 1.f));
    Rendering::cajaEnMundo(espejo, glm::vec3(0.f), glm::vec3(2.f), mn, mx);
    CHECK(cercaDe(mn, glm::vec3(-2.f, 0.f, 0.f)) && cercaDe(mx, glm::vec3(0.f, 2.f, 2.f)),
          "escala negativa: la caja sigue ordenada");
}

void testDistanciaYTamano() {
    ReglasDescarte reglas;
    reglas.distanciaMaxima = 30.f;
    const DescarteObjetos d(kVista, kProyeccion, 720, reglas);
    MotivoDescarte m;
    CHECK(!descarta(d, glm::vec3(-1.f, -1.f, -15.f), glm::vec3(1.f, 1.f, -13.f)),
          "a 23 de la camara se dibuja");
    CHECK(descarta(d, glm::vec3(-1.f, -1.f, -25.f), glm::vec3(1.f, 1.f, -21.f), &m) &&
              m == MotivoDescarte::Distancia,
          "a 31 de la camara se descarta por distancia");
    CHECK(!descarta(d, glm::vec3(-1.f, -1.f, -30.f), glm::vec3(1.f, 1.f, -19.f)),
          "una caja larga con la punta cerca se dibuja");
    ReglasDescarte sinLimite;
    sinLimite.distanciaMaxima = 0.f;
    const DescarteObjetos d2(kVista, kProyeccion, 720, sinLimite);
    CHECK(!descarta(d2, glm::vec3(-1.f, -1.f, -60.f), glm::vec3(1.f, 1.f, -58.f)),
          "sin distancia maxima no se descarta por distancia");

    ReglasDescarte tamano;
    tamano.distancia = false;
    tamano.tamanoMinimoPx = 4;
    const DescarteObjetos d3(kVista, kProyeccion, 720, tamano);
    // Caja de 0,02 a 80 de distancia: menos de 1 pixel con 720 de alto.
    CHECK(descarta(d3, glm::vec3(-0.01f, -0.01f, -70.01f), glm::vec3(0.01f, 0.01f, -69.99f), &m) &&
              m == MotivoDescarte::Tamano,
          "una caja de menos de 4 pixeles se descarta por tamano");
    CHECK(!descarta(d3, glm::vec3(-1.f, -1.f, -71.f), glm::vec3(1.f, 1.f, -69.f)),
          "una caja de 2 a 80 de distancia (unos 20 pixeles) se dibuja");
    const glm::mat4 orto = glm::ortho(-10.f, 10.f, -10.f, 10.f, 0.1f, 100.f);
    const DescarteObjetos d4(kVista, orto, 720, tamano);
    CHECK(!descarta(d4, glm::vec3(-0.01f, -0.01f, -0.01f), glm::vec3(0.01f, 0.01f, 0.01f)),
          "en ortografica no se descarta por tamano");
}

// Orden del cuadro: opacos por tramo de distancia, material y de adelante
// hacia atras; transparentes al final, de atras hacia adelante.
void testOrdenDeDibujo() {
    using Rendering::ClaveDibujo;
    int matA = 0, matB = 0;
    std::vector<ClaveDibujo> claves = {
        {true, 5.0f, &matA, 0},   // transparente cerca
        {false, 9.0f, &matA, 1},  // opaco lejos (tramo 8-16)
        {false, 3.0f, &matB, 2},  // opaco cerca (tramo 2-4)
        {true, 20.0f, &matA, 3},  // transparente lejos
        {false, 2.5f, &matA, 4},  // mismo tramo que el 2, otro material
        {false, 3.5f, &matA, 5},  // mismo tramo y material que el 4
    };
    Rendering::ordenarDibujos(claves);
    std::vector<std::size_t> orden;
    for (const ClaveDibujo& c : claves) orden.push_back(c.indice);

    CHECK(!claves[0].transparente && !claves[3].transparente && claves[4].transparente &&
              claves[5].transparente,
          "los opacos van antes que todos los transparentes");
    CHECK(orden[4] == 3 && orden[5] == 0,
          "los transparentes van de atras hacia adelante");
    CHECK(orden[3] == 1, "un opaco de un tramo mas lejano va despues");
    const bool aJuntos = (orden[0] == 4 && orden[1] == 5) || (orden[1] == 4 && orden[2] == 5);
    CHECK(aJuntos, "dentro del tramo, los del mismo material van juntos y de adelante hacia atras");

    std::vector<ClaveDibujo> iguales = {{false, 1.0f, &matA, 2}, {false, 1.0f, &matA, 0},
                                        {false, 1.0f, &matA, 1}};
    Rendering::ordenarDibujos(iguales);
    CHECK(iguales[0].indice == 0 && iguales[1].indice == 1 && iguales[2].indice == 2,
          "con todo igual se respeta el orden de la jerarquia");

    CHECK(std::fabs(Rendering::distanciaMasLejana(glm::vec3(0.f), glm::vec3(-1.f, 0.f, 0.f),
                                                  glm::vec3(3.f, 4.f, 0.f)) -
                    5.0f) < 1e-5f,
          "la esquina mas lejana de la caja");
}

// Instanciado: se juntan las candidatas con la misma malla, firma y espejado;
// los grupos salen en el orden de su primer miembro.
void testAgruparInstancias() {
    using Rendering::ClaveInstancia;
    int mallaA = 0, mallaB = 0;
    const std::vector<ClaveInstancia> claves = {
        {true, &mallaA, 7, false},   // 0: grupo A
        {true, &mallaB, 7, false},   // 1: sola (B no se repite)
        {true, &mallaA, 7, false},   // 2: grupo A
        {false, &mallaA, 7, false},  // 3: no candidata (p. ej. transparente)
        {true, &mallaA, 9, false},   // 4: otra firma de material
        {true, &mallaA, 7, true},    // 5: espejada
        {true, &mallaA, 7, false},   // 6: grupo A
    };
    const auto grupos = Rendering::agruparInstancias(claves);
    CHECK(grupos.size() == 5, "cinco grupos: A, B, la no candidata, otra firma y la espejada");
    CHECK(grupos[0] == std::vector<std::size_t>({0, 2, 6}),
          "las iguales se juntan en el lugar de la primera y en su orden");
    CHECK(grupos[1] == std::vector<std::size_t>({1}), "una malla sin repetir queda sola");
    CHECK(grupos[2] == std::vector<std::size_t>({3}), "una no candidata queda sola");
    CHECK(grupos[3] == std::vector<std::size_t>({4}), "otra firma de material no se junta");
    CHECK(grupos[4] == std::vector<std::size_t>({5}), "una copia espejada no se junta");

    // Otro nivel de detalle dibuja otros indices: no se junta.
    std::vector<ClaveInstancia> conNivel = {{true, &mallaA, 7, false, 0},
                                            {true, &mallaA, 7, false, 1},
                                            {true, &mallaA, 7, false, 0}};
    const auto porNivel = Rendering::agruparInstancias(conNivel);
    CHECK(porNivel.size() == 2 && porNivel[0] == std::vector<std::size_t>({0, 2}),
          "el nivel de detalle separa los grupos");
}

namespace {
// Material de prueba: solo valores, sin texturas cargadas.
class MaterialPrueba : public IMaterial {
public:
    float ambiente[4] = {0.2f, 0.2f, 0.2f, 1.0f};
    float difuso[4] = {0.8f, 0.8f, 0.8f, 1.0f};
    float especular[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    float emision[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    float brillo = 32.0f;
    std::string mapaDifuso;
    bool dobleCara = false;
    ModoTransparencia modo = ModoTransparencia::Opaco;
    float umbralRecorte = 0.5f;
    std::string shaderFrag;
    std::string shaderVert;
    const float* getAmbient() const override { return ambiente; }
    const float* getDiffuse() const override { return difuso; }
    const float* getSpecular() const override { return especular; }
    const float* getEmission() const override { return emision; }
    float getShininess() const override { return brillo; }
    const std::string& getDiffuseMapPath() const override { return mapaDifuso; }
    const std::string& getSpecularMapPath() const override { return vacio_; }
    const std::string& getNormalMapPath() const override { return vacio_; }
    const std::string& getEmissionMapPath() const override { return vacio_; }
    bool hasDiffuseMap() const override { return !mapaDifuso.empty(); }
    bool hasSpecularMap() const override { return false; }
    bool hasNormalMap() const override { return false; }
    bool hasEmissionMap() const override { return false; }
    bool esDobleCara() const override { return dobleCara; }
    ModoTransparencia modoTransparencia() const override { return modo; }
    float umbralRecorteAlfa() const override { return umbralRecorte; }
    const std::string& getShaderFragmentPath() const override { return shaderFrag; }
    const std::string& getShaderVertexPath() const override { return shaderVert; }

private:
    std::string vacio_;
};

std::size_t firmaDe(const IMaterial& m) {
    std::size_t firma = 0;
    Rendering::mezclarFirmaMaterial(firma, m);
    return firma;
}
}  // namespace

// Dos materiales con los mismos valores se dibujan juntos; cualquier valor
// distinto (color, textura, doble cara) los separa.
void testFirmaMaterial() {
    MaterialPrueba a, b;
    CHECK(firmaDe(a) == firmaDe(b), "mismos valores, misma firma aunque sean dos materiales");
    b.difuso[0] = 0.5f;
    CHECK(firmaDe(a) != firmaDe(b), "otro color difuso cambia la firma");
    b = a;
    b.mapaDifuso = "Assets/ladrillo.png";
    CHECK(firmaDe(a) != firmaDe(b), "otra textura cambia la firma");
    b = a;
    b.dobleCara = true;
    CHECK(firmaDe(a) != firmaDe(b), "doble cara cambia la firma");
    b = a;
    b.brillo = 8.0f;
    CHECK(firmaDe(a) != firmaDe(b), "otro brillo cambia la firma");
    b = a;
    b.modo = IMaterial::ModoTransparencia::RecorteAlfa;
    CHECK(firmaDe(a) != firmaDe(b), "cambiar modoTransparencia cambia la firma");
    b = a;
    b.umbralRecorte = 0.25f;
    CHECK(firmaDe(a) != firmaDe(b), "cambiar umbralRecorteAlfa cambia la firma");
    b = a;
    b.shaderFrag = "Shaders/agua.frag";
    CHECK(firmaDe(a) != firmaDe(b), "asignar shaderFragmentPath cambia la firma");
    b = a;
    b.shaderVert = "Shaders/olas.vert";
    CHECK(firmaDe(a) != firmaDe(b), "asignar shaderVertexPath cambia la firma");
}

// Un mapa de sombra se reutiliza solo si su firma es la misma que la del
// dibujo guardado en ese slot.
void testCacheSombras() {
    using Rendering::CacheSombras;
    using Rendering::FirmaSombra;
    const float matriz[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 2, 0, 3, 1};
    int malla = 0;
    auto firmaCon = [&](const float* m) {
        FirmaSombra f;
        f.agregar(1024u);
        f.agregar(&malla);
        f.agregar(m, 16);
        return f;
    };

    CacheSombras cache;
    const FirmaSombra a = firmaCon(matriz);
    CHECK(!cache.vigente(0, a), "un slot sin dibujo guardado no esta vigente");
    cache.recordar(0, a);
    CHECK(cache.vigente(0, firmaCon(matriz)), "la misma firma reutiliza el mapa");
    CHECK(!cache.vigente(1, a), "otro slot no comparte el dibujo");

    float movida[16];
    std::copy(matriz, matriz + 16, movida);
    movida[12] += 0.001f;
    CHECK(!cache.vigente(0, firmaCon(movida)), "mover un objeto apenas invalida el mapa");

    FirmaSombra orden1, orden2;
    orden1.agregar(1u);
    orden1.agregar(2u);
    orden2.agregar(2u);
    orden2.agregar(1u);
    CHECK(orden1.valor() != orden2.valor(), "el orden de los valores cuenta");

    FirmaSombra animada = firmaCon(matriz);
    animada.invalidar();
    CHECK(!cache.vigente(0, animada), "una firma invalida nunca reutiliza");
    cache.recordar(0, animada);
    CHECK(!cache.vigente(0, a), "guardar una firma invalida olvida el slot");

    cache.recordar(0, a);
    cache.recordar(1, a);
    cache.olvidarDesde(1);
    CHECK(cache.vigente(0, a) && !cache.vigente(1, a), "olvidarDesde suelta los slots siguientes");
    cache.olvidar(0);
    CHECK(!cache.vigente(0, a), "olvidar suelta el slot");
    cache.recordar(0, a);
    cache.olvidarTodo();
    CHECK(!cache.vigente(0, a), "olvidarTodo suelta todo");
}


// Topes de Rendimiento.json: por defecto no cambian nada; con valores,
// acotan la resolucion, el alcance y el radio de cada luz.
void testTopesSombrasProyecto() {
    using Rendering::CandidatoProyector;
    CandidatoProyector base;
    base.resolucion = 4096;
    base.distancia = 60.f;
    base.radio = 20.f;

    ConfigRendimiento::Sombras porDefecto;
    CandidatoProyector c = base;
    Rendering::aplicarTopesProyecto(c, porDefecto);
    CHECK(c.resolucion == 4096 && c.distancia == 60.f && c.radio == 20.f,
          "con los valores por defecto las sombras quedan como estaban");

    ConfigRendimiento::Sombras tope;
    tope.resolucionMaxima = 1024;
    tope.distancia = 30.f;
    c = base;
    Rendering::aplicarTopesProyecto(c, tope);
    CHECK(c.resolucion == 1024, "la resolucion maxima del proyecto acota el mapa");
    CHECK(c.distancia == 30.f && c.radio == 20.f,
          "la distancia acota el alcance y no agranda el radio");
    tope.distancia = 10.f;
    c = base;
    Rendering::aplicarTopesProyecto(c, tope);
    CHECK(c.radio == 10.f, "la distancia tambien acota el radio de las direccionales");
}
