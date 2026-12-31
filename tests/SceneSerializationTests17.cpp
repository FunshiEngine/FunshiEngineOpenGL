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
// Piezas por cuadro del editor que no dependen de dibujar: la coincidencia de
// una ruta con las rutas abiertas en los espacios de trabajo (resaltado en el
// explorador y en las listas de Sprites y Animaciones, tambien a traves de
// enlaces simbolicos) y el calculo del reloj por cuadro (delta, FPS y espera
// del limite de FPS).
#include "SceneSerializationTestsDetalle.h"
#include <cmath>
#include <fstream>
#include "../FunshiEngineGL/src/EngineTime.h"
#include "../FunshiEngineGL/src/GUI/RutasAbiertas.h"

namespace {

void escribirArchivo(const fs::path& ruta) {
    std::ofstream salida(ruta);
    salida << "x";
}

// Crea un enlace simbolico; false si el sistema no lo permite (Windows sin
// permisos), en cuyo caso se saltan las comprobaciones con enlaces.
bool crearEnlace(const fs::path& destino, const fs::path& enlace, bool carpeta) {
    std::error_code ec;
    if (carpeta) fs::create_directory_symlink(destino, enlace, ec);
    else fs::create_symlink(destino, enlace, ec);
    return !ec;
}

void coincidenciaDeRutasAbiertas() {
    TempPruebas::CarpetaPrueba carpeta("funshi_rutas_abiertas");
    const fs::path base = carpeta.ruta();
    fs::create_directories(base / "sprites");
    escribirArchivo(base / "sprites" / "heroe.png");
    escribirArchivo(base / "sprites" / "enemigo.png");
    const std::string heroe = (base / "sprites" / "heroe.png").string();
    const std::string enemigo = (base / "sprites" / "enemigo.png").string();

    CHECK(!RutasAbiertas::coinciden(heroe, ""), "una ruta abierta vacia no coincide con nada");
    CHECK(!RutasAbiertas::coinciden("", ""), "dos rutas vacias no coinciden");
    CHECK(RutasAbiertas::coinciden(heroe, heroe), "la misma ruta coincide");
    CHECK(!RutasAbiertas::coinciden(enemigo, heroe), "otro archivo no coincide");
    const std::string conPunto = (base / "sprites" / "." / "heroe.png").string();
    const std::string conPadre = (base / "sprites" / ".." / "sprites" / "heroe.png").string();
    CHECK(RutasAbiertas::coinciden(conPunto, heroe) && RutasAbiertas::coinciden(heroe, conPunto),
          "una ruta con '.' coincide con su forma directa, en los dos sentidos");
    CHECK(RutasAbiertas::coinciden(conPadre, heroe), "una ruta con '..' coincide con su forma directa");
    const std::string inexistente = (base / "sprites" / "nuevo.png").string();
    const std::string inexistenteConPunto = (base / "sprites" / "." / "nuevo.png").string();
    CHECK(RutasAbiertas::coinciden(inexistenteConPunto, inexistente),
          "un archivo que todavia no existe coincide por su forma normalizada");
    CHECK(!RutasAbiertas::coinciden(heroe, inexistente),
          "un archivo que no existe no coincide con otro que si");
    CHECK(RutasAbiertas::formaCanonica(conPadre) == RutasAbiertas::formaCanonica(heroe),
          "la forma canonica resuelve '..'");

    // Enlaces simbolicos: al archivo y a la carpeta que lo contiene.
    const fs::path enlaceArchivo = base / "atajo.png";
    const fs::path enlaceCarpeta = base / "enlace_sprites";
    if (crearEnlace(base / "sprites" / "heroe.png", enlaceArchivo, false) &&
        crearEnlace(base / "sprites", enlaceCarpeta, true)) {
        CHECK(RutasAbiertas::coinciden(enlaceArchivo.string(), heroe),
              "un enlace al archivo abierto coincide aunque tenga otro nombre");
        CHECK(RutasAbiertas::coinciden(heroe, enlaceArchivo.string()),
              "el archivo coincide con la ruta abierta por un enlace");
        CHECK(RutasAbiertas::coinciden((enlaceCarpeta / "heroe.png").string(), heroe),
              "una ruta a traves de una carpeta enlazada coincide");
        CHECK(!RutasAbiertas::coinciden((enlaceCarpeta / "enemigo.png").string(), heroe),
              "otro archivo a traves de la carpeta enlazada no coincide");
    }
}

// Instantes exactos en float: el calculo del reloj es el mismo con float y
// con double, asi que fija lo que no depende de la precision.
void relojPorCuadro() {
    RelojCuadros reloj;
    reloj.iniciar(2.0);
    CHECK(reloj.cuadrosEnVentana == 0 && reloj.fps == 0.0f, "iniciar pone a cero el contador y los FPS");
    reloj.avanzar(2.25);
    CHECK(reloj.delta == 0.25f, "el delta es el tiempo desde el ultimo cuadro");
    reloj.avanzar(2.5);
    reloj.avanzar(2.75);
    CHECK(reloj.delta == 0.25f && reloj.fps == 0.0f && reloj.cuadrosEnVentana == 3,
          "antes de un segundo los FPS no cambian");
    reloj.avanzar(3.0);
    CHECK(reloj.fps == 4.0f && reloj.cuadrosEnVentana == 0,
          "al cumplirse un segundo los FPS son los cuadros de la ventana");
    reloj.avanzar(3.5);
    reloj.avanzar(4.5);
    CHECK(reloj.delta == 1.0f && std::fabs(reloj.fps - 2.0f / 1.5f) < 1e-6f,
          "una ventana larga divide los cuadros por su duracion");
    CHECK(reloj.restante(4, 4.5) == 0.25f, "a 4 FPS faltan 0,25 s al comienzo del cuadro");
    CHECK(reloj.restante(4, 4.625) == 0.125f, "el restante descuenta lo transcurrido");
    CHECK(reloj.restante(4, 5.0) < 0.0f, "si el cuadro ya duro mas, el restante es negativo");
    reloj.iniciar(10.0);
    reloj.avanzar(10.5);
    CHECK(reloj.delta == 0.5f && reloj.cuadrosEnVentana == 1, "iniciar de nuevo toma otra referencia");
}

}  // namespace

void editorPorCuadroSinDibujar() {
    coincidenciaDeRutasAbiertas();
    relojPorCuadro();
}
