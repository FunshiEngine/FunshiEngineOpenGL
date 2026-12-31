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
#ifndef TIME_H
#define TIME_H

// Calculo del reloj por cuadro a partir de instantes en segundos. Esta
// separado del reloj del sistema para poder probarlo con instantes elegidos:
// Time le pasa el tiempo actual y lee de aca el delta y los FPS. Los
// instantes son absolutos (segundos desde el arranque) y se guardan en
// double para que el delta conserve la resolucion en sesiones largas; el
// delta y los FPS ya son diferencias y se entregan en float.
struct RelojCuadros {
    // Instante del ultimo cuadro y del comienzo de la ventana de FPS.
    double ultimoCuadro = 0.0;
    double inicioVentanaFps = 0.0;
    // Cuadros contados desde el comienzo de la ventana de FPS.
    int cuadrosEnVentana = 0;
    // Tiempo entre los dos ultimos cuadros y FPS de la ultima ventana.
    float delta = 0.0f;
    float fps = 0.0f;

    // Toma `ahora` como ultimo cuadro y comienzo de la ventana de FPS, y pone
    // a cero el contador y los FPS.
    void iniciar(double ahora);
    // Avanza un cuadro: delta = ahora - ultimo cuadro; cuando la ventana de
    // FPS dura al menos un segundo, recalcula los FPS y la reinicia.
    void avanzar(double ahora);
    // Segundos que faltan en `ahora` para completar un cuadro de duracion
    // 1/fpsObjetivo contado desde el ultimo cuadro (negativo si ya paso).
    double restante(int fpsObjetivo, double ahora) const;
};

class Time {
private:
    static RelojCuadros reloj;

public:
    static void start();
    static void update();
    static float getDeltaTime();
    static float getFPS();
    static void limitFPS(int targetFPS);
};

#endif
