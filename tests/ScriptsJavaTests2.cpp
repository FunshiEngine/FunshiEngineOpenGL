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
#include "ScriptsJavaTestsDetalle.h"

static const ValorCampo* buscar(const std::vector<ValorCampo>& v,
                                const std::string& n) {
    for (const auto& x : v)
        if (x.nombre == n) return &x;
    return nullptr;
}

int main() {
    if (!hayJavac()) {
        std::cout << "scripts-java-tests: SKIP (no hay javac; resuelto por "
                     "JAVAC/JAVA_HOME/PATH y no encontrado)."
                  << std::endl;
        return 77;
    }

    // Carpeta temporal unica por proceso (RAII); `ec` se conserva porque la
    // limpieza explicita de mas abajo lo usa.
    TempPruebas::CarpetaPrueba carpetaDir("funshi_java_test");
    const fs::path dir = carpetaDir.ruta();
    std::error_code ec;
    const std::string fuente = (dir / "MiPruebaJava.java").string();
    {
        std::ofstream f(fuente);
        f << FUENTE_JAVA;
    }

    std::string error;
    ComportamientoCargado comportamiento;
    bool ok = ScriptRuntime::compilarYCargar(fuente, "MiPruebaJava",
                                             comportamiento, error);
    CHECK(ok, "compilarYCargar Java exitoso");
    if (!ok) {
        std::cout << "  Error: " << error << std::endl;
        CHECK(false, "sin error de compilacion Java (ver stdout)");
        fs::remove_all(dir, ec);
        std::cout << "ScriptsJava: " << total << " verificaciones, " << fallos
                  << " fallos" << std::endl;
        return 1;
    }

    CHECK(comportamiento.valido(), "objeto Java creado");
    CHECK(comportamiento.lenguaje == "java", "lenguaje = java");
    CHECK(comportamiento.campos.size() == 54,
          "campos publicos Java soportados reflejados (con long como objeto)");

    // Inyectar SerializeField y verificar por lectura.
    std::vector<ValorCampo> valores = ScriptRuntime::extraer(comportamiento);
    for (auto& v : valores) {
        if (v.nombre == "velocidad") v.contenido = 7.0f;
        if (v.nombre == "vidas") v.contenido = 9;
        if (v.nombre == "activo") v.contenido = false;
        if (v.nombre == "etiqueta") v.contenido = std::string("mundo");
        if (v.nombre == "camara") v.contenido = std::string("Inexistente");
    }
    ScriptRuntime::inyectar(comportamiento, valores);

    valores = ScriptRuntime::extraer(comportamiento);
    const ValorCampo* vel = buscar(valores, "velocidad");
    const ValorCampo* vid = buscar(valores, "vidas");
    const ValorCampo* act = buscar(valores, "activo");
    const ValorCampo* eti = buscar(valores, "etiqueta");
    const ValorCampo* ref = buscar(valores, "camara");
    CHECK(vel && vel->como<float>() == 7.0f, "velocidad inyectada = 7");
    CHECK(vid && vid->como<int>() == 9, "vidas inyectadas = 9");
    CHECK(act && act->como<bool>() == false, "activo inyectado = false");
    CHECK(eti && eti->como<std::string>() == "mundo", "etiqueta = mundo");
    CHECK(ref && ref->tag == TagTipo::Objeto &&
              ref->como<std::string>().empty(),
          "un long Java es referencia a objeto y el nombre ausente queda vacio");

    // Ciclo: iniciar fija vidas=100, dos actualizar suman 2.
    ScriptRuntime::llamarInicio(comportamiento, nullptr);
    valores = ScriptRuntime::extraer(comportamiento);
    const ValorCampo* nombreObjeto = buscar(valores, "nombreObjeto");
    const ValorCampo* posX = buscar(valores, "x");
    const ValorCampo* posY = buscar(valores, "y");
    const ValorCampo* posZ = buscar(valores, "z");
    const ValorCampo* giro = buscar(valores, "giro");
    const ValorCampo* ejeX = buscar(valores, "ejeX");
    const ValorCampo* ejeY = buscar(valores, "ejeY");
    const ValorCampo* ejeZ = buscar(valores, "ejeZ");
    const ValorCampo* escalaZ = buscar(valores, "escalaZ");
    const ValorCampo* sonido = buscar(valores, "sonido");
    const ValorCampo* nombreMeta = buscar(valores, "nombreMeta");
    const ValorCampo* sostenida = buscar(valores, "sostenida");
    const ValorCampo* pulsada = buscar(valores, "pulsada");
    const ValorCampo* soltada = buscar(valores, "soltada");
    const ValorCampo* mouseX = buscar(valores, "mouseX");
    const ValorCampo* mouseY = buscar(valores, "mouseY");
    const ValorCampo* movimientoFisico = buscar(valores, "movimientoFisico");
    const ValorCampo* saltoFisico = buscar(valores, "saltoFisico");
    const ValorCampo* tagObjeto = buscar(valores, "tagObjeto");
    const ValorCampo* etiquetaSuelo = buscar(valores, "etiquetaSuelo");
    const ValorCampo* colliderResuelto = buscar(valores, "colliderResuelto");
    const ValorCampo* refCamara = buscar(valores, "camara");
    const ValorCampo* porId = buscar(valores, "porIdOk");
    const ValorCampo* porTag = buscar(valores, "porTagOk");
    CHECK(nombreObjeto && nombreObjeto->como<std::string>() == "stub",
          "Java accede al nombre mediante la API del objeto");
    CHECK(posX && posY && posZ && posX->como<float>() == 1.0f &&
              posY->como<float>() == 2.0f && posZ->como<float>() == 3.0f,
          "Java consulta la posicion local por eje");
    CHECK(MotorScript::posicion[0] == 2.0f &&
              MotorScript::posicion[1] == 4.0f &&
              MotorScript::posicion[2] == 6.0f,
          "Java fija la posicion local mediante la API");
    CHECK(MotorScript::escala[0] == 4.0f &&
              MotorScript::escala[1] == 5.0f &&
              MotorScript::escala[2] == 6.0f,
          "Java fija y consulta escala por eje");
    CHECK(MotorScript::rotacion[0] == 0.5f &&
              MotorScript::rotacion[1] == 1.0f &&
              MotorScript::rotacion[2] == 0.0f &&
              MotorScript::rotacion[3] == 0.0f,
          "Java fija y consulta angulo y eje de rotacion");
    CHECK(giro && ejeX && ejeY && ejeZ && escalaZ &&
              giro->como<float>() == 0.5f && ejeX->como<float>() == 1.0f &&
              ejeY->como<float>() == 0.0f && ejeZ->como<float>() == 0.0f &&
              escalaZ->como<float>() == 6.0f,
          "Java lee todos los getters de rotacion y escala");
    CHECK(sonido && sonido->como<int>() == 73 &&
              MotorScript::handleSonidoDetenido == 73,
          "Java reproduce y detiene sonido por servicio");
    const ValorCampo* musicaOk = buscar(valores, "musicaOk");
    CHECK(musicaOk && musicaOk->como<bool>() &&
              MotorScript::fundidoSalida == 0.0f &&
              MotorScript::volumenBus == 0.5f,
          "Java reproduce la musica por ruta, la detiene y ajusta el bus");
    CHECK(nombreMeta && nombreMeta->como<std::string>() == "meta",
          "Java usa el handle opaco del objeto encontrado en la API");
    CHECK(sostenida && pulsada && soltada && sostenida->como<bool>() &&
              pulsada->como<bool>() && soltada->como<bool>(),
          "Java consulta tecla sostenida, pulsada y liberada");
    CHECK(mouseX && mouseY && mouseX->como<float>() == 12.5f &&
              mouseY->como<float>() == -4.0f,
          "Java consulta el delta del mouse por servicios");
    CHECK(movimientoFisico && movimientoFisico->como<bool>() &&
              saltoFisico && saltoFisico->como<bool>(),
          "Java accede al movimiento horizontal y al salto por la API");
    CHECK(tagObjeto && tagObjeto->como<std::string>() == "suelo" &&
              etiquetaSuelo && etiquetaSuelo->como<bool>() &&
              colliderResuelto && colliderResuelto->como<bool>(),
          "Java consulta tags y resuelve el dueño de un collider");
    CHECK(refCamara && refCamara->como<std::string>() == "meta",
          "un long Java guarda el handle y se lee como nombre del objeto");
    CHECK(porId && porId->como<bool>() && porTag && porTag->como<bool>(),
          "Java resuelve objetos por id y por etiqueta");
    const ValorCampo* masaLeida = buscar(valores, "masaLeida");
    const ValorCampo* masaOk = buscar(valores, "masaOk");
    const ValorCampo* gravOk = buscar(valores, "gravOk");
    const ValorCampo* escalaGravLeida = buscar(valores, "escalaGravLeida");
    const ValorCampo* friccionLeida = buscar(valores, "friccionLeida");
    const ValorCampo* friccionOk = buscar(valores, "friccionOk");
    const ValorCampo* freezeOk = buscar(valores, "freezeOk");
    const ValorCampo* gravLeidaY = buscar(valores, "gravLeidaY");
    const ValorCampo* crearOk = buscar(valores, "crearOk");
    const ValorCampo* destruirOk = buscar(valores, "destruirOk");
    const ValorCampo* clonarOk = buscar(valores, "clonarOk");
    const ValorCampo* agregarOk = buscar(valores, "agregarOk");
    CHECK(masaLeida && masaLeida->como<float>() == 2.0f && masaOk &&
              masaOk->como<bool>() && MotorScript::masaCuerpo == 3.0f,
          "Java lee y fija la masa del cuerpo");
    CHECK(gravOk && gravOk->como<bool>() && escalaGravLeida &&
              escalaGravLeida->como<float>() == 1.0f &&
              MotorScript::escalaGrav == 2.0f,
          "Java lee uso y escala de gravedad por cuerpo");
    CHECK(friccionLeida && friccionLeida->como<float>() == 0.5f && friccionOk &&
              friccionOk->como<bool>() && MotorScript::friccionCuerpo == 0.1f,
          "Java lee y fija la friccion del cuerpo");
    CHECK(freezeOk && freezeOk->como<bool>() &&
              MotorScript::freezeP[0] && !MotorScript::freezeP[1] &&
              MotorScript::freezeP[2] && !MotorScript::freezeR[0] &&
              MotorScript::freezeR[1] && !MotorScript::freezeR[2],
          "Java congela posicion y rotacion por ejes");
    CHECK(gravLeidaY && gravLeidaY->como<float>() == -2.0f &&
              MotorScript::gravMundo[1] == -2.0f,
          "Java fija y lee la gravedad global");
    CHECK(crearOk && crearOk->como<bool>() && destruirOk &&
              destruirOk->como<bool>() && clonarOk &&
              clonarOk->como<bool>() && agregarOk &&
              agregarOk->como<bool>(),
           "Java crea, destruye, clona y agrega componentes");
    CHECK(buscar(valores, "hudActiva") &&
              buscar(valores, "hudActiva")->como<bool>() &&
              buscar(valores, "hudEstadoOk") &&
              buscar(valores, "hudEstadoOk")->como<bool>() &&
              buscar(valores, "hudValorOk") &&
              buscar(valores, "hudValorOk")->como<bool>() &&
              buscar(valores, "hudSalida") &&
              buscar(valores, "hudSalida")->como<std::string>() == "3",
          "Java manipula interfaces web por nativos (estado, valor y salida)");
    CHECK(buscar(valores, "v14Ok") && buscar(valores, "v14Ok")->como<bool>(),
          "Java invoca todos los nativos de la API v14");

    ScriptRuntime::llamarContacto(comportamiento, nullptr, nullptr, nullptr,
                                  TipoContacto::Inicio);
    ScriptRuntime::llamarContacto(comportamiento, nullptr, nullptr, nullptr,
                                  TipoContacto::Persistencia);
    ScriptRuntime::llamarContacto(comportamiento, nullptr, nullptr, nullptr,
                                  TipoContacto::Fin);
    valores = ScriptRuntime::extraer(comportamiento);
    CHECK(buscar(valores, "contactosInicio") &&
              buscar(valores, "contactosInicio")->como<int>() == 1 &&
              buscar(valores, "contactosPersistencia") &&
              buscar(valores, "contactosPersistencia")->como<int>() == 1 &&
              buscar(valores, "contactosFin") &&
              buscar(valores, "contactosFin")->como<int>() == 1,
          "Java recibe inicio, persistencia y fin de contacto");

    ScriptRuntime::llamarActualizar(comportamiento, nullptr, 0.016f);
    ScriptRuntime::llamarActualizar(comportamiento, nullptr, 0.016f);
    valores = ScriptRuntime::extraer(comportamiento);
    vid = buscar(valores, "vidas");
    CHECK(vid && vid->como<int>() == 102, "iniciar(100)+2x actualizar = 102");

    ScriptRuntime::llamarDetener(comportamiento, nullptr);
    valores = ScriptRuntime::extraer(comportamiento);
    vid = buscar(valores, "vidas");
    CHECK(vid && vid->como<int>() == -1, "detener deja vidas = -1");
    CHECK(buscar(valores, "servicioOnStop") &&
              buscar(valores, "servicioOnStop")->como<bool>(),
          "los servicios de escena siguen disponibles durante detener");
    CHECK(MotorScript::textoImpreso == std::string("acci") + "\xC3\xB3" + "n",
          "Java conserva texto UTF-8 al imprimir por la API del motor");

    // Una version anterior del runtime invalida incluso clases que tengan un
    // mtime posterior al fuente; no se reutiliza bytecode de otra API.
    {
        const fs::path raizCache = BackendJava::cacheDir();
        const fs::path raizVersion =
            raizCache / ("runtime_" +
                         std::to_string(MotorScript::versionRuntimeScript));
        const fs::path claseCompilada =
            raizVersion / "clases" / "MiPruebaJava.class";
        const fs::path versionRuntime =
            raizVersion / "sdk" / "runtime.version";
        const auto mtimePrevio = fs::last_write_time(claseCompilada);
        fs::last_write_time(
            claseCompilada, fs::file_time_type::clock::now() +
                                std::chrono::hours(1));
        {
            std::ofstream version(versionRuntime);
            version << "obsoleto\n";
        }
        ComportamientoCargado runtimeActualizado;
        const bool okRuntime = ScriptRuntime::compilarYCargar(
            fuente, "MiPruebaJava", runtimeActualizado, error);
        CHECK(okRuntime, "un cache Java de runtime anterior se recompila");
        if (okRuntime) {
            const auto mtimeActual =
                fs::last_write_time(claseCompilada, ec);
            CHECK(!ec && mtimeActual != mtimePrevio &&
                      mtimeActual < fs::file_time_type::clock::now() +
                                        std::chrono::minutes(1),
                  "se reemplaza la clase obsoleta aunque su mtime fuera reciente");
            std::ifstream version(versionRuntime);
            std::string valorVersion;
            std::getline(version, valorVersion);
            CHECK(valorVersion ==
                      std::to_string(MotorScript::versionRuntimeScript),
                  "el cache registra la version actual del runtime");
        }
        ScriptRuntime::descargar(runtimeActualizado);
    }

    // Segundo componente sobre el MISMO fuente: la cola de la escena lo
    // entrega con un ComportamientoCargado vacio (estado por componente).
    // La clase ya esta compilada, asi que no hay que volver a pasar por javac.
    {
        const fs::path claseCompilada =
            fs::path(BackendJava::cacheDir()) /
            ("runtime_" +
             std::to_string(MotorScript::versionRuntimeScript)) /
            "clases" / "MiPruebaJava.class";
        std::error_code ecClase;
        const auto mtimeAntes = fs::last_write_time(claseCompilada, ecClase);
        CHECK(!ecClase, "la clase del primer componente existe");

        ComportamientoCargado segundo;
        const bool okSegundo = ScriptRuntime::compilarYCargar(
            fuente, "MiPruebaJava", segundo, error);
        CHECK(okSegundo, "segundo componente Java sobre el mismo fuente carga bien");
        if (!okSegundo) std::cout << "  Error: " << error << std::endl;
        if (!ecClase) {
            std::error_code ecDespues;
            const auto mtimeDespues =
                fs::last_write_time(claseCompilada, ecDespues);
            CHECK(!ecDespues && mtimeDespues == mtimeAntes,
                  "la clase no se volvio a compilar (sigue al dia)");
        }
        ScriptRuntime::descargar(segundo);
    }

    ScriptRuntime::descargar(comportamiento);
    CHECK(!comportamiento.valido(), "descargar invalida el comportamiento Java");

    // Hot reload: editar el fuente (misma clase) y volver a cargar en la MISMA
    // JVM debe aplicar la nueva version. El classloader del sistema cachea por
    // nombre (FindClass devolveria la clase vieja); el backend carga con un
    // classloader hijo fresco -> la nueva version manda.
    {
        std::ofstream f(fuente);
        f << "public class MiPruebaJava implements Comportamiento {\n"
             "    public int vidas = 3;\n"
             "    @Override public void iniciar(long o) { vidas = 200; }\n"
             "    @Override public void actualizar(long o, double dt) { vidas += 1; }\n"
             "}\n";
    }
    // Asegurar un mtime estrictamente posterior (gate del hot reload).
    fs::last_write_time(
        fuente, fs::last_write_time(fuente) + std::chrono::seconds(1));

    ComportamientoCargado recargado;
    bool okRecarga = ScriptRuntime::compilarYCargar(
        fuente, "MiPruebaJava", recargado, error);
    CHECK(okRecarga, "recompilar Java tras editar el fuente (misma JVM)");
    if (okRecarga) {
        ScriptRuntime::llamarInicio(recargado, nullptr);
        valores = ScriptRuntime::extraer(recargado);
        const ValorCampo* vid2 = buscar(valores, "vidas");
        CHECK(vid2 && vid2->como<int>() == 200,
              "el reload aplica la NUEVA version (iniciar deja vidas=200)");
        ScriptRuntime::llamarActualizar(recargado, nullptr, 0.016f);
        valores = ScriptRuntime::extraer(recargado);
        vid2 = buscar(valores, "vidas");
        CHECK(vid2 && vid2->como<int>() == 201,
              "actualizar de la clase nueva corre (vidas=201)");
        ScriptRuntime::descargar(recargado);
    }

    // Diagnostico del fallo de carga: pedir una clase que no esta en el .class
    // obliga a la JVM a lanzar, y el mensaje tiene que traer el motivo real
    // (ClassNotFoundException) y donde se busco. Con ExceptionClear() a secas el
    // texto era "no se encontro la clase", indistinguible del caso en que el
    // .class es de otra version de Java (UnsupportedClassVersionError), que es
    // justo lo que pasa cuando javac y la JVM salen de raices distintas.
    {
        ComportamientoCargado ausente;
        std::string errorAusente;
        const bool okAusente = ScriptRuntime::compilarYCargar(
            fuente, "ClaseQueNoExiste", ausente, errorAusente);
        CHECK(!okAusente, "una clase inexistente no carga");
        CHECK(!ausente.valido(), "no queda un comportamiento a medias");
        CHECK(errorAusente.find("motivo:") != std::string::npos,
              "el error de carga incluye el motivo de la excepcion");
        CHECK(errorAusente.find("ClaseQueNoExiste") != std::string::npos,
              "el error de carga nombra la clase que no se encontro");
        CHECK(errorAusente.find("libjvm:") != std::string::npos &&
                  errorAusente.find("javac:") != std::string::npos,
              "el error de carga dice con que compilador y con que JVM se busco");
        std::cout << "  Error informado: " << errorAusente << std::endl;
    }

    // Tareas desde Java: el Runnable de trabajo corre en un hilo del pool
    // (enganchado a la JVM), alTerminar y tareaDespues en el principal, y
    // descargar cancela lo pendiente y suelta las referencias.
    {
        Hilos::fijarHiloPrincipal();
        const std::string fuenteTareas = (dir / "ConTareasJava.java").string();
        {
            std::ofstream f(fuenteTareas);
            f << "public class ConTareasJava implements Comportamiento {\n"
                 "    public int resultado = 0;\n"
                 "    public int hilos = 0;\n"
                 "    public int esperas = 0;\n"
                 "    private int suma = 0;\n"
                 "    private boolean otroHilo = false;\n"
                 "    @Override public void iniciar(long o) {\n"
                 "        Nativo.tareaEnSegundoPlano(() -> {\n"
                 "            int s = 0;\n"
                 "            for (int i = 1; i <= 100; i++) s += i;\n"
                 "            suma = s;\n"
                 "            otroHilo = !Nativo.esHiloPrincipal();\n"
                 "        }, () -> {\n"
                 "            resultado = suma;\n"
                 "            hilos = (otroHilo ? 1 : 0) + (Nativo.esHiloPrincipal() ? 10 : 0);\n"
                 "        });\n"
                 "        Nativo.tareaDespues(0.05f, () -> esperas += 1);\n"
                 "        Nativo.tareaDespues(1000f, () -> esperas += 100);\n"
                 "    }\n"
                 "    @Override public void actualizar(long o, double dt) {}\n"
                 "}\n";
        }
        ComportamientoCargado conTareas;
        std::string errorTareas;
        const bool okTareas = ScriptRuntime::compilarYCargar(
            fuenteTareas, "ConTareasJava", conTareas, errorTareas);
        CHECK(okTareas, "el script Java con tareas compila y carga");
        if (!okTareas) std::cout << "  Error: " << errorTareas << std::endl;
        if (okTareas) {
            auto campo = [&](const char* nombre) {
                const auto vals = ScriptRuntime::extraer(conTareas);
                const ValorCampo* v = buscar(vals, nombre);
                return v ? v->como<int>() : -999;
            };
            ScriptRuntime::llamarInicio(conTareas, nullptr);
            CHECK(ScriptRuntime::tareas().activas(conTareas.instancia) == 3,
                  "iniciar dejo 3 tareas del script Java");
            for (int i = 0; i < 400 && campo("resultado") == 0; ++i) {
                ScriptRuntime::tareas().procesar(0.0f);
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            CHECK(campo("resultado") == 5050,
                  "Java: alTerminar recibe lo calculado en segundo plano");
            CHECK(campo("hilos") == 11,
                  "Java: el trabajo corre en otro hilo y alTerminar en el principal");
            ScriptRuntime::tareas().procesar(0.06f);
            CHECK(campo("esperas") == 1, "Java: tareaDespues corre a tiempo");
            ScriptRuntime::descargar(conTareas);
            CHECK(ScriptRuntime::tareas().activas() == 0,
                  "Java: descargar cancela las tareas del script");
        }
    }

    // Red desde Java: el script abre la partida con clave, decide quien
    // entra, recibe un mensaje armado y contesta; descargar quita sus oyentes.
    {
        using namespace FunshiRed;
        const std::string fuenteRed = (dir / "ConRedJava.java").string();
        {
            std::ofstream f(fuenteRed);
            f << "public class ConRedJava implements Comportamiento {\n"
                 "    public int conectados = 0;\n"
                 "    public int ultimo = 0;\n"
                 "    public int rechazados = 0;\n"
                 "    @Override public void iniciar(long o) {\n"
                 "        Red.alPedirEntrada((j, texto) -> {\n"
                 "            if (texto.equals(\"malo\")) { rechazados++; return false; }\n"
                 "            return true;\n"
                 "        });\n"
                 "        Red.alConectarJugador(j -> conectados++);\n"
                 "        Red.alRecibir(\"hola\", (j, m) -> {\n"
                 "            ultimo = m.entero();\n"
                 "            String nombre = m.texto();\n"
                 "            Red.enviar(j, \"eco\", new EscritorMensaje().entero(ultimo * 2)\n"
                 "                .texto(\"eco \" + nombre), Red.EN_ORDEN);\n"
                 "        });\n"
                 "        Red.iniciarServidor(0, 4, \"sala\");\n"
                 "    }\n"
                 "    @Override public void actualizar(long o, double dt) {}\n"
                 "}\n";
        }
        ComportamientoCargado conRed;
        std::string errorRed;
        const bool okRed =
            ScriptRuntime::compilarYCargar(fuenteRed, "ConRedJava", conRed, errorRed);
        CHECK(okRed, "el script Java con red compila y carga");
        if (!okRed) std::cout << "  Error: " << errorRed << std::endl;
        if (okRed) {
            auto campo = [&](const char* nombre) {
                const auto vals = ScriptRuntime::extraer(conRed);
                const ValorCampo* v = buscar(vals, nombre);
                return v ? v->como<int>() : -999;
            };
            RedScripts& global = RedScripts::global();
            ScriptRuntime::llamarInicio(conRed, nullptr);
            CHECK(global.esServidor(), "Java: el script abrio la partida");
            CHECK(global.oyentes(conRed.instancia) == 3, "Java: el script dejo 3 oyentes");
            SesionRed sesionCliente;
            RedScripts cliente(sesionCliente);
            int eco = 0;
            std::string textoEco;
            int dc = 0;
            cliente.suscribir(&dc, AvisoRed::Recibir, "eco", [&](DatosAvisoRed& d) {
                if (d.tam >= 6) {
                    std::memcpy(&eco, d.datos, 4);
                    const int n = d.datos[4] | (d.datos[5] << 8);
                    if (6 + n <= d.tam)
                        textoEco.assign(reinterpret_cast<const char*>(d.datos + 6),
                                        static_cast<std::size_t>(n));
                }
            });
            auto bombear = [&](const std::function<bool()>& listo) {
                for (int i = 0; i < 600 && !listo(); ++i) {
                    global.actualizar(0.016f);
                    cliente.actualizar(0.016f);
                    std::this_thread::sleep_for(std::chrono::milliseconds(2));
                }
                return listo();
            };
            const int puerto = global.sesion().puertoLocal();
            OpcionesConexionRed oc;
            oc.clave = "sala";
            oc.datosEntrada = "malo";
            cliente.conectar("127.0.0.1", puerto, oc);
            bombear([&] { return cliente.estado() == EstadoRed::Desconectado; });
            CHECK(campo("rechazados") == 1 &&
                      cliente.ultimoMotivo() == MotivoRed::RechazadoPorServidor,
                  "Java: alPedirEntrada deja afuera a 'malo'");
            oc.datosEntrada = "Ivan";
            cliente.conectar("127.0.0.1", puerto, oc);
            CHECK(bombear([&] { return campo("conectados") == 1; }),
                  "Java: alConectarJugador se entera");
            const unsigned char hola[] = {21, 0, 0, 0, 3, 0, 'A', 'n', 'a'};
            cliente.enviar(-1, "hola", hola, sizeof(hola), CanalRed::EnOrden);
            CHECK(bombear([&] { return eco != 0; }), "Java: el script contesta");
            CHECK(campo("ultimo") == 21 && eco == 42 && textoEco == "eco Ana",
                  "Java: LectorMensaje y EscritorMensaje arman y leen el mensaje");
            ScriptRuntime::descargar(conRed);
            CHECK(global.oyentes() == 0, "Java: descargar quita los oyentes del script");
            global.desconectar();
        }
    }

    // 9. Escenas y datos de la partida desde Java: avisos con su dueno, textos
    //    con cualquier caracter y datos que quedan al descargar el script.
    {
        const std::string fuenteEsc = (dir / "ConEscenasJava.java").string();
        {
            std::ofstream f(fuenteEsc);
            f << "public class ConEscenasJava implements Comportamiento {\n"
                 "    public int cargas = 0;\n"
                 "    public int descargas = 0;\n"
                 "    public int vidas = 0;\n"
                 "    public int bien = 0;\n"
                 "    public int anteriorBien = 0;\n"
                 "    @Override public void iniciar(long o) {\n"
                 "        Escena.alCargar((escena, anterior) -> {\n"
                 "            cargas++;\n"
                 "            if (escena.equals(\"Nivel 2\") && anterior.equals(\"Menú\")) anteriorBien = 1;\n"
                 "        });\n"
                 "        Escena.alDescargar((escena, siguiente) -> {\n"
                 "            descargas++;\n"
                 "            Partida.fijar(\"salio\", true);\n"
                 "        });\n"
                 "        Partida.fijar(\"vidas\", 3);\n"
                 "        Partida.fijar(\"nombre\", \"Iván 🎮\");\n"
                 "        boolean jsonMalo = Partida.fijarJson(\"roto\", \"{\");\n"
                 "        Partida.fijarJson(\"inventario\", \"[1,2]\");\n"
                 "        vidas = (int) Partida.numero(\"vidas\");\n"
                 "        String[] claves = Partida.claves();\n"
                 "        if (!jsonMalo && Partida.tipo(\"inventario\") == Partida.JSON &&\n"
                 "            Partida.texto(\"nombre\").equals(\"Iván 🎮\") &&\n"
                 "            Partida.texto(\"falta\", \"x\").equals(\"x\") &&\n"
                 "            claves.length == 3 && claves[0].equals(\"inventario\") &&\n"
                 "            Escena.cargar(1, 0x1234L) && !Escena.cargar(2) && Escena.existe(\"Nivel 2\") &&\n"
                 "            Escena.mantenerEntreEscenas(0x1234L, true) && Escena.esPersistente(0x1234L) &&\n"
                 "            Escena.mantenerEntreEscenas(0x1234L, false) && !Escena.esPersistente(0x1234L) &&\n"
                 "            Escena.actualId().equals(\"esc_menu\")) bien = 1;\n"
                 "    }\n"
                 "    @Override public void actualizar(long o, double dt) {}\n"
                 "}\n";
        }
        ComportamientoCargado conEsc;
        std::string errorEsc;
        const bool okEsc =
            ScriptRuntime::compilarYCargar(fuenteEsc, "ConEscenasJava", conEsc, errorEsc);
        CHECK(okEsc, "el script Java con escenas compila y carga");
        if (!okEsc) std::cout << "  Error: " << errorEsc << std::endl;
        if (okEsc) {
            auto campo = [&](const char* nombre) {
                const auto vals = ScriptRuntime::extraer(conEsc);
                const ValorCampo* v = buscar(vals, nombre);
                return v ? v->como<int>() : -999;
            };
            DatosPartida& partida = DatosPartida::global();
            partida.limpiar();
            AvisosEscenaScript& avisos = AvisosEscenaScript::global();
            ScriptRuntime::llamarInicio(conEsc, nullptr);
            CHECK(avisos.oyentes(conEsc.instancia) == 2, "Java: el script dejo 2 oyentes de escena");
            CHECK(campo("vidas") == 3, "Java: guarda y lee un numero de la partida");
            CHECK(campo("bien") == 1, "Java: textos, JSON, claves y escenas");
            CHECK(partida.texto("nombre", "") == "Iv\xC3\xA1n \xF0\x9F\x8E\xAE",
                  "Java: el texto llega al motor en UTF-8 con acentos y emojis");
            AvisosEscenaScript::Datos descargar;
            descargar.aviso = AvisosEscenaScript::Aviso::DescargarEscena;
            descargar.escena = "Men\xC3\xBA";
            descargar.otra = "Nivel 2";
            avisos.emitir(descargar);
            CHECK(campo("descargas") == 1 && campo("cargas") == 0 && partida.logico("salio"),
                  "Java: el aviso de descarga llega solo a su oyente");
            AvisosEscenaScript::Datos cargar;
            cargar.aviso = AvisosEscenaScript::Aviso::CargarEscena;
            cargar.escena = "Nivel 2";
            cargar.otra = "Men\xC3\xBA";
            avisos.emitir(cargar);
            CHECK(campo("cargas") == 1 && campo("anteriorBien") == 1,
                  "Java: el aviso de carga trae la escena y la anterior");
            ScriptRuntime::descargar(conEsc);
            CHECK(avisos.oyentes() == 0, "Java: descargar quita los oyentes de escena");
            CHECK(partida.numero("vidas", 0) == 3, "Java: los datos quedan al descargar el script");
            partida.limpiar();
        }
    }

    fs::remove_all(dir, ec);
    std::cout << "ScriptsJava: " << total << " verificaciones, " << fallos
              << " fallos" << std::endl;
    return fallos == 0 ? 0 : 1;
}
