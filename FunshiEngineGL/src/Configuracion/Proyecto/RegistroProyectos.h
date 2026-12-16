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
#ifndef CONFIGURACION_PROYECTO_REGISTRO_PROYECTOS_H
#define CONFIGURACION_PROYECTO_REGISTRO_PROYECTOS_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// Registro persistente de proyectos (<FunshiEngine-DATA>/Proyects/proyectos.json).
// Permite almacenar y resolver proyectos ubicados en cualquier carpeta del
// sistema de archivos manteniendo compatibilidad con los proyectos legacy que
// viven directamente dentro de Proyects/.
//
// Formato JSON (v1):
//   {
//     "formato": "funshi-proyectos",
//     "version": 1,
//     "proyectos": [
//       { "nombre": "MiJuego", "ruta": "/ruta/absoluta/MiJuego" }
//     ]
//   }
namespace RegistroProyectos {

constexpr int kVersionFormato = 1;
constexpr const char* kNombreArchivo = "proyectos.json";

struct Entrada {
    std::string nombre;
    std::string ruta;
    // Marca de tiempo monotonica (epoch ms) de la ultima apertura/creacion.
    // 0 indica que todavia no se abrio desde el editor.
    std::int64_t ultimoAcceso = 0;
};

// Ruta por defecto del registro: <Proyects>/proyectos.json.
std::string rutaPorDefecto();

// Normaliza una ruta de carpeta de proyecto (absoluta y sin separador final).
std::string normalizarRuta(const std::string& ruta);

// Compara dos nombres de proyecto (insensible a mayusculas en Windows).
bool mismosNombres(const std::string& a, const std::string& b);

// Compara dos rutas de carpeta (normalizadas).
bool mismasRutas(const std::string& a, const std::string& b);

// Lee todas las entradas validas del archivo de registro. Tolerante ante
// archivo ausente o corrupto (devuelve lista vacia).
std::vector<Entrada> leer(const std::string& rutaArchivo = std::string());

// Persiste la lista completa de entradas mediante escritura atomica.
bool guardar(const std::vector<Entrada>& entradas, std::string& error,
             const std::string& rutaArchivo = std::string());

// Busca la ruta registrada para un nombre de proyecto. Usa cache en memoria
// validada contra el estado del archivo en disco para evitar relecturas por
// frame.
std::optional<std::string> buscarRuta(const std::string& nombre,
                                      const std::string& rutaArchivo = std::string());

// Busca una entrada registrada cuya ruta coincida con `rutaCarpeta`.
std::optional<Entrada> buscarPorRuta(const std::string& rutaCarpeta,
                                     const std::string& rutaArchivo = std::string());

// Registra o actualiza un proyecto con su ruta absoluta.
bool registrar(const std::string& nombre, const std::string& rutaCarpeta,
               std::string& error, const std::string& rutaArchivo = std::string());

// Quita un proyecto del registro (no borra archivos del disco).
bool eliminar(const std::string& nombre, std::string& error,
              const std::string& rutaArchivo = std::string());

// Renombra una entrada del registro actualizando su nombre y su ruta nueva.
bool renombrar(const std::string& viejo, const std::string& nuevo,
               const std::string& rutaNueva, std::string& error,
               const std::string& rutaArchivo = std::string());

// Sincroniza el archivo de registro con las subcarpetas de `raizProyects`:
// agrega proyectos locales que aun no figuren en el registro sin pisar rutas
// personalizadas existentes, y garantiza que `proyectos.json` exista en disco.
bool sincronizarConCarpeta(const std::string& raizProyects, std::string& error,
                           const std::string& rutaArchivo = std::string());

// Registra la apertura/creacion reciente de un proyecto en proyectos.json
// actualizando su ultimoAcceso de forma estrictamente creciente.
bool marcarAcceso(const std::string& nombre, std::string& error,
                  const std::string& rutaArchivo = std::string());

// Devuelve hasta `limite` nombres de proyectos abiertos recientemente
// ordenados del mas reciente al mas antiguo. Si `priorizado` no esta vacio y
// existe en el registro, se coloca siempre primero (sin duplicados).
std::vector<std::string> recientes(std::size_t limite = 4,
                                   const std::string& priorizado = std::string(),
                                   const std::string& rutaArchivo = std::string());

// Invalida la cache interna (util en pruebas).
void invalidarCache();

}  // namespace RegistroProyectos

#endif  // CONFIGURACION_PROYECTO_REGISTRO_PROYECTOS_H
