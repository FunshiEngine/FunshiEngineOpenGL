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
// Clusteres de mallas grandes (Rendering/Mallas/Clusteres): el armado
// conserva los triangulos y los limites sirven para descartar.
#include "SceneSerializationTestsDetalle.h"

#include <algorithm>
#include <array>

#include "../FunshiEngineGL/src/Rendering/Mallas/Clusteres.h"
#include "../FunshiEngineGL/src/Rendering/Escena/LoteEstatico.h"
#include "../FunshiEngineGL/src/Rendering/LuzHorneada/UvLightmap.h"

#include <cmath>
#include <filesystem>

namespace {

// Grilla plana en z = 0 que mira a +Z (orden antihorario visto desde +Z), de
// lado x lado celdas de 0.1 m, partida en dos regiones (mitad de abajo y de
// arriba).
Mesh grillaPlana(int lado) {
    Mesh m;
    for (int y = 0; y <= lado; ++y)
        for (int x = 0; x <= lado; ++x) m.vertices.push_back(vec3(x * 0.1f, y * 0.1f, 0.0f));
    auto v = [lado](int x, int y) { return static_cast<unsigned int>(y * (lado + 1) + x); };
    for (int y = 0; y < lado; ++y) {
        if (y == lado / 2) {
            SubMalla abajo;
            abajo.indiceCantidad = static_cast<unsigned int>(m.indices.size());
            m.subMallas.push_back(abajo);
        }
        for (int x = 0; x < lado; ++x)
            m.indices.insert(m.indices.end(), {v(x, y), v(x + 1, y), v(x + 1, y + 1), v(x, y),
                                               v(x + 1, y + 1), v(x, y + 1)});
    }
    SubMalla arriba;
    arriba.indiceInicio = m.subMallas[0].indiceCantidad;
    arriba.indiceCantidad = static_cast<unsigned int>(m.indices.size()) - arriba.indiceInicio;
    m.subMallas.push_back(arriba);
    return m;
}

// Triangulos de un rango, rotados para que empiecen por el indice menor (asi
// se comparan sin perder el sentido de giro) y ordenados.
std::vector<std::array<unsigned int, 3>> triangulos(const std::vector<unsigned int>& idx,
                                                    unsigned int inicio, unsigned int cantidad) {
    std::vector<std::array<unsigned int, 3>> t;
    for (unsigned int i = inicio; i + 2 < inicio + cantidad; i += 3) {
        std::array<unsigned int, 3> a = {idx[i], idx[i + 1], idx[i + 2]};
        while (a[0] > a[1] || a[0] > a[2]) a = {a[1], a[2], a[0]};
        t.push_back(a);
    }
    std::sort(t.begin(), t.end());
    return t;
}

}  // namespace

void clusteresDeMallasGrandes() {
    const Mesh grilla = grillaPlana(64);  // 8192 triangulos
    const Rendering::ClusteresMalla cl = Rendering::armarClusteres(grilla);
    CHECK(cl.regiones.size() == 2 && !cl.regiones[0].empty() && !cl.regiones[1].empty(),
          "una malla de 8192 triangulos arma clusteres en cada region");
    CHECK(cl.indices.size() == grilla.indices.size(), "los indices reordenados son tantos como los de la malla");

    bool mismosTriangulos = true, contiguos = true, tamano = true;
    for (std::size_t r = 0; r < grilla.subMallas.size(); ++r) {
        const SubMalla& s = grilla.subMallas[r];
        if (triangulos(grilla.indices, s.indiceInicio, s.indiceCantidad) !=
            triangulos(cl.indices, s.indiceInicio, s.indiceCantidad))
            mismosTriangulos = false;
        unsigned int esperado = s.indiceInicio;
        for (const Rendering::Cluster& c : cl.regiones[r]) {
            if (c.inicio != esperado) contiguos = false;
            if (c.cantidad == 0 || c.cantidad > 124 * 3) tamano = false;
            esperado = c.inicio + c.cantidad;
        }
        if (esperado != s.indiceInicio + s.indiceCantidad) contiguos = false;
    }
    CHECK(mismosTriangulos, "cada region conserva sus triangulos y su sentido de giro");
    CHECK(contiguos, "los clusteres de una region cubren su rango seguidos y sin huecos");
    CHECK(tamano, "ningun cluster pasa de 124 triangulos");

    // La grilla mira a +Z: vista de frente se dibuja, vista de atras se
    // descarta por el cono.
    const float delante[3] = {3.2f, 3.2f, 5.0f};
    const float detras[3] = {3.2f, 3.2f, -5.0f};
    int deEspaldasDelante = 0, deEspaldasDetras = 0;
    for (const Rendering::Cluster& c : cl.regiones[0]) {
        deEspaldasDelante += Rendering::clusterDeEspaldas(c.centro, c.radio, c.eje, c.corte, delante);
        deEspaldasDetras += Rendering::clusterDeEspaldas(c.centro, c.radio, c.eje, c.corte, detras);
    }
    CHECK(deEspaldasDelante == 0, "vista de frente ningun cluster queda de espaldas");
    CHECK(deEspaldasDetras == static_cast<int>(cl.regiones[0].size()),
          "vista de atras todos los clusteres planos quedan de espaldas");
    const float haciaMenosZ[3] = {0.0f, 0.0f, -1.0f};
    const float haciaMasZ[3] = {0.0f, 0.0f, 1.0f};
    const Rendering::Cluster& c0 = cl.regiones[0].front();
    CHECK(!Rendering::clusterDeEspaldasOrto(c0.eje, c0.corte, haciaMenosZ) &&
              Rendering::clusterDeEspaldasOrto(c0.eje, c0.corte, haciaMasZ),
          "con camara ortografica el cono usa la direccion de la vista");
    const float ejeAbierto[3] = {0.0f, 0.0f, 1.0f};
    CHECK(!Rendering::clusterDeEspaldas(c0.centro, c0.radio, ejeAbierto, 1.0f, detras),
          "un cono que no sirve (corte 1) nunca descarta");

    // Juntar rangos: los visibles seguidos van en uno solo.
    std::vector<Rendering::Cluster> tres(4);
    for (unsigned int i = 0; i < 4; ++i) {
        tres[i].inicio = i * 30;
        tres[i].cantidad = 30;
    }
    const auto rangos = Rendering::juntarRangos(tres, {true, true, false, true});
    CHECK(rangos.size() == 2 && rangos[0].inicio == 0 && rangos[0].cantidad == 60 &&
              rangos[1].inicio == 90 && rangos[1].cantidad == 30,
          "los clusteres visibles seguidos se juntan en un rango");
    CHECK(Rendering::juntarRangos(tres, {false, false, false, false}).empty(),
          "sin visibles no hay rangos");

    // Una malla chica no se parte; con un minimo mas bajo, si.
    const Mesh chica = grillaPlana(16);  // 512 triangulos
    CHECK(Rendering::armarClusteres(chica).vacio(), "una malla chica no arma clusteres");
    CHECK(!Rendering::armarClusteres(chica, 256).vacio(), "con un minimo mas bajo la misma malla se parte");
    Mesh rota = grilla;
    rota.indices[5] = static_cast<unsigned int>(rota.vertices.size() + 3);
    CHECK(Rendering::armarClusteres(rota).vacio(), "una malla con indices fuera de rango no se parte");

    // v43: precarga cercana (radio cercano + guard band de frustum) y fusion acotada de rangos.
    {
        // Frustum simple: cubo [-5,5] en X/Y y [-20,-0.1] en Z (camara en origen mirando -Z).
        const float planos[6][4] = {
            { 1.0f,  0.0f,  0.0f,  5.0f},  // x >= -5
            {-1.0f,  0.0f,  0.0f,  5.0f},  // x <=  5
            { 0.0f,  1.0f,  0.0f,  5.0f},  // y >= -5
            { 0.0f, -1.0f,  0.0f,  5.0f},  // y <=  5
            { 0.0f,  0.0f, -1.0f, -0.1f},  // z <= -0.1 (near)
            { 0.0f,  0.0f,  1.0f, 20.0f},  // z >= -20  (far)
        };
        const float cam[3] = {0.0f, 0.0f, 0.0f};
        bool cerca = false;

        // 1) Cluster detras de la camara pero dentro de radioCercano (2.5m): precargado!
        const float detrasCerca[3] = {0.0f, 0.0f, 1.5f};
        CHECK(Rendering::clusterVisibleEnFrustumConMargen(
                  planos, detrasCerca, 0.5f, cam, 0.15f, 2.5f, &cerca) &&
                  cerca,
              "cluster dentro del radio cercano al jugador se precarga para evitar clipping");

        // 2) Cluster justo fuera del borde izquierdo (x = -6.0, radio = 0.5, z = -10):
        //    sin margen se descarta; con margenFrustum = 0.25 se precarga!
        const float bordeIzq[3] = {-6.0f, 0.0f, -10.0f};
        CHECK(!Rendering::clusterVisibleEnFrustumConMargen(
                  planos, bordeIzq, 0.5f, cam, 0.0f, 0.0f, &cerca),
              "cluster fuera del frustum sin margen queda descartado");
        CHECK(Rendering::clusterVisibleEnFrustumConMargen(
                  planos, bordeIzq, 0.5f, cam, 0.25f, 2.5f, &cerca) &&
                  !cerca,
              "cluster adyacente al borde entra por guard band de precarga");

        // 3) Cluster lejano fuera de camara: descartado incluso con margen y radio cercano.
        const float lejanoFuera[3] = {25.0f, 0.0f, -10.0f};
        CHECK(!Rendering::clusterVisibleEnFrustumConMargen(
                  planos, lejanoFuera, 1.0f, cam, 0.15f, 2.5f, &cerca),
              "cluster lejano fuera de camara se descarta");

        // 4) Fusion acotada de rangos: 5 rangos alternados reducidos a maxRangos=2
        //    fusionando primero las brechas mas chicas.
        std::vector<Rendering::Cluster> nueve(9);
        for (unsigned int i = 0; i < 9; ++i) {
            nueve[i].inicio = i * 30u;
            nueve[i].cantidad = 30u;
        }
        const std::vector<bool> vis = {true, false, true, false, true, false, false, false, true};
        const auto acotados = Rendering::juntarRangosAcotados(nueve, vis, 2);
        CHECK(acotados.size() == 2 &&
                  acotados[0].inicio == 0u && acotados[0].cantidad == 150u &&
                  acotados[1].inicio == 240u && acotados[1].cantidad == 30u,
              "juntarRangosAcotados fusiona las brechas pequenas y respeta maxRangos");
    }

    // v44 M-1: LoteEstatico combina mallas estaticas distintas del mismo material,
    // separa por celda/material, cachea por huella e invalida al mover un objeto.
    {
        Mesh triA;
        triA.vertices = {vec3(0, 0, 0), vec3(1, 0, 0), vec3(0, 1, 0)};
        triA.normals = {vec3(0, 0, 1), vec3(0, 0, 1), vec3(0, 0, 1)};
        triA.uvs = {vec2(0, 0), vec2(1, 0), vec2(0, 1)};
        triA.indices = {0, 1, 2};

        Mesh triB;
        triB.vertices = {vec3(0, 0, 0), vec3(2, 0, 0), vec3(0, 2, 0)};
        triB.normals = {vec3(0, 0, 1), vec3(0, 0, 1), vec3(0, 0, 1)};
        triB.uvs = {vec2(0, 0), vec2(1, 0), vec2(0, 1)};
        triB.indices = {0, 1, 2};

        auto identidadTrasladada = [](float tx, float ty, float tz, float out[16]) {
            const float m[16] = {1, 0, 0, 0,  0, 1, 0, 0,  0, 0, 1, 0,  tx, ty, tz, 1};
            std::copy(m, m + 16, out);
        };

        std::vector<Rendering::PiezaLoteEstatico> piezas(3);
        piezas[0].indiceOrigen = 0;
        piezas[0].idObjeto = 10;
        piezas[0].malla = &triA;
        piezas[0].indiceCantidad = 3;
        piezas[0].firmaMaterial = 777;
        piezas[0].centroMundo = {1.0f, 0.0f, 1.0f};
        identidadTrasladada(1.0f, 0.0f, 1.0f, piezas[0].modelo);

        piezas[1].indiceOrigen = 1;
        piezas[1].idObjeto = 11;
        piezas[1].malla = &triB;
        piezas[1].indiceCantidad = 3;
        piezas[1].firmaMaterial = 777;
        piezas[1].centroMundo = {4.0f, 0.0f, 2.0f};
        identidadTrasladada(4.0f, 0.0f, 2.0f, piezas[1].modelo);

        // Material distinto: queda suelto en noAgrupados.
        piezas[2].indiceOrigen = 2;
        piezas[2].idObjeto = 12;
        piezas[2].malla = &triA;
        piezas[2].indiceCantidad = 3;
        piezas[2].firmaMaterial = 999;
        piezas[2].centroMundo = {2.0f, 0.0f, 2.0f};
        identidadTrasladada(2.0f, 0.0f, 2.0f, piezas[2].modelo);

        Rendering::CacheLotesEstaticos cache;
        int descartes = 0;
        const auto r1 = cache.construir(piezas, [&](std::uint64_t) { ++descartes; });
        CHECK(r1.lotes.size() == 1 && r1.lotesReconstruidos == 1 && r1.lotesReutilizados == 0 &&
                  r1.lotes[0].cantidadObjetos == 2 && r1.lotes[0].malla->indices.size() == 6 &&
                  r1.noAgrupados.size() == 1 && r1.noAgrupados[0] == 2,
              "LoteEstatico fusiona 2 mallas distintas del mismo material y deja suelto el otro");
        const std::uint64_t idPrimera = r1.lotes[0].malla->idInstancia;
        CHECK(std::fabs(r1.lotes[0].malla->vertices[0].x - 1.0f) < 1e-4f &&
                  std::fabs(r1.lotes[0].malla->vertices[3].x - 4.0f) < 1e-4f,
              "LoteEstatico hornea vertices en espacio mundo");

        // Misma composicion: reutiliza el lote cacheado sin reconstruir.
        const auto r2 = cache.construir(piezas, [&](std::uint64_t) { ++descartes; });
        CHECK(r2.lotes.size() == 1 && r2.lotesReutilizados == 1 && r2.lotesReconstruidos == 0 &&
                  r2.lotes[0].malla->idInstancia == idPrimera && descartes == 0,
              "LoteEstatico reutiliza el lote cacheado cuando no cambian matrices ni mallas");

        // Mover un objeto invalida el lote y notifica descarte del MeshGPU viejo.
        identidadTrasladada(6.0f, 0.0f, 2.0f, piezas[1].modelo);
        const auto r3 = cache.construir(piezas, [&](std::uint64_t) { ++descartes; });
        CHECK(r3.lotes.size() == 1 && r3.lotesReconstruidos == 1 &&
                  r3.lotes[0].malla->idInstancia != idPrimera && descartes == 1,
              "LoteEstatico invalida y descarta el lote viejo cuando se mueve un objeto");
    }
}

namespace {

// Caja de lado 2 con 8 vertices compartidos y dos regiones (arriba/abajo y
// los costados).
Mesh cajaCompartida() {
    Mesh m;
    for (int i = 0; i < 8; ++i)
        m.vertices.push_back(vec3((i & 1) ? 1.f : -1.f, (i & 2) ? 1.f : -1.f, (i & 4) ? 1.f : -1.f));
    m.indices = {2, 6, 7, 2, 7, 3, 0, 1, 5, 0, 5, 4,   // arriba, abajo
                 4, 5, 7, 4, 7, 6, 0, 2, 3, 0, 3, 1,   // +z, -z
                 1, 3, 7, 1, 7, 5, 0, 4, 6, 0, 6, 2};  // +x, -x
    SubMalla a;
    a.nombreMaterial = "tapas";
    a.indiceCantidad = 12;
    SubMalla b;
    b.nombreMaterial = "costados";
    b.indiceInicio = 12;
    b.indiceCantidad = 24;
    m.subMallas = {a, b};
    m.computeNormals();
    return m;
}

// Marca en una grilla los centros de texel dentro de cada triangulo UV2: si
// un texel cae en dos triangulos, hay solape.
bool sinSolapes(const Mesh& m, int lado) {
    std::vector<int> dueno(static_cast<std::size_t>(lado * lado), -1);
    for (std::size_t t = 0; t + 2 < m.indices.size(); t += 3) {
        const vec2 a = m.uvs2[m.indices[t]], b = m.uvs2[m.indices[t + 1]], c = m.uvs2[m.indices[t + 2]];
        const float area = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
        if (std::fabs(area) < 1e-12f) continue;
        for (int y = 0; y < lado; ++y)
            for (int x = 0; x < lado; ++x) {
                const float px = (x + 0.5f) / lado, py = (y + 0.5f) / lado;
                const float w0 = ((b.x - px) * (c.y - py) - (c.x - px) * (b.y - py)) / area;
                const float w1 = ((c.x - px) * (a.y - py) - (a.x - px) * (c.y - py)) / area;
                const float w2 = 1.0f - w0 - w1;
                const float e = 1e-4f;
                if (w0 <= e || w1 <= e || w2 <= e) continue;
                int& d = dueno[static_cast<std::size_t>(y * lado + x)];
                if (d != -1 && d != static_cast<int>(t)) return false;
                d = static_cast<int>(t);
            }
    }
    return true;
}

// Los triangulos de la derivada, llevados a los vertices de origen por
// posicion, son los mismos y en el mismo orden.
bool mismosTriangulos(const Mesh& origen, const Mesh& derivada) {
    if (origen.indices.size() != derivada.indices.size()) return false;
    for (std::size_t i = 0; i < origen.indices.size(); ++i) {
        const vec3& p = origen.vertices[origen.indices[i]];
        const vec3& q = derivada.vertices[derivada.indices[i]];
        if (p.x != q.x || p.y != q.y || p.z != q.z) return false;
    }
    return true;
}

}  // namespace

void uvLightmapConXatlas() {
    const Mesh caja = cajaCompartida();
    const Rendering::ResultadoUv2 r = Rendering::generarUv2(caja);
    CHECK(r.ok && r.ancho > 0 && r.alto > 0, "la caja tiene UV del lightmap");
    CHECK(r.malla.vertices.size() > caja.vertices.size() &&
              r.malla.uvs2.size() == r.malla.vertices.size() &&
              r.malla.normals.size() == r.malla.vertices.size(),
          "las costuras duplican vertices y cada uno tiene su UV2 y su normal");
    CHECK(mismosTriangulos(caja, r.malla), "los mismos triangulos en el mismo orden");
    bool dentro = true;
    for (const vec2& uv : r.malla.uvs2) dentro = dentro && uv.x >= 0.f && uv.x <= 1.f && uv.y >= 0.f && uv.y <= 1.f;
    CHECK(dentro, "las UV2 quedan en [0, 1]");
    CHECK(sinSolapes(r.malla, 256), "las islas de la caja no se pisan");
    CHECK(r.malla.subMallas.size() == 2 && r.malla.subMallas[1].indiceInicio == 12 &&
              r.malla.subMallas[1].indiceCantidad == 24 && r.malla.subMallas[1].nombreMaterial == "costados",
          "las regiones conservan sus rangos y materiales");

    // Esfera grande: mas islas, tambien sin solapes.
    Mesh esfera;
    const int anillos = 24, segmentos = 48;
    for (int a = 0; a <= anillos; ++a)
        for (int s = 0; s <= segmentos; ++s) {
            const float fi = 3.14159265f * a / anillos, te = 6.28318531f * s / segmentos;
            esfera.vertices.push_back(vec3(std::sin(fi) * std::cos(te), std::cos(fi), std::sin(fi) * std::sin(te)));
        }
    for (int a = 0; a < anillos; ++a)
        for (int s = 0; s < segmentos; ++s) {
            const auto v = [segmentos](int i, int j) { return static_cast<unsigned int>(i * (segmentos + 1) + j); };
            esfera.indices.insert(esfera.indices.end(), {v(a, s), v(a, s + 1), v(a + 1, s), v(a, s + 1),
                                                         v(a + 1, s + 1), v(a + 1, s)});
        }
    esfera.computeNormals();
    const Rendering::ResultadoUv2 re = Rendering::generarUv2(esfera);
    CHECK(re.ok && mismosTriangulos(esfera, re.malla) && sinSolapes(re.malla, 512),
          "la esfera tambien tiene UV2 sin solapes");

    // Firma y cache.
    Mesh movida = caja;
    movida.vertices[0].x += 0.5f;
    CHECK(Rendering::firmaMalla(caja) == r.firma && Rendering::firmaMalla(movida) != r.firma,
          "la firma cambia si cambia la geometria");
    TempPruebas::CarpetaPrueba carpeta("uv2-cache");
    const std::string ruta = (std::filesystem::path(carpeta.ruta()) / "caja.bin").string();
    Rendering::ResultadoUv2 leido;
    CHECK(Rendering::guardarUv2(ruta, r) && Rendering::cargarUv2(ruta, r.firma, leido) &&
              leido.malla.indices == r.malla.indices && leido.malla.uvs2.size() == r.malla.uvs2.size() &&
              leido.malla.subMallas.size() == 2 && leido.ancho == r.ancho,
          "la UV2 se guarda y se vuelve a leer igual");
    Rendering::ResultadoUv2 otra;
    CHECK(!Rendering::cargarUv2(ruta, r.firma + 1, otra), "con otra firma no se usa la cache");

    Mesh vacia;
    CHECK(!Rendering::generarUv2(vacia).ok, "una malla vacia no tiene UV2");
}
