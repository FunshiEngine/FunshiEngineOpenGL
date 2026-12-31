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
#ifndef ESCRITOR_DIAGNOSTICOS_H
#define ESCRITOR_DIAGNOSTICOS_H

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

// Escribe las lineas JSON del registro de diagnosticos en su archivo. Cada
// escritura llega al sistema operativo antes de volver (un lector externo ve
// el evento enseguida) y devuelve si se pudo escribir.
//
// Modo persistente (POSIX): el archivo queda abierto entre eventos con
// O_APPEND y se reabre cuando la ruta deja de apuntar al mismo archivo (se
// borro, se renombro o se reemplazo por fuera) o cuando cambia la ruta. Cada
// evento cuesta un stat y un write en lugar de crear carpetas, abrir y cerrar.
// En Windows el modo persistente no esta disponible: un archivo abierto
// impediria borrar o renombrar la carpeta del proyecto, asi que cada escritura
// abre, escribe y cierra.
class EscritorDiagnosticos {
public:
#if defined(_WIN32)
    static constexpr bool kPersistenteDisponible = false;
#else
    static constexpr bool kPersistenteDisponible = true;
#endif

    explicit EscritorDiagnosticos(bool persistente = kPersistenteDisponible);
    ~EscritorDiagnosticos();

    EscritorDiagnosticos(const EscritorDiagnosticos&) = delete;
    EscritorDiagnosticos& operator=(const EscritorDiagnosticos&) = delete;

    // Agrega texto al final de archivo, creando su carpeta si hace falta.
    bool agregar(const std::filesystem::path& archivo, const std::string& texto);
    // Deja en archivo exactamente contenido (trunca y escribe), creando su
    // carpeta si hace falta.
    bool reemplazar(const std::filesystem::path& archivo, const std::string& contenido);
    // Suelta el archivo abierto; la escritura siguiente lo vuelve a abrir.
    void cerrar() noexcept;

    bool persistente() const noexcept { return persistente_; }
    bool abierto() const noexcept { return descriptor_ >= 0; }
    // Cantidad de aperturas del archivo desde que se creo el escritor.
    std::size_t aperturas() const noexcept { return aperturas_; }

private:
    bool abrir(const std::filesystem::path& archivo, bool truncar);
    bool sigueSiendoElMismo() const;

    bool persistente_;
    std::filesystem::path rutaAbierta_;
    int descriptor_ = -1;
    std::uint64_t dispositivo_ = 0;
    std::uint64_t nodo_ = 0;
    std::size_t aperturas_ = 0;
};

#endif  // ESCRITOR_DIAGNOSTICOS_H
