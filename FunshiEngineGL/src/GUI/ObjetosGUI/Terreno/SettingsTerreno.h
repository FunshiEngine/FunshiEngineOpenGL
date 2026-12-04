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
#ifndef SETTINGSTERRENO_H
#define SETTINGSTERRENO_H

#include <string>

#include "../SettingsComponent.h"

class EditorController;
class GameObject;
class Terreno;

// Panel del inspector del Terreno (estilo Unity): datos (.ftern), generacion
// procedural, medidas, capas de pintura y distancia de detalle.
class SettingsTerreno : public SettingsComponent {
public:
    SettingsTerreno(GameObject* objeto, EditorController* editor);

    Component* getComponent() override;
    void showDataComponent() override;

private:
    void dibujarDatos(Terreno& terreno);
    // Cantidad de vertices por lado de un terreno ya creado (con deshacer).
    void dibujarVertices(Terreno& terreno);
    void dibujarGenerar(Terreno& terreno);
    void dibujarMedidas(Terreno& terreno);
    void dibujarCapas(Terreno& terreno);
    // Pinceles de la escena (SettingsTerrenoPinceles.cpp).
    void dibujarPinceles(Terreno& terreno);
    // Ruta donde se guarda un terreno nuevo: <assets>/Terrenos/<objeto>.ftern
    // (o el .ftern que el terreno ya tiene). Vacia sin proyecto abierto.
    std::string rutaDestino(const Terreno& terreno) const;
    // Los datos cambiaron enteros: el collider se rehace con ellos.
    void datosReemplazados();

    GameObject* gameObject_ = nullptr;
    EditorController* editor_ = nullptr;
    int preset_ = 0;
    int indiceResolucion_ = 3;  // 257
    // Vertices elegidos en "Datos" y los del terreno la ultima vez que se
    // vio: si el terreno cambia (aplicar, deshacer, otro .ftern) el combo
    // vuelve al valor real.
    int verticesElegidos_ = 0;
    int verticesVistos_ = 0;
    float tamano_[3] = {256.0f, 60.0f, 256.0f};
    // Altura de "Crear plano" en porcentaje del alto: a mitad de altura queda
    // lugar para hundir el suelo con Bajar ademas de levantarlo con Subir.
    float nivelPlano_ = 50.0f;
    int semilla_ = 1337;
    // Medidas mientras se arrastran: se aplican al soltar (cambiarlas rehace
    // el quadtree y la colision).
    float medidas_[3] = {0.0f, 0.0f, 0.0f};
    bool editandoMedidas_ = false;
    std::string mensaje_;
    bool mensajeError_ = false;
};

#endif  // SETTINGSTERRENO_H
