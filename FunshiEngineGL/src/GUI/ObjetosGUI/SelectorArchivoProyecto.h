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
#ifndef SELECTORARCHIVOPROYECTO_H
#define SELECTORARCHIVOPROYECTO_H

// Lista de archivos del proyecto que se abre con el boton redondo de un campo
// de asset (malla, imagen, audio). Recorre la carpeta del proyecto con un
// filtro, muestra icono + ruta relativa con buscador y devuelve la ruta
// elegida. Abrir y dibujar deben llamarse dentro del mismo PushID.

#include <array>
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

struct EntornoPanel;

class SelectorArchivoProyecto {
public:
    using Filtro = std::function<bool(const std::string&)>;

    // Recorre el proyecto (hasta kMaximo archivos) y abre el popup.
    void abrir(const EntornoPanel& entorno, const Filtro& filtro);

    struct Textos {
        const char* pista = "";    // texto de ayuda del buscador
        const char* vacia = "";    // cuando no hay archivos que mostrar
        const char* ninguno = nullptr;  // primera fila para quitar la ruta; nullptr = sin ella
    };
    // Dibuja el popup si esta abierto. Devuelve true el cuadro en que se elige
    // una fila; en elegida queda la ruta absoluta ("" si se eligio Ninguno).
    bool dibujar(const EntornoPanel& entorno, const std::string& actual, const Textos& textos,
                 std::string& elegida);

    static constexpr size_t kMaximo = 500;

    // Extension en minusculas y con el punto, como la pide IconosGUI.
    static std::string extension(const std::string& ruta);

private:
    struct Entrada {
        std::string ruta;
        std::string relativa;
    };
    std::vector<Entrada> archivos_;
    std::array<char, 128> filtro_{};
    // Esquina inferior izquierda y ancho del campo que abrio la lista: el
    // popup se abre justo debajo, del mismo ancho.
    float x_ = 0.0f, y_ = 0.0f, ancho_ = 0.0f;
};

// Fila completa de un archivo: campo con icono y nombre (ruta en el tooltip),
// soltar desde el explorador y boton redondo con la lista del proyecto. Las
// rutas que no pasan el filtro se ignoran. Devuelve true cuando se suelta o se
// elige un archivo (nueva = ruta absoluta) o Ninguno (nueva = ""). Usa una
// lista compartida: solo puede haber una abierta a la vez.
struct CampoArchivo {
    const char* etiqueta = "";
    const char* vacio = "";        // texto en gris si no hay archivo
    bool conNinguno = true;        // fila "vacio" en la lista para quitarlo
};
bool campoArchivo(const EntornoPanel* entorno, const CampoArchivo& campo, const std::string& actual,
                  const SelectorArchivoProyecto::Filtro& filtro, std::string& nueva);

#endif
