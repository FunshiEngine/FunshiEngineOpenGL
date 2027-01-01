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
#ifndef REVISIONFILTROARBOL_H
#define REVISIONFILTROARBOL_H

#include <cstring>
#include <string>

// Decide cuando el panel del arbol de archivos tiene que volver a recorrer
// las carpetas para la cantidad de elementos, las subcarpetas y el filtro.
// El recorrido depende solo del arbol y del texto del buscador: se repite si
// el arbol se reconstruyo (invalidar), si es otro arbol, si cambio el texto o
// si el panel no se dibujo en el cuadro anterior (mientras esta oculto el
// arbol puede reemplazarse sin que el panel lo vea).
class RevisionFiltroArbol {
public:
    void invalidar() noexcept { invalida_ = true; }

    // true si hay que recalcular en el cuadro `cuadro` con el arbol y el
    // filtro dados; deja registrado lo que se uso para la proxima consulta.
    bool necesitaRecalcular(const void* arbol, const char* filtro, int cuadro) {
        const char* texto = filtro ? filtro : "";
        const bool cuadroSeguido = cuadro == ultimoCuadro_ + 1 || cuadro == ultimoCuadro_;
        const bool recalcular = invalida_ || arbol != arbol_ ||
                                std::strcmp(filtro_.c_str(), texto) != 0 || !cuadroSeguido;
        ultimoCuadro_ = cuadro;
        if (recalcular) {
            invalida_ = false;
            arbol_ = arbol;
            filtro_.assign(texto);
        }
        return recalcular;
    }

private:
    bool invalida_ = true;
    const void* arbol_ = nullptr;
    std::string filtro_;
    int ultimoCuadro_ = -2;
};

#endif
