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
// Pruebas headless de los efectos de pantalla de componente: que efectos se
// ven segun la camara o la zona (mezcla, fundidos, prioridad y orden) y los
// uniforms que se leen del fragment para el Inspector.

#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

#include "../FunshiEngineGL/src/Rendering/Efectos/PlantillaEfecto.h"
#include "../FunshiEngineGL/src/Rendering/Efectos/ReflexionUniforms.h"
#include "../FunshiEngineGL/src/Rendering/Shaders/GestorShaders.h"
#include "../FunshiEngineGL/src/Rendering/Shaders/ShaderSources.h"
#include "../FunshiEngineGL/src/Rendering/Efectos/ResolucionEfectos.h"
#include "ShadersTestsDetalle.h"

namespace {

using funshi::escena::EfectoPantalla;
using funshi::escena::ParametroEfecto;

bool cerca(float a, float b) { return std::fabs(a - b) < 1e-4f; }

// Una fuente con su estado propio.
struct Fuente {
    EfectoPantalla datos;
    glm::mat4 mundo{1.0f};
    float peso = 0.0f;
    bool iniciado = false;
    float tiempo = 0.0f;
    Rendering::FuenteEfecto ver() {
        Rendering::FuenteEfecto f;
        f.datos = &datos;
        f.mundo = mundo;
        f.peso = &peso;
        f.pesoIniciado = &iniciado;
        f.tiempoVisible = &tiempo;
        return f;
    }
};

std::vector<Rendering::EfectoResuelto> resolver(std::vector<Fuente*> fuentes,
                                                const Rendering::VistaEfectos& vista) {
    std::vector<Rendering::FuenteEfecto> v;
    for (Fuente* f : fuentes) v.push_back(f->ver());
    return Rendering::resolverEfectos(v, vista);
}

}  // namespace

void testZonasEfectos() {
    std::cout << "-- efectos: camara, zonas, mezcla y fundidos" << std::endl;
    EfectoPantalla caja;
    caja.modo = EfectoPantalla::Zona;
    caja.tamano[0] = caja.tamano[1] = caja.tamano[2] = 4.0f;
    caja.distanciaMezcla = 2.0f;
    const glm::mat4 enX10 = glm::translate(glm::mat4(1.0f), glm::vec3(10, 0, 0));
    CHECK(Rendering::distanciaZona(caja, enX10, glm::vec3(10, 1, -1)) == 0.0f,
          "adentro de la caja la distancia es 0");
    CHECK(cerca(Rendering::distanciaZona(caja, enX10, glm::vec3(13, 0, 0)), 1.0f),
          "a 1 unidad de la cara de la caja la distancia es 1");
    const glm::mat4 escalada = glm::scale(enX10, glm::vec3(2.0f));
    CHECK(cerca(Rendering::distanciaZona(caja, escalada, glm::vec3(15, 0, 0)), 1.0f),
          "la escala del objeto agranda la zona y la distancia se mide en el mundo");
    const glm::mat4 rotada = glm::rotate(enX10, glm::radians(45.0f), glm::vec3(0, 1, 0));
    CHECK(Rendering::distanciaZona(caja, rotada, glm::vec3(12.5f, 0, 0)) == 0.0f,
          "la caja girada 45 grados llega mas lejos en diagonal");

    EfectoPantalla esfera = caja;
    esfera.forma = EfectoPantalla::Esfera;
    CHECK(Rendering::distanciaZona(esfera, enX10, glm::vec3(11.9f, 0, 0)) == 0.0f &&
              cerca(Rendering::distanciaZona(esfera, enX10, glm::vec3(10, 3, 0)), 1.0f),
          "la esfera usa la mitad del tamano como radio");
    CHECK(Rendering::distanciaZona(caja, glm::mat4(0.0f), glm::vec3(0)) > 1e20f,
          "una zona con escala 0 no ocupa lugar");

    Rendering::VistaEfectos vista;
    vista.posicionCamara = glm::vec3(13, 0, 0);
    CHECK(cerca(Rendering::pesoObjetivo(caja, enX10, vista), 0.5f),
          "a mitad de la distancia de mezcla el peso es 0,5");
    vista.posicionCamara = glm::vec3(20, 0, 0);
    CHECK(Rendering::pesoObjetivo(caja, enX10, vista) == 0.0f, "lejos de la zona no se ve");
    caja.distanciaMezcla = 0.0f;
    vista.posicionCamara = glm::vec3(12.01f, 0, 0);
    CHECK(Rendering::pesoObjetivo(caja, enX10, vista) == 0.0f,
          "sin mezcla, apenas afuera ya no se ve");

    EfectoPantalla camara;
    CHECK(Rendering::pesoObjetivo(camara, glm::mat4(1.0f), vista) == 1.0f,
          "fijo en camara sin nombre: se ve con cualquier camara");
    camara.camara = "Camara jugador";
    vista.camara = "Otra";
    CHECK(Rendering::pesoObjetivo(camara, glm::mat4(1.0f), vista) == 0.0f,
          "fijo en otra camara: no se ve");
    vista.camara = "Camara jugador";
    CHECK(Rendering::pesoObjetivo(camara, glm::mat4(1.0f), vista) == 1.0f,
          "fijo en la camara que dibuja: se ve");

    // Fundidos: el primer frame salta y despues se acerca al objetivo.
    Fuente f;
    f.datos.shader = "/p/a.frag";
    f.datos.modo = EfectoPantalla::Zona;
    f.datos.distanciaMezcla = 0.0f;
    f.datos.fundidoEntrada = 1.0f;
    f.datos.fundidoSalida = 0.5f;
    f.datos.intensidad = 0.8f;
    Rendering::VistaEfectos v;
    v.dt = 0.25f;
    v.posicionCamara = glm::vec3(0);
    auto r = resolver({&f}, v);
    CHECK(r.size() == 1 && cerca(r[0].intensidad, 0.8f) && f.peso == 1.0f,
          "el primer frame toma el peso de una vez (intensidad x peso)");
    v.posicionCamara = glm::vec3(100, 0, 0);
    r = resolver({&f}, v);
    CHECK(r.size() == 1 && cerca(f.peso, 0.5f), "al salir baja con el fundido de salida");
    r = resolver({&f}, v);
    CHECK(r.empty() && f.peso == 0.0f && f.tiempo == 0.0f,
          "al terminar de salir no se dibuja y su tiempo vuelve a 0");
    v.posicionCamara = glm::vec3(0);
    r = resolver({&f}, v);
    CHECK(r.size() == 1 && cerca(f.peso, 0.25f) && cerca(r[0].tiempoEfecto, 0.25f),
          "al entrar sube con el fundido de entrada y cuenta su tiempo");

    // Editor: solo los que piden previsualizarse.
    Fuente oculto;
    oculto.datos.shader = "/p/b.frag";
    oculto.datos.previsualizarEnEditor = false;
    Rendering::VistaEfectos editor;
    editor.vistaEditor = true;
    CHECK(resolver({&oculto}, editor).empty(), "en el editor no se ve si no pide previsualizarse");
    Fuente sinShader;
    CHECK(resolver({&sinShader}, Rendering::VistaEfectos{}).empty(), "sin shader no se dibuja");
}

void testCadenaEfectosComponente() {
    std::cout << "-- efectos: prioridad y orden de los componentes" << std::endl;
    Fuente a, b, c, d;
    a.datos.shader = "/p/tono.frag";
    a.datos.orden = 5;
    b.datos.shader = "/p/lluvia.frag";
    b.datos.orden = -1;
    c.datos.shader = "/p/tono.frag";  // mismo shader que a, mas prioridad
    c.datos.orden = 5;
    c.datos.prioridad = 3;
    c.datos.intensidad = 0.4f;
    d.datos.shader = "/p/grano.frag";
    d.datos.orden = 5;
    d.datos.prioridad = 9;
    d.datos.parametros.resize(1);
    const auto r = resolver({&a, &b, &c, &d}, Rendering::VistaEfectos{});
    CHECK(r.size() == 3, "el mismo shader en dos componentes se dibuja una vez");
    CHECK(r.size() == 3 && r[0].archivo == "/p/lluvia.frag", "el menor orden va primero");
    CHECK(r.size() == 3 && r[1].archivo == "/p/grano.frag" && r[2].archivo == "/p/tono.frag",
          "a igual orden va primero el de mayor prioridad");
    CHECK(r.size() == 3 && cerca(r[2].intensidad, 0.4f) && r[2].prioridad == 3,
          "del shader repetido queda el de mayor prioridad");
    CHECK(r.size() == 3 && r[1].uniformes == &d.datos.parametros,
          "cada efecto lleva los parametros de su componente");
}

void testReflexionUniforms() {
    std::cout << "-- efectos: uniforms del fragment para el Inspector" << std::endl;
    const std::string fuente =
        "#version 330 core\n"
        "#include \"efecto_comun\"\n"
        "uniform float uFuerza;\n"
        "uniform vec2 uCentro; // centro de la onda\n"
        "uniform highp vec3 uViento;\n"
        "uniform vec4 uTinte;   // Color del tinte\n"
        "uniform vec4 uCaja;\n"
        "uniform sampler2D uRuido;\n"
        "uniform float uIntensidad;\n"
        "uniform mat4 uMatriz;\n"
        "uniform float uLista[4];\n"
        "uniform float uA, uB;\n"
        "// uniform float uComentado;\n"
        "/* uniform float uEnBloque;\n"
        "   uniform float uTambien; */\n"
        "uniform float uFuerza;\n"
        "void main() {}\n";
    const auto u = Rendering::reflejarUniforms(fuente);
    CHECK(u.size() == 6, "se listan los seis uniforms propios editables");
    CHECK(u.size() == 6 && u[0].nombre == "uFuerza" && u[0].tipo == ParametroEfecto::Flotante &&
              u[1].tipo == ParametroEfecto::Vec2 && u[2].nombre == "uViento" &&
              u[2].tipo == ParametroEfecto::Vec3,
          "float, vec2 y vec3 (con precision) en su orden");
    CHECK(u.size() == 6 && u[3].tipo == ParametroEfecto::ColorRGBA &&
              u[4].tipo == ParametroEfecto::Vec4 && u[5].tipo == ParametroEfecto::Textura,
          "un vec4 con color en el comentario es color; sampler2D es textura");

    std::vector<ParametroEfecto> params(2);
    params[0].nombre = "uFuerza";
    params[0].valor[0] = 0.7f;
    params[1].nombre = "uViejo";
    CHECK(Rendering::sincronizarParametros(u, params), "sincronizar con uniforms nuevos cambia");
    CHECK(params.size() == 6 && params[0].valor[0] == 0.7f && params[3].valor[0] == 1.0f &&
              params[3].valor[3] == 1.0f,
          "se conserva el valor existente y los colores nuevos arrancan en blanco");
    CHECK(!Rendering::sincronizarParametros(u, params), "sincronizar dos veces no cambia nada");
    auto cambiado = u;
    cambiado[0].tipo = ParametroEfecto::Vec2;
    Rendering::sincronizarParametros(cambiado, params);
    CHECK(params[0].tipo == ParametroEfecto::Vec2 && params[0].valor[0] == 0.0f,
          "si cambia el tipo del uniform el valor vuelve a 0");
}

void testPlantillaEfecto() {
    std::cout << "-- efectos: plantilla del taller" << std::endl;
    using funshi::escena::ParametroEfecto;
    const std::string fuente = Rendering::plantillaEfecto();

    // Se preprocesa con el fragmento comun como cualquier efecto del proyecto.
    BackendFalso backend;
    Rendering::GestorShaders gestor(backend);
    gestor.registrarShader("taller:vista", kEfectoVertexShader, fuente);
    bool compilo = true;
    try {
        gestor.obtener("taller:vista");
    } catch (const std::exception&) {
        compilo = false;
    }
    CHECK(compilo && backend.ultimoFragment.find("#include") == std::string::npos &&
              backend.ultimoFragment.find("uIntensidad") != std::string::npos,
          "la plantilla incluye efecto_comun y se preprocesa");

    // Sus uniforms aparecen en el Inspector: el tinte como color.
    const auto uniforms = Rendering::reflejarUniforms(fuente);
    CHECK(uniforms.size() == 2, "la plantilla declara dos uniforms editables");
    CHECK(!uniforms.empty() && uniforms[0].nombre == "uTinte" &&
              uniforms[0].tipo == ParametroEfecto::ColorRGBA,
          "uTinte se edita como color");

    CHECK(Rendering::nombreArchivoEfecto("Mi efecto") == "Mi_efecto.frag",
          "los espacios pasan a guion bajo");
    CHECK(Rendering::nombreArchivoEfecto(" lluvia.FRAG ") == "lluvia.frag",
          "la extension escrita no se duplica");
    CHECK(Rendering::nombreArchivoEfecto("../x/y") == "xy.frag",
          "no se puede salir de la carpeta Efectos");
    CHECK(Rendering::nombreArchivoEfecto("  ").empty() &&
              Rendering::nombreArchivoEfecto("!!!").empty() &&
              Rendering::nombreArchivoEfecto("_ _").empty(),
          "un nombre sin letras ni numeros no sirve");

    const auto px = Rendering::patronPruebaEfecto(64, 32);
    CHECK(px.size() == 64u * 32u * 4u, "el patron de prueba tiene el tamano pedido");
    bool opaco = true, hayRojo = false;
    for (std::size_t i = 0; i < px.size(); i += 4) {
        opaco = opaco && px[i + 3] == 255;
        hayRojo = hayRojo || (px[i] > 200 && px[i + 1] < 80);
    }
    CHECK(opaco && hayRojo, "el patron es opaco y tiene circulos de color");
    CHECK(Rendering::patronPruebaEfecto(0, 10).empty(), "tamano 0 da un patron vacio");
}
