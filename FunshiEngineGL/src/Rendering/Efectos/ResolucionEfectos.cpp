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
#include "ResolucionEfectos.h"

#include <algorithm>
#include <cmath>

namespace Rendering {

namespace {

using Datos = funshi::escena::EfectoPantalla;

constexpr float kApagado = 0.0005f;

float positivo(float v) { return std::isfinite(v) && v > 0.0f ? v : 0.0f; }

}  // namespace

float distanciaZona(const Datos& datos, const glm::mat4& mundo, const glm::vec3& punto) {
    // Matriz sin inversa (escala 0): la zona no ocupa lugar.
    if (std::fabs(glm::determinant(mundo)) < 1e-12f) return 1e30f;
    const glm::vec3 local = glm::vec3(glm::inverse(mundo) * glm::vec4(punto, 1.0f));
    glm::vec3 masCercano;
    if (datos.forma == Datos::Esfera) {
        const float radio = positivo(datos.tamano[0]) * 0.5f;
        const float largo = glm::length(local);
        if (largo <= radio) return 0.0f;
        masCercano = local * (radio / largo);
    } else {
        const glm::vec3 medio(positivo(datos.tamano[0]) * 0.5f,
                              positivo(datos.tamano[1]) * 0.5f,
                              positivo(datos.tamano[2]) * 0.5f);
        masCercano = glm::clamp(local, -medio, medio);
        if (masCercano == local) return 0.0f;
    }
    // La distancia se mide en el mundo: respeta la escala del objeto.
    return glm::length(glm::vec3(mundo * glm::vec4(masCercano, 1.0f)) - punto);
}

float pesoObjetivo(const Datos& datos, const glm::mat4& mundo, const VistaEfectos& vista) {
    if (datos.modo == Datos::Zona) {
        const float d = distanciaZona(datos, mundo, vista.posicionCamara);
        if (d <= 0.0f) return 1.0f;
        const float mezcla = positivo(datos.distanciaMezcla);
        return mezcla > 0.0f ? std::max(0.0f, 1.0f - d / mezcla) : 0.0f;
    }
    return datos.camara.empty() || datos.camara == vista.camara ? 1.0f : 0.0f;
}

std::vector<EfectoResuelto> resolverEfectos(std::vector<FuenteEfecto>& fuentes,
                                            const VistaEfectos& vista) {
    struct Candidato {
        EfectoResuelto efecto;
        std::size_t aparicion;
    };
    std::vector<Candidato> candidatos;
    const float dt = positivo(vista.dt);
    for (std::size_t i = 0; i < fuentes.size(); ++i) {
        FuenteEfecto& f = fuentes[i];
        if (!f.datos || !f.peso || !f.pesoIniciado || !f.tiempoVisible) continue;
        const Datos& d = *f.datos;
        const bool cuenta = !d.shader.empty() && (!vista.vistaEditor || d.previsualizarEnEditor);
        const float objetivo = cuenta ? pesoObjetivo(d, f.mundo, vista) : 0.0f;

        float& peso = *f.peso;
        if (!*f.pesoIniciado) {
            peso = objetivo;
            *f.pesoIniciado = true;
        } else if (peso != objetivo) {
            const float segundos = positivo(objetivo > peso ? d.fundidoEntrada : d.fundidoSalida);
            const float paso = segundos > 0.0f ? dt / segundos : 1.0f;
            peso = objetivo > peso ? std::min(objetivo, peso + paso)
                                   : std::max(objetivo, peso - paso);
        }
        if (peso <= kApagado) {
            *f.tiempoVisible = 0.0f;
            continue;
        }
        *f.tiempoVisible += dt;

        const float intensidad =
            std::clamp(std::isfinite(d.intensidad) ? d.intensidad : 0.0f, 0.0f, 1.0f) * peso;
        if (intensidad <= kApagado || !cuenta) continue;
        Candidato c;
        c.efecto.archivo = d.shader;
        c.efecto.intensidad = intensidad;
        c.efecto.tiempoEfecto = *f.tiempoVisible;
        c.efecto.uniformes = &d.parametros;
        c.efecto.orden = d.orden;
        c.efecto.prioridad = d.prioridad;
        c.aparicion = i;
        candidatos.push_back(c);
    }

    // Mismo shader en varios componentes: queda el de mayor prioridad (a
    // igual prioridad, el que mas se ve).
    std::vector<Candidato> unicos;
    for (const Candidato& c : candidatos) {
        auto it = std::find_if(unicos.begin(), unicos.end(), [&](const Candidato& u) {
            return u.efecto.archivo == c.efecto.archivo;
        });
        if (it == unicos.end()) {
            unicos.push_back(c);
        } else if (c.efecto.prioridad > it->efecto.prioridad ||
                   (c.efecto.prioridad == it->efecto.prioridad &&
                    c.efecto.intensidad > it->efecto.intensidad)) {
            *it = c;
        }
    }
    std::stable_sort(unicos.begin(), unicos.end(), [](const Candidato& a, const Candidato& b) {
        if (a.efecto.orden != b.efecto.orden) return a.efecto.orden < b.efecto.orden;
        if (a.efecto.prioridad != b.efecto.prioridad)
            return a.efecto.prioridad > b.efecto.prioridad;
        return a.aparicion < b.aparicion;
    });
    std::vector<EfectoResuelto> salida;
    salida.reserve(unicos.size());
    for (Candidato& c : unicos) salida.push_back(std::move(c.efecto));
    return salida;
}

}  // namespace Rendering
