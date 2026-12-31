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
#include "EscritorDiagnosticos.h"

#include <fstream>
#include <system_error>

#if !defined(_WIN32)
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace {

bool crearCarpetaDe(const std::filesystem::path& archivo) {
    if (archivo.parent_path().empty()) return true;
    std::error_code error;
    std::filesystem::create_directories(archivo.parent_path(), error);
    return !error;
}

// Apertura, escritura y cierre en una sola llamada (sin descriptor guardado).
bool escribirDeUnaVez(const std::filesystem::path& archivo, const std::string& texto,
                      bool truncar) {
    const std::ios::openmode modo =
        std::ios::out | std::ios::binary | (truncar ? std::ios::trunc : std::ios::app);
    std::ofstream salida(archivo, modo);
    if (!salida) return false;
    salida.write(texto.data(), static_cast<std::streamsize>(texto.size()));
    salida.flush();
    return static_cast<bool>(salida);
}

#if !defined(_WIN32)
bool escribirTodo(int descriptor, const std::string& texto) {
    const char* datos = texto.data();
    std::size_t restante = texto.size();
    while (restante > 0) {
        const ssize_t escritos = ::write(descriptor, datos, restante);
        if (escritos < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        datos += escritos;
        restante -= static_cast<std::size_t>(escritos);
    }
    return true;
}
#endif

}  // namespace

EscritorDiagnosticos::EscritorDiagnosticos(bool persistente)
    : persistente_(persistente && kPersistenteDisponible) {}

EscritorDiagnosticos::~EscritorDiagnosticos() { cerrar(); }

void EscritorDiagnosticos::cerrar() noexcept {
#if !defined(_WIN32)
    if (descriptor_ >= 0) ::close(descriptor_);
#endif
    descriptor_ = -1;
    rutaAbierta_.clear();
}

bool EscritorDiagnosticos::agregar(const std::filesystem::path& archivo,
                                   const std::string& texto) {
    if (!persistente_) {
        if (!crearCarpetaDe(archivo)) return false;
        ++aperturas_;
        return escribirDeUnaVez(archivo, texto, false);
    }
#if defined(_WIN32)
    return false;
#else
    if (descriptor_ >= 0 && (archivo != rutaAbierta_ || !sigueSiendoElMismo())) cerrar();
    if (descriptor_ < 0 && !abrir(archivo, false)) return false;
    if (escribirTodo(descriptor_, texto)) return true;
    cerrar();
    return false;
#endif
}

bool EscritorDiagnosticos::reemplazar(const std::filesystem::path& archivo,
                                      const std::string& contenido) {
    cerrar();
    if (!persistente_) {
        if (!crearCarpetaDe(archivo)) return false;
        ++aperturas_;
        return escribirDeUnaVez(archivo, contenido, true);
    }
#if defined(_WIN32)
    return false;
#else
    if (!abrir(archivo, true)) return false;
    if (escribirTodo(descriptor_, contenido)) return true;
    cerrar();
    return false;
#endif
}

bool EscritorDiagnosticos::abrir(const std::filesystem::path& archivo, bool truncar) {
#if defined(_WIN32)
    (void)archivo;
    (void)truncar;
    return false;
#else
    if (!crearCarpetaDe(archivo)) return false;
    int banderas = O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC;
    if (truncar) banderas |= O_TRUNC;
    int descriptor = -1;
    do {
        descriptor = ::open(archivo.c_str(), banderas, 0666);
    } while (descriptor < 0 && errno == EINTR);
    if (descriptor < 0) return false;
    ++aperturas_;
    struct stat datos {};
    if (::fstat(descriptor, &datos) != 0) {
        ::close(descriptor);
        return false;
    }
    descriptor_ = descriptor;
    rutaAbierta_ = archivo;
    dispositivo_ = static_cast<std::uint64_t>(datos.st_dev);
    nodo_ = static_cast<std::uint64_t>(datos.st_ino);
    return true;
#endif
}

// La ruta sigue nombrando el archivo abierto: mismo dispositivo y mismo nodo.
// Si se borro, se renombro o se reemplazo por otro, la escritura siguiente
// tiene que ir al archivo que hay ahora en la ruta.
bool EscritorDiagnosticos::sigueSiendoElMismo() const {
#if defined(_WIN32)
    return false;
#else
    struct stat datos {};
    if (::stat(rutaAbierta_.c_str(), &datos) != 0) return false;
    return static_cast<std::uint64_t>(datos.st_dev) == dispositivo_ &&
           static_cast<std::uint64_t>(datos.st_ino) == nodo_;
#endif
}
