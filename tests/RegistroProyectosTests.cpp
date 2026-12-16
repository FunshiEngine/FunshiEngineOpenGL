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
// Pruebas headless del registro persistente de proyectos (proyectos.json) y
// proyectos ubicados en carpetas arbitrarias del disco.

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "TempPruebas.h"
#include "../FunshiEngineGL/src/Configuracion/ProjectManager.h"
#include "../FunshiEngineGL/src/Configuracion/ProjectPaths.h"
#include "../FunshiEngineGL/src/Configuracion/Proyecto/ArchivoProyecto.h"
#include "../FunshiEngineGL/src/Configuracion/Proyecto/ImportarProyecto.h"
#include "../FunshiEngineGL/src/Configuracion/Proyecto/RegistroProyectos.h"

namespace fs = std::filesystem;

namespace {

int total = 0;
int fallos = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        ++total;                                                              \
        if (!(cond)) {                                                        \
            ++fallos;                                                         \
            std::cout << "FALLO: " << msg << " (linea " << __LINE__ << ")"    \
                      << std::endl;                                           \
        }                                                                     \
    } while (0)

void fijarEnv(const char* clave, const std::string& valor) {
#ifdef _WIN32
    _putenv_s(clave, valor.c_str());
#else
    setenv(clave, valor.c_str(), 1);
#endif
}

void escribirArchivo(const fs::path& ruta, const std::string& contenido) {
    fs::create_directories(ruta.parent_path());
    std::ofstream(ruta, std::ios::binary) << contenido;
}

void crearProyectoManual(const fs::path& carpeta, const std::string& nombre) {
    escribirArchivo(carpeta / "Memory" / "ConfiguracionProyecto.json", "{}");
    escribirArchivo(carpeta / ("src" + nombre) / "Scripts" / "Main.cpp", "// ok");
    ArchivoProyecto::Datos d;
    d.nombre = nombre;
    d.motor = "0.6.31";
    std::string err;
    ArchivoProyecto::escribir((carpeta / (nombre + ".fnep")).string(), d, err);
}

void probarCrudRegistroAislado(const fs::path& base) {
    const fs::path reg = base / "Proyects" / "proyectos.json";
    const fs::path dirA = base / "Externos" / "JuegoA";
    const fs::path dirB = base / "Externos" / "JuegoB";
    fs::create_directories(dirA);
    fs::create_directories(dirB);

    CHECK(RegistroProyectos::leer(reg.string()).empty(),
          "registro ausente devuelve lista vacia");

    std::string err;
    CHECK(RegistroProyectos::registrar("JuegoA", dirA.string(), err, reg.string()),
          "registra JuegoA en archivo dedicado");
    CHECK(fs::is_regular_file(reg), "persiste proyectos.json en disco");

    auto rutaA = RegistroProyectos::buscarRuta("JuegoA", reg.string());
    CHECK(rutaA && RegistroProyectos::mismasRutas(*rutaA, dirA.string()),
          "buscarRuta devuelve la ruta exacta registrada");
    auto porRuta = RegistroProyectos::buscarPorRuta(dirA.string(), reg.string());
    CHECK(porRuta && porRuta->nombre == "JuegoA",
          "buscarPorRuta resuelve la entrada por carpeta");

    CHECK(RegistroProyectos::renombrar("JuegoA", "JuegoB", dirB.string(), err, reg.string()),
          "renombrar actualiza nombre y ruta");
    CHECK(!RegistroProyectos::buscarRuta("JuegoA", reg.string()).has_value(),
          "el nombre viejo ya no figura tras renombrar");
    auto rutaB = RegistroProyectos::buscarRuta("JuegoB", reg.string());
    CHECK(rutaB && RegistroProyectos::mismasRutas(*rutaB, dirB.string()),
          "el nombre nuevo apunta a la ruta nueva");

    // Sincronizar con carpeta Proyects agrega locales sin pisar externos.
    const fs::path local = base / "Proyects" / "LocalLegacy";
    fs::create_directories(local);
    CHECK(RegistroProyectos::sincronizarConCarpeta((base / "Proyects").string(), err,
                                                   reg.string()),
          "sincronizarConCarpeta registra carpetas legacy");
    CHECK(RegistroProyectos::buscarRuta("LocalLegacy", reg.string()).has_value(),
          "LocalLegacy quedo registrado");
    CHECK(RegistroProyectos::buscarRuta("JuegoB", reg.string()).has_value(),
          "JuegoB externo se conserva al sincronizar");

    CHECK(RegistroProyectos::eliminar("JuegoB", err, reg.string()),
          "eliminar quita la entrada del registro");
    CHECK(!RegistroProyectos::buscarRuta("JuegoB", reg.string()).has_value(),
          "JuegoB ya no esta en el registro");

    // Tolerancia ante JSON corrupto.
    escribirArchivo(reg, "{ corrupto");
    RegistroProyectos::invalidarCache();
    CHECK(RegistroProyectos::leer(reg.string()).empty(),
          "JSON corrupto se tolera devolviendo lista vacia");
}

void probarCicloDeVidaUbicacionesExternas(const fs::path& raizPrueba) {
    const fs::path ubicacionExterna = raizPrueba / "MisJuegos";
    const fs::path ubicacionCopia = raizPrueba / "OtraUbicacion";
    fs::create_directories(ubicacionExterna);
    fs::create_directories(ubicacionCopia);

    ProjectManager::asegurarEstructuraBase();
    CHECK(fs::is_regular_file(ProjectPaths::rutaRegistroProyectos()),
          "asegurarEstructuraBase crea proyectos.json en Proyects/");

    // 1) Crear proyecto en ubicacion externa.
    std::error_code ec;
    CHECK(ProjectManager::crearProyectoNuevo("Aventura", ec, ubicacionExterna.string()),
          "crearProyectoNuevo crea proyecto en ubicacion externa");
    const fs::path esperada = ubicacionExterna / "Aventura";
    CHECK(RegistroProyectos::mismasRutas(ProjectPaths::directorioProyecto("Aventura"),
                                         esperada.string()),
          "ProjectPaths::directorioProyecto resuelve a la ubicacion externa");
    CHECK(fs::is_directory(ProjectPaths::directorioSrc("Aventura")),
          "ProjectPaths::directorioSrc apunta dentro de la ubicacion externa");
    CHECK(fs::is_regular_file(ArchivoProyecto::rutaDe("Aventura")),
          "el .fnep se crea dentro de la ubicacion externa");

    // 2) Descubrimiento incluye el proyecto externo.
    const auto lista = ProjectManager::descubrirProyectos();
    bool encontroAventura = false;
    for (const auto& p : lista) {
        if (p.nombre == "Aventura") {
            encontroAventura = p.valido && RegistroProyectos::mismasRutas(p.ruta, esperada.string());
        }
    }
    CHECK(encontroAventura, "descubrirProyectos incluye proyectos en ubicaciones externas");

    // 3) Renombrar en sitio (mantiene la misma carpeta padre externa).
    CHECK(ProjectManager::renombrarProyecto("Aventura", "Aventura2"),
          "renombrarProyecto funciona para proyectos externos");
    const fs::path esperadaRen = ubicacionExterna / "Aventura2";
    CHECK(fs::is_directory(esperadaRen / "srcAventura2"),
          "renombrar mantiene el proyecto en su carpeta padre y renombra src");
    CHECK(fs::is_regular_file(esperadaRen / "Aventura2.fnep"),
          "renombrar actualiza el .fnep");
    CHECK(RegistroProyectos::mismasRutas(ProjectPaths::directorioProyecto("Aventura2"),
                                         esperadaRen.string()),
          "proyectos.json se actualiza con la ruta renombrada");

    // 4) Desvincular quita del registro sin borrar archivos en disco.
    CHECK(ProjectManager::desvincularProyecto("Aventura2"),
          "desvincularProyecto quita del registro");
    CHECK(!RegistroProyectos::buscarRuta("Aventura2").has_value(),
          "Aventura2 ya no figura en proyectos.json");
    CHECK(fs::is_directory(esperadaRen),
          "desvincular no borra la carpeta del proyecto en disco");

    // 5) Importar vinculando en su ubicacion actual (sin copiar).
    const auto origenVinc = ImportarProyecto::analizarParaRegistro(esperadaRen.string());
    CHECK(origenVinc.valido() && origenVinc.nombre == "Aventura2",
          "analizarParaRegistro reconoce el proyecto externo desvinculado");
    CHECK(ImportarProyecto::vincular(origenVinc, "Aventura2") ==
              ImportarProyecto::Problema::Ninguno,
          "vincular registra el proyecto en su ubicacion actual");
    CHECK(ImportarProyecto::analizarParaRegistro(esperadaRen.string()).problema ==
              ImportarProyecto::Problema::YaEstaEnProyectos,
          "analizarParaRegistro rechaza una carpeta ya registrada");

    // 6) Importar copiando a una ubicacion personalizada con otro nombre.
    const fs::path externoUsb = raizPrueba / "USB" / "Retro";
    crearProyectoManual(externoUsb, "Retro");
    const auto origenCopia = ImportarProyecto::analizarParaRegistro(externoUsb.string());
    CHECK(origenCopia.valido(), "analizarParaRegistro reconoce proyecto de USB");
    CHECK(ImportarProyecto::importarEn(origenCopia, "RetroCopia", ubicacionCopia.string()) ==
              ImportarProyecto::Problema::Ninguno,
          "importarEn copia a la ubicacion elegida y registra en proyectos.json");
    CHECK(RegistroProyectos::mismasRutas(ProjectPaths::directorioProyecto("RetroCopia"),
                                         (ubicacionCopia / "RetroCopia").string()),
          "RetroCopia resuelve a la ubicacion elegida al importar");
    CHECK(fs::is_directory(ubicacionCopia / "RetroCopia" / "srcRetroCopia"),
          "la copia renombro src al nombre nuevo");

    // 7) Abrir un .fnep externo valido lo registra automaticamente.
    const fs::path externoFnepDir = raizPrueba / "OtroDisco" / "Plataformas";
    crearProyectoManual(externoFnepDir, "Plataformas");
    std::string errFnep;
    auto abierto = ArchivoProyecto::resolverApertura(
        (externoFnepDir / "Plataformas.fnep").string(), errFnep);
    CHECK(abierto && *abierto == "Plataformas",
          "resolverApertura abre un .fnep en una ubicacion externa valida");
    CHECK(RegistroProyectos::mismasRutas(ProjectPaths::directorioProyecto("Plataformas"),
                                         externoFnepDir.string()),
          "resolverApertura registra la ubicacion externa en proyectos.json");

    // Un .fnep suelto sin Memory/ + src<Nombre>/ se sigue rechazando.
    const fs::path suelto = raizPrueba / "Suelto" / "Plataformas.fnep";
    fs::create_directories(suelto.parent_path());
    fs::copy_file(externoFnepDir / "Plataformas.fnep", suelto);
    CHECK(!ArchivoProyecto::resolverApertura(suelto.string(), errFnep).has_value(),
          "un .fnep suelto fuera de una estructura valida se rechaza");

    // 8) Eliminar borra la carpeta externa y la entrada de proyectos.json.
    CHECK(ProjectManager::eliminarProyecto("RetroCopia"),
          "eliminarProyecto elimina un proyecto en ubicacion externa");
    CHECK(!fs::exists(ubicacionCopia / "RetroCopia"),
          "la carpeta externa se borro del disco");
    CHECK(!RegistroProyectos::buscarRuta("RetroCopia").has_value(),
          "la entrada se retiro de proyectos.json");
}

}  // namespace

int main() {
    TempPruebas::CarpetaPrueba carpeta("registro_proyectos");
    const fs::path dataDir = carpeta.ruta() / "FunshiEngine-DATA";
    // Fijar FUNSHI_DATA_DIR ANTES de la primera llamada a ProjectPaths::directorioBase()
    // para aislar por completo el entorno de pruebas.
    fijarEnv("FUNSHI_DATA_DIR", dataDir.string());

    probarCrudRegistroAislado(carpeta.ruta() / "aislado");
    probarCicloDeVidaUbicacionesExternas(carpeta.ruta() / "ciclo");

    std::cout << "Pruebas: " << total << ", fallos: " << fallos << std::endl;
    std::cout << (fallos == 0 ? "REGISTRO PROYECTOS TESTS OK"
                              : "REGISTRO PROYECTOS TESTS FALLO")
              << std::endl;
    return fallos == 0 ? 0 : 1;
}
