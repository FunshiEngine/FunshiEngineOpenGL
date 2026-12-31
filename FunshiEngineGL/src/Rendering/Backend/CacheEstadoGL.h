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
#ifndef CACHEESTADOGL_H
#define CACHEESTADOGL_H

#include <cstdint>

namespace Rendering {
namespace Backend {

// Copia del estado de OpenGL que el backend cambia en cada dibujo: programa en
// uso, mezcla (activa y funcion), prueba y mascara de profundidad y
// desplazamiento de poligonos. No llama a GL: cada metodo recibe el valor que
// se quiere fijar, lo anota y devuelve true solo si difiere del anotado (o si
// el anotado es desconocido), es decir, cuando la llamada a GL hace falta.
//
// La copia solo es valida si todo cambio de ese estado pasa por aca. Despues
// de cualquier codigo que toque GL por su cuenta (ImGui) o de un contexto
// nuevo se llama a invalidar(): todo queda desconocido y la proxima llamada de
// cada estado va a GL.
class CacheEstadoGL {
public:
    CacheEstadoGL() { invalidar(); }

    // Olvida todo el estado anotado.
    void invalidar();

    // glUseProgram(nombre).
    bool programa(std::uint32_t nombre);
    // El programa se borro: si era el anotado, pasa a desconocido (GL lo
    // mantiene en uso hasta el proximo glUseProgram y puede reutilizar el
    // nombre despues).
    void programaBorrado(std::uint32_t nombre);

    // glEnable/glDisable(GL_BLEND).
    bool mezcla(bool activa);
    // Funcion de mezcla (glBlendFunc / glBlendFuncSeparate), identificada por
    // el modo de mezcla del backend.
    bool funcionMezcla(int modo);

    // glEnable/glDisable(GL_DEPTH_TEST).
    bool pruebaProfundidad(bool activa);
    // glDepthMask.
    bool mascaraProfundidad(bool escribe);

    // glEnable/glDisable(GL_POLYGON_OFFSET_FILL).
    bool desplazamiento(bool activo);
    // glPolygonOffset(factor, unidades).
    bool valoresDesplazamiento(float factor, float unidades);

private:
    // -1 = desconocido; si no, el valor anotado (0/1 en los booleanos).
    std::int64_t programa_ = -1;
    int mezcla_ = -1;
    int funcionMezcla_ = -1;
    int pruebaProfundidad_ = -1;
    int mascaraProfundidad_ = -1;
    int desplazamiento_ = -1;
    bool valoresConocidos_ = false;
    float factor_ = 0.0f;
    float unidades_ = 0.0f;

    static bool cambiarBool(int& anotado, bool valor);
};

}  // namespace Backend
}  // namespace Rendering

#endif
