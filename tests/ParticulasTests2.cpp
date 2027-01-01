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
#include "ParticulasTestsDetalle.h"

#include <memory>

void probarLectorPerfil() {
    TempPruebas::CarpetaPrueba carpeta("funshi_particulas_tests");
    const std::string base = carpeta.ruta().string();

    // Un perfil completo.
    const std::string ruta = base + "/humo.json";
    escribirArchivo(ruta, R"({
  "version": 1,
  "nombre": "Humo",
  "textura": "particulas/humo.png",
  "vida": [0.6, 1.2],
  "velocidad": [1.0, 2.0],
  "aceleracion": [0.0, -1.0, 0.5],
  "rozamiento": 0.25,
  "tamanos": [0.4, 1.0, 1.2],
  "colores": [[1, 1, 1, 0.6], [0.5, 0.5, 0.5, 0.0]]
})");
    PerfilParticula perfil;
    std::string error;
    CHECK(cargarPerfilDesdeJson(ruta, perfil, error),
          "Lector: un perfil valido se carga");
    CHECK(perfil.nombre == "Humo", "Lector: se lee el nombre");
    CHECK(perfil.textura == "particulas/humo.png", "Lector: se lee la textura");
    CHECK(cerca(perfil.vidaMinima, 0.6f) && cerca(perfil.vidaMaxima, 1.2f),
          "Lector: se lee el rango de vida");
    CHECK(cerca(perfil.velocidadMinima, 1.0f) && cerca(perfil.velocidadMaxima, 2.0f),
          "Lector: se lee el rango de velocidad");
    CHECK(cerca(perfil.aceleracion[1], -1.0f) && cerca(perfil.aceleracion[2], 0.5f),
          "Lector: se lee la aceleracion");
    CHECK(cerca(perfil.rozamiento, 0.25f), "Lector: se lee el rozamiento");
    CHECK(perfil.tamanos.size() == 3, "Lector: se lee la curva de tamanos");
    CHECK(perfil.colores.size() == 2, "Lector: se lee la curva de colores");
    CHECK(cerca(perfil.colores[0][3], 0.6f), "Lector: se lee el alfa del color");
    CHECK(perfil.tieneCurvas(), "Lector: un perfil con curvas lo dice");

    // Un perfil minimo: todos los campos son opcionales.
    const std::string minimo = base + "/minimo.json";
    escribirArchivo(minimo, "{ \"nombre\": \"Simple\" }");
    PerfilParticula simple;
    CHECK(cargarPerfilDesdeJson(minimo, simple, error),
          "Lector: un perfil con un solo campo se carga");
    CHECK(simple.nombre == "Simple", "Lector: se lee el nombre del perfil minimo");
    CHECK(!simple.tieneCurvas(), "Lector: el perfil minimo no tiene curvas");

    // Errores.
    PerfilParticula descartada;
    CHECK(!cargarPerfilDesdeJson(base + "/no-existe.json", descartada, error),
          "Lector: un archivo inexistente se rechaza");
    CHECK(!error.empty(), "Lector: el archivo inexistente se explica");

    const std::string roto = base + "/roto.json";
    escribirArchivo(roto, "{ esto no es json ");
    CHECK(!cargarPerfilDesdeJson(roto, descartada, error),
          "Lector: un JSON mal formado se rechaza");
    CHECK(!error.empty(), "Lector: el JSON mal formado se explica");

    const std::string vidaInvalida = base + "/vida.json";
    escribirArchivo(vidaInvalida, "{ \"vida\": [2.0, 1.0] }");
    CHECK(!cargarPerfilDesdeJson(vidaInvalida, descartada, error),
          "Lector: un rango de vida invertido se rechaza");
    CHECK(!error.empty(), "Lector: el rango invertido se explica");

    const std::string vidaMala = base + "/vida-mala.json";
    escribirArchivo(vidaMala, "{ \"vida\": 5 }");
    CHECK(!cargarPerfilDesdeJson(vidaMala, descartada, error),
          "Lector: un rango de vida que no es un array se rechaza");

    const std::string colorMalo = base + "/color.json";
    escribirArchivo(colorMalo, "{ \"colores\": [[1, 0, 0]] }");
    CHECK(!cargarPerfilDesdeJson(colorMalo, descartada, error),
          "Lector: un color con menos de 4 componentes se rechaza");
}

// --- Geometria del lote ------------------------------------------------------

void probarGeometria() {
    ParticulasBuilder builder;
    CHECK(builder.vacio(), "Geometria: el lote arranca vacio");
    CHECK(builder.vertices() == nullptr, "Geometria: sin geometria no hay vertices");

    Particula particula;
    particula.posicion[0] = 5.0f;
    particula.posicion[1] = 0.0f;
    particula.posicion[2] = 1.0f;
    particula.tamano = 2.0f;  // lado del quad: el semilado es 1
    particula.color[0] = 0.5f;
    particula.color[1] = 0.25f;
    particula.color[2] = 0.125f;
    particula.color[3] = 1.0f;

    const float uv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    builder.agregarParticula(particula, uv);

    CHECK(!builder.vacio(), "Geometria: hay geometria");
    CHECK(builder.cantidadParticulas() == 1, "Geometria: una particula agregada");
    CHECK(builder.cantidadVertices() == 6,
          "Geometria: cada particula aporta seis vertices (dos triangulos)");
    CHECK(builder.bytes() == 6 * ParticulasBuilder::kFloatsPorVertice * sizeof(float),
          "Geometria: el tamano en bytes es el del vertice por los vertices");
    CHECK(builder.vertices() != nullptr, "Geometria: hay vertices");

    const float* v = builder.vertices();
    // El vertice va de 9 floats: posicion (3), uv (2) y color (4). El primer
    // vertice es la esquina inferior izquierda del quad, en el plano XY, con
    // la particula en el centro: el lado del quad es 2, asi que el semilado
    // es 1 y la esquina cae en (4.5, -0.5).
    CHECK(cerca(v[0], 4.5f) && cerca(v[1], -0.5f) && cerca(v[2], 1.0f),
          "Geometria: el primer vertice es la esquina del quad");
    CHECK(cerca(v[3], 0.0f) && cerca(v[4], 0.0f),
          "Geometria: la uv del primer vertice es la esquina de la region");
    CHECK(cerca(v[5], 0.5f) && cerca(v[6], 0.25f) && cerca(v[8], 1.0f),
          "Geometria: el color del vertice es el de la particula");
    // El tercer vertice es la esquina superior derecha del quad.
    CHECK(cerca(v[18], 5.5f) && cerca(v[19], 0.5f),
          "Geometria: la tercera esquina esta en el otro extremo del quad");
    CHECK(cerca(v[21], 1.0f) && cerca(v[22], 1.0f),
          "Geometria: la uv de la tercera esquina es la opuesta");

    // Con rotacion de 90 grados las esquinas giran: la inferior izquierda
    // (-0.5, -0.5) pasa a (-0.5, 0.5) en el espacio rotado.
    builder.limpiar();
    Particula girada = particula;
    girada.rotacion = 1.5707963f;
    builder.agregarParticula(girada, uv);
    const float* g = builder.vertices();
    CHECK(cerca(g[0], 5.5f, 1e-3f) && cerca(g[1], -0.5f, 1e-3f),
          "Geometria: la rotacion gira el quad alrededor de la particula");

    // Billboard 3D con camara girada 90 grados (mirando a lo largo de +X):
    // right = (0, 0, 1), up = (0, 1, 0). El quad se expande en el plano YZ
    // manteniendo X constante en el centro de la particula.
    builder.limpiar();
    const float right90[3] = {0.0f, 0.0f, 1.0f};
    const float up90[3] = {0.0f, 1.0f, 0.0f};
    builder.agregarParticula(particula, uv, right90, up90);
    const float* b = builder.vertices();
    CHECK(cerca(b[0], 5.0f) && cerca(b[1], -0.5f) && cerca(b[2], 0.5f),
          "Billboard 3D: esquina inferior izquierda expandida sobre ejes de camara");
    CHECK(cerca(b[18], 5.0f) && cerca(b[19], 0.5f) && cerca(b[20], 1.5f),
          "Billboard 3D: esquina superior derecha expandida en plano YZ");

    // Varias particulas se acumulan.
    builder.limpiar();
    builder.agregarParticula(particula, uv);
    builder.agregarParticula(particula, uv);
    CHECK(builder.cantidadParticulas() == 2, "Geometria: se acumulan particulas");
    CHECK(builder.cantidadVertices() == 12, "Geometria: dos particulas, doce vertices");
}

// Una particula con perfil nace con el primer punto de sus curvas, no con el
// color y el tamano del emisor: el motor la dibuja antes de actualizarla.
void probarNacimientoConPerfil() {
    auto perfil = std::make_shared<PerfilParticula>();
    perfil->tamanos = {0.25f, 1.0f};
    perfil->colores = {{0.4f, 0.0f, 0.0f, 0.9f}, {0.2f, 0.0f, 0.0f, 0.0f}};
    ParametrosEmisor parametros;
    parametros.tamanoMinimo = parametros.tamanoMaximo = 2.0f;
    const float origen[3] = {0.0f, 0.0f, 0.0f};
    SistemaParticulas sistema;
    sistema.emitir(parametros, origen, perfil);
    const Particula& p = sistema.particulas().back();
    CHECK(std::fabs(p.tamano - 0.5f) < 1e-5f,
          "Nacimiento: el tamano ya viene escalado por la curva");
    CHECK(std::fabs(p.color[0] - 0.4f) < 1e-5f && std::fabs(p.color[1]) < 1e-5f &&
              std::fabs(p.color[3] - 0.9f) < 1e-5f,
          "Nacimiento: el color es el primero de la curva, no el del emisor");
    sistema.emitir(parametros, origen);
    CHECK(std::fabs(sistema.particulas().back().tamano - 2.0f) < 1e-5f &&
              std::fabs(sistema.particulas().back().color[0] - 1.0f) < 1e-5f,
          "Nacimiento: sin perfil siguen valiendo los del emisor");
}

// Atlas: region de cada cuadro, eleccion por modo y cuadro al azar al nacer.
// Giro: rango al azar que se suma al del emisor.
void probarAtlasYGiro() {
    PerfilParticula perfil;
    perfil.atlasColumnas = 4;
    perfil.atlasFilas = 2;
    float uv[4];
    perfil.regionCuadro(0, uv);
    CHECK(std::fabs(uv[0]) < 1e-6f && std::fabs(uv[2] - 0.25f) < 1e-6f &&
              std::fabs(uv[1] - 0.5f) < 1e-6f && std::fabs(uv[3] - 1.0f) < 1e-6f,
          "Atlas: el cuadro 0 es el de arriba a la izquierda");
    perfil.regionCuadro(5, uv);
    CHECK(std::fabs(uv[0] - 0.25f) < 1e-6f && std::fabs(uv[1]) < 1e-6f &&
              std::fabs(uv[3] - 0.5f) < 1e-6f,
          "Atlas: el cuadro 5 es el segundo de la fila de abajo");
    CHECK(perfil.cuadroEn(0.0f, 0.0f, 3) == 0 && perfil.cuadroEn(0.5f, 0.0f, 3) == 4 &&
              perfil.cuadroEn(1.0f, 0.0f, 3) == 7,
          "Atlas: en modo vida recorre los cuadros de nacimiento a muerte");
    perfil.modoAtlas = PerfilParticula::ModoAtlas::Azar;
    CHECK(perfil.cuadroEn(0.9f, 5.0f, 3) == 3, "Atlas: en modo azar queda el cuadro inicial");
    perfil.modoAtlas = PerfilParticula::ModoAtlas::Bucle;
    perfil.cuadrosPorSegundo = 10.0f;
    CHECK(perfil.cuadroEn(0.0f, 0.55f, 6) == 3,
          "Atlas: en modo bucle avanza y vuelve a empezar");

    auto conAzar = std::make_shared<PerfilParticula>(perfil);
    conAzar->modoAtlas = PerfilParticula::ModoAtlas::Azar;
    conAzar->giroMinimo = 1.0f;
    conAzar->giroMaximo = 2.0f;
    conAzar->velocidadGiroMinima = -3.0f;
    conAzar->velocidadGiroMaxima = 3.0f;
    ParametrosEmisor parametros;
    parametros.rotacionInicial = 10.0f;
    const float origen[3] = {0.0f, 0.0f, 0.0f};
    SistemaParticulas sistema;
    bool cuadrosValidos = true, girosValidos = true, distintos = false;
    int primero = -1;
    for (int i = 0; i < 200; ++i) {
        sistema.emitir(parametros, origen, conAzar);
        const Particula& p = sistema.particulas().back();
        cuadrosValidos = cuadrosValidos && p.cuadroInicial >= 0 && p.cuadroInicial < 8;
        girosValidos = girosValidos && p.rotacion >= 11.0f && p.rotacion <= 12.0f &&
                       p.velocidadRotacion >= -3.0f && p.velocidadRotacion <= 3.0f;
        if (primero < 0) primero = p.cuadroInicial;
        else if (p.cuadroInicial != primero) distintos = true;
    }
    CHECK(cuadrosValidos && distintos, "Atlas: cada particula nace con un cuadro valido y no todas el mismo");
    CHECK(girosValidos, "Giro: el giro al azar se suma al del emisor y respeta el rango");

    // Sin rangos ni atlas, la secuencia es la misma que sin perfil.
    SistemaParticulas a, b;
    auto plano = std::make_shared<PerfilParticula>();
    a.emitir(parametros, origen, plano);
    b.emitir(parametros, origen);
    CHECK(std::fabs(a.particulas().back().velocidad[0] - b.particulas().back().velocidad[0]) < 1e-6f &&
              std::fabs(a.particulas().back().velocidad[1] - b.particulas().back().velocidad[1]) < 1e-6f,
          "Giro: un perfil sin rangos no cambia los numeros al azar del resto");
}

// Tabla de perfiles y rutas propias: cada particula guarda indices, el
// sistema guarda el perfil mientras quede alguna particula suya (aunque el
// emisor lo suelte) y lo suelta cuando muere la ultima.
void probarTablaPerfiles() {
    ParametrosEmisor parametros;
    parametros.vidaMinima = parametros.vidaMaxima = 1.0f;
    const float origen[3] = {0.0f, 0.0f, 0.0f};
    SistemaParticulas sistema;
    auto perfil = std::make_shared<PerfilParticula>();
    perfil->nombre = "Humo";
    perfil->tamanos = {2.0f};
    std::weak_ptr<PerfilParticula> testigo = perfil;
    const std::string ruta = "/proyecto/Assets/Particulas/chispa_larga_de_prueba.png";

    sistema.emitir(parametros, origen, perfil, ruta);
    sistema.emitir(parametros, origen, perfil, ruta);
    sistema.emitir(parametros, origen);
    const Particula& primera = sistema.particulas().front();
    const Particula& sinPerfil = sistema.particulas().back();
    CHECK(sistema.perfil(primera.indicePerfil) == perfil.get() &&
              sistema.texturaOverride(primera.idTexturaOverride) == ruta,
          "Tabla: la particula encuentra su perfil y su ruta por indice");
    CHECK(sistema.particulas()[1].indicePerfil == primera.indicePerfil &&
              sistema.particulas()[1].idTexturaOverride == primera.idTexturaOverride,
          "Tabla: las particulas del mismo emisor comparten la entrada");
    CHECK(sinPerfil.indicePerfil == Particula::kSinIndice &&
              sistema.perfil(sinPerfil.indicePerfil) == nullptr &&
              sistema.texturaOverride(sinPerfil.idTexturaOverride).empty(),
          "Tabla: sin perfil ni ruta los indices no apuntan a nada");
    CHECK(sistema.perfilesEnUso() == 1u && sistema.rutasEnUso() == 1u,
          "Tabla: un perfil y una ruta en uso");

    // El emisor suelta el perfil: las particulas siguen con el.
    perfil.reset();
    CHECK(!testigo.expired(), "Tabla: el perfil vive mientras haya particulas suyas");
    sistema.actualizar(0.5f);
    const Particula& viva = sistema.particulas().front();
    CHECK(sistema.perfil(viva.indicePerfil) != nullptr &&
              std::fabs(viva.tamano - viva.tamanoBase * 2.0f) < 1e-5f,
          "Tabla: las particulas se actualizan con su perfil sin el emisor");
    sistema.actualizar(1.0f);
    CHECK(sistema.cantidad() == 0u && testigo.expired() && sistema.perfilesEnUso() == 0u &&
              sistema.rutasEnUso() == 0u,
          "Tabla: al morir la ultima particula se suelta el perfil y la ruta");

    // Una entrada libre se reutiliza para otro perfil.
    auto otro = std::make_shared<PerfilParticula>();
    sistema.emitir(parametros, origen, otro, "otra.png");
    CHECK(sistema.perfil(sistema.particulas().back().indicePerfil) == otro.get() &&
              sistema.texturaOverride(sistema.particulas().back().idTexturaOverride) ==
                  "otra.png" &&
              sistema.perfilesEnUso() == 1u,
          "Tabla: un perfil nuevo toma una entrada libre");

    // Presupuesto y limpiar tambien sueltan.
    std::weak_ptr<PerfilParticula> testigoOtro = otro;
    otro.reset();
    sistema.fijarPresupuesto(0);
    CHECK(testigoOtro.expired() && sistema.perfilesEnUso() == 0u,
          "Tabla: bajar el presupuesto suelta el perfil de las descartadas");
    sistema.fijarPresupuesto(2);
    auto tercero = std::make_shared<PerfilParticula>();
    std::weak_ptr<PerfilParticula> testigoTercero = tercero;
    sistema.emitir(parametros, origen, tercero);
    sistema.emitir(parametros, origen, tercero);
    sistema.emitir(parametros, origen);  // descarta la mas vieja
    tercero.reset();
    CHECK(!testigoTercero.expired() && sistema.perfilesEnUso() == 1u,
          "Tabla: descartar la mas vieja no suelta un perfil que sigue en uso");
    sistema.limpiar();
    CHECK(testigoTercero.expired() && sistema.perfilesEnUso() == 0u &&
              sistema.rutasEnUso() == 0u,
          "Tabla: limpiar suelta todos los perfiles");
}

int main() {
    probarEmision();
    probarCono();
    probarPresupuesto();
    probarIntegracion();
    probarMuerte();
    probarReproducibilidad();
    probarCurvas();
    probarLectorPerfil();
    probarGeometria();
    probarNacimientoConPerfil();
    probarAtlasYGiro();
    probarTablaPerfiles();

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
