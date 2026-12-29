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
#include "ScriptsRuntimeTestsDetalle.h"

namespace ScriptsRuntimeTestsDetalle {

int total = 0;
int fallos = 0;

}  // namespace ScriptsRuntimeTestsDetalle
using namespace ScriptsRuntimeTestsDetalle;

namespace MotorScript {

const ApiScriptGameObject* tablaApi() {
    static const ApiScriptGameObject tabla = {
        /* .nombre           = */ [](const void*) { return "stub"; },
        /* .posicionX        = */ [](const void*) { return 0.0f; },
        /* .posicionY        = */ [](const void*) { return 0.0f; },
        /* .posicionZ        = */ [](const void*) { return 0.0f; },
        /* .fijarPosicion    = */
        [](void*, float, float, float) {},
        /* .fijarEscala      = */
        [](void*, float, float, float) {},
        /* .fijarRotacionEjes = */
        [](void*, float, float, float, float) {},
        /* .imprimirConsola  = */
        [](const char*) {},
        /* .rotacionAngulo = */ [](const void*) { return 0.0f; },
        /* .rotacionEjeX = */ [](const void*) { return 0.0f; },
        /* .rotacionEjeY = */ [](const void*) { return 1.0f; },
        /* .rotacionEjeZ = */ [](const void*) { return 0.0f; },
        /* .escalaX = */ [](const void*) { return 1.0f; },
        /* .escalaY = */ [](const void*) { return 1.0f; },
        /* .escalaZ = */ [](const void*) { return 1.0f; },
        /* .fijarVelocidadHorizontal = */ [](void*, float, float) {
            return false;
        },
        /* .saltar = */ [](void*, float) { return false; },
        /* .etiqueta = */ [](const void*) { return ""; },
        /* .tieneEtiqueta = */ [](const void*, const char*) { return false; },
        /* .objetoDeCollider = */ [](const void*) -> void* { return nullptr; },
        /* .masa = */ [](const void*) { return 0.0f; },
        /* .fijarMasa = */ [](void*, float) { return false; },
        /* .usaGravedad = */ [](const void*) { return false; },
        /* .fijarUsoGravedad = */ [](void*, bool) { return false; },
        /* .escalaGravedad = */ [](const void*) { return 0.0f; },
        /* .fijarEscalaGravedad = */ [](void*, float) { return false; },
        /* .friccion = */ [](const void*) { return 0.0f; },
        /* .fijarFriccion = */ [](void*, float) { return false; },
        /* .posicionCongelada = */ [](const void*, int) { return false; },
        /* .fijarFreezePosicion = */ [](void*, bool, bool, bool) {
            return false;
        },
        /* .rotacionCongelada = */ [](const void*, int) { return false; },
        /* .fijarFreezeRotacion = */ [](void*, bool, bool, bool) {
            return false;
        },
        /* --- v6 (runtime v14) --- */
        /* .emisorActivo = */ [](const void*) { return false; },
        /* .emisorEstablecerActivo = */ [](void*, bool) { return false; },
        /* .emisorFijarTasa = */ [](void*, int) { return false; },
        /* .emisorEmitirRafaga = */ [](void*, int) { return false; },
        /* .animador2DFijarRango = */ [](void*, int, int, float, bool) {
            return false;
        },
        /* .animador2DReproducir = */ [](void*, bool) { return false; },
        /* .animador2DReiniciar = */ [](void*) { return false; },
        /* .spriteFijarTinte = */ [](void*, float, float, float, float) {
            return false;
        },
        /* .spriteFijarFlipX = */ [](void*, bool) { return false; },
        /* .estaActivo = */ [](const void*) { return true; },
        /* .fijarActivo = */ [](void*, bool) {},
        /* .materialFijarDifuso = */ [](void*, float, float, float) {
            return false;
        },
        /* .materialFijarEmision = */ [](void*, float, float, float) {
            return false;
        },
        /* --- v7 (runtime v15) --- */
        /* .animadorClip = */ [](void*, const char*) { return false; },
        /* .animadorReproducir = */ [](void*) { return false; },
        /* .animadorPausar = */ [](void*) { return false; },
        /* .animadorReiniciar = */ [](void*) { return false; },
        /* --- v8 (runtime v16) --- */
        /* .esqueletoReproducirClip = */ [](void*, const char*, float, bool) {
            return false;
        },
        /* .esqueletoFijarVelocidad = */ [](void*, float) { return false; },
        /* .esqueletoPausar = */ [](void*) { return false; },
        /* .esqueletoReanudar = */ [](void*) { return false; },
        /* --- v9 (runtime v17) --- */
        /* .camaraFijarFov = */ [](void*, float) { return false; },
        /* .camaraObtenerFov = */ [](const void*) { return 0.0f; },
        /* --- v10 (runtime v18) --- */
        /* .materialRegionFijarDifuso = */ [](void*, const char*, float, float, float) { return false; },
        /* .materialRegionFijarEmision = */ [](void*, const char*, float, float, float) { return false; },
        /* --- v11 (runtime v20) --- */
        /* .terrenoObtenerAltura = */ [](const void*, float, float) { return 0.0f; },
        /* .terrenoObtenerNormal = */ [](const void*, float, float, float*, float*, float*) { return false; },
        /* .terrenoEsHueco = */ [](const void*, float, float) { return false; },
        /* .terrenoObtenerCapaDominante = */ [](const void*, float, float) { return -1; },
        /* .spriteFijarTextura = */ [](void*, const char*) { return false; },
        /* --- v12 (runtime v23) --- */
        /* .animSetBool = */ [](void*, const char*, bool) { return false; },
        /* .animSetInt = */ [](void*, const char*, int) { return false; },
        /* .animSetFloat = */ [](void*, const char*, float) { return false; },
        /* .animTrigger = */ [](void*, const char*) { return false; },
        /* .animEstadoActual = */ [](const void*) { return ""; },
        /* --- v13 (runtime v36) --- */
        /* .fijarRotacionEuler = */ [](void*, float, float, float) {},
        /* .fijarRotacionCuaternion = */ [](void*, float, float, float, float) {},
        /* .camaraFijarNearPlane = */ [](void*, float) { return false; },
        /* .camaraObtenerNearPlane = */ [](const void*) { return 0.1f; },
        /* --- v14 (runtime v37) --- */
        /* .modeloFijarCapaDibujo = */ [](void*, int) { return false; },
        /* .modeloObtenerCapaDibujo = */ [](const void*) { return 0; },
        /* .camaraFijarNearPrimerPlano = */ [](void*, float) { return false; },
        /* .camaraObtenerNearPrimerPlano = */ [](const void*) { return 0.005f; },
        /* .camaraFijarFovPrimerPlano = */ [](void*, float) { return false; },
        /* .camaraObtenerFovPrimerPlano = */ [](const void*) { return 60.0f; },
        /* --- v15 (runtime v38) --- */
        /* .fijarEtiqueta = */ [](void*, const char*) {},
        /* .rigidBodyFijarActivo = */ [](void*, bool) { return false; },
        /* .rigidBodyEstaActivo = */ [](const void*) { return false; },
        /* --- v16 (runtime v39) --- */
        /* .posicionGlobalX = */ [](const void*) { return 0.0f; },
        /* .posicionGlobalY = */ [](const void*) { return 0.0f; },
        /* .posicionGlobalZ = */ [](const void*) { return 0.0f; },
        /* .adelanteGlobal = */ [](const void*, float* x, float* y, float* z) {
            if (x) *x = 0.0f; if (y) *y = 0.0f; if (z) *z = -1.0f;
        },
        /* .emisorFijarDireccion = */ [](void*, float, float, float) { return false; },
        /* .socketFijarHueso = */ [](void*, const char*) { return false; },
        /* .esqueletoPosicionHueso = */ [](const void*, const char*, float*, float*, float*) { return false; },
        /* --- v17 (runtime v40) --- */
        /* .modeloBoundsLocal = */ [](const void*, float*, float*, float*, float*, float*, float*) { return false; },
        /* .rigidBodyAplicarImpulso = */ [](void*, float, float, float) { return false; },
        /* .rigidBodyAplicarImpulsoEnPunto = */ [](void*, float, float, float, float, float, float) { return false; },
        /* .rigidBodyAplicarTorque = */ [](void*, float, float, float) { return false; },
        /* .rigidBodyFijarVelocidadLineal = */ [](void*, float, float, float) { return false; },
        /* .rigidBodyObtenerVelocidadLineal = */ [](const void*, float*, float*, float*) { return false; },
        /* .rigidBodyFijarVelocidadAngular = */ [](void*, float, float, float) { return false; },
        /* .rigidBodyObtenerVelocidadAngular = */ [](const void*, float*, float*, float*) { return false; },
        /* --- v18 (runtime v41) --- */
        /* .esqueletoTransformHueso = */ [](const void*, const char*, float*, float*) { return false; },
        /* .animadorFijarIgnorarRootMotion = */ [](void*, bool) { return false; },
        /* .animadorIgnoraRootMotion = */ [](const void*) { return false; },
        /* .animadorFijarHuesosOcultos = */ [](void*, const char*) { return false; },
        /* .animadorFijarOcultarHuesosEnSombras = */ [](void*, bool) { return false; },
        /* --- v19 (runtime v45) --- */
        /* .materialFijarOpacidad = */ [](void*, float) { return false; },
        /* .materialFijarModoTransparencia = */ [](void*, int, float) { return false; },
        /* .materialFijarUvOffset = */ [](void*, float, float) { return false; },
        /* .materialFijarUvScale = */ [](void*, float, float) { return false; },
        /* .materialFijarShader = */ [](void*, const char*, const char*) { return false; },
        /* .materialRegionFijarOpacidad = */ [](void*, const char*, float) { return false; },
        /* .materialRegionFijarUvOffset = */ [](void*, const char*, float, float) { return false; },
        /* .materialRegionFijarUvScale = */ [](void*, const char*, float, float) { return false; },
        /* .modeloCantidadVertices = */ [](const void*) { return 0; },
        /* .modeloLeerVertices = */ [](const void*, float*, int) { return 0; },
        /* .modeloActualizarVertices = */ [](void*, const float*, int, bool) { return false; },
        /* .version = */ 19,
    };
    return &tabla;
}

// Solo las tareas (v20), la red (v14 y v21), los avisos de escena y los datos
// de la partida (v22) son reales:
// los prueban los scripts de tareas y de red de punta a punta. El resto de los
// servicios queda nulo.
const ScriptServices* tablaServicios() {
    static const ScriptServices servicios = [] {
        ScriptServices s{};
        s.tareaEnSegundoPlano = &serviciosTareaEnSegundoPlano;
        s.tareaEnHiloPrincipal = &serviciosTareaEnHiloPrincipal;
        s.tareaDespues = &serviciosTareaDespues;
        s.tareaCancelar = &serviciosTareaCancelar;
        s.tareaCancelada = &serviciosTareaCancelada;
        s.esHiloPrincipal = &serviciosEsHiloPrincipal;
        s.redIniciarHost = &serviciosRedIniciarHost;
        s.redConectar = &serviciosRedConectar;
        s.redCerrar = &serviciosRedCerrar;
        s.redEstado = &serviciosRedEstado;
        s.redMiPeerId = &serviciosRedMiPeerId;
        s.redCantidadPeers = &serviciosRedCantidadPeers;
        s.redEnviar = &serviciosRedEnviar;
        s.redRecibir = &serviciosRedRecibir;
        s.redIniciarServidor = &serviciosRedIniciarServidor;
        s.redConectarA = &serviciosRedConectarA;
        s.redExpulsar = &serviciosRedExpulsar;
        s.redJugadores = &serviciosRedJugadores;
        s.redPing = &serviciosRedPing;
        s.redPerdida = &serviciosRedPerdida;
        s.redUltimoMotivo = &serviciosRedUltimoMotivo;
        s.redEnviarMensaje = &serviciosRedEnviarMensaje;
        s.redRecibirMensaje = &serviciosRedRecibirMensaje;
        s.redSuscribir = &serviciosRedSuscribir;
        s.redDesuscribir = &serviciosRedDesuscribir;
        s.escenaSuscribir = &serviciosEscenaSuscribir;
        s.escenaDesuscribir = &serviciosEscenaDesuscribir;
        s.redCambiarEscenaParaTodos = &serviciosRedCambiarEscenaParaTodos;
        s.partidaFijarNumero = &serviciosPartidaFijarNumero;
        s.partidaFijarTexto = &serviciosPartidaFijarTexto;
        s.partidaFijarLogico = &serviciosPartidaFijarLogico;
        s.partidaFijarJson = &serviciosPartidaFijarJson;
        s.partidaTipo = &serviciosPartidaTipo;
        s.partidaNumero = &serviciosPartidaNumero;
        s.partidaTexto = &serviciosPartidaTexto;
        s.partidaLogico = &serviciosPartidaLogico;
        s.partidaJson = &serviciosPartidaJson;
        s.partidaBorrar = &serviciosPartidaBorrar;
        s.partidaLimpiar = &serviciosPartidaLimpiar;
        s.partidaCantidad = &serviciosPartidaCantidad;
        s.partidaClave = &serviciosPartidaClave;
        s.partidaGuardar = &serviciosPartidaGuardar;
        s.partidaCargar = &serviciosPartidaCargar;
        s.version = 22;
        return s;
    }();
    return &servicios;
}

}  // namespace MotorScript

bool casiIgual(float a, float b) {
    return std::fabs(a - b) < 1e-5f;
}

std::string fuenteScript(const std::string& clase) {
    return
        "#include \"Behaviour/IScriptBehaviour.h\"\n"
        "\n"
        "class FUNSHI_NOMBRE_CLASE : public IScriptBehaviour {\n"
        "public:\n"
        "    float velocidad = 2.0f;\n"
        "    int vidas = 3;\n"
        "    int pasos = 0;\n"
        "\n"
        "    REFLECT_INICIO(FUNSHI_NOMBRE_CLASE)\n"
        "        REFLECT_CAMPO(velocidad)\n"
        "        REFLECT_CAMPO(vidas)\n"
        "        REFLECT_CAMPO(pasos)\n"
        "    REFLECT_FIN\n"
        "\n"
        "    void onStart(GameObject* owner) override { (void)owner; pasos = 100; }\n"
        "    void onUpdate(GameObject* owner, float deltaTime) override {\n"
        "        (void)owner; (void)deltaTime;\n"
        "        pasos += 1;\n"
        "        if (api) api->imprimirConsola(\"hola\");\n"
        "    }\n"
        "    void onCollisionEnter(GameObject*, Collider*, Collider*) override {\n"
        "        pasos += 10;\n"
        "    }\n"
        "    void onCollisionStay(GameObject*, Collider*, Collider*) override {\n"
        "        pasos += 20;\n"
        "    }\n"
        "    void onCollisionExit(GameObject*, Collider*, Collider*) override {\n"
        "        pasos += 30;\n"
        "    }\n"
        "    void onStop(GameObject* owner) override { (void)owner; vidas = -1; }\n"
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

std::string fuenteScriptTareas(const std::string& clase) {
    return
        "#include \"Behaviour/IScriptBehaviour.h\"\n"
        "#include <memory>\n"
        "\n"
        "class FUNSHI_NOMBRE_CLASE : public IScriptBehaviour {\n"
        "public:\n"
        "    int resultado = 0;\n"
        "    int hilos = 0;\n"
        "    int esperas = 0;\n"
        "\n"
        "    REFLECT_INICIO(FUNSHI_NOMBRE_CLASE)\n"
        "        REFLECT_CAMPO(resultado)\n"
        "        REFLECT_CAMPO(hilos)\n"
        "        REFLECT_CAMPO(esperas)\n"
        "    REFLECT_FIN\n"
        "\n"
        "    void onStart(GameObject*) override {\n"
        "        // El trabajo solo toca su estado; los campos se escriben en\n"
        "        // alTerminar, ya en el hilo principal.\n"
        "        struct Estado { int suma = 0; bool otroHilo = false; };\n"
        "        auto estado = std::make_shared<Estado>();\n"
        "        enSegundoPlano(\n"
        "            [this, estado] {\n"
        "                for (int i = 1; i <= 100; ++i) estado->suma += i;\n"
        "                estado->otroHilo = !esHiloPrincipal();\n"
        "            },\n"
        "            [this, estado] {\n"
        "                resultado = estado->suma;\n"
        "                hilos = (estado->otroHilo ? 1 : 0) +\n"
        "                        (esHiloPrincipal() ? 10 : 0);\n"
        "            });\n"
        "        despues(0.05f, [this] { esperas += 1; });\n"
        "        despues(1000.0f, [this] { esperas += 100; });\n"
        "    }\n"
        "    void onUpdate(GameObject*, float) override {}\n"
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

std::string fuenteScriptRed(const std::string& clase) {
    return
        "#include \"Behaviour/IScriptBehaviour.h\"\n"
        "\n"
        "class FUNSHI_NOMBRE_CLASE : public IScriptBehaviour {\n"
        "public:\n"
        "    int conectados = 0;\n"
        "    int recibidos = 0;\n"
        "    int ultimo = 0;\n"
        "    int rechazados = 0;\n"
        "\n"
        "    REFLECT_INICIO(FUNSHI_NOMBRE_CLASE)\n"
        "        REFLECT_CAMPO(conectados)\n"
        "        REFLECT_CAMPO(recibidos)\n"
        "        REFLECT_CAMPO(ultimo)\n"
        "        REFLECT_CAMPO(rechazados)\n"
        "    REFLECT_FIN\n"
        "\n"
        "    void onStart(GameObject*) override {\n"
        "        using namespace MotorScript;\n"
        "        red().alPedirEntrada([this](int, const std::string& texto) {\n"
        "            if (texto == \"malo\") { ++rechazados; return false; }\n"
        "            return true;\n"
        "        });\n"
        "        red().alConectarJugador([this](int) { ++conectados; });\n"
        "        red().alRecibir(\"hola\", [this](int jugador, LectorMensaje& m) {\n"
        "            ++recibidos;\n"
        "            ultimo = m.entero();\n"
        "            EscritorMensaje r;\n"
        "            r.entero(ultimo * 2).texto(\"eco\");\n"
        "            red().enviar(jugador, \"eco\", r);\n"
        "        });\n"
        "        red().iniciarServidor(0, 4, \"sala\");\n"
        "    }\n"
        "    void onUpdate(GameObject*, float) override {}\n"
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

std::string fuenteScriptEscenas(const std::string& clase) {
    return
        "#include \"Behaviour/IScriptBehaviour.h\"\n"
        "\n"
        "class FUNSHI_NOMBRE_CLASE : public IScriptBehaviour {\n"
        "public:\n"
        "    int cargas = 0;\n"
        "    int descargas = 0;\n"
        "    int vidas = 0;\n"
        "    int tipoInventario = 0;\n"
        "    int porDefectoBien = 0;\n"
        "    int anteriorBien = 0;\n"
        "\n"
        "    REFLECT_INICIO(FUNSHI_NOMBRE_CLASE)\n"
        "        REFLECT_CAMPO(cargas)\n"
        "        REFLECT_CAMPO(descargas)\n"
        "        REFLECT_CAMPO(vidas)\n"
        "        REFLECT_CAMPO(tipoInventario)\n"
        "        REFLECT_CAMPO(porDefectoBien)\n"
        "        REFLECT_CAMPO(anteriorBien)\n"
        "    REFLECT_FIN\n"
        "\n"
        "    void onStart(GameObject*) override {\n"
        "        escenas().alCargarEscena([this](const std::string& escena,\n"
        "                                        const std::string& anterior) {\n"
        "            ++cargas;\n"
        "            anteriorBien = escena == \"Nivel 2\" && anterior == \"Nivel 1\";\n"
        "        });\n"
        "        escenas().alDescargarEscena([this](const std::string&, const std::string&) {\n"
        "            ++descargas;\n"
        "            partida().fijar(\"salio\", true);\n"
        "        });\n"
        "        partida().fijar(\"vidas\", 3);\n"
        "        partida().fijarJson(\"inventario\", \"{\\\"llaves\\\":2}\");\n"
        "        vidas = static_cast<int>(partida().numero(\"vidas\"));\n"
        "        tipoInventario = static_cast<int>(partida().tipo(\"inventario\"));\n"
        "        porDefectoBien = partida().texto(\"nombre\", \"nadie\") == \"nadie\" &&\n"
        "                         partida().claves().size() == 2;\n"
        "    }\n"
        "    void onUpdate(GameObject*, float) override {}\n"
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

bool hayCompilador() {
    const char* cxx = std::getenv("FUNSHI_CXX");
    const std::string ruta = cxx && *cxx ? cxx : FUNSHI_CXX_COMPILER;
    // Sondeo SIN shell (H-3 nivel 2): Proceso::ejecutar tira el output al
    // dispositivo nulo de la plataforma (H-14: NUL / /dev/null — ahora
    // abierto por el runner en vez de escrito por cmd.exe). El flag depende
    // de la familia: g++/clang++ entienden --version; cl.exe usa /?, porque
    // `cl --version` no existe y dejaba el test en skip. Con MSVC el test
    // puede seguir: el entorno del toolset (INCLUDE/LIB/PATH) lo harvesta
    // BackendCpp el mismo.
    const std::string flag = CompilacionCpp::familiaCompilador() ==
                                     CompilacionCpp::Familia::Msvc
                                 ? "/?"
                                 : "--version";
    return SondeoToolchain::sondear(ruta, flag);
}

void escribirFuente(const std::string& ruta,
                           const std::string& contenido) {
    std::ofstream f(ruta);
    f << contenido;
}

void tocarFuente(const std::string& ruta) {
    std::error_code ec;
    auto t = fs::last_write_time(ruta, ec);
    if (!ec) fs::last_write_time(ruta, t + std::chrono::seconds(5), ec);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

// Fija o quita una variable de entorno de forma portable: POSIX usa setenv /
// unsetenv y Windows _putenv_s. El valor nullptr borra la variable.
void fijarVariable(const char* nombre, const char* valor) {
#if defined(_WIN32)
    _putenv_s(nombre, valor ? valor : "");
#else
    if (valor)
        setenv(nombre, valor, 1);
    else
        unsetenv(nombre);
#endif
}
