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
#include "SombrasTestsDetalle.h"

void testElProyectorConservaElIndiceDeSuLuz() {
    // La sombra tiene que atenuar la contribucion de SU luz: por eso el
    // proyector lleva el indice de la luz a la que pertenece.
    CandidatoProyector candidato;
    candidato.tipo = TipoLuzProyector::Spot;
    candidato.indiceLuz = 3;
    candidato.sesgo = 0.002f;
    candidato.fuerza = 0.5f;

    ProyectorSombra salida[1];
    const ResultadoSeleccion resultado = seleccionarProyectores(
        &candidato, 1, 4, glm::vec3(0.f), salida);
    CHECK(resultado.elegidos == 1, "el candidato se elige");
    CHECK(salida[0].indiceLuz == 3,
          "el proyector conserva el indice de su luz");
    CHECK(salida[0].sesgo == 0.002f, "el proyector conserva el sesgo");
    CHECK(salida[0].fuerza == 0.5f, "el proyector conserva la fuerza");
}

void testElLimiteCoincideConElShader() {
    // El fragmento de iluminacion (lo incluyen las mallas y el terreno)
    // declara cuantos mapas puede consultar. Si el motor sube el limite y el
    // shader no, sobran mapas; si el shader sube y el motor no, el motor
    // escribe fuera del array.
    const std::string declaracion =
        "const int MAX_SHADOWS = " +
        std::to_string(Rendering::kMaxProyectoresSombra) + ";";
    CHECK(std::string(kFragmentoIluminacion).find(declaracion) !=
              std::string::npos,
          "el limite de mapas del shader es el mismo que el del motor");
}

// Cada cara del cubemap mira en la direccion de su cara (+X, -X, +Y, -Y, +Z,
// -Z): un punto delante de la luz en esa direccion cae en el centro de la cara.
void testCarasDelCuboMiranSuDireccion() {
    const glm::vec3 luz(1.f, 2.f, 3.f);
    glm::mat4 caras[kCarasCuboLuz];
    matricesCaraCubo(luz, 50.f, caras);
    const glm::vec3 dirs[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
                               {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    bool centradas = true;
    for (int c = 0; c < 6; ++c) {
        glm::vec4 clip = caras[c] * glm::vec4(luz + dirs[c] * 10.f, 1.f);
        glm::vec3 ndc = glm::vec3(clip) / clip.w;
        if (!cercaDe(ndc.x, 0.f) || !cercaDe(ndc.y, 0.f) || ndc.z <= -1.f || ndc.z >= 1.f)
            centradas = false;
    }
    CHECK(centradas, "cada cara del cubemap mira hacia su direccion");

    // Convencion de OpenGL en +X: arriba es -Y, asi que un punto con y mayor
    // que la luz queda en la mitad inferior de la cara (ndc.y < 0).
    glm::vec4 clip = caras[0] * glm::vec4(luz + glm::vec3(10.f, 3.f, 0.f), 1.f);
    CHECK(clip.y / clip.w < 0.f, "la cara +X usa -Y como arriba (convencion GL)");
}

// La spot usa perspectiva: un punto en el eje del cono cae en el centro y uno
// en el borde del cono queda dentro del mapa.
void testSpotEnPerspectiva() {
    const glm::vec3 pos(0.f, 10.f, 0.f);
    const glm::mat4 m = matrizLuzSpot(pos, glm::vec3(0.f, -1.f, 0.f), 30.f, 40.f);
    CHECK(esFinita(m), "la matriz de la spot es finita");
    glm::vec4 eje = m * glm::vec4(0.f, 0.f, 0.f, 1.f);
    CHECK(cercaDe(eje.x / eje.w, 0.f) && cercaDe(eje.y / eje.w, 0.f),
          "el eje de la spot cae en el centro del mapa");
    const float borde = 10.f * std::tan(glm::radians(30.f));
    glm::vec4 b = m * glm::vec4(borde, 0.f, 0.f, 1.f);
    CHECK(std::fabs(b.x / b.w) < 1.f, "el borde del cono queda dentro del mapa");
    glm::vec4 lejos = m * glm::vec4(0.f, -29.f, 0.f, 1.f);
    glm::vec4 cerca = m * glm::vec4(0.f, 5.f, 0.f, 1.f);
    CHECK(lejos.z / lejos.w > cerca.z / cerca.w, "la profundidad crece con la distancia");
}

// Barrer el centro a lo largo de una fraccion de texel deja la matriz
// direccional casi siempre igual (a lo sumo cambia al cruzar un borde de texel
// en cada eje): la sombra no "nada" al mover la camara. Sin estabilizar, cada
// posicion daria una matriz distinta.
void testDireccionalEstable() {
    const glm::vec3 dir(0.3f, -1.f, 0.2f);
    const float radio = 20.f;
    const int res = 1024;
    const float texel = 2.f * radio / res;
    auto igual = [](const glm::mat4& a, const glm::mat4& b) {
        for (int c = 0; c < 4; ++c)
            for (int r = 0; r < 4; ++r)
                if (std::fabs(a[c][r] - b[c][r]) > 1e-5f) return false;
        return true;
    };
    std::vector<glm::mat4> estables;
    std::vector<glm::mat4> libres;
    for (int i = 0; i <= 20; ++i) {
        const glm::vec3 centro(3.1f + i * 0.01f * texel, 0.7f, -2.3f);
        const glm::mat4 m = matrizDireccionalEstable(centro, dir, radio, 60.f, res);
        const glm::mat4 n = matrizLuz(focoDireccional(centro, dir, radio, 60.f));
        bool nueva = true;
        for (const glm::mat4& e : estables) if (igual(e, m)) nueva = false;
        if (nueva) estables.push_back(m);
        nueva = true;
        for (const glm::mat4& e : libres) if (igual(e, n)) nueva = false;
        if (nueva) libres.push_back(n);
    }
    CHECK(estables.size() <= 4, "la matriz direccional se ajusta a la grilla de texeles");
    CHECK(libres.size() > estables.size(), "sin ajuste la matriz cambia con cada posicion");
}

// Una escena guardada antes del formato con version (primer byte = el bool
// activado) se sigue leyendo; solo el sesgo pasa al valor por defecto.
void testFormatoViejo() {
    TempPruebas::CarpetaPrueba carpeta("funshi_sombras_tests_v1");
    const auto ruta = carpeta.ruta() / "sombras_v1.bin";
    {
        std::ofstream salida(ruta, std::ios::binary);
        const bool activado = false;
        const int resolucion = 2048;
        const float valores[4] = {0.002f, 0.6f, 35.f, 120.f};
        salida.write(reinterpret_cast<const char*>(&activado), sizeof(bool));
        salida.write(reinterpret_cast<const char*>(&resolucion), sizeof(int));
        salida.write(reinterpret_cast<const char*>(valores), sizeof(valores));
    }
    Sombras leida;
    {
        std::ifstream entrada(ruta, std::ios::binary);
        leida.loadComponent(&entrada);
    }
    CHECK(!leida.estaActivado() && leida.getResolucion() == 2048 &&
              cercaDe(leida.getFuerza(), 0.6f) && cercaDe(leida.getRadio(), 35.f) &&
              cercaDe(leida.getDistancia(), 120.f),
          "el formato viejo conserva todo salvo el sesgo");
    CHECK(cercaDe(leida.getSesgo(), Sombras::kSesgoPorDefecto),
          "el sesgo viejo pasa al valor por defecto");
}

// Spot y puntual le pasan al shader la tangente del medio campo: con ella el
// normal offset sigue al tamano real del texel a cada distancia.
void testTangenteDelCampo() {
    CandidatoProyector c[3];
    c[0].tipo = TipoLuzProyector::Spot;
    c[0].anguloSpotGrados = 30.f;
    c[1].tipo = TipoLuzProyector::Puntual;
    c[2].tipo = TipoLuzProyector::Direccional;
    ProyectorSombra p[3];
    seleccionarProyectores(c, 3, 3, glm::vec3(0.f), p);
    CHECK(cercaDe(p[0].tanCampo, std::tan(glm::radians(campoSpotGrados(30.f) * 0.5f))),
          "el spot usa la tangente de su campo");
    CHECK(cercaDe(p[1].tanCampo, 1.f), "la puntual usa caras de 90 grados");
    CHECK(p[2].tanCampo == 0.f, "la direccional usa el texel fijo");
}

// Camara alta mirando al suelo: el centro cae en el suelo que mira y la
// matriz que encierra la escena deja el suelo y lo que proyecta dentro del
// mapa (antes quedaban fuera con la camara a mas de 'distancia' del suelo).
void testDireccionalConCamaraAlta() {
    const glm::vec3 camara(0.f, 90.f, -20.f);
    const glm::vec3 frente = glm::normalize(glm::vec3(0.f, -90.f, 20.f));
    const glm::vec3 centro = centroSombraDireccional(camara, frente, 0.f, 20.f);
    CHECK(cercaDe(centro, glm::vec3(0.f, 0.f, 0.f), 0.01f),
          "el centro es el punto del suelo que mira la camara");
    const glm::vec3 lejos = centroSombraDireccional(camara, glm::vec3(0.f, 0.f, 1.f), 0.f, 20.f);
    CHECK(cercaDe(lejos, camara + glm::vec3(0.f, 0.f, 10.f)),
          "mirando al horizonte el centro queda a medio radio delante");

    const glm::vec3 dir = glm::normalize(glm::vec3(1.f, -1.f, 0.f));
    const glm::mat4 m = matrizDireccionalEnvolvente(centro, dir, 20.f, 1024, -60.f, 5.f);
    auto dentro = [&](const glm::vec3& p) {
        const glm::vec4 c = m * glm::vec4(p, 1.f);
        return std::fabs(c.x) <= c.w && std::fabs(c.y) <= c.w && std::fabs(c.z) <= c.w;
    };
    CHECK(dentro(glm::vec3(0.f)) && dentro(glm::vec3(3.f, 0.f, -2.f)),
          "el suelo que mira la camara entra en el mapa");
    CHECK(dentro(glm::vec3(-20.f, 22.f, 0.f)),
          "lo que esta lejos hacia la luz tambien entra (proyecta)");
    const glm::mat4 corrido =
        matrizDireccionalEnvolvente(centro + glm::vec3(0.f, 0.f, 0.01f), dir, 20.f, 1024, -60.f, 5.f);
    CHECK(glm::length(m[3] - corrido[3]) < 1e-4f,
          "mover el centro menos de un texel no mueve el mapa");
}

// Descarte de la pasada: una caja fuera del volumen de la luz no se dibuja;
// una que lo toca, aunque sea en parte, si.
void testDescartePorVolumen() {
    const glm::mat4 spot = matrizLuzSpot(glm::vec3(0.f, 10.f, 0.f), glm::vec3(0.f, -1.f, 0.f),
                                         30.f, 20.f);
    CHECK(!cajaFueraDelVolumen(spot, glm::vec3(-1.f, 0.f, -1.f), glm::vec3(1.f, 2.f, 1.f)),
          "la caja bajo el foco se dibuja");
    CHECK(!cajaFueraDelVolumen(spot, glm::vec3(-1.f, 0.f, -1.f), glm::vec3(40.f, 1.f, 1.f)),
          "la caja que entra en parte se dibuja");
    CHECK(cajaFueraDelVolumen(spot, glm::vec3(30.f, 0.f, 30.f), glm::vec3(32.f, 2.f, 32.f)),
          "la caja fuera del cono se saltea");
    CHECK(cajaFueraDelVolumen(spot, glm::vec3(-1.f, 12.f, -1.f), glm::vec3(1.f, 14.f, 1.f)),
          "la caja detras del foco se saltea");
    CHECK(cajaFueraDelVolumen(spot, glm::vec3(-1.f, -15.f, -1.f), glm::vec3(1.f, -12.f, 1.f)),
          "la caja pasado el alcance se saltea");
    glm::mat4 caras[kCarasCuboLuz];
    matricesCaraCubo(glm::vec3(0.f), 10.f, caras);
    int carasConCaja = 0;
    for (const glm::mat4& m : caras)
        if (!cajaFueraDelVolumen(m, glm::vec3(3.f, -0.5f, -0.5f), glm::vec3(4.f, 0.5f, 0.5f)))
            ++carasConCaja;
    CHECK(carasConCaja >= 1 && carasConCaja < kCarasCuboLuz,
          "una caja al costado de la puntual no se dibuja en todas las caras");
}

// En SombrasTests3.cpp.
void testFrustumDeLaCamara();
void testCajaEnElMundo();
void testDistanciaYTamano();
void testOrdenDeDibujo();
void testAgruparInstancias();
void testOclusionHiZ();
void testFirmaMaterial();
void testCacheSombras();
void testTopesSombrasProyecto();

int main() {
    testVistaMiraEnLaDireccion();
    testVistaVerticalNoEsNaN();
    testVistaDireccionNula();
    testProyeccionAbragaLaCaja();
    testProyeccionVolumenValido();
    testMatrizLuzEnfocaElFoco();
    testMatrizCubreLaEscena();
    testLaDireccionManda();
    testValoresPorDefecto();
    testValoresAcotados();
    testViajeDeIdaYVuelta();
    testLecturaAcotaValores();
    testSeleccionDeProyectores();
    testSeleccionSinCandidatos();
    testAvisoLimiteProyectores();
    testMapaDeSombras();
    testMapaCubemap();
    testElProyectorConservaElIndiceDeSuLuz();
    testElLimiteCoincideConElShader();
    testCarasDelCuboMiranSuDireccion();
    testSpotEnPerspectiva();
    testDireccionalEstable();
    testFormatoViejo();
    testTangenteDelCampo();
    testDireccionalConCamaraAlta();
    testDescartePorVolumen();
    testFrustumDeLaCamara();
    testCajaEnElMundo();
    testDistanciaYTamano();
    testOrdenDeDibujo();
    testAgruparInstancias();
    testOclusionHiZ();
    testFirmaMaterial();
    testCacheSombras();
    testTopesSombrasProyecto();

    std::cout << "SombrasTests: " << total << " verificaciones, " << fallos
              << " fallos" << std::endl;
    return fallos > 0 ? 1 : 0;
}
