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
// enlaces simbolicos) con sus formas canonicas cacheadas, cuando se recalcula
// el filtro del arbol de archivos, la firma de claves del menu de ventanas y
// el calculo del reloj por cuadro (delta, FPS y espera del limite de FPS).
#include "SceneSerializationTestsDetalle.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <vector>
#include "../FunshiEngineGL/src/EngineTime.h"
#include "../FunshiEngineGL/src/GUI/FileManagerGUI/RevisionFiltroArbol.h"
#include "../FunshiEngineGL/src/GUI/RutasAbiertas.h"
#include "../FunshiEngineGL/src/GUIManager/FirmaClaves.h"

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

// Consulta y FormaCacheada dan lo mismo que coinciden() para toda ruta
// consultada y toda ruta abierta, y la forma de cada ruta abierta se calcula
// una sola vez mientras no cambia.
void formasCanonicasCacheadas() {
    TempPruebas::CarpetaPrueba carpeta("funshi_formas_cacheadas");
    const fs::path base = carpeta.ruta();
    fs::create_directories(base / "src");
    std::vector<std::string> archivos;
    for (int i = 0; i < 200; ++i) {
        const fs::path ruta = base / "src" / ("archivo" + std::to_string(i) + ".png");
        escribirArchivo(ruta);
        archivos.push_back(ruta.string());
    }
    std::vector<std::string> consultadas = archivos;
    consultadas.push_back((base / "src" / "." / "archivo7.png").string());
    consultadas.push_back((base / "src" / "nuevo.png").string());
    consultadas.push_back("");
    const bool conEnlaces = crearEnlace(base / "src" / "archivo3.png", base / "atajo.png", false);
    if (conEnlaces) consultadas.push_back((base / "atajo.png").string());

    // Tres espacios de trabajo con archivo abierto, uno por un camino con '..'.
    const std::string abiertas[3] = {
        archivos[3], (base / "src" / ".." / "src" / "archivo150.png").string(),
        (base / "src" / "nuevo.png").string()};
    RutasAbiertas::FormaCacheada formas[3];
    bool mismaRegla = true;
    for (const std::string& ruta : consultadas) {
        RutasAbiertas::Consulta consulta(ruta);
        for (int k = 0; k < 3; ++k) {
            if (consulta.coincide(abiertas[k], formas[k]) !=
                RutasAbiertas::coinciden(ruta, abiertas[k]))
                mismaRegla = false;
        }
    }
    CHECK(mismaRegla, "la consulta con formas cacheadas coincide con la regla directa");

    // Un cuadro del explorador: cada archivo visible se consulta contra los
    // tres espacios, en el orden en que lo hace el gestor (corta en el primero
    // que coincide).
    auto cuadroDirecto = [&]() {
        for (const std::string& ruta : archivos)
            for (int k = 0; k < 3; ++k)
                if (RutasAbiertas::coinciden(ruta, abiertas[k])) break;
    };
    auto cuadroCacheado = [&]() {
        for (const std::string& ruta : archivos) {
            RutasAbiertas::Consulta consulta(ruta);
            for (int k = 0; k < 3; ++k)
                if (consulta.coincide(abiertas[k], formas[k])) break;
        }
    };
    std::size_t antes = RutasAbiertas::formasCalculadas();
    cuadroDirecto();
    const std::size_t directas = RutasAbiertas::formasCalculadas() - antes;
    antes = RutasAbiertas::formasCalculadas();
    cuadroCacheado();
    const std::size_t cacheadas = RutasAbiertas::formasCalculadas() - antes;
    std::cout << "  formas canonicas por cuadro con 200 archivos y 3 rutas abiertas: "
              << directas << " -> " << cacheadas << std::endl;
    // 198 archivos que no coinciden con ninguna: 2 formas por espacio (6);
    // archivo150 coincide en el segundo (4); archivo3 coincide como texto (0).
    CHECK(directas == 1192, "la regla directa calcula dos formas por archivo y espacio");
    CHECK(cacheadas == 199, "con cache se calcula una forma por archivo que no coincide como texto");

    RutasAbiertas::FormaCacheada forma;
    antes = RutasAbiertas::formasCalculadas();
    forma.de(archivos[0]);
    forma.de(archivos[0]);
    const std::size_t unaVez = RutasAbiertas::formasCalculadas() - antes;
    CHECK(unaVez == 1, "la forma de una ruta abierta se calcula una vez");
    const fs::path& otra = forma.de(archivos[1]);
    CHECK(RutasAbiertas::formasCalculadas() - antes == 2 &&
              otra == RutasAbiertas::formaCanonica(archivos[1]),
          "al cambiar la ruta abierta se calcula la forma nueva");

    // Listas escaneadas una vez (Sprites y Animaciones): la forma de cada
    // fila sale del escaneo y da lo mismo que la regla directa.
    std::vector<fs::path> formasLista;
    RutasAbiertas::calcularFormas(consultadas, formasLista);
    CHECK(formasLista.size() == consultadas.size(), "hay una forma por ruta de la lista");
    bool listaIgual = true;
    for (std::size_t i = 0; i < consultadas.size(); ++i)
        for (int k = 0; k < 3; ++k)
            if (RutasAbiertas::coinciden(consultadas[i], formasLista[i], abiertas[k], formas[k]) !=
                RutasAbiertas::coinciden(consultadas[i], abiertas[k]))
                listaIgual = false;
    CHECK(listaIgual, "la lista con formas precalculadas resalta lo mismo que la regla directa");
    antes = RutasAbiertas::formasCalculadas();
    for (std::size_t i = 0; i < archivos.size(); ++i)
        RutasAbiertas::coinciden(archivos[i], formasLista[i], abiertas[0], formas[0]);
    CHECK(RutasAbiertas::formasCalculadas() == antes,
          "dibujar la lista con formas precalculadas no calcula formas");
    std::vector<fs::path> vacia;
    RutasAbiertas::calcularFormas({}, vacia);
    CHECK(vacia.empty(), "una lista vacia no tiene formas");
}

// El filtro del arbol se recalcula solo cuando cambia algo de lo que depende.
void revisionDelFiltroDelArbol() {
    RevisionFiltroArbol revision;
    int arbolA = 0, arbolB = 0;
    CHECK(revision.necesitaRecalcular(&arbolA, "", 10), "el primer cuadro recalcula");
    CHECK(!revision.necesitaRecalcular(&arbolA, "", 11), "sin cambios no recalcula");
    CHECK(!revision.necesitaRecalcular(&arbolA, nullptr, 12), "un filtro nulo es igual a uno vacio");
    CHECK(!revision.necesitaRecalcular(&arbolA, "", 12), "el mismo cuadro dos veces no recalcula");
    CHECK(revision.necesitaRecalcular(&arbolA, "mod", 13), "un texto nuevo recalcula");
    CHECK(!revision.necesitaRecalcular(&arbolA, "mod", 14), "el mismo texto no recalcula");
    CHECK(revision.necesitaRecalcular(&arbolA, "mode", 15), "un texto mas largo recalcula");
    CHECK(revision.necesitaRecalcular(&arbolA, "", 16), "borrar el texto recalcula");
    CHECK(revision.necesitaRecalcular(&arbolB, "", 17), "otro arbol recalcula");
    revision.invalidar();
    CHECK(revision.necesitaRecalcular(&arbolB, "", 18), "tras invalidar (rescaneo) recalcula");
    CHECK(!revision.necesitaRecalcular(&arbolB, "", 19), "despues de recalcular vuelve a reutilizar");
    CHECK(revision.necesitaRecalcular(&arbolB, "", 21),
          "si el panel no se dibujo en el cuadro anterior recalcula");
}

// La firma dice si la secuencia de claves del cuadro es la misma que la del
// anterior; si no, guarda la nueva.
void firmaDeClavesDelMenu() {
    const std::vector<std::string> ventanas = {"BrowseFile", "ShowFolder",
                                               "Animaciones y Particulas", "Camaras"};
    FirmaClaves firma;
    auto recorrer = [&firma](const std::vector<std::string>& claves) {
        firma.comenzar();
        bool todasIguales = true;
        for (const std::string& c : claves) todasIguales = firma.agregar(c) && todasIguales;
        const bool igual = firma.terminar();
        return igual && todasIguales;
    };
    CHECK(!recorrer(ventanas), "sin secuencia guardada no es igual");
    CHECK(recorrer(ventanas), "la misma secuencia es igual");
    CHECK(recorrer(ventanas), "y lo sigue siendo en los cuadros siguientes");
    std::vector<std::string> conPanel = ventanas;
    conPanel.insert(conPanel.end() - 1, "mod.ejemplo.panel");
    CHECK(!recorrer(conPanel), "una clave nueva en el medio no es igual");
    CHECK(recorrer(conPanel), "la secuencia nueva queda guardada");
    CHECK(!recorrer(ventanas), "quitar una clave no es igual");
    std::vector<std::string> otroOrden = {"ShowFolder", "BrowseFile",
                                          "Animaciones y Particulas", "Camaras"};
    CHECK(!recorrer(otroOrden), "las mismas claves en otro orden no son iguales");
    std::vector<std::string> corta(ventanas.begin(), ventanas.end() - 1);
    recorrer(ventanas);
    CHECK(!recorrer(corta), "una secuencia mas corta no es igual");
    CHECK(!recorrer(ventanas), "volver a la mas larga no es igual");
    std::vector<std::string> repetida = {"Camaras", "BrowseFile", "Camaras"};
    recorrer(repetida);
    CHECK(recorrer(repetida), "una secuencia con claves repetidas igual a la guardada es igual");
    firma.comenzar();
    CHECK(firma.agregar("Camaras") && !firma.agregar("ShowFolder") && !firma.agregar("Camaras") &&
              !firma.terminar(),
          "despues de la primera diferencia ninguna clave cuenta como igual");
    firma.olvidar();
    CHECK(!recorrer(repetida), "tras olvidar ninguna secuencia es igual");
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

// En sesiones largas los instantes absolutos son grandes: el delta y el
// restante del limite de FPS conservan la resolucion del cuadro.
void relojEnSesionesLargas() {
    const double horas[] = {2.3, 10.0, 18.2};
    for (double h : horas) {
        RelojCuadros reloj;
        const double inicio = h * 3600.0;
        reloj.iniciar(inicio);
        float peor = 0.0f;
        for (int i = 1; i <= 120; ++i) {
            reloj.avanzar(inicio + i / 60.0);
            peor = std::max(peor, std::fabs(reloj.delta - 1.0f / 60.0f));
        }
        CHECK(peor < 1e-6f, "a las " << h << " h el delta de un cuadro de 1/60 s es exacto (error "
                                     << peor << ")");
        CHECK(std::fabs(reloj.fps - 60.0f) < 1e-3f, "a las " << h << " h los FPS son 60");
        CHECK(std::fabs(reloj.restante(60, inicio + 2.0 + 0.005) - (1.0 / 60.0 - 0.005)) < 1e-9,
              "a las " << h << " h el restante del limite de FPS es exacto");
    }
}

}  // namespace

void editorPorCuadroSinDibujar() {
    coincidenciaDeRutasAbiertas();
    formasCanonicasCacheadas();
    revisionDelFiltroDelArbol();
    firmaDeClavesDelMenu();
    relojPorCuadro();
    relojEnSesionesLargas();
}
