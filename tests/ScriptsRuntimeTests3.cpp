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
// Script C++ con campos vec3 cargado de verdad (compilado a .so y abierto con
// dlopen). El ejecutable de esta prueba enlaza vec3 igual que el motor: sin
// exportar sus simbolos a las bibliotecas que carga. Si vec3 vuelve a depender
// de una definicion que solo existe en el motor, el script queda con un
// simbolo sin resolver y la carga falla aca, igual que en el editor.
#include "ScriptsRuntimeTestsDetalle.h"
#include "../FunshiEngineGL/src/Behaviour/Backends/CacheArtefactosCpp.h"
#include "../FunshiEngineGL/src/Behaviour/ManifiestoScriptsPrecompilados.h"
#include <thread>

std::string fuenteScriptVec3() {
    return
        "#include \"Behaviour/IScriptBehaviour.h\"\n"
        "\n"
        "class FUNSHI_NOMBRE_CLASE : public IScriptBehaviour {\n"
        "public:\n"
        "    vec3 destino = vec3(1.0f, 2.0f, 3.0f);\n"
        "    std::vector<vec3> puntos{vec3(), vec3(0.0f, 4.0f, 0.0f)};\n"
        "    float largo = 0.0f;\n"
        "    float producto = 0.0f;\n"
        "\n"
        "    REFLECT_INICIO(FUNSHI_NOMBRE_CLASE)\n"
        "        REFLECT_CAMPO(destino)\n"
        "        REFLECT_ARRAY(puntos)\n"
        "        REFLECT_CAMPO(largo)\n"
        "        REFLECT_CAMPO(producto)\n"
        "    REFLECT_FIN\n"
        "\n"
        "    void onStart(GameObject*) override {}\n"
        "    void onUpdate(GameObject*, float) override {\n"
        "        const vec3 paso = (destino + vec3(1.0f, 0.0f, 0.0f)) * 2.0f;\n"
        "        largo = paso.magnitude();\n"
        "        producto = destino.dot(puntos.back());\n"
        "    }\n"
        "\n"
        "    std::vector<::ReflejoScripts::DefCampo>\n"
        "    camposReflejados() const override { return reflexion(); }\n"
        "};\n"
        "\n"
        "extern \"C\" IScriptBehaviour* FUNSHI_CREAR_COMPORTAMIENTO(\n"
        "    const MotorScript::ApiScriptGameObject* api) {\n"
        "    (void)api;\n"
        "    return new FUNSHI_NOMBRE_CLASE();\n"
        "}\n";
}

void probarScriptConVec3(const fs::path& dir) {
    const std::string fuente = (dir / "ConVec3.cpp").string();
    escribirFuente(fuente, fuenteScriptVec3());
    ComportamientoCargado conVec3;
    std::string error;
    const bool ok =
        ScriptRuntime::compilarYCargar(fuente, "ConVec3", conVec3, error);
    CHECK(ok, "el script con campos vec3 compila y carga");
    if (!ok) {
        std::cout << "  Error del backend: " << error << std::endl;
        return;
    }
    if (!conVec3.valido()) return;

    const ValorCampo* destino = nullptr;
    const ValorCampo* puntos = nullptr;
    std::vector<ValorCampo> valores = extraerCampos(conVec3);
    for (const auto& v : valores) {
        if (v.nombre == "destino") destino = &v;
        if (v.nombre == "puntos") puntos = &v;
    }
    CHECK(destino && destino->tag == TagTipo::Vec3,
          "el campo vec3 se refleja con el tipo Vec3");
    CHECK(puntos && puntos->tag == TagTipo::Vec3s,
          "el std::vector<vec3> se refleja con el tipo Vec3s");
    if (destino && destino->tag == TagTipo::Vec3) {
        const vec3& d = destino->como<vec3>();
        CHECK(casiIgual(d.x, 1.0f) && casiIgual(d.y, 2.0f) &&
                  casiIgual(d.z, 3.0f),
              "el valor inicial del vec3 se lee desde el script");
    }
    if (puntos && puntos->tag == TagTipo::Vec3s)
        CHECK(puntos->como<std::vector<vec3>>().size() == 2,
              "la lista de vec3 trae sus 2 elementos");

    for (auto& v : valores)
        if (v.nombre == "destino") v.contenido = vec3(2.0f, 0.0f, 1.0f);
    inyectarCampos(conVec3, valores);
    ScriptRuntime::llamarActualizar(conVec3, nullptr, 0.016f);

    for (const auto& v : extraerCampos(conVec3)) {
        if (v.nombre == "destino") {
            const vec3& d = v.como<vec3>();
            CHECK(casiIgual(d.x, 2.0f) && casiIgual(d.y, 0.0f) &&
                      casiIgual(d.z, 1.0f),
                  "el vec3 inyectado llega al script");
        }
        // (2+1, 0, 1) * 2 = (6, 0, 2): largo = sqrt(40).
        if (v.nombre == "largo")
            CHECK(casiIgual(v.como<float>(), std::sqrt(40.0f)),
                  "el script suma, escala y mide un vec3");
        // (2, 0, 1) . (0, 4, 0) = 0.
        if (v.nombre == "producto")
            CHECK(casiIgual(v.como<float>(), 0.0f),
                  "el script calcula el producto escalar de dos vec3");
    }
    ScriptRuntime::descargar(conVec3, nullptr);
}

void probarScriptPrecompiladoSinCompilador(const fs::path& dir) {
    const fs::path dirExport = dir / "paquete_exportado";
    const fs::path dirScripts = dirExport / "Scripts";
    const fs::path dirBinCpp = dirExport / "scripts_bin" / "cpp";
    std::error_code ec;
    fs::create_directories(dirScripts, ec);
    fs::create_directories(dirBinCpp, ec);

    // 1. Compilar una vez para obtener el .so/.dll real del script.
    const std::string fuenteOriginal = (dirScripts / "SinCompilador.cpp").string();
    escribirFuente(fuenteOriginal, fuenteScriptVec3());
    ComportamientoCargado compilado;
    std::string error;
    const bool okComp = ScriptRuntime::compilarYCargar(
        fuenteOriginal, "SinCompilador", compilado, error);
    CHECK(okComp && compilado.valido(),
          "compilacion inicial para preparar artefacto precompilado");
    if (!okComp || !compilado.valido()) return;

    const std::string artefactoOriginal = compilado.artefacto;
    ScriptRuntime::descargar(compilado, nullptr);

    const std::string nombreBin =
        fs::path(artefactoOriginal).filename().string();
    fs::copy_file(artefactoOriginal, dirBinCpp / nombreBin,
                  fs::copy_options::overwrite_existing, ec);
    CHECK(!ec, "copia el binario compilado dentro de scripts_bin/cpp");

    // 2. Eliminar el fuente .cpp y publicar scripts_bin/manifiesto.json.
    fs::remove(fuenteOriginal, ec);
    CHECK(!fs::exists(fuenteOriginal),
          "el archivo fuente .cpp ya no existe en el paquete exportado");

    ManifiestoScriptsPrecompilados m;
    m.version = 1;
    m.runtimeVersion = MotorScript::versionRuntimeScript;
    m.plataforma = "linux";
    m.entradas.push_back({"Scripts/SinCompilador.cpp", "SinCompilador", "cpp",
                          "cpp/" + nombreBin});
    CHECK(ManifiestoScriptsPrecompilados::escribir(
              ManifiestoScriptsPrecompilados::rutaPorDefecto(dirExport.string()),
              m),
          "escribe manifiesto de prueba para carga sin compilador");

    // 3. Invalidar FUNSHI_CXX y fijar FUNSHI_PRECOMPILED_DIR al paquete.
    const char* cxxPrev = std::getenv("FUNSHI_CXX");
    const std::string cxxGuardado = cxxPrev ? std::string(cxxPrev) : std::string();
    const bool teniaCxx = cxxPrev != nullptr;
    fijarVariable("FUNSHI_CXX", "/compilador/inexistente/no_usar");
    fijarVariable("FUNSHI_PRECOMPILED_DIR", dirExport.string().c_str());

    ComportamientoCargado cargado;
    error.clear();
    const bool okPrecomp = ScriptRuntime::compilarYCargar(
        fuenteOriginal, "SinCompilador", cargado, error);
    CHECK(okPrecomp && cargado.valido(),
          "BackendCpp carga el binario precompilado sin fuente ni compilador");
    if (!okPrecomp) {
        std::cout << "  Error precompilado: " << error << std::endl;
    } else {
        CHECK(cargado.precompilado,
              "marca el comportamiento como precompilado");
        CHECK(!ScriptRuntime::cambioElFuente(cargado),
              "desactiva hot reload para scripts precompilados");
        ScriptRuntime::llamarActualizar(cargado, nullptr, 0.016f);
        float largo = 0.0f;
        for (const auto& v : extraerCampos(cargado)) {
            if (v.nombre == "largo") largo = v.como<float>();
        }
        CHECK(largo > 0.0f,
              "el script precompilado ejecuta onUpdate correctamente");
        ScriptRuntime::descargar(cargado, nullptr);
    }

    // Restaurar variables de entorno.
    fijarVariable("FUNSHI_PRECOMPILED_DIR", nullptr);
    fijarVariable("FUNSHI_CXX", teniaCxx ? cxxGuardado.c_str() : nullptr);
}

void probarHotReloadVersionadoYConcurrencia(const fs::path& dir) {
    auto generarFuenteUnique = [](int valorRetorno) {
        return std::string(
                   "#include \"Behaviour/IScriptBehaviour.h\"\n"
                   "template <typename T>\n"
                   "inline int& contadorUnique() { static int v = ") +
               std::to_string(valorRetorno) +
               "; return v; }\n"
               "class FUNSHI_NOMBRE_CLASE : public IScriptBehaviour {\n"
               "public:\n"
               "    int resultado = 0;\n"
               "    REFLECT_INICIO(FUNSHI_NOMBRE_CLASE)\n"
               "        REFLECT_CAMPO(resultado)\n"
               "    REFLECT_FIN\n"
               "    void onStart(GameObject* o) override { (void)o; }\n"
               "    void onUpdate(GameObject* o, float d) override {\n"
               "        (void)o; (void)d;\n"
               "        resultado = contadorUnique<int>();\n"
               "    }\n"
               "    void onStop(GameObject* o) override { (void)o; }\n"
               "    std::vector<::ReflejoScripts::DefCampo>\n"
               "    camposReflejados() const override { return reflexion(); }\n"
               "};\n"
               "extern \"C\" IScriptBehaviour* FUNSHI_CREAR_COMPORTAMIENTO(\n"
               "    const MotorScript::ApiScriptGameObject* api) {\n"
               "    (void)api;\n"
               "    return new FUNSHI_NOMBRE_CLASE();\n"
               "}\n";
    };

    auto leerResultado = [](ComportamientoCargado& c) {
        ScriptRuntime::llamarActualizar(c, nullptr, 0.016f);
        for (const auto& v : extraerCampos(c)) {
            if (v.nombre == "resultado") return v.como<int>();
        }
        return -1;
    };

    const std::string fuente = (dir / "HotReloadUnique.cpp").string();
    escribirFuente(fuente, generarFuenteUnique(111));
    CHECK(!ScriptRuntime::tieneArtefactoVigente(fuente, "HotReloadUnique"),
          "tieneArtefactoVigente es false antes de compilar");

    // 1. Dos componentes vivos comparten v1; al recompilar a v2, el primero
    //    carga el codigo nuevo (222) incluso con STB_GNU_UNIQUE y con el
    //    segundo componente aun reteniendo v1.
    ComportamientoCargado compA;
    ComportamientoCargado compB;
    std::string errA;
    std::string errB;
    CHECK(ScriptRuntime::compilarYCargar(fuente, "HotReloadUnique", compA, errA),
          "hot reload unique: compA carga v1");
    CHECK(ScriptRuntime::tieneArtefactoVigente(fuente, "HotReloadUnique"),
          "tieneArtefactoVigente es true tras compilar v1");
    CHECK(ScriptRuntime::compilarYCargar(fuente, "HotReloadUnique", compB, errB),
          "hot reload unique: compB comparte v1");
    const std::string artefactoV1 = compA.artefacto;
    CHECK(!artefactoV1.empty() && compB.artefacto == artefactoV1,
          "hot reload unique: dos instancias comparten el mismo artefacto v1");
    CHECK(leerResultado(compA) == 111 && leerResultado(compB) == 111,
          "hot reload unique: ambas instancias ejecutan v1 (111)");

    escribirFuente(fuente, generarFuenteUnique(222));
    tocarFuente(fuente);
    CHECK(!ScriptRuntime::tieneArtefactoVigente(fuente, "HotReloadUnique"),
          "tieneArtefactoVigente vuelve a false al modificar el fuente");

    ScriptRuntime::descargar(compA, nullptr);
    CHECK(ScriptRuntime::compilarYCargar(fuente, "HotReloadUnique", compA, errA),
          "hot reload unique: compA recarga v2 mientras compB sigue en v1");
    const std::string artefactoV2 = compA.artefacto;
    CHECK(artefactoV2 != artefactoV1,
          "hot reload unique: v2 genera un nombre de artefacto versionado distinto");
    CHECK(leerResultado(compA) == 222,
          "hot reload unique: compA ejecuta codigo nuevo v2 (222)");
    CHECK(leerResultado(compB) == 111,
          "hot reload unique: compB sigue ejecutando v1 mientras no se recargue");

    // Al descargar el ultimo consumidor de v1, el artefacto obsoleto v1 se borra
    // pero el vigente v2 permanece en cache.
    ScriptRuntime::descargar(compB, nullptr);
    std::error_code ec;
    CHECK(!fs::exists(artefactoV1, ec),
          "hot reload unique: el artefacto obsoleto v1 se elimina al descargar su ultimo usuario");
    ScriptRuntime::descargar(compA, nullptr);
    CHECK(fs::exists(artefactoV2, ec),
          "hot reload unique: el artefacto vigente v2 se conserva en cache tras descargar");

    // 2. Compilacion concurrente del mismo .cpp nuevo desde 2 hilos (single-flight).
    const std::string fuenteConc = (dir / "ConcurrenteCpp.cpp").string();
    escribirFuente(fuenteConc, generarFuenteUnique(333));
    ComportamientoCargado h1;
    ComportamientoCargado h2;
    std::string e1;
    std::string e2;
    bool ok1 = false;
    bool ok2 = false;
    std::thread t1([&]() {
        ok1 = ScriptRuntime::compilarYCargar(fuenteConc, "ConcurrenteCpp", h1, e1);
    });
    std::thread t2([&]() {
        ok2 = ScriptRuntime::compilarYCargar(fuenteConc, "ConcurrenteCpp", h2, e2);
    });
    t1.join();
    t2.join();
    CHECK(ok1 && ok2 && h1.valido() && h2.valido(),
          "compilacion concurrente single-flight del mismo .cpp tiene exito en ambos hilos");
    CHECK(h1.artefacto == h2.artefacto && leerResultado(h1) == 333 &&
              leerResultado(h2) == 333,
          "compilacion concurrente comparte artefacto y ejecuta 333 en ambos");
    ScriptRuntime::descargar(h1, nullptr);
    ScriptRuntime::descargar(h2, nullptr);

    // 3. Callbacks onEnable / onDisable via ScriptRuntime::llamarActivar/Desactivar.
    const std::string fuenteCiclo = (dir / "CicloEnableDisable.cpp").string();
    escribirFuente(
        fuenteCiclo,
        "#include \"Behaviour/IScriptBehaviour.h\"\n"
        "class FUNSHI_NOMBRE_CLASE : public IScriptBehaviour {\n"
        "public:\n"
        "    int activaciones = 0;\n"
        "    int desactivaciones = 0;\n"
        "    REFLECT_INICIO(FUNSHI_NOMBRE_CLASE)\n"
        "        REFLECT_CAMPO(activaciones)\n"
        "        REFLECT_CAMPO(desactivaciones)\n"
        "    REFLECT_FIN\n"
        "    void onStart(GameObject*) override {}\n"
        "    void onEnable(GameObject*) override { ++activaciones; }\n"
        "    void onDisable(GameObject*) override { ++desactivaciones; }\n"
        "    void onUpdate(GameObject*, float) override {}\n"
        "    std::vector<::ReflejoScripts::DefCampo>\n"
        "    camposReflejados() const override { return reflexion(); }\n"
        "};\n"
        "extern \"C\" IScriptBehaviour* FUNSHI_CREAR_COMPORTAMIENTO(\n"
        "    const MotorScript::ApiScriptGameObject*) {\n"
        "    return new FUNSHI_NOMBRE_CLASE();\n"
        "}\n");
    ComportamientoCargado ciclo;
    std::string errCiclo;
    CHECK(ScriptRuntime::compilarYCargar(fuenteCiclo, "CicloEnableDisable",
                                         ciclo, errCiclo),
          "compila script con onEnable/onDisable");
    ScriptRuntime::llamarInicio(ciclo, nullptr);
    ScriptRuntime::llamarActivar(ciclo, nullptr);
    ScriptRuntime::llamarDesactivar(ciclo, nullptr);
    ScriptRuntime::llamarActivar(ciclo, nullptr);
    int act = -1;
    int des = -1;
    for (const auto& v : extraerCampos(ciclo)) {
        if (v.nombre == "activaciones") act = v.como<int>();
        if (v.nombre == "desactivaciones") des = v.como<int>();
    }
    CHECK(act == 2 && des == 1,
          "onEnable/onDisable se invocan y contabilizan correctamente (2 / 1)");
    ScriptRuntime::descargar(ciclo, nullptr);
}

// Cargas sucesivas de un script cuyo header local se edita entre ellas: en
// cada carga se consulta la cache (tieneArtefactoVigente) y se compilan y
// cargan dos instancias del mismo fuente, como al dar Play. La segunda carga
// tiene que ver el header nuevo, recompilar y ejecutar el codigo nuevo.
void probarRecompilacionEntreCargas(const fs::path& dir) {
    const fs::path carpeta = dir / "EntreCargas";
    std::error_code ec;
    fs::create_directories(carpeta, ec);
    const std::string header = (carpeta / "ValorEntreCargas.h").string();
    const std::string fuente = (carpeta / "ScriptEntreCargas.cpp").string();
    escribirFuente(header, "#pragma once\nconstexpr int kValorEntreCargas = 10;\n");
    escribirFuente(
        fuente,
        "#include \"Behaviour/IScriptBehaviour.h\"\n"
        "#include \"ValorEntreCargas.h\"\n"
        "class FUNSHI_NOMBRE_CLASE : public IScriptBehaviour {\n"
        "public:\n"
        "    int valor = 0;\n"
        "    REFLECT_INICIO(FUNSHI_NOMBRE_CLASE)\n"
        "        REFLECT_CAMPO(valor)\n"
        "    REFLECT_FIN\n"
        "    void onStart(GameObject*) override {}\n"
        "    void onUpdate(GameObject*, float) override { valor = kValorEntreCargas; }\n"
        "    std::vector<::ReflejoScripts::DefCampo>\n"
        "    camposReflejados() const override { return reflexion(); }\n"
        "};\n"
        "extern \"C\" IScriptBehaviour* FUNSHI_CREAR_COMPORTAMIENTO(\n"
        "    const MotorScript::ApiScriptGameObject*) {\n"
        "    return new FUNSHI_NOMBRE_CLASE();\n"
        "}\n");

    auto leerValor = [](ComportamientoCargado& c) {
        ScriptRuntime::llamarActualizar(c, nullptr, 0.016f);
        for (const auto& v : extraerCampos(c)) {
            if (v.nombre == "valor") return v.como<int>();
        }
        return -1;
    };

    struct Carga {
        bool vigenteAntes = false;
        bool ok = false;
        std::string artefacto;
        int valorA = -1;
        int valorB = -1;
    };
    // Una carga: con una sesion del memo de huellas abierta, como la de
    // CompiladorScriptsEscena, consulta la cache y compila y carga dos
    // instancias.
    auto cargar = [&]() {
        const CacheArtefactosCpp::SesionHuellas sesion;
        Carga r;
        r.vigenteAntes =
            ScriptRuntime::tieneArtefactoVigente(fuente, "ScriptEntreCargas");
        ComportamientoCargado a;
        ComportamientoCargado b;
        std::string errA;
        std::string errB;
        const bool okA =
            ScriptRuntime::compilarYCargar(fuente, "ScriptEntreCargas", a, errA);
        const bool okB =
            ScriptRuntime::compilarYCargar(fuente, "ScriptEntreCargas", b, errB);
        r.ok = okA && okB && a.artefacto == b.artefacto;
        r.artefacto = a.artefacto;
        r.valorA = okA ? leerValor(a) : -1;
        r.valorB = okB ? leerValor(b) : -1;
        if (!errA.empty()) std::cout << "  Error del backend: " << errA << std::endl;
        ScriptRuntime::descargar(a, nullptr);
        ScriptRuntime::descargar(b, nullptr);
        return r;
    };

    const Carga primera = cargar();
    CHECK(!primera.vigenteAntes, "entre cargas: sin artefacto antes de la primera carga");
    CHECK(primera.ok && primera.valorA == 10 && primera.valorB == 10,
          "entre cargas: la primera carga compila y las dos instancias ven 10");

    const Carga repetida = cargar();
    CHECK(repetida.vigenteAntes && repetida.ok &&
              repetida.artefacto == primera.artefacto && repetida.valorA == 10,
          "entre cargas: sin cambios se reutiliza el artefacto");

    escribirFuente(header, "#pragma once\nconstexpr int kValorEntreCargas = 20;\n");
    tocarFuente(header);
    const Carga editada = cargar();
    CHECK(!editada.vigenteAntes,
          "entre cargas: editar el header invalida el artefacto de la carga anterior");
    CHECK(editada.ok && editada.artefacto != primera.artefacto &&
              editada.valorA == 20 && editada.valorB == 20,
          "entre cargas: la carga siguiente recompila y ejecuta el codigo nuevo");
    fs::remove_all(carpeta, ec);
}

// Bus de eventos de scripts sin compilador: orden FIFO por id de las
// colisiones y conteo de suscripciones por evento a traves de las cuatro
// mutaciones (alta, reemplazo por claveUnica, baja por id y baja por dueno).
void probarEventosColisionYSuscripciones() {
    EventosScript bus;
    int duenoA = 0;
    int duenoB = 0;
    std::vector<std::string> orden;
    auto oyente = [&orden](const char* etiqueta) {
        return [&orden, etiqueta](const EventosScript::Datos& d) {
            orden.push_back(std::string(etiqueta) + ":" + d.nombre + ":" +
                            d.colision.nombreA + "-" + d.colision.nombreB);
        };
    };

    EventosScript::DatosColision col;
    col.nombreA = "A";
    col.nombreB = "B";
    bus.emitirColision(1, col);
    CHECK(orden.empty(), "sin oyentes, emitir una colision no llama a nadie");
    CHECK(bus.oyentesDeEvento(EventosScript::kColisionInicio) == 0,
          "sin suscripciones no hay oyentes de ColisionInicio");
    CHECK(!bus.hayOyentesDeColision(), "sin suscripciones no hay oyentes de colision");

    EventosScript::Filtro inicio;
    inicio.nombreEvento = EventosScript::kColisionInicio;
    EventosScript::Filtro fin;
    fin.nombreEvento = EventosScript::kColisionFin;
    EventosScript::Filtro propio;
    propio.nombreEvento = "Propio";

    const auto id1 = bus.suscribir(&duenoA, inicio, oyente("1"));
    const auto id2 = bus.suscribir(&duenoB, inicio, oyente("2"));
    const auto id3 = bus.suscribir(&duenoA, fin, oyente("3"));
    const auto id4 = bus.suscribir(&duenoB, propio, oyente("4"));
    CHECK(id1 > 0 && id2 > id1 && id3 > id2 && id4 > id3,
          "los ids de suscripcion crecen en orden de alta");
    CHECK(bus.oyentesDeEvento(EventosScript::kColisionInicio) == 2 &&
              bus.oyentesDeEvento(EventosScript::kColisionFin) == 1 &&
              bus.oyentesDeEvento(EventosScript::kColisionPersistencia) == 0 &&
              bus.oyentesDeEvento("Propio") == 1 && bus.oyentesDeEvento("") == 4,
          "las altas cuentan por nombre de evento");
    CHECK(bus.hayOyentesDeColision(), "con suscripciones a colisiones hay oyentes");

    bus.emitirColision(1, col);
    bus.emitirColision(2, col);
    bus.emitirColision(3, col);
    CHECK(orden.size() == 3 && orden[0] == "1:ColisionInicio:A-B" &&
              orden[1] == "2:ColisionInicio:A-B" && orden[2] == "3:ColisionFin:A-B",
          "las colisiones llegan en orden FIFO por id y solo a su evento");

    // Reemplazo por claveUnica: la suscripcion vieja sale y entra una nueva al
    // final del orden.
    EventosScript::Filtro inicioUnico = inicio;
    inicioUnico.claveUnica = "k";
    const auto id5 = bus.suscribir(&duenoA, inicioUnico, oyente("5"));
    const auto id6 = bus.suscribir(&duenoA, inicioUnico, oyente("6"));
    CHECK(id6 > id5 && bus.oyentesDeEvento(EventosScript::kColisionInicio) == 3,
          "el reemplazo por claveUnica no duplica la suscripcion");
    orden.clear();
    bus.emitirColision(1, col);
    CHECK(orden.size() == 3 && orden[0] == "1:ColisionInicio:A-B" &&
              orden[1] == "2:ColisionInicio:A-B" && orden[2] == "6:ColisionInicio:A-B",
          "el oyente reemplazado recibe al final y el anterior ya no recibe");

    CHECK(bus.desuscribir(id2) && !bus.desuscribir(id2),
          "desuscribir quita una vez");
    CHECK(bus.oyentesDeEvento(EventosScript::kColisionInicio) == 2,
          "la baja por id descuenta del evento");
    bus.quitarDe(&duenoA);
    CHECK(bus.oyentesDeEvento(EventosScript::kColisionInicio) == 0 &&
              bus.oyentesDeEvento(EventosScript::kColisionFin) == 0 &&
              bus.oyentesDeEvento("Propio") == 1,
          "la baja por dueno descuenta de cada evento");
    CHECK(!bus.hayOyentesDeColision(),
          "un evento propio no cuenta como oyente de colision");
    orden.clear();
    bus.emitirColision(1, col);
    bus.emitirColision(3, col);
    CHECK(orden.empty(), "tras las bajas ninguna colision llega a nadie");

    // Un oyente que se suscribe durante la emision no recibe el evento en curso
    // pero si el siguiente.
    const auto id7 = bus.suscribir(&duenoB, inicio, [&](const EventosScript::Datos&) {
        orden.push_back("7");
        bus.suscribir(&duenoB, inicio, oyente("8"));
    });
    CHECK(id7 > 0, "suscripcion que se suscribe al recibir");
    bus.emitirColision(1, col);
    CHECK(orden.size() == 1 && orden[0] == "7",
          "la suscripcion hecha dentro de la emision no recibe el evento en curso");
    CHECK(bus.oyentesDeEvento(EventosScript::kColisionInicio) == 2,
          "la suscripcion hecha dentro de la emision cuenta");
    bus.quitarDe(nullptr);
    CHECK(bus.oyentesDeEvento("") == 0 &&
              bus.oyentesDeEvento(EventosScript::kColisionInicio) == 0,
          "quitarDe(nullptr) quita todo");
    EventosScript::Filtro persistencia;
    persistencia.nombreEvento = EventosScript::kColisionPersistencia;
    const auto id9 = bus.suscribir(&duenoA, persistencia, oyente("9"));
    CHECK(bus.hayOyentesDeColision(), "ColisionPersistencia cuenta como oyente de colision");
    bus.desuscribir(id9);
    CHECK(!bus.hayOyentesDeColision() && bus.oyentesDeEvento("") == 0,
          "sin la ultima suscripcion no quedan oyentes de colision");
}
