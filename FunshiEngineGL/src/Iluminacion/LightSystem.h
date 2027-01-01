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
#ifndef LIGHTSYSTEM_H
#define LIGHTSYSTEM_H

// Subsistema de iluminacion (solo CPU, sin estado GL): cada frame escanea los
// GameObjects de la escena, toma sus componentes Light y exporta los datos para
// que el renderer de la escena los suba como uniforms del shader. No queda
// estado de luz en OpenGL: en un contexto core la iluminacion viaja por el
// shader, y aca no se toca ninguna funcion de GL. Light es solo data.
#include <vector>

class GameObject;

template <typename T>
class Position;

template <typename T>
class ListaDE;
class SceneRegistry;

// Descripcion CPU de una luz del escenario, lista para uniforms del shader.
// Es la contraparte de aplicarLightComponent: position/direction se derivan
// del Transform del objeto dueño (como GL_LIGHT0..7), no del estado GL.
struct LightData {
    int type = 0;              // 0 direccional, 1 punto, 2 spot (LightType)
    float worldPos[3] = {0.f, 0.f, 0.f};   // dir para direccional, pos punto/spot
    float direction[3] = {0.f, 0.f, -1.f}; // forward del objeto (spot/dir)
    float ambient[3] = {0.f, 0.f, 0.f};
    float diffuse[3] = {1.f, 1.f, 1.f};
    float specular[3] = {1.f, 1.f, 1.f};
    float constant = 1.f;
    float linear = 0.f;
    float quadratic = 0.f;
    float spotCutoffDegrees = 45.f;
};

class LightSystem {
public:
    // Luces que ilumina cada dibujo (los slots del shader). La escena puede
    // tener mas: cada dibujo usa las que mas lo alcanzan (SeleccionLuces).
    static constexpr int kMaxLights = 16;

    LightSystem();
    ~LightSystem() = default;

    // Luz global del modelo (antes GL_LIGHT_MODEL_AMBIENT), default gris tenue.
    void setGlobalAmbient(float r, float g, float b);

    const float* getGlobalAmbient() const noexcept { return globalAmbient_; }

    // Version CPU de la pasada de luces: llena 'luces' con todas las luces
    // activas de la escena, en el orden del arbol (posicion = Transform, la
    // direccional usa la rotacion del forward). No hay tope: el limite de
    // kMaxLights es por dibujo y lo aplica la seleccion de cada objeto.
    //
    // Si se pasa 'duenos', se llena en paralelo con el objeto que lleva cada
    // luz (mismo indice). El que necesita saber de que objeto sale cada luz
    // (por ejemplo, para leer los ajustes de sombra que tiene adjuntos) lo
    // tiene asi sin depender de que dos recorridos coincidan.
    void collectLights(ListaDE<GameObject*>* objects, std::vector<LightData>& luces,
                       std::vector<GameObject*>* duenos = nullptr) const;

    // Igual que la version con lista, sobre los objetos de la escena del
    // registro: recorre su vista de luces (solo los objetos con Light, en el
    // mismo orden que la vista plana) en lugar de todos los objetos.
    void collectLights(SceneRegistry& registro, std::vector<LightData>& luces,
                       std::vector<GameObject*>* duenos = nullptr) const;

private:
    float globalAmbient_[4] = {0.15f, 0.15f, 0.15f, 1.f};
};

#endif