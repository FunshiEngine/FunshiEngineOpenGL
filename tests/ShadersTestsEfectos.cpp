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
// Pruebas headless de los efectos de pantalla: el fragmento comun y el efecto
// de paso en el gestor de shaders, y el estado de la cadena (intensidades,
// fundidos, parametros, orden y fallos) sin contexto grafico.

#include <cmath>

#include "../FunshiEngineGL/src/Rendering/Efectos/EfectosPantalla.h"
#include "ShadersTestsDetalle.h"

void testShadersDeEfectos() {
    std::cout << "-- shaders: fragmento comun y efecto de paso" << std::endl;

    BackendFalso backend;
    Rendering::GestorShaders gestor(backend);
    CHECK(gestor.tiene("efecto_paso"), "el gestor conoce efecto_paso");
    bool compilo = true;
    try {
        gestor.obtener("efecto_paso");
    } catch (const std::exception&) {
        compilo = false;
    }
    CHECK(compilo, "efecto_paso se preprocesa sin errores");
    CHECK(backend.ultimoFragment.find("#include") == std::string::npos &&
              backend.ultimoFragment.find("uniform sampler2D uEscena") !=
                  std::string::npos,
          "efecto_paso trae el fragmento comun resuelto");
    CHECK(backend.ultimoVertex.find("gl_VertexID") != std::string::npos &&
              backend.ultimoVertex.find("vUv") != std::string::npos,
          "los efectos usan el triangulo de pantalla completa con UV");

    // Un efecto del proyecto usa el mismo fragmento comun.
    gestor.registrarShader("efecto_archivo:prueba.frag", "#version 330 core\nvoid main(){}\n",
                           "#version 330 core\n#include \"efecto_comun\"\nvoid main(){}\n");
    gestor.obtener("efecto_archivo:prueba.frag");
    CHECK(backend.ultimoFragment.find("uTiempoEfecto") != std::string::npos &&
              backend.ultimoFragment.find("uParametros") != std::string::npos,
          "un fragment del proyecto puede incluir efecto_comun");

    // Recarga: olvidar un programa lo recompila con el fuente nuevo.
    const int antes = backend.programasCreados;
    gestor.registrarShader("efecto_archivo:prueba.frag", "#version 330 core\nvoid main(){}\n",
                           "#version 330 core\n#include \"efecto_comun\"\n"
                           "void main(){ FragColor = vec4(1.0); }\n");
    gestor.obtener("efecto_archivo:prueba.frag");
    CHECK(backend.programasCreados == antes,
          "sin olvidar, el programa compilado se sigue usando");
    gestor.olvidar("efecto_archivo:prueba.frag");
    gestor.obtener("efecto_archivo:prueba.frag");
    CHECK(backend.programasCreados == antes + 1 &&
              backend.ultimoFragment.find("vec4(1.0)") != std::string::npos,
          "olvidar el programa lo recompila con el fuente nuevo");
}

void testEstadoEfectos() {
    std::cout << "-- efectos: intensidad, fundidos, parametros y orden" << std::endl;
    using Rendering::EfectosPantalla;
    EfectosPantalla e;
    const std::string a = "Shaders/a.frag", b = "Shaders/b.glsl", c = "Shaders/c.frag";

    CHECK(!e.hayActivos(), "sin efectos no hay nada que dibujar");
    CHECK(!e.fijar("sodio", 1.0f, 0.0f), "un nombre que no es un fragment se rechaza");
    CHECK(!e.fijarParametro("sodio", 0, 1.0f), "ni se le fijan parametros");
    CHECK(e.fijar(a, 1.0f, 0.0f, "/proyecto/Shaders/a.frag"), "un fragment se prende");
    CHECK(e.intensidad(a) == 1.0f, "sin fundido llega de una vez");
    CHECK(e.fijar(b, 2.0f, 0.0f) && e.intensidad(b) == 1.0f, "la intensidad se acota a 1");
    CHECK(e.fijar(c, std::nanf(""), 0.0f) && e.intensidad(c) == 0.0f && e.activos().size() == 2,
          "una intensidad NaN cuenta como apagado");

    e.fijar(c, 1.0f, 2.0f);
    CHECK(e.intensidad(c) == 0.0f, "con fundido arranca en 0");
    for (int i = 0; i < 5; ++i) e.avanzar(0.2f);
    CHECK(std::fabs(e.intensidad(c) - 0.5f) < 1e-4f, "a mitad del fundido va por la mitad");
    for (int i = 0; i < 10; ++i) e.avanzar(0.2f);
    CHECK(e.intensidad(c) == 1.0f, "el fundido termina en el objetivo");
    e.avanzar(10.0f);
    CHECK(std::fabs(e.tiempo() - 3.25f) < 1e-4f, "un frame muy largo cuenta como 0,25 s");

    // Orden de la cadena: el orden en que se prendieron.
    const auto activos = e.activos();
    CHECK(activos.size() == 3 && activos[0]->nombre == a && activos[1]->nombre == b &&
              activos[2]->nombre == c,
          "la cadena sigue el orden en que se prendieron");
    CHECK(!activos.empty() && activos[0]->archivo == "/proyecto/Shaders/a.frag" &&
              activos[1]->archivo == b,
          "cada efecto lleva su ruta resuelta (o el nombre si no se dio)");

    // Parametros: cambiados y guardados antes de prender.
    CHECK(e.parametro(a, 0) == 0.0f, "los parametros arrancan en 0");
    CHECK(e.fijarParametro(a, 0, 0.3f) && e.parametro(a, 0) == 0.3f, "un parametro se cambia");
    CHECK(!e.fijarParametro(a, 4, 1.0f) && !e.fijarParametro(a, -1, 1.0f),
          "solo hay cuatro parametros");
    const std::string d = "Shaders/d.frag";
    CHECK(e.fijarParametro(d, 2, 0.7f) && e.parametro(d, 2) == 0.7f,
          "se puede fijar antes de prender");
    e.fijar(d, 1.0f, 0.0f);
    CHECK(e.parametro(d, 2) == 0.7f && e.parametro(d, 0) == 0.0f,
          "al prender usa lo guardado y el resto en 0");

    // Apagar con fundido y que desaparezca.
    e.fijar(b, 0.0f, 0.5f);
    e.avanzar(0.25f);
    CHECK(e.intensidad(b) > 0.0f, "apagando con fundido todavia se ve");
    e.avanzar(0.25f);
    e.avanzar(0.01f);
    CHECK(e.intensidad(b) == 0.0f, "al terminar el fundido se apaga");
    bool sigue = false;
    for (const auto* x : e.activos()) sigue = sigue || x->nombre == b;
    CHECK(!sigue, "un efecto apagado sale de la cadena");

    // El tiempo del efecto vuelve a 0 al prenderlo otra vez y va al final.
    e.fijar(b, 1.0f, 0.0f);
    const auto otraVez = e.activos();
    CHECK(!otraVez.empty() && otraVez.back()->nombre == b && otraVez.back()->tiempoEfecto == 0.0f,
          "al volver a prender arranca en 0 y va al final de la cadena");

    // Un fragment que no compila sale de la cadena hasta que cambia.
    e.marcarFallo(a);
    bool hayA = false;
    for (const auto* x : e.activos()) hayA = hayA || x->nombre == a;
    CHECK(!hayA, "un efecto que no compila no se dibuja");
    e.quitarFallo("/proyecto/Shaders/a.frag");
    hayA = false;
    for (const auto* x : e.activos()) hayA = hayA || x->nombre == a;
    CHECK(hayA, "cuando su archivo cambia se vuelve a intentar");

    e.quitarTodos();
    CHECK(!e.hayActivos() && e.tiempo() == 0.0f && e.parametro(d, 2) == 0.0f,
          "quitarTodos apaga todo y olvida los parametros");
    CHECK(EfectosPantalla::esArchivo("Shaders/X.FRAG") && EfectosPantalla::esArchivo("a.glsl") &&
              !EfectosPantalla::esArchivo("sodio") && !EfectosPantalla::esArchivo(".frag.png"),
          "solo las rutas .frag y .glsl son efectos");
}
