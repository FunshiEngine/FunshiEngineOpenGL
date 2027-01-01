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
#ifndef BINARIO_H
#define BINARIO_H

#include <fstream>
#include <istream>
#include <ostream>
#include <string>

// Flujo de lectura o escritura del binario de una entidad. Con una ruta abre
// el archivo (ObjectN<id>.db, .prefab...); con un flujo ya abierto escribe o
// lee en el (por ejemplo, un std::ostringstream en memoria) con los mismos
// bytes que en el archivo.
class Binario {
private:
    std::string path;
    std::ofstream* ofBin;
    std::ifstream* ifBin;
    // Flujos externos: no son propiedad del Binario y se sueltan al cerrar.
    std::ostream* salidaExterna;
    std::istream* entradaExterna;

public:
    explicit Binario(std::string path);
    // Escribe en `salida` (getPath() queda vacio). El flujo tiene que vivir
    // hasta ofCloseBinary().
    explicit Binario(std::ostream& salida);
    // Lee de `entrada` (getPath() queda vacio). El flujo tiene que vivir
    // hasta ifCloseBinary().
    explicit Binario(std::istream& entrada);
    ~Binario();

    Binario(const Binario&) = delete;
    Binario& operator=(const Binario&) = delete;

    std::string getPath();
    // Devuelven false si el archivo no se pudo abrir (sin directorio, sin
    // permisos...). En ese caso NO se escribe ni se lee nada y el fallo queda
    // logueado: antes los dos devolvian void y cada write()/read() fallaba en
    // silencio. Con un flujo externo no abren nada y devuelven si el flujo
    // esta en buen estado.
    bool ofOpenBinary();
    bool ifOpenBinary();
    // Con archivo lo cierran; con un flujo externo lo sueltan (el flujo no se
    // cierra ni se destruye).
    void ofCloseBinary();
    void ifCloseBinary();
    // Archivos abiertos por ruta; nullptr con un flujo externo.
    std::ofstream* getOfBinariFile();
    std::ifstream* getIfBinariFile();
    // Flujo de escritura o lectura vigente: el flujo externo o el archivo
    // (este ultimo aunque no se haya podido abrir); nullptr si no hay ninguno.
    std::ostream* getSalida();
    std::istream* getEntrada();
    // true si hay un flujo de escritura o lectura utilizable: el externo o el
    // archivo abierto.
    bool salidaAbierta() const;
    bool entradaAbierta() const;
};

#endif
