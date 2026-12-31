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
// Pruebas headless del sistema de shaders:
//
//  - el preprocesador de #include (resuelto en CPU, porque OpenGL 3.3 no
//    tiene ARB_shading_language_include): inserta el fragmento, resuelve
//    includes anidados, y rechaza un include que no existe, uno ciclico y un
//    anidamiento excesivo,
//  - el gestor de shaders: el programa se compila una sola vez y se comparte
//    entre quien lo pide, el fuente que llega al backend ya viene
//    preprocesado y un nombre desconocido es un error claro,
//  - los shaders de sombra: el programa de profundidad del mapa y la consulta
//    que hace el shader de mallas.
//
// El backend es falso (no-op): sin pila grafica ni driver.

#include "ShadersTestsDetalle.h"

#include <cstdlib>
#include <new>
#include "../FunshiEngineGL/src/Rendering/Shaders/AdaptadorGlslEs3.h"

int total = 0;
int fallos = 0;

// Reservas de memoria del proceso mientras contarReservas esta prendido: la
// busqueda de un uniform ya resuelto no tiene que reservar nada.
namespace {
bool contarReservas = false;
long reservas = 0;
}  // namespace

void* operator new(std::size_t bytes) {
    if (contarReservas) ++reservas;
    if (void* p = std::malloc(bytes ? bytes : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

// --- Preprocesador de includes ------------------------------------------------

static void testPreprocesadorIncluye() {
    std::cout << "-- preprocesador: el include se inserta en su sitio"
              << std::endl;

    Rendering::PreprocesadorShaders::Fragmentos fragmentos;
    fragmentos["comun"] = "float escala = 2.0;\n";

    const std::string fuente =
        "#version 330 core\n"
        "#include \"comun\"\n"
        "void main() { escala = 1.0; }\n";

    const std::string resultado =
        Rendering::PreprocesadorShaders::preprocesar(fuente, fragmentos);

    CHECK(resultado.find("float escala = 2.0;") != std::string::npos,
          "el fragmento incluido aparece en el fuente compuesto");
    CHECK(resultado.find("#include \"comun\"") == std::string::npos,
          "el include desaparece del fuente compuesto");
    CHECK(resultado.find("void main() { escala = 1.0; }") != std::string::npos,
          "el resto del fuente se conserva");
    CHECK(resultado.find("// fragmento 1: comun\n#line 1 1\n") != std::string::npos,
          "el fragmento incluido lleva su #line (los errores del driver "
          "señalan el fragmento)");
    CHECK(resultado.find("#line 3 0\n") != std::string::npos,
          "la numeracion del fuente origen se restaura tras el include");
    CHECK(resultado.find("#line 1 \"") == std::string::npos,
          "el #line no lleva nombres: GLSL 3.30 sin extensiones solo acepta "
          "numeros de fuente");
}

static void testPreprocesadorAnidados() {
    std::cout << "-- preprocesador: los includes anidados se resuelven"
              << std::endl;

    Rendering::PreprocesadorShaders::Fragmentos fragmentos;
    fragmentos["base"] = "float a = 1.0;\n#include \"extra\"\n";
    fragmentos["extra"] = "float b = 2.0;\n";

    const std::string resultado = Rendering::PreprocesadorShaders::preprocesar(
        "#version 330 core\n#include \"base\"\n", fragmentos);

    CHECK(resultado.find("float a = 1.0;") != std::string::npos,
          "el fragmento exterior aparece");
    CHECK(resultado.find("float b = 2.0;") != std::string::npos,
          "el fragmento anidado aparece");
    CHECK(resultado.find("#include") == std::string::npos,
          "no queda ningun include sin resolver");
}

static void testPreprocesadorErrores() {
    std::cout << "-- preprocesador: un include invalido es un error claro"
              << std::endl;

    Rendering::PreprocesadorShaders::Fragmentos fragmentos;
    fragmentos["ciclo"] = "#include \"ciclo\"\n";

    // 1. Include que no existe.
    bool lanzo = false;
    try {
        Rendering::PreprocesadorShaders::preprocesar(
            "#version 330 core\n#include \"noExiste\"\n", fragmentos);
    } catch (const ShaderIncludeException& e) {
        lanzo = true;
        CHECK(std::string(e.what()).find("noExiste") != std::string::npos,
              "el error nombra el fragmento que falta");
    }
    CHECK(lanzo, "un include que no existe lanza ShaderIncludeException");

    // 2. Include ciclico: no puede colgarse el motor.
    lanzo = false;
    try {
        Rendering::PreprocesadorShaders::preprocesar(
            "#version 330 core\n#include \"ciclo\"\n", fragmentos);
    } catch (const ShaderIncludeException&) {
        lanzo = true;
    }
    CHECK(lanzo, "un include ciclico lanza ShaderIncludeException");

    // 3. Anidamiento excesivo: se corta, no se cuelga.
    Rendering::PreprocesadorShaders::Fragmentos profundos;
    for (int i = 0; i < 40; ++i)
        profundos["f" + std::to_string(i)] =
            "#include \"f" + std::to_string(i + 1) + "\"\n";
    profundos["f40"] = "float fin = 1.0;\n";
    lanzo = false;
    try {
        Rendering::PreprocesadorShaders::preprocesar(
            "#version 330 core\n#include \"f0\"\n", profundos);
    } catch (const ShaderIncludeException&) {
        lanzo = true;
    }
    CHECK(lanzo, "un anidamiento excesivo lanza ShaderIncludeException");

    // 4. Un include de sistema (<...>) se deja intacto: lo resuelve el driver.
    const std::string resultado = Rendering::PreprocesadorShaders::preprocesar(
        "#version 330 core\n#include <algo>\n", fragmentos);
    CHECK(resultado.find("#include <algo>") != std::string::npos,
          "un include de sistema se deja intacto");
}

// --- Gestor de shaders --------------------------------------------------------

static void testGestorComparteProgramas() {
    std::cout << "-- gestor: el programa se compila una vez y se comparte"
              << std::endl;

    BackendFalso backend;
    Rendering::GestorShaders gestor(backend);

    CHECK(gestor.tiene("malla"), "el gestor conoce los shaders incorporados");
    CHECK(gestor.tiene("sprite"), "el gestor conoce el shader de sprite");
    CHECK(!gestor.tiene("inexistente"), "un shader desconocido no existe");

    auto primero = gestor.obtener("sprite");
    auto segundo = gestor.obtener("sprite");
    CHECK(primero.get() == segundo.get(),
          "dos pedidos del mismo shader devuelven el mismo programa");
    CHECK(backend.programasCreados == 1,
          "el shader se compila una sola vez, no una por pedido");
    CHECK(gestor.cantidadProgramas() == 1, "el gestor lleva un programa");

    // El fragmento compartido no se vuelve a compilar para otro dibujante.
    gestor.obtener("malla");
    CHECK(backend.programasCreados == 2,
          "un shader distinto se compila aparte");

    // Un nombre desconocido es un error claro.
    bool lanzo = false;
    try {
        gestor.obtener("noExiste");
    } catch (const RuntimeException&) {
        lanzo = true;
    }
    CHECK(lanzo, "pedir un shader que no existe es un error");
}

static void testGestorPreprocesaElFuente() {
    std::cout << "-- gestor: el fuente que llega al backend ya viene "
                 "preprocesado"
              << std::endl;

    BackendFalso backend;
    Rendering::GestorShaders gestor(backend);
    gestor.registrarFragmento("luces", "uniform int uLuces;\n");
    gestor.registrarShader("prueba", "#version 330 core\n#include \"luces\"\n",
                            "#version 330 core\nvoid main() {}\n");

    gestor.obtener("prueba");
    CHECK(backend.ultimoVertex.find("uniform int uLuces;") != std::string::npos,
          "el fragmento incluido llega al backend resuelto");
    CHECK(backend.ultimoVertex.find("#include") == std::string::npos,
          "al backend no le llega ningun include");
}

static void testGestorInvalidar() {
    std::cout << "-- gestor: invalidar libera los programas" << std::endl;

    BackendFalso backend;
    Rendering::GestorShaders gestor(backend);
    gestor.obtener("linea");
    CHECK(gestor.cantidadProgramas() == 1, "hay un programa compilado");

    gestor.invalidar();
    CHECK(gestor.cantidadProgramas() == 0, "invalidar deja el gestor vacio");
    CHECK(backend.programasDestruidos == 1, "el programa se libera en el backend");

    // El que lo tenia sigue vivo (puntero compartido): no queda colgando.
    gestor.obtener("linea");
    CHECK(backend.programasCreados == 2, "el shader se vuelve a compilar");
}

static void testShadersDeSombras() {
    std::cout << "-- shaders: el mapa de sombras tiene su programa y el shader "
                 "de mallas lo consulta"
              << std::endl;

    BackendFalso backend;
    Rendering::GestorShaders gestor(backend);

    CHECK(gestor.tiene("profundidad"),
          "el gestor conoce el programa de profundidad");

    gestor.obtener("profundidad");
    CHECK(backend.ultimoVertex.find("uModelLight") != std::string::npos,
          "el programa de profundidad proyecta con modelo x matriz de la luz");
    CHECK(backend.ultimoFragment.find("void main") != std::string::npos,
          "el programa de profundidad tiene su propio fragment shader");

    // Luces puntuales: el cubemap guarda distancia / alcance (lineal).
    CHECK(gestor.tiene("profundidad_cubo"),
          "el gestor conoce el programa de profundidad del cubemap");
    gestor.obtener("profundidad_cubo");
    CHECK(backend.ultimoFragment.find("gl_FragDepth") != std::string::npos &&
              backend.ultimoFragment.find("uAlcance") != std::string::npos,
          "el cubemap escribe la distancia lineal a la luz");

    // El shader de mallas es el que consulta el mapa.
    gestor.obtener("malla");
    CHECK(backend.ultimoFragment.find("sampler2DShadow") != std::string::npos,
          "el shader de mallas lee los mapas como sampler2DShadow");
    CHECK(backend.ultimoFragment.find("uShadowMatrix") != std::string::npos,
          "el shader de mallas recibe la matriz de cada mapa");
    CHECK(backend.ultimoFragment.find("uShadowLightIndex") != std::string::npos,
          "el shader de mallas sabe a que luz pertenece cada mapa");
    CHECK(backend.ultimoFragment.find("uShadowCount") != std::string::npos,
          "el shader de mallas sabe cuantos mapas hay");
}

static void testShaderInterfaz3D() {
    std::cout << "-- shaders: el Canvas en Camara y Mundo tiene su programa"
              << std::endl;

    BackendFalso backend;
    Rendering::GestorShaders gestor(backend);

    CHECK(gestor.tiene("ui3d"), "el gestor conoce el programa de la interfaz 3D");
    gestor.obtener("ui3d");
    CHECK(backend.ultimoVertex.find("uView") != std::string::npos &&
              backend.ultimoVertex.find("uProjection") != std::string::npos,
          "el vertice se proyecta con la camara de la pasada");
    CHECK(backend.ultimoFragment.find("uModo") != std::string::npos,
          "el fragmento elige color, imagen o texto");
    CHECK(backend.ultimoFragment.find("smoothstep") != std::string::npos &&
              backend.ultimoFragment.find("fwidth") != std::string::npos,
          "el texto se recorta del campo de distancia con borde suave");
    CHECK(backend.ultimoFragment.find("discard") != std::string::npos,
          "los pixeles transparentes no se dibujan");
}

// Resaltado de la seleccion: los programas existen y la silueta trae la
// clasificacion contra la profundidad de la escena ya resuelta.
void testShadersDeResaltado() {
    std::cout << "-- shaders: el resaltado de la seleccion tiene sus programas"
              << std::endl;

    BackendFalso backend;
    Rendering::GestorShaders gestor(backend);

    const char* nombres[] = {"resaltado_silueta", "resaltado_silueta2d",
                             "resaltado_distancia", "resaltado_borde",
                             "copia_pantalla"};
    for (const char* nombre : nombres)
        CHECK(gestor.tiene(nombre), "el gestor conoce cada programa del resaltado");

    gestor.obtener("resaltado_silueta");
    CHECK(backend.ultimoVertex.find("uModelLight") != std::string::npos &&
              backend.ultimoVertex.find("uBones") != std::string::npos,
          "la silueta de una malla usa el vertex del pase de profundidad (con skinning)");
    CHECK(backend.ultimoFragment.find("#include") == std::string::npos &&
              backend.ultimoFragment.find("mascaraResaltado") != std::string::npos,
          "la clasificacion de la silueta llega incluida al driver");

    gestor.obtener("resaltado_silueta2d");
    CHECK(backend.ultimoVertex.find("uUvRect") != std::string::npos &&
              backend.ultimoFragment.find("mascaraResaltado") != std::string::npos,
          "la silueta de un sprite recorta su region y clasifica igual");
}

static void testShadersDeImpostor() {
    std::cout << "-- shaders: horneado ortografico y dibujado de impostores"
              << std::endl;

    BackendFalso backend;
    Rendering::GestorShaders gestor(backend);

    const char* nombres[] = {"impostor_hornear_albedo",
                             "impostor_hornear_normal", "impostor"};
    for (const char* nombre : nombres) {
        CHECK(gestor.tiene(nombre), "el gestor conoce cada programa de impostor");
        gestor.obtener(nombre);
        CHECK(backend.ultimoVertex.find("#include") == std::string::npos &&
                  backend.ultimoFragment.find("#include") == std::string::npos,
              "los shaders de impostor llegan sin includes pendientes");
        const std::string vEs3 =
            Rendering::AdaptadorGlslEs3::adaptar(backend.ultimoVertex);
        const std::string fEs3 =
            Rendering::AdaptadorGlslEs3::adaptar(backend.ultimoFragment);
        CHECK(Rendering::AdaptadorGlslEs3::esValidoEs3(vEs3) &&
                  Rendering::AdaptadorGlslEs3::esValidoEs3(fEs3),
              "los shaders de impostor se adaptan a GLSL ES 3.00");
    }

    gestor.obtener("impostor");
    CHECK(backend.ultimoFragment.find("contribucionLuz") != std::string::npos &&
              backend.ultimoFragment.find("factorSombra") != std::string::npos &&
              backend.ultimoFragment.find("discard") != std::string::npos,
          "el shader de impostor recorta por alfa y evalua luces y sombras");
}

static void testShaderMallaAlfaYTiempo() {
    std::cout << "-- shaders: malla soporta alfa por textura, recorte, uTime y 16 luces"
              << std::endl;

    BackendFalso backend;
    Rendering::GestorShaders gestor(backend);
    gestor.obtener("malla");
    CHECK(backend.ultimoFragment.find("uUseTextureAlpha") != std::string::npos &&
              backend.ultimoFragment.find("uAlphaCutoff") != std::string::npos &&
              backend.ultimoFragment.find("discard") != std::string::npos,
          "el shader de malla expone uUseTextureAlpha, uAlphaCutoff y discard");
    CHECK(backend.ultimoVertex.find("uTime") != std::string::npos &&
              backend.ultimoFragment.find("uTime") != std::string::npos,
          "el shader de malla expone uTime en vertex y fragment");
    CHECK(backend.ultimoFragment.find("MAX_LIGHTS = 16") != std::string::npos,
          "el fragmento de iluminacion soporta 16 luces por dibujo");
    const std::string vEs3 =
        Rendering::AdaptadorGlslEs3::adaptar(backend.ultimoVertex);
    const std::string fEs3 =
        Rendering::AdaptadorGlslEs3::adaptar(backend.ultimoFragment);
    CHECK(Rendering::AdaptadorGlslEs3::esValidoEs3(vEs3) &&
              Rendering::AdaptadorGlslEs3::esValidoEs3(fEs3),
          "el shader de malla actualizado se adapta limpiamente a GLSL ES 3.00");
}

// Un uniform que ya tiene ese valor en el programa no se vuelve a subir. Solo
// se recuerda mientras el programa es el activo.
void testCacheValoresUniform() {
    BackendFalso backend;
    backend.locationFalsa = 3;
    ShaderProgram a = ShaderProgram::fromSource(backend, "v", "f");
    ShaderProgram b = ShaderProgram::fromSource(backend, "v", "f");

    a.use();
    a.setFloat("uX", 1.0f);
    a.setFloat("uX", 1.0f);
    CHECK(backend.uniformsSubidos == 1, "el mismo valor dos veces se sube una vez");
    a.setFloat("uX", 2.0f);
    CHECK(backend.uniformsSubidos == 2, "un valor distinto se sube");
    a.setMat4("uM", glm::mat4(1.0f));
    a.setMat4("uM", glm::mat4(1.0f));
    CHECK(backend.uniformsSubidos == 3, "una matriz igual no se vuelve a subir");

    ShaderProgram::unbind(backend);
    a.setFloat("uX", 5.0f);
    a.setFloat("uX", 5.0f);
    CHECK(backend.uniformsSubidos == 5, "sin el programa activo se sube siempre");
    a.use();
    a.setFloat("uX", 2.0f);
    CHECK(backend.uniformsSubidos == 5,
          "lo subido con el programa activo se conserva tras soltarlo y volver a usarlo");

    b.use();
    b.setFloat("uX", 2.0f);
    CHECK(backend.uniformsSubidos == 6, "cada programa tiene su propia cache");
    a.setFloat("uX", 7.0f);
    a.use();
    a.setFloat("uX", 7.0f);
    CHECK(backend.uniformsSubidos == 8,
          "un set con otro programa activo no queda anotado en la cache");
}

// Cada nombre se consulta al backend una vez por programa (tambien los que el
// programa no tiene, que quedan en -1 y no se suben). Los nombres largos y
// con indice resuelven igual que los cortos. Mover el programa conserva lo
// resuelto; asignarlo por movimiento lo descarta.
void testBusquedaUniforms() {
    BackendFalso backend;
    backend.locationFalsa = 10;
    backend.desconocidos = {"uNoExiste", "uLightWorldPos[15]"};
    ShaderProgram a = ShaderProgram::fromSource(backend, "v", "f");
    a.use();

    a.setInt("uA", 1);
    a.setInt("uA", 2);
    CHECK(backend.consultasLocation == 1 && backend.uniformsSubidos == 2,
          "un nombre se consulta una vez y cada valor nuevo se sube");
    a.setVec3("uLightWorldPos[12]", glm::vec3(1.0f));
    a.setVec3("uLightWorldPos[12]", glm::vec3(2.0f));
    CHECK(backend.consultasLocation == 2 && backend.uniformsSubidos == 4,
          "un nombre largo con indice tambien se consulta una sola vez");
    CHECK(backend.locations.count("uLightWorldPos[12]") == 1,
          "el backend recibe el nombre completo con su indice");

    const int subidas = backend.uniformsSubidos;
    a.setFloat("uNoExiste", 1.0f);
    a.setFloat("uNoExiste", 2.0f);
    a.setVec3("uLightWorldPos[15]", glm::vec3(1.0f));
    CHECK(backend.consultasLocation == 4 && backend.uniformsSubidos == subidas,
          "un nombre que el programa no tiene se consulta una vez y no se sube");

    // Otro programa (un shader de material) resuelve sus nombres por su cuenta.
    ShaderProgram b = ShaderProgram::fromSource(backend, "v", "f");
    b.use();
    b.setInt("uA", 1);
    CHECK(backend.consultasLocation == 5, "cada programa resuelve sus propios nombres");

    ShaderProgram c(std::move(a));
    c.use();
    c.setInt("uA", 3);
    CHECK(backend.consultasLocation == 5, "mover el programa conserva los nombres resueltos");
    ShaderProgram d = ShaderProgram::fromSource(backend, "v", "f");
    d = std::move(c);
    d.use();
    d.setInt("uA", 4);
    CHECK(backend.consultasLocation == 6,
          "asignar por movimiento descarta lo resuelto y se vuelve a consultar");

    // Un nombre ya resuelto, largo o corto, se busca sin reservar memoria (sin
    // armar un std::string temporal).
    d.setVec3("uLightWorldPos[12]", glm::vec3(0.0f));
    d.setFloat("uNoExiste", 0.0f);
    reservas = 0;
    contarReservas = true;
    for (int i = 0; i < 100; ++i) {
        d.setVec3("uLightWorldPos[12]", glm::vec3(static_cast<float>(i)));
        d.setFloat("uNoExiste", static_cast<float>(i));
        d.setInt("uA", i);
    }
    contarReservas = false;
    std::cout << "  [uniforms] reservas de memoria en 300 busquedas resueltas: " << reservas
              << std::endl;
    CHECK(reservas == 0, "buscar un uniform ya resuelto no reserva memoria");
}

// Las tablas de uniforms indexados resuelven cada indice como el nombre
// completo, una vez por programa y formato; los que el programa no tiene
// quedan en -1 y no se suben.
void testUbicacionesIndexadas() {
    BackendFalso backend;
    backend.locationFalsa = 20;
    backend.desconocidos = {"uLightTypes[3]", "uShadowMap1"};
    ShaderProgram a = ShaderProgram::fromSource(backend, "v", "f");
    a.use();

    const int* tipos = a.ubicacionesIndexadas("uLightTypes[%d]", 4);
    CHECK(backend.consultasLocation == 4, "cada indice se consulta al backend una vez");
    CHECK(tipos[0] == backend.locations["uLightTypes[0]"] &&
              tipos[2] == backend.locations["uLightTypes[2]"] && tipos[3] == -1,
          "cada indice tiene la location de su nombre completo y -1 si no existe");
    a.setInt("uLightTypes[1]", 5);
    CHECK(backend.consultasLocation == 4,
          "el nombre completo ya resuelto por la tabla no se vuelve a consultar");
    const int* otra = a.ubicacionesIndexadas("uLightTypes[%d]", 4);
    CHECK(otra == tipos && backend.consultasLocation == 4,
          "pedir la misma tabla no vuelve a consultar");

    const int subidas = backend.uniformsSubidos;
    a.setIntEn(tipos[1], 5);
    CHECK(backend.uniformsSubidos == subidas,
          "el setter por location recuerda lo subido por nombre");
    a.setIntEn(tipos[0], 1);
    a.setIntEn(tipos[3], 1);
    CHECK(backend.uniformsSubidos == subidas + 1,
          "por location se sube el valor nuevo y -1 no hace nada");

    const int* mapas = a.ubicacionesIndexadas("uShadowMap%d", 2);
    CHECK(mapas[0] == backend.locations["uShadowMap0"] && mapas[1] == -1,
          "un formato sin corchetes arma el nombre con el indice pegado");

    ShaderProgram b = ShaderProgram::fromSource(backend, "v", "f");
    const int consultas = backend.consultasLocation;
    b.ubicacionesIndexadas("uLightTypes[%d]", 4);
    CHECK(backend.consultasLocation == consultas + 4,
          "cada programa arma sus propias tablas (shaders de material)");

    ShaderProgram c = ShaderProgram::fromSource(backend, "v", "f");
    c = std::move(a);
    c.ubicacionesIndexadas("uLightTypes[%d]", 4);
    CHECK(backend.consultasLocation == consultas + 8,
          "asignar por movimiento descarta las tablas y se vuelven a armar");

    reservas = 0;
    contarReservas = true;
    for (int i = 0; i < 100; ++i) c.ubicacionesIndexadas("uLightTypes[%d]", 4);
    contarReservas = false;
    CHECK(reservas == 0, "pedir una tabla ya armada no reserva memoria");
}

int main() {
    testCacheValoresUniform();
    testBusquedaUniforms();
    testUbicacionesIndexadas();
    testPreprocesadorIncluye();
    testPreprocesadorAnidados();
    testPreprocesadorErrores();
    testGestorComparteProgramas();
    testGestorPreprocesaElFuente();
    testGestorInvalidar();
    testShadersDeSombras();
    testShaderInterfaz3D();
    testShadersDeResaltado();
    testShadersDeImpostor();
    testShaderMallaAlfaYTiempo();
    testShadersDeEfectos();
    testEstadoEfectos();
    testZonasEfectos();
    testCadenaEfectosComponente();
    testReflexionUniforms();
    testPlantillaEfecto();

    std::cout << "ShadersTests: " << total << " verificaciones, " << fallos
              << " fallos" << std::endl;
    return fallos > 0 ? 1 : 0;
}
