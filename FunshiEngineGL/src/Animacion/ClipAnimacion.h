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
#ifndef ANIMACION_CLIPANIMACION_H
#define ANIMACION_CLIPANIMACION_H

#include <string>
#include <vector>

// Curva de interpolacion entre este keyframe y el siguiente.
enum class EasingAnimacion {
    Lineal = 0,
    Suave = 1,
};

// Fotograma clave de un Transform en 3D o 2D. Cada canal (posicion, rotacion,
// escala) es opcional: un clip puede animar solo la posicion y dejar intactas
// la rotacion y la escala del objeto.
// La rotacion usa la misma convencion que Transform::setRotatef():
// [anguloEnGrados, ejeX, ejeY, ejeZ].
struct KeyframeTransform {
    float tiempo = 0.0f;
    bool tienePosicion = false;
    float posicion[3] = {0.0f, 0.0f, 0.0f};
    bool tieneRotacion = false;
    float rotacion[4] = {0.0f, 0.0f, 1.0f, 0.0f};
    bool tieneEscala = false;
    float escala[3] = {1.0f, 1.0f, 1.0f};
    EasingAnimacion easing = EasingAnimacion::Lineal;
};

// Resultado de evaluar un clip en un instante concreto.
struct PoseAnimacion {
    bool tienePosicion = false;
    float posicion[3] = {0.0f, 0.0f, 0.0f};
    bool tieneRotacion = false;
    float rotacion[4] = {0.0f, 0.0f, 1.0f, 0.0f};
    bool tieneEscala = false;
    float escala[3] = {1.0f, 1.0f, 1.0f};
};

// Clip declarativo de animacion de Transform (keyframes ordenados por tiempo).
// Logica pura sin OpenGL ni ImGui, pensada para ser reutilizada por
// AnimadorTransform, el editor y las pruebas headless.
struct ClipAnimacion {
    std::string nombre;
    bool bucle = true;
    std::vector<KeyframeTransform> keyframes;

    // Duracion total del clip (tiempo del ultimo keyframe, o 0 si esta vacio).
    float duracion() const noexcept;

    // Ordena los keyframes por tiempo ascendente.
    void ordenarKeyframes();

    // Evalua la pose interpolada en el instante `tiempo` (en segundos).
    // Cada canal se interpola sobre los keyframes que lo definen.
    PoseAnimacion evaluar(float tiempo) const;
};

// Carga un clip desde un archivo JSON (.anim.json / .json). Devuelve false y
// describe el motivo en `error` si el archivo no abre, el JSON es invalido o
// algun campo tiene tipo/rango incorrecto.
bool cargarClipDesdeJson(const std::string& rutaAbsoluta, ClipAnimacion& out,
                         std::string& error);

// Guarda un clip a un archivo JSON creando las carpetas padre si faltan.
bool guardarClipAJson(const std::string& rutaAbsoluta,
                      const ClipAnimacion& clip, std::string& error);

#endif // ANIMACION_CLIPANIMACION_H
