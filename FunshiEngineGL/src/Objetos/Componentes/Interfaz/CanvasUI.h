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
#ifndef CANVAS_UI_H
#define CANVAS_UI_H

#include <iostream>
#include <variant>

#include "../Nucleo/Component.h"
#include "../../../UI/LienzoUI.h"
#include "../../../UI/SistemaUI.h"
#include "../../../Scenes/Serializacion/AdaptadorFlujo.h"
#include "funshi/escena/Componentes.h"

class GameObject;

// Componentes del Canvas. Un Canvas es un objeto con el componente Canvas; sus
// elementos son objetos hijos (a cualquier profundidad) con RectTransformUI y
// un componente visual: ImagenUI, PanelUI, TextoUI o BotonUI. El orden en la
// jerarquia es el orden de dibujo.
//
// Los datos y el formato los define FunshiEngineSceneSerialization; cada
// componente guarda la struct de la biblioteca y la escribe con sus codecs,
// asi el motor, la CLI y el MCP leen los mismos bytes.
// Rutas de archivos dentro de los datos: en la escena van relativas a la raiz
// de assets del proyecto y en memoria absolutas. Los tipos sin rutas no hacen
// nada.
template <typename Datos>
void rutasParaGuardar(Datos&) {}
template <typename Datos>
void rutasAlCargar(Datos&) {}
void rutasParaGuardar(funshi::escena::ImagenUI& datos);
void rutasAlCargar(funshi::escena::ImagenUI& datos);

template <typename Datos>
class ComponenteUI : public Component {
protected:
    Datos datos_;

    void serializeComponent(std::ofstream* file) override {
        Datos copia = datos_;
        rutasParaGuardar(copia);
        funshi::escena::Escritor out;
        funshi::escena::escribirDatos(out, copia);
        AdaptadorFlujo::escribir(file, out);
    }

    void deserializeComponent(std::ifstream* file) override {
        if (!file || !file->is_open()) return;
        funshi::escena::DatosComponente datos = Datos{};
        if (!AdaptadorFlujo::leer(file, [&datos](funshi::escena::Lector& in) {
                funshi::escena::leerDatos(in, datos);
            })) {
            std::cerr << "[escena] " << funshi::escena::nombreTipoDe(datos)
                      << " ilegible; se usan los valores por defecto\n";
            datos_ = Datos{};
            return;
        }
        datos_ = std::get<Datos>(datos);
        rutasAlCargar(datos_);
    }

public:
    const Datos& datos() const { return datos_; }
    Datos& datos() { return datos_; }
    void fijarDatos(const Datos& datos) { datos_ = datos; }
};

// El Canvas guarda ademas el estado del juego: los widgets que salen de sus
// elementos en el ultimo frame y que widget tiene el raton. Ese estado no se
// guarda en la escena.
class Canvas : public ComponenteUI<funshi::escena::Canvas> {
public:
    LienzoUI& lienzo() noexcept { return lienzo_; }
    const LienzoUI& lienzo() const noexcept { return lienzo_; }
    SistemaUI& sistema() noexcept { return sistema_; }
    const SistemaUI& sistema() const noexcept { return sistema_; }

private:
    LienzoUI lienzo_;
    SistemaUI sistema_;
};
class RectTransformUI : public ComponenteUI<funshi::escena::RectTransformUI> {};
class ImagenUI : public ComponenteUI<funshi::escena::ImagenUI> {};
class PanelUI : public ComponenteUI<funshi::escena::PanelUI> {};
class TextoUI : public ComponenteUI<funshi::escena::TextoUI> {};
class BotonUI : public ComponenteUI<funshi::escena::BotonUI> {};

// Objeto con Canvas que contiene a `objeto` (el mismo o un ancestro), o nulo.
GameObject* canvasQueContiene(GameObject& objeto);

#endif // CANVAS_UI_H
