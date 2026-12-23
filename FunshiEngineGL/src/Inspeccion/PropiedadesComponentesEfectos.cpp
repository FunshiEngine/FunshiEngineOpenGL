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
#include "PropiedadesComponentesDetalle.h"

#include "../Configuracion/EditorConfig.h"
#include "../Objetos/Componentes/Efectos/EfectoPantalla.h"

namespace MotorInspeccion {

// Efecto de pantalla: los valores escalares. Los parametros del shader se
// sincronizan desde el Inspector con los uniforms del fragment.
void CatalogoPropiedades::registrarEfectos() {
    using E = EfectoPantalla;
    registrar("EfectoPantalla", {
        propiedadTexto<E>(
            "shader", "Shader del proyecto (.frag o .glsl)",
            [](E* e) { return EditorConfig::relativizarRuta(e->datos().shader); },
            [](E* e, const std::string& v) {
                e->datos().shader = v.empty() ? std::string() : EditorConfig::absolutizarRuta(v);
            }),
        conDefecto(propiedadEnumeracion<E>(
            "mode", "Fijo en", {"Camara", "Zona"},
            [](E* e) { return static_cast<int>(e->datos().modo); },
            [](E* e, int v) { e->datos().modo = static_cast<std::uint8_t>(v); }),
            "Camara"),
        propiedadTexto<E>(
            "camera", "Camara (vacio: la que dibuja)",
            [](E* e) { return e->datos().camara; },
            [](E* e, const std::string& v) { e->datos().camara = v; }),
        conDefecto(propiedadEnumeracion<E>(
            "shape", "Forma de la zona", {"Caja", "Esfera"},
            [](E* e) { return static_cast<int>(e->datos().forma); },
            [](E* e, int v) { e->datos().forma = static_cast<std::uint8_t>(v); }),
            "Caja"),
        propiedadVec3<E>(
            "size", "Tamano de la zona",
            [](E* e) {
                const float* t = e->datos().tamano;
                return std::array<float, 3>{t[0], t[1], t[2]};
            },
            [](E* e, float x, float y, float z) {
                e->datos().tamano[0] = std::max(0.0f, x);
                e->datos().tamano[1] = std::max(0.0f, y);
                e->datos().tamano[2] = std::max(0.0f, z);
            }),
        conDefecto(conMinimo(propiedadFlotante<E>(
            "blendDistance", "Distancia de mezcla",
            [](E* e) { return e->datos().distanciaMezcla; },
            [](E* e, float v) { e->datos().distanciaMezcla = v; }), 0.0f), "2"),
        propiedadEntera<E>(
            "priority", "Prioridad",
            [](E* e) { return static_cast<int>(e->datos().prioridad); },
            [](E* e, int v) { e->datos().prioridad = v; }),
        propiedadEntera<E>(
            "order", "Orden en la cadena",
            [](E* e) { return static_cast<int>(e->datos().orden); },
            [](E* e, int v) { e->datos().orden = v; }),
        conDefecto(conRango(propiedadFlotante<E>(
            "intensity", "Intensidad",
            [](E* e) { return e->datos().intensidad; },
            [](E* e, float v) { e->datos().intensidad = v; }), 0.0f, 1.0f), "1"),
        conDefecto(conMinimo(propiedadFlotante<E>(
            "fadeIn", "Fundido de entrada (s)",
            [](E* e) { return e->datos().fundidoEntrada; },
            [](E* e, float v) { e->datos().fundidoEntrada = v; }), 0.0f), "0"),
        conDefecto(conMinimo(propiedadFlotante<E>(
            "fadeOut", "Fundido de salida (s)",
            [](E* e) { return e->datos().fundidoSalida; },
            [](E* e, float v) { e->datos().fundidoSalida = v; }), 0.0f), "0"),
        propiedadBooleana<E>(
            "previewInEditor", "Ver en el editor",
            [](E* e) { return e->datos().previsualizarEnEditor; },
            [](E* e, bool v) { e->datos().previsualizarEnEditor = v; }),
    });
}

}  // namespace MotorInspeccion
