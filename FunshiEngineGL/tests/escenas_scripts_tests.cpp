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
// Pruebas headless de lo que ven los scripts al cambiar de escena: el pedido
// de cambio (primero gana, por posicion, recargar), los avisos de carga y
// descarga con su dueno, y los datos de la partida (tipos, archivo).
#include "Behaviour/AvisosEscenaScript.h"
#include "Behaviour/DatosPartida.h"
#include "Hilos/TareasScript.h"
#include "Scenes/Indice/CambioEscenaJuego.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

int total = 0;
int fallos = 0;

void check(bool cond, const char* msg, int linea) {
    ++total;
    if (!cond) {
        ++fallos;
        std::cerr << "FALLO (linea " << linea << "): " << msg << "\n";
    }
}

#define CHECK(c, m) check((c), (m), __LINE__)

CatalogoEscenasJuego::Catalogo catalogoDePrueba() {
    CatalogoEscenasJuego::Catalogo c;
    c.actual = "menu";
    c.escenas.push_back({"menu", "Menu", "m.db", "m/", -1});
    c.escenas.push_back({"nivel1", "Nivel 1", "n1.db", "n1/", -1});
    c.escenas.push_back({"nivel2", "Nivel 2", "n2.db", "n2/", -1});
    c.escenas.push_back({"rota", "Rota", "", "", -1});
    return c;
}

void pruebaCambioEscena() {
    CambioEscenaJuego e;
    CHECK(!e.solicitar("Menu"), "fuera del juego no se cambia de escena");
    CHECK(e.actualNombre().empty() && e.actualIndice() == -1, "fuera del juego no hay escena");

    e.fijarDisponible([](const CatalogoEscenasJuego::Escena& esc) { return !esc.rutaBBDD.empty(); });
    e.iniciar(catalogoDePrueba());
    CHECK(e.enJuego(), "el juego empieza");
    CHECK(e.actualId() == "menu" && e.inicioId() == "menu", "arranca en la escena abierta");
    CHECK(e.actualNombre() == "Menu" && e.actualIndice() == 0, "nombre y posicion de la abierta");
    CHECK(e.cantidad() == 4 && e.nombre(1) == "Nivel 1" && e.nombre(9).empty(),
          "lista de escenas por posicion");
    CHECK(e.existe("nivel 2") && e.existe("nivel2") && !e.existe("Nivel 3") && !e.existe(""),
          "existe por nombre sin mayusculas o por id");

    CHECK(!e.solicitar("No esta"), "una escena que no existe no se pide");
    CHECK(!e.solicitar("Rota"), "una escena sin archivos no se pide");
    CHECK(!e.hayPendiente(), "los pedidos fallidos no dejan nada pendiente");

    CHECK(e.solicitarIndice(1), "se pide por posicion");
    CHECK(!e.solicitar("Nivel 2"), "el segundo pedido del mismo frame pierde");
    CHECK(!e.solicitarIndice(2), "tambien por posicion");
    CHECK(!e.recargar(), "y recargar");
    CHECK(e.tomarPendiente() == "nivel1", "queda el primer pedido");
    CHECK(!e.hayPendiente(), "tomarlo lo olvida");
    e.fijarActual("nivel1");
    CHECK(e.actualIndice() == 1 && e.actualNombre() == "Nivel 1", "la escena nueva queda abierta");
    CHECK(e.inicioId() == "menu", "la del inicio no cambia");

    CHECK(!e.solicitarIndice(-1) && !e.solicitarIndice(4), "posiciones fuera de rango");
    CHECK(e.recargar(), "recargar pide la escena abierta");
    CHECK(e.tomarPendiente() == "nivel1", "recargar es volver a la misma");
    CHECK(e.solicitar("nivel 2"), "el frame siguiente se puede pedir otra");
    e.tomarPendiente();

    e.terminar();
    CHECK(!e.enJuego() && e.cantidad() == 0 && e.actualId().empty(), "terminar borra todo");
    CHECK(!e.recargar(), "sin juego no hay nada que recargar");
}

void pruebaAvisosEscena() {
    AvisosEscenaScript avisos;
    std::vector<std::string> orden;
    int scriptA = 0, scriptB = 0;
    const void* duenoVisto = nullptr;
    int liberados = 0;

    avisos.suscribir(&scriptA, AvisosEscenaScript::Aviso::CargarEscena,
                     [&](const AvisosEscenaScript::Datos& d) {
                         orden.push_back("A:" + d.escena + "<" + d.otra);
                         duenoVisto = TareasScript::duenoActual();
                     },
                     [&] { ++liberados; });
    const int idB = avisos.suscribir(
        &scriptB, AvisosEscenaScript::Aviso::DescargarEscena,
        [&](const AvisosEscenaScript::Datos& d) { orden.push_back("B:" + d.escena + ">" + d.otra); },
        [&] { ++liberados; });
    CHECK(avisos.oyentes() == 2 && avisos.oyentes(&scriptA) == 1, "dos oyentes, uno por script");

    AvisosEscenaScript::Datos descargar;
    descargar.aviso = AvisosEscenaScript::Aviso::DescargarEscena;
    descargar.escena = "Menu";
    descargar.otra = "Nivel 1";
    avisos.emitir(descargar);
    AvisosEscenaScript::Datos cargar;
    cargar.aviso = AvisosEscenaScript::Aviso::CargarEscena;
    cargar.escena = "Nivel 1";
    cargar.otra = "Menu";
    avisos.emitir(cargar);
    CHECK(orden.size() == 2 && orden[0] == "B:Menu>Nivel 1" && orden[1] == "A:Nivel 1<Menu",
          "cada aviso llega solo a los suyos, con la escena y la otra");
    CHECK(duenoVisto == &scriptA, "el oyente corre como codigo de su script");
    CHECK(TareasScript::duenoActual() == nullptr, "despues no queda dueno fijado");

    CHECK(avisos.desuscribir(idB) && liberados == 1, "desuscribir libera una vez");
    CHECK(!avisos.desuscribir(idB), "dos veces no");
    avisos.quitarDe(&scriptA);
    CHECK(avisos.oyentes() == 0 && liberados == 2, "quitar los de un script los libera");

    // Un oyente que se quita a si mismo durante el aviso se libera al terminar.
    int liberadoPropio = 0;
    int id = 0;
    bool seguiaVivo = false;
    id = avisos.suscribir(&scriptA, AvisosEscenaScript::Aviso::CargarEscena,
                          [&](const AvisosEscenaScript::Datos&) {
                              avisos.desuscribir(id);
                              seguiaVivo = liberadoPropio == 0;
                          },
                          [&] { ++liberadoPropio; });
    avisos.emitir(cargar);
    CHECK(seguiaVivo && liberadoPropio == 1, "quitarse dentro del aviso es seguro");

    // Un oyente que falla no corta a los demas.
    int llamados = 0;
    avisos.suscribir(&scriptA, AvisosEscenaScript::Aviso::CargarEscena,
                     [](const AvisosEscenaScript::Datos&) { throw std::runtime_error("x"); });
    avisos.suscribir(&scriptB, AvisosEscenaScript::Aviso::CargarEscena,
                     [&](const AvisosEscenaScript::Datos&) { ++llamados; });
    avisos.emitir(cargar);
    CHECK(llamados == 1, "un oyente que falla no corta a los demas");
    avisos.quitarDe(nullptr);
    CHECK(avisos.oyentes() == 0, "quitar todos");

    int liberadoSinOyente = 0;
    CHECK(avisos.suscribir(&scriptA, AvisosEscenaScript::Aviso::CargarEscena, nullptr,
                           [&] { ++liberadoSinOyente; }) == 0 &&
              liberadoSinOyente == 1,
          "sin oyente devuelve 0 y libera");
}

void pruebaDatosPartida() {
    DatosPartida d;
    CHECK(d.fijarNumero("vidas", 3) && d.numero("vidas") == 3.0, "numero");
    CHECK(d.fijarTexto("nombre", "Ana") && d.texto("nombre") == "Ana", "texto");
    CHECK(d.fijarLogico("jefe", true) && d.logico("jefe"), "verdadero o falso");
    CHECK(d.fijarJson("inventario", R"({"llaves":2,"items":["espada"]})"), "JSON");
    CHECK(!d.fijarJson("roto", "{no es json"), "JSON invalido no entra");
    CHECK(!d.existe("roto"), "y no deja la clave");
    CHECK(!d.fijarNumero("", 1) && !d.fijarNumero(std::string(300, 'x'), 1), "claves invalidas");

    CHECK(d.tipo("vidas") == DatosPartida::Tipo::Numero &&
              d.tipo("nombre") == DatosPartida::Tipo::Texto &&
              d.tipo("jefe") == DatosPartida::Tipo::Logico &&
              d.tipo("inventario") == DatosPartida::Tipo::Json &&
              d.tipo("nada") == DatosPartida::Tipo::Ninguno,
          "cada clave sabe su tipo");
    CHECK(d.numero("nombre", -1) == -1 && d.texto("vidas", "?") == "?" && !d.logico("vidas"),
          "otro tipo devuelve el valor por defecto");
    CHECK(d.json("vidas") == "3.0" || d.json("vidas") == "3", "un numero como JSON");
    CHECK(d.json("nombre") == "\"Ana\"", "un texto como JSON");
    CHECK(d.json("nada").empty(), "sin la clave no hay JSON");

    CHECK(d.fijarNumero("vidas", 2) && d.numero("vidas") == 2 && d.cantidad() == 4,
          "fijar de nuevo reemplaza");
    CHECK(d.fijarTexto("vidas", "muchas") && d.tipo("vidas") == DatosPartida::Tipo::Texto,
          "y puede cambiar de tipo");
    const auto claves = d.claves();
    CHECK(claves.size() == 4 && claves[0] == "inventario" && claves[3] == "vidas",
          "claves en orden alfabetico");

    const auto carpeta =
        std::filesystem::temp_directory_path() / "funshi_datos_partida_tests";
    std::filesystem::remove_all(carpeta);
    const std::string ruta = (carpeta / "guardado" / "partida.json").string();
    std::string error;
    CHECK(d.guardar(ruta, &error), "guardar crea la carpeta y escribe");
    CHECK(!std::filesystem::exists(ruta + ".tmp"), "no queda el temporal");

    DatosPartida otra;
    otra.fijarNumero("vieja", 1);
    CHECK(otra.cargar(ruta, &error), "cargar lee el archivo");
    CHECK(!otra.existe("vieja"), "cargar reemplaza todo");
    CHECK(otra.texto("vidas") == "muchas" && otra.texto("nombre") == "Ana" && otra.logico("jefe"),
          "los valores vuelven iguales");
    CHECK(otra.json("inventario") == R"({"items":["espada"],"llaves":2})", "el JSON vuelve igual");

    {
        std::ofstream roto(carpeta / "roto.json");
        roto << "[1,2,3]";
    }
    CHECK(!otra.cargar((carpeta / "roto.json").string(), &error) && !error.empty(),
          "un archivo que no es un objeto no se carga");
    CHECK(otra.cantidad() == 4, "y no cambia nada");
    CHECK(!otra.cargar((carpeta / "no-existe.json").string()), "un archivo que no existe tampoco");

    CHECK(otra.borrar("jefe") && !otra.borrar("jefe") && otra.cantidad() == 3, "borrar una clave");
    otra.limpiar();
    CHECK(otra.cantidad() == 0, "limpiar deja vacio");
    std::filesystem::remove_all(carpeta);
}

}  // namespace

int main() {
    pruebaCambioEscena();
    pruebaAvisosEscena();
    pruebaDatosPartida();
    if (fallos > 0) {
        std::cerr << "FALLOS: " << fallos << " de " << total << " comprobaciones\n";
        return 1;
    }
    std::cout << "OK: " << total << " comprobaciones, 0 fallos\n";
    return 0;
}
