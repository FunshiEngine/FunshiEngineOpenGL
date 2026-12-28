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

#include <cstdint>
#include <iostream>
#include <string>
#include <variant>
#include <vector>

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

// Control de opacidad e interactividad heredada por todos los descendientes
// del elemento en un Canvas (no pisa los colores de diseno de los hijos).
struct DatosGrupoUI {
    float alfa = 1.0f;
    bool interactivo = true;
    bool bloqueaRaton = false;
};

class GrupoUI : public Component {
public:
    const DatosGrupoUI& datos() const noexcept { return datos_; }
    DatosGrupoUI& datos() noexcept { return datos_; }
    void fijarDatos(const DatosGrupoUI& d) { datos_ = d; }

protected:
    void serializeComponent(std::ofstream* file) override;
    void deserializeComponent(std::ifstream* file) override;

private:
    DatosGrupoUI datos_;
};

// Control nativo de deslizador horizontal (slider) para Canvas.
struct DatosDeslizadorUI {
    float valorMin = 0.0f;
    float valorMax = 1.0f;
    float valor = 0.5f;
    float paso = 0.0f;
    bool interactivo = true;
    float colorFondo[4] = {0.18f, 0.20f, 0.24f, 0.92f};
    float colorRelleno[4] = {0.28f, 0.56f, 0.90f, 1.0f};
    float colorPerilla[4] = {0.92f, 0.94f, 0.97f, 1.0f};
};

class DeslizadorUI : public Component {
public:
    const DatosDeslizadorUI& datos() const noexcept { return datos_; }
    DatosDeslizadorUI& datos() noexcept { return datos_; }
    void fijarDatos(const DatosDeslizadorUI& d) { datos_ = d; }

protected:
    void serializeComponent(std::ofstream* file) override;
    void deserializeComponent(std::ifstream* file) override;

private:
    DatosDeslizadorUI datos_;
};

// Control nativo de casilla de verificacion (checkbox) para Canvas.
struct DatosCasillaUI {
    bool marcada = false;
    bool interactivo = true;
    std::string texto = "Opcion";
    float tamanoFuente = 18.0f;
    float colorFondo[4] = {0.18f, 0.20f, 0.24f, 0.95f};
    float colorMarca[4] = {0.28f, 0.72f, 0.44f, 1.0f};
    float colorTexto[4] = {1.0f, 1.0f, 1.0f, 1.0f};
};

class CasillaUI : public Component {
public:
    const DatosCasillaUI& datos() const noexcept { return datos_; }
    DatosCasillaUI& datos() noexcept { return datos_; }
    void fijarDatos(const DatosCasillaUI& d) { datos_ = d; }

protected:
    void serializeComponent(std::ofstream* file) override;
    void deserializeComponent(std::ifstream* file) override;

private:
    DatosCasillaUI datos_;
};

// Control nativo de lista desplegable (dropdown) para Canvas.
struct DatosDesplegableUI {
    std::vector<std::string> opciones = {"Opcion 1", "Opcion 2"};
    int indiceSeleccionado = 0;
    bool interactivo = true;
    float tamanoFuente = 18.0f;
    float colorFondo[4] = {0.18f, 0.20f, 0.24f, 0.96f};
    float colorLista[4] = {0.12f, 0.14f, 0.18f, 0.98f};
    float colorResalte[4] = {0.26f, 0.48f, 0.80f, 0.95f};
    float colorTexto[4] = {1.0f, 1.0f, 1.0f, 1.0f};
};

class DesplegableUI : public Component {
public:
    const DatosDesplegableUI& datos() const noexcept { return datos_; }
    DatosDesplegableUI& datos() noexcept { return datos_; }
    void fijarDatos(const DatosDesplegableUI& d) { datos_ = d; }

protected:
    void serializeComponent(std::ofstream* file) override;
    void deserializeComponent(std::ifstream* file) override;

private:
    DatosDesplegableUI datos_;
};

// Objeto con Canvas que contiene a `objeto` (el mismo o un ancestro), o nulo.
GameObject* canvasQueContiene(GameObject& objeto);

#endif // CANVAS_UI_H
