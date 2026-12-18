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
#ifndef PROJECT_PATHS_H
#define PROJECT_PATHS_H

// _HAS_STD_BYTE=0 DEBE ir ANTES de cualquier include de stdlib en Windows
// para evitar colision con typedef 'byte' de rpcndr.h vs std::byte (C++17)
#ifdef _WIN32
#define _HAS_STD_BYTE 0
#endif

#include <string>

// La eleccion de raiz de datos, aislada para poder probarla con rutas de
// verdad (ver el .cpp): devuelve rutaOriginal si ahi se puede escribir, si no
// rutaUsuario cuando esa si sirve, y si ninguna sirve vuelve a rutaOriginal.
namespace ProjectPathsDetalle {
std::string elegirRaizDeDatos(const std::string& rutaOriginal,
                              const std::string& rutaUsuario);
} // namespace ProjectPathsDetalle

namespace ProjectPaths {

// Directorio del ejecutable (ancla portable: config/proyectos junto al binario)
std::string directorioEjecutable();
// Ruta completa del ejecutable del proceso (vacia si no se pudo obtener).
std::string rutaEjecutable();

// Carpeta de datos por usuario del motor (legacy): %APPDATA%\FunshiEngineGL en
// Windows, $XDG_DATA_HOME/FunshiEngineGL o ~/.local/share/FunshiEngineGL en Linux.
// Vacia si el proceso no tiene carpeta de usuario definida.
std::string directorioDatosPorUsuario();

// Nombre logico del proyecto/juego activo para derivar su subcarpeta de
// guardado portable cuando no existe FUNSHI_SAVE_DIR.
void fijarNombreJuegoActual(const std::string& nombreJuego);

// Carpeta portable de guardado para scripts y datos de partida:
//   1. Variable de entorno FUNSHI_SAVE_DIR (Android internalDataPath / override).
//   2. <directorioDatosPorUsuario()>/Saves/<nombreSanitizado>.
std::string directorioGuardadoJuego(const std::string& nombreJuego = "");

// Raiz compartida del ecosistema FunshiEngine (FUNSHI_HOME):
//   1. Variable de entorno FUNSHI_HOME (si esta definida)
//   2. Windows: %LOCALAPPDATA%\FunshiEngine (respaldo %APPDATA%\FunshiEngine)
//   3. Linux/macOS: $XDG_DATA_HOME/FunshiEngine (respaldo ~/.local/share/FunshiEngine)
// Alberga FunshiEngine-DATA/, registry/, config/, models/, bin/ y runtime/.
std::string directorioFunshiHome();

// Raiz FunshiEngine-DATA, donde viven los proyectos, las escenas y la configuracion.
//
// Orden de resolucion (cacheado por proceso):
//   1. FUNSHI_DATA_DIR / FUNSHI_PROJECTS_DATA_DIR (override explicito)
//   2. FUNSHI_HOME/FunshiEngine-DATA (cuando FUNSHI_HOME esta definida)
//   3. <exeDir>/FunshiEngine-DATA solo si existe el marcador .funshi-portable
//   4. <directorioFunshiHome()>/FunshiEngine-DATA (raiz compartida del ecosistema)
//   5. Respaldo a <exeDir>/FunshiEngine-DATA si no hay carpeta de usuario escribible.
std::string directorioBase();

// La ubicacion historica (<exeDir>/FunshiEngine-DATA) este o no sea la elegida. Se
// expone para poder informar al usuario y para la migracion de la linea de abajo.
std::string directorioBaseOriginal();

// true cuando directorioBase() cayo a la carpeta de datos por usuario porque la
// ruta junto al ejecutable no es escribible.
bool datosEnRutaDeUsuario();

// Migra una sola vez los datos que hubieran quedado en directorioBaseOriginal()
// hacia la carpeta de datos por usuario. Solo actsua si se esta usando el
// fallback y el destino esta vacio (nunca pisa datos existentes). Devuelve
// true si copio algo y deja en `mensaje` el texto para el usuario; devuelve
// false con `mensaje` vacio si no habia nada que migrar.
bool migrarDatosDesdeRutaOriginal(std::string& mensaje);

// Copia el arbol `origen` dentro de `destino`, que debe estar VACIO: si ya tiene
// algo, no copia nada y no es un error (deja `error` vacio y devuelve false).
// Es la operacion que hace la migracion de arriba, expuesta aparte porque en un
// runner de CI la carpeta del ejecutable SIEMPRE es escribible, asi que la
// migracion completa no se puede ejecutar ahi y esta parte queda sin cubrir.
bool copiarArbolSiDestinoVacio(const std::string& origen,
                               const std::string& destino,
                               std::string& error);

// Carpetas de primer nivel bajo FunshiEngine-DATA/
std::string directorioProyects();
std::string directorioConfiguraciones();
std::string directorioExportaciones();
std::string directorioToolchains();

// Archivo persistente con el indice de proyectos y sus ubicaciones en disco:
// <Proyects>/proyectos.json
std::string rutaRegistroProyectos();

// Carpeta de un proyecto dentro de una ubicacion padre elegida:
// <ubicacionPadre>/<nombre> (si ubicacionPadre esta vacia, usa directorioProyects()).
std::string directorioProyectoEn(const std::string& ubicacionPadre,
                                 const std::string& nombreProyecto);

// Proyecto especifico: resuelve desde proyectos.json si esta registrado,
// o cae al respaldo historico <Proyects>/<nombre>.
std::string directorioProyecto(const std::string& nombreProyecto);

// Subcarpetas del proyecto
std::string directorioMemory(const std::string& nombreProyecto);
std::string directorioBinarios(const std::string& nombreProyecto);
std::string nombreRaizSrc(const std::string& nombreProyecto);
std::string directorioSrc(const std::string& nombreProyecto);
std::string directorioScripts(const std::string& nombreProyecto);

// Archivos de configuracion
std::string rutaConfiguracionGeneral();        // <Configuraciones>/Configuracion.json
std::string rutaConfiguracionProyecto(const std::string& nombreProyecto); // <Memory>/ConfiguracionProyecto.json

// Archivos de escena (binarios)
std::string rutaScenePrefijo(const std::string& nombreProyecto);
std::string rutaSceneBBDD(const std::string& nombreProyecto);
std::string rutaSceneDir(const std::string& nombreProyecto);
// Varias escenas: indice <Memory>/Escenas.json y prefijo absoluto de una
// escena a partir del suyo relativo a Memory (ver Scenes/Indice/IndiceEscenas.h).
std::string rutaIndiceEscenas(const std::string& nombreProyecto);
std::string rutaEscena(const std::string& nombreProyecto, const std::string& prefijoRelativo);
std::string rutaImguiIni(const std::string& nombreProyecto);

// Exportacion: <Exportaciones>/<nombreExportacion>/
std::string directorioExportacion(const std::string& nombreExportacion);

// Validacion de nombre de proyecto (sin separadores, vacio, reservados)
bool esNombreValido(const std::string& nombre);

// Carpetas de mods
std::string directorioMods();        // <directorioBase>/Mods (global)
std::string directorioModsProyecto(const std::string& nombreProyecto); // <proyecto>/Mods

} // namespace ProjectPaths

#endif // PROJECT_PATHS_H