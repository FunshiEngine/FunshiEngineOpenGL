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
#ifndef CARPETAPADRE_H
#define CARPETAPADRE_H

#include <string>

// Destino de "Subir a la carpeta padre" en la vista de contenido: la carpeta
// INMEDIATAMENTE superior a la abierta, sin salir de la raiz del proyecto.
//
// En el arbol de archivos cada carpeta guarda su nombre (pathName) y la ruta
// completa de la carpeta que la contiene (pathRoot), asi que el padre es
// pathRoot. Antes se calculaba parent_path(pathName), que para un nombre
// suelto es vacio: siempre terminaba en la raiz.
//
// Devuelve "" si la carpeta abierta ya es la raiz del proyecto.
inline std::string rutaCarpetaPadre(const std::string& pathRoot, const std::string& pathName,
                                    const std::string& nombreRaiz) {
    if (pathRoot.empty() || pathName.empty() || pathName == nombreRaiz) return std::string();
    return pathRoot;
}

#endif
