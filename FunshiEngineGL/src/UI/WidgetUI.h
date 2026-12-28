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
#ifndef WIDGETUI_H
#define WIDGETUI_H

#include <string>
#include <vector>

#include "TiposUI.h"

// Datos de un widget del HUD. Son datos planos: el motor los serializa tal
// cual y el renderer los convierte en primitivas de dibujo.
//
// El `id` es el nombre con el que un script se refiere al widget ("vida",
// "botonStart"): tiene que ser unico dentro del lienzo. El orden de la lista
// de widgets es el orden de apilado (el ultimo se dibuja encima).
struct WidgetUI {
    // Identificador del widget dentro del lienzo. Vacio = el widget no es
    // referenciable desde un script (sirve igual para lo visual).
    std::string id;
    TipoWidgetUI tipo = TipoWidgetUI::Etiqueta;
    // Anclaje del widget respecto a la pantalla.
    AnclaUI ancla = AnclaUI::ArribaIzquierda;
    // Separacion en pixeles respecto al punto de anclaje.
    Vec2UI desplazamiento;
    // Tamano del widget en pixeles.
    Vec2UI tamano{160.0f, 32.0f};
    // Color de fondo (panel y boton) o del texto (etiqueta).
    ColorUI color;
    // Color del texto (boton y etiqueta).
    ColorUI colorTexto{1.0f, 1.0f, 1.0f, 1.0f};
    // Texto del widget (etiqueta y boton).
    std::string texto;
    // Ruta de la textura del proyecto (imagen). Vacia = sin imagen.
    std::string rutaTextura;
    // Tamano del texto en puntos. La fuente se escala a este tamano.
    float tamanoTexto = 18.0f;
    // Si el widget se dibuja. Un widget invisible no se dibuja ni recibe el
    // raton, pero sigue en la lista (su estado se conserva).
    bool visible = true;
    // Alineacion horizontal del texto dentro del rectangulo del widget.
    AlineacionTextoUI alineacionTexto = AlineacionTextoUI::Izquierda;
    // Si es true, ajusta automaticamente las lineas al ancho del widget (word-wrap).
    bool ajustarLinea = false;
    // Si el texto de una etiqueta se centra en el alto del widget (si no, va
    // arriba).
    bool centrarVertical = false;
    // Si un panel o una imagen visible tapa el raton a los widgets que quedan
    // debajo: un boton tapado no recibe el clic.
    bool bloqueaRaton = false;
    // Si un boton acepta el raton. Un boton no interactivo se dibuja atenuado.
    bool interactivo = true;
    // Si el boton usa `colorSobre` y `colorPulsado` en lugar de aclarar
    // `color` cuando tiene el raton encima.
    bool coloresDeEstado = false;
    ColorUI colorSobre;
    ColorUI colorPulsado;

    // --- Deslizador (TipoWidgetUI::Deslizador) ---
    float valorMin = 0.0f;
    float valorMax = 1.0f;
    float valor = 0.0f;
    float paso = 0.0f;  // 0 = continuo
    ColorUI colorRelleno{0.28f, 0.56f, 0.90f, 1.0f};
    ColorUI colorPerilla{0.92f, 0.94f, 0.97f, 1.0f};

    // --- Casilla (TipoWidgetUI::Casilla) ---
    bool marcada = false;
    ColorUI colorMarca{0.28f, 0.72f, 0.44f, 1.0f};

    // --- Desplegable (TipoWidgetUI::Desplegable) ---
    std::vector<std::string> opciones;
    int indiceSeleccionado = 0;
    bool abierto = false;
    ColorUI colorLista{0.14f, 0.16f, 0.20f, 0.96f};
    ColorUI colorResalte{0.26f, 0.48f, 0.80f, 0.95f};
};

#endif // WIDGETUI_H
