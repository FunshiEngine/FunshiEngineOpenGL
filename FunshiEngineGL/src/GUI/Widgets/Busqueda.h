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
#ifndef GUI_WIDGETS_BUSQUEDA_H
#define GUI_WIDGETS_BUSQUEDA_H

// Reglas comunes de los buscadores de los paneles (Jerarquia, Proyecto,
// Contenido y Consola). No dependen de ImGui, asi se prueban solas.

#include <cstddef>
#include <cstring>
#include <string>

namespace Busqueda {

// Letra en minuscula para comparar sin distinguir mayusculas. Solo cambia las
// letras ASCII: los bytes de UTF-8 (tildes, kana, cirilico) se comparan tal
// cual, que alcanza para encontrar un nombre escribiendolo igual.
inline char minuscula(char c) {
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

// Un filtro vacio, nulo o de solo espacios no filtra nada.
inline bool filtroVacio(const char* filtro) {
    if (!filtro) return true;
    for (const char* p = filtro; *p; ++p)
        if (*p != ' ' && *p != '\t') return false;
    return true;
}

// true si el texto contiene el filtro, sin distinguir mayusculas y sin contar
// los espacios de los extremos del filtro.
inline bool coincide(const char* texto, const char* filtro) {
    if (filtroVacio(filtro)) return true;
    if (!texto) return false;
    while (*filtro == ' ' || *filtro == '\t') ++filtro;
    std::size_t largo = std::strlen(filtro);
    while (largo > 0 && (filtro[largo - 1] == ' ' || filtro[largo - 1] == '\t')) --largo;
    const std::size_t largoTexto = std::strlen(texto);
    if (largo > largoTexto) return false;
    for (std::size_t i = 0; i + largo <= largoTexto; ++i) {
        std::size_t j = 0;
        while (j < largo && minuscula(texto[i + j]) == minuscula(filtro[j])) ++j;
        if (j == largo) return true;
    }
    return false;
}

inline bool coincide(const std::string& texto, const char* filtro) {
    return coincide(texto.c_str(), filtro);
}

}  // namespace Busqueda

#endif
