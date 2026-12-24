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
#ifndef RENDERING_CAPACIDADES_GRAFICO_H
#define RENDERING_CAPACIDADES_GRAFICO_H

namespace Rendering {

// Lo que ofrece el contexto grafico real (no el pedido): con esto se eligen
// los caminos opcionales (oclusion, clusteres) y se informa en las
// estadisticas. Todo en false / 0 si todavia no hay contexto.
struct CapacidadesGrafico {
    int versionMayor = 0;
    int versionMenor = 0;
    bool esGLES = false;
    // Shaders de computo (GL 4.3 / GLES 3.1).
    bool compute = false;
    // glDrawElementsIndirect (GL 4.0 / GLES 3.1).
    bool drawIndirect = false;
    // glMultiDrawElements: varios rangos de indices en una llamada.
    bool multiDraw = false;
    // Fences y buffers de lectura (PBO): leer de la GPU sin frenar el cuadro.
    bool lecturaAsincrona = false;
};

}  // namespace Rendering

#endif
