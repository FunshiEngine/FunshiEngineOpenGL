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
}
