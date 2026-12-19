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
#include "BackendJavaDetalle.h"

#include <atomic>
#include <cstdint>
#include "../ManifiestoScriptsPrecompilados.h"

namespace {

// Fuentes del SDK de red, escenas, partida y eventos (Red, EscritorMensaje,
// LectorMensaje, Escena, Partida, EventoColision, Evento, FiltroColision,
// Eventos).
std::vector<std::string> rutasSdkRed(const std::string& sdkDir) {
    return {(fs::path(sdkDir) / "Red.java").string(),
            (fs::path(sdkDir) / "EscritorMensaje.java").string(),
            (fs::path(sdkDir) / "LectorMensaje.java").string(),
            (fs::path(sdkDir) / "Escena.java").string(),
            (fs::path(sdkDir) / "Partida.java").string(),
            (fs::path(sdkDir) / "EventoColision.java").string(),
            (fs::path(sdkDir) / "Evento.java").string(),
            (fs::path(sdkDir) / "FiltroColision.java").string(),
            (fs::path(sdkDir) / "Eventos.java").string()};
}

std::string firmarCaracter(const std::string& tipo) {
    if (tipo == "int") return "I";
    if (tipo == "long") return "J";
    if (tipo == "float") return "F";
    if (tipo == "double") return "D";
    if (tipo == "boolean") return "Z";
    if (tipo == "java.lang.String") return "Ljava/lang/String;";
    return "";
}

ReflejoScripts::TagTipo etiquetaDeTipo(const std::string& tipo) {
    using ReflejoScripts::TagTipo;
    if (tipo == "int") return TagTipo::Entero;
    // Un `long` publico es una referencia a GameObject (handle opaco, como el
    // `long objeto` de iniciar/actualizar): en el inspector se edita por
    // drag & drop y en disco se guarda por nombre, igual que `GameObject*`
    // en C++. Otros tipos de referencia no se soportan como SerializeField.
    if (tipo == "long") return TagTipo::Objeto;
    if (tipo == "float") return TagTipo::Flotante;
    if (tipo == "double") return TagTipo::Doble;
    if (tipo == "boolean") return TagTipo::Booleano;
    return TagTipo::Texto; // java.lang.String
}

std::string leerArchivo(const std::string& ruta) {
    std::ifstream f(ruta);
    return std::string((std::istreambuf_iterator<char>(f)),
                       std::istreambuf_iterator<char>());
}

void escribirSiCambia(const std::string& ruta, const std::string& contenido) {
    std::error_code ec;
    if (fs::exists(ruta, ec) && leerArchivo(ruta) == contenido) return;
    fs::create_directories(fs::path(ruta).parent_path(), ec);
    std::ofstream f(ruta);
    f << contenido;
}

}  // namespace

bool asegurarSdkJavaCompilado(std::string& clasesDirOut,
                              std::string& sdkDirOut,
                              std::string& error) {
    std::error_code ec;
    const std::string versionEsperada =
        std::to_string(MotorScript::versionRuntimeScript);
    const std::string cache =
        (fs::path(directorioCache()) / ("runtime_" + versionEsperada)).string();
    const std::string clasesDir = (fs::path(cache) / "clases").string();
    const std::string sdkDir = (fs::path(cache) / "sdk").string();
    const std::string logPath = (fs::path(cache) / "javac_sdk.log").string();
    const std::string versionSdk =
        (fs::path(sdkDir) / "runtime.version").string();

    fs::create_directories(sdkDir, ec);
    if (leerArchivo(versionSdk) != versionEsperada + "\n") {
        fs::remove_all(clasesDir, ec);
        if (ec) {
            error = "No se pudo invalidar el cache Java del runtime: " +
                    ec.message();
            return false;
        }
        ec.clear();
        escribirSiCambia(versionSdk, versionEsperada + "\n");
        if (leerArchivo(versionSdk) != versionEsperada + "\n") {
            error = "No se pudo actualizar la version del cache Java.";
            return false;
        }
    }
    fs::create_directories(clasesDir, ec);
    if (ec) {
        error = "No se pudo crear el cache Java: " + ec.message();
        return false;
    }

    const std::string sdkComportamiento =
        (fs::path(sdkDir) / "Comportamiento.java").string();
    const std::string sdkNativo = (fs::path(sdkDir) / "Nativo.java").string();
    const std::string sdkCargador =
        (fs::path(sdkDir) / "Cargador.java").string();
    escribirSiCambia(sdkComportamiento, SRC_COMPORTAMIENTO);
    escribirSiCambia(sdkNativo, SRC_NATIVO);
    escribirSiCambia(sdkCargador, SRC_CARGADOR);
    const std::vector<std::string> sdkRed = rutasSdkRed(sdkDir);
    escribirSiCambia(sdkRed[0], SRC_RED);
    escribirSiCambia(sdkRed[1], SRC_ESCRITOR_MENSAJE);
    escribirSiCambia(sdkRed[2], SRC_LECTOR_MENSAJE);
    escribirSiCambia(sdkRed[3], SRC_ESCENA);
    escribirSiCambia(sdkRed[4], SRC_PARTIDA);
    escribirSiCambia(sdkRed[5], SRC_EVENTO_COLISION);
    escribirSiCambia(sdkRed[6], SRC_EVENTO);
    escribirSiCambia(sdkRed[7], SRC_FILTRO_COLISION);
    escribirSiCambia(sdkRed[8], SRC_EVENTOS);

    const bool sdkListo =
        fs::exists(fs::path(clasesDir) / "Comportamiento.class", ec) &&
        fs::exists(fs::path(clasesDir) / "Nativo.class", ec) &&
        fs::exists(fs::path(clasesDir) / "Cargador.class", ec) &&
        fs::exists(fs::path(clasesDir) / "Red.class", ec) &&
        fs::exists(fs::path(clasesDir) / "EscritorMensaje.class", ec) &&
        fs::exists(fs::path(clasesDir) / "LectorMensaje.class", ec) &&
        fs::exists(fs::path(clasesDir) / "Escena.class", ec) &&
        fs::exists(fs::path(clasesDir) / "Partida.class", ec) &&
        fs::exists(fs::path(clasesDir) / "EventoColision.class", ec) &&
        fs::exists(fs::path(clasesDir) / "Evento.class", ec) &&
        fs::exists(fs::path(clasesDir) / "FiltroColision.class", ec) &&
        fs::exists(fs::path(clasesDir) / "Eventos.class", ec);
    if (!sdkListo) {
        const std::string javac = javacExe();
        if (!ResolucionJdk::compiladorEjecutable(javac)) {
            error = "No se encontro javac para compilar el SDK JVM: " + javac +
                    contextoHerramientas(clasesDir);
            return false;
        }
        // Los fuentes se escriben en UTF-8. Sin -encoding, javac anterior a
        // JDK 18 los lee con la codificacion del sistema (cp1252 en Windows)
        // y rompe acentos y emojis de los literales.
        std::vector<std::string> argv = {
            javac, "-encoding", "UTF-8", "-d", clasesDir, "-cp", clasesDir,
            sdkComportamiento, sdkNativo, sdkCargador};
        argv.insert(argv.end(), sdkRed.begin(), sdkRed.end());
        if (Proceso::ejecutar(argv, logPath) != 0) {
            error = "Error al compilar el SDK JVM:\n" + leerArchivo(logPath);
            return false;
        }
    }

    clasesDirOut = clasesDir;
    sdkDirOut = sdkDir;
    return true;
}

bool BackendJava::compilarYCargar(const std::string& fuente,
                                  const std::string& nombreClase,
                                  ComportamientoCargado& salida,
                                  std::string& error) {
    std::error_code ec;
    {
        std::string dirPrecomp;
        std::string errManifiesto;
        const std::string dirBase =
            ManifiestoScriptsPrecompilados::directorioBaseRuntime();
        if (ManifiestoScriptsPrecompilados::buscarArtefacto(
                dirBase, fuente, nombreClase, "java",
                MotorScript::versionRuntimeScript, dirPrecomp, errManifiesto)) {
            const fs::path clasePath =
                fs::path(dirPrecomp) / (nombreClase + ".class");
            if (fs::is_regular_file(clasePath, ec) && !ec) {
                if (!cargarClaseJvmEnComportamiento(dirPrecomp, nombreClase,
                                                    fuente, "precompilado",
                                                    "java", false, salida,
                                                    error))
                    return false;
                salida.precompilado = true;
                return true;
            }
        } else if (!errManifiesto.empty()) {
            error = errManifiesto;
            return false;
        }
    }

    if (!fs::exists(fuente, ec)) {
        error = "El fuente Java no existe:\n" + fuente;
        return false;
    }

    std::string clasesDir;
    std::string sdkDir;
    if (!asegurarSdkJavaCompilado(clasesDir, sdkDir, error)) return false;
    static std::atomic<std::uint64_t> contadorLogJava{1};
    const std::string logPath =
        (fs::path(clasesDir).parent_path() /
         ("javac_" +
          std::to_string(contadorLogJava.fetch_add(1, std::memory_order_relaxed)) +
          ".log"))
            .string();

    auto mtime = [](const std::string& r) {
        std::error_code e;
        auto t = fs::last_write_time(r, e);
        if (e) return std::string();
        return std::to_string(static_cast<long long>(t.time_since_epoch().count()));
    };

    const std::string claseCompilada =
        (fs::path(clasesDir) / (nombreClase + ".class")).string();
    const std::string mtimeFuente = mtime(fuente);
    auto claseVigente = [&]() {
        std::error_code ecClase;
        const auto tClase = fs::last_write_time(claseCompilada, ecClase);
        if (ecClase) return false;
        std::error_code ecFuente;
        const auto tFuente = fs::last_write_time(fuente, ecFuente);
        if (ecFuente) return false;
        return tClase >= tFuente;
    };
    const bool recompilar = !claseVigente();
    if (recompilar) {
        const std::string javac = javacExe();
        if (!ResolucionJdk::compiladorEjecutable(javac)) {
            error = "No se encontro javac para compilar el script Java: " + javac +
                    "\n  hace falta un JDK (no un JRE) con bin/javac, o define "
                    "JAVAC con la ruta del compilador." +
                    contextoHerramientas(clasesDir);
            return false;
        }
        const std::string sdkComportamiento =
            (fs::path(sdkDir) / "Comportamiento.java").string();
        const std::string sdkNativo = (fs::path(sdkDir) / "Nativo.java").string();
        const std::string sdkCargador = (fs::path(sdkDir) / "Cargador.java").string();
        std::vector<std::string> argv = {
            javac,     "-encoding",       "UTF-8",   "-d",       clasesDir,
            "-cp",     clasesDir,         sdkComportamiento,     sdkNativo,
            sdkCargador};
        const std::vector<std::string> sdkRed = rutasSdkRed(sdkDir);
        argv.insert(argv.end(), sdkRed.begin(), sdkRed.end());
        argv.push_back(fuente);
        int rc = Proceso::ejecutar(argv, logPath);
        if (rc != 0) {
            error = "Error al compilar el script Java:\n" + leerArchivo(logPath);
            return false;
        }
    }

    return cargarClaseJvmEnComportamiento(clasesDir, nombreClase, fuente,
                                          mtimeFuente, "java", false, salida,
                                          error);
}

namespace {

struct CacheClaseJvm {
    jobject cargadorGlobal = nullptr;
    jclass claseGlobal = nullptr;
    jmethodID constructor = nullptr;
    jmethodID iniciar = nullptr;
    jmethodID activar = nullptr;
    jmethodID desactivar = nullptr;
    jmethodID actualizar = nullptr;
    jmethodID detener = nullptr;
    jmethodID colisionInicio = nullptr;
    jmethodID colisionPersistencia = nullptr;
    jmethodID colisionFin = nullptr;
};

std::unordered_map<std::string, CacheClaseJvm>& mapaCacheClasesJvm() {
    static std::unordered_map<std::string, CacheClaseJvm> mapa;
    return mapa;
}

}  // namespace

void limpiarCacheClasesJvm(JNIEnv* env) {
    auto& mapa = mapaCacheClasesJvm();
    if (env) {
        for (auto& [clave, entrada] : mapa) {
            if (entrada.claseGlobal) env->DeleteGlobalRef(entrada.claseGlobal);
            if (entrada.cargadorGlobal) env->DeleteGlobalRef(entrada.cargadorGlobal);
        }
    }
    mapa.clear();
}

bool cargarClaseJvmEnComportamiento(const std::string& clasesDir,
                                    const std::string& nombreClase,
                                    const std::string& fuente,
                                    const std::string& mtimeFuente,
                                    const char* lenguaje,
                                    bool incluirPrivadosKotlin,
                                    ComportamientoCargado& salida,
                                    std::string& error) {
    if (!arrancarJvm(clasesDir, error)) return false;
    JNIEnv* env = entorno();
    MarcoLocalJNI marcoLocal(env);
    if (!marcoLocal.abrir(64)) {
        error = "No se pudo reservar el marco local JNI." +
                contextoHerramientas(clasesDir) +
                "\n  motivo:  " + detalleExcepcion(env);
        return false;
    }
    if (!registrarNativos(clasesDir, error)) return false;

    // Clave de cache por directorio de clases, nombre de clase y mtime del
    // fuente: multiples instancias del mismo script comparten el ClassLoader y
    // la clase definida; si el fuente cambia (hot reload), el mtime cambia y
    // se crea un ClassLoader hijo fresco.
    const std::string claveCache =
        clasesDir + "\x1f" + nombreClase + "\x1f" + mtimeFuente;
    auto& cacheClases = mapaCacheClasesJvm();
    jclass clase = nullptr;
    jmethodID constructor = nullptr;
    auto itCache = cacheClases.find(claveCache);
    if (itCache != cacheClases.end() && itCache->second.claseGlobal &&
        itCache->second.constructor) {
        clase = itCache->second.claseGlobal;
        constructor = itCache->second.constructor;
    } else {
        jclass claseCargador = env->FindClass("Cargador");
        if (!claseCargador) {
            error = "No se encontro el SDK 'Cargador' (classloader de hot reload)." +
                    contextoHerramientas(clasesDir) +
                    "\n  motivo:  " + detalleExcepcion(env);
            return false;
        }
        jmethodID ctorCargador =
            env->GetMethodID(claseCargador, "<init>", "(Ljava/lang/String;)V");
        if (!ctorCargador) {
            env->ExceptionClear();
            error = "El SDK 'Cargador' no tiene constructor (String).";
            return false;
        }
        jmethodID cargarDeCargador =
            env->GetMethodID(claseCargador, "cargar",
                             "(Ljava/lang/String;)Ljava/lang/Class;");
        if (!cargarDeCargador) {
            env->ExceptionClear();
            error = "El SDK 'Cargador' no expone cargar(String).";
            return false;
        }

        jstring jBase = env->NewStringUTF(nuevoNombreUTF8(clasesDir).c_str());
        jobject cargadorObj = env->NewObject(claseCargador, ctorCargador, jBase);
        env->DeleteLocalRef(jBase);
        if (!cargadorObj) {
            error = "No se pudo crear el classloader hijo para '" + nombreClase +
                    "'." + contextoHerramientas(clasesDir) +
                    "\n  motivo:  " + detalleExcepcion(env);
            return false;
        }

        jstring jNombre = env->NewStringUTF(nombreClase.c_str());
        jclass claseLocal = static_cast<jclass>(
            env->CallObjectMethod(cargadorObj, cargarDeCargador, jNombre));
        env->DeleteLocalRef(jNombre);
        if (!claseLocal) {
            error = "No se encontro la clase Java '" + nombreClase +
                    "' (¿el nombre de la clase coincide con el archivo?)." +
                    contextoHerramientas(clasesDir) +
                    "\n  motivo:  " + detalleExcepcion(env);
            return false;
        }
        constructor = env->GetMethodID(claseLocal, "<init>", "()V");
        if (!constructor) {
            env->ExceptionClear();
            error = "La clase Java '" + nombreClase + "' no tiene constructor vacio.";
            return false;
        }
        CacheClaseJvm entrada;
        entrada.cargadorGlobal = env->NewGlobalRef(cargadorObj);
        entrada.claseGlobal = static_cast<jclass>(env->NewGlobalRef(claseLocal));
        entrada.constructor = constructor;
        entrada.iniciar = env->GetMethodID(claseLocal, "iniciar", "(J)V");
        entrada.actualizar = env->GetMethodID(claseLocal, "actualizar", "(JD)V");
        entrada.detener = env->GetMethodID(claseLocal, "detener", "(J)V");
        entrada.colisionInicio =
            env->GetMethodID(claseLocal, "colisionInicio", "(JJJ)V");
        entrada.colisionPersistencia =
            env->GetMethodID(claseLocal, "colisionPersistencia", "(JJJ)V");
        entrada.colisionFin = env->GetMethodID(claseLocal, "colisionFin", "(JJJ)V");
        if (!entrada.cargadorGlobal || !entrada.claseGlobal ||
            !entrada.iniciar || !entrada.actualizar || !entrada.detener ||
            !entrada.colisionInicio || !entrada.colisionPersistencia ||
            !entrada.colisionFin || env->ExceptionCheck()) {
            const std::string detalle = detalleExcepcion(env);
            if (entrada.claseGlobal) env->DeleteGlobalRef(entrada.claseGlobal);
            if (entrada.cargadorGlobal) env->DeleteGlobalRef(entrada.cargadorGlobal);
            error = "La clase Java '" + nombreClase +
                    "' debe exponer iniciar(long), actualizar(long,double) y "
                    "detener(long)." +
                    (detalle.empty() ? std::string() : "\n  motivo:  " + detalle);
            return false;
        }
        entrada.activar = env->GetMethodID(claseLocal, "alActivar", "(J)V");
        if (!entrada.activar && env->ExceptionCheck()) env->ExceptionClear();
        entrada.desactivar = env->GetMethodID(claseLocal, "alDesactivar", "(J)V");
        if (!entrada.desactivar && env->ExceptionCheck()) env->ExceptionClear();
        itCache = cacheClases.emplace(claveCache, entrada).first;
        clase = itCache->second.claseGlobal;
    }

    jobject objeto = env->NewObject(clase, constructor);
    if (!objeto) {
        env->ExceptionClear();
        error = "No se pudo instanciar la clase Java '" + nombreClase + "'.";
        return false;
    }

    auto* datos = new DatosJava();
    datos->iniciar = itCache->second.iniciar;
    datos->activar = itCache->second.activar;
    datos->desactivar = itCache->second.desactivar;
    datos->actualizar = itCache->second.actualizar;
    datos->detener = itCache->second.detener;
    datos->colisionInicio = itCache->second.colisionInicio;
    datos->colisionPersistencia = itCache->second.colisionPersistencia;
    datos->colisionFin = itCache->second.colisionFin;

    // Reflexion de campos -> SerializeField. En Java se leen los campos publicos
    // (getFields); en Kotlin las propiedades `var` compilan a backing fields
    // privados con getters/setters, asi que se usa getDeclaredFields saltando
    // estaticos y sinteticos ($).
    std::vector<ReflejoScripts::DefCampo> campos;
    jclass claseClass = env->FindClass("java/lang/Class");
    jmethodID obtenerCampos =
        claseClass
            ? env->GetMethodID(claseClass,
                               incluirPrivadosKotlin ? "getDeclaredFields"
                                                     : "getFields",
                               "()[Ljava/lang/reflect/Field;")
            : nullptr;
    jmethodID nombreClaseJava =
        claseClass
            ? env->GetMethodID(claseClass, "getName",
                               "()Ljava/lang/String;")
            : nullptr;
    if (claseClass) env->DeleteLocalRef(claseClass);
    jclass claseField = env->FindClass("java/lang/reflect/Field");
    jclass claseModifier = env->FindClass("java/lang/reflect/Modifier");
    jmethodID getName = claseField
                            ? env->GetMethodID(claseField, "getName",
                                               "()Ljava/lang/String;")
                            : nullptr;
    jmethodID getType = claseField
                            ? env->GetMethodID(claseField, "getType",
                                               "()Ljava/lang/Class;")
                            : nullptr;
    jmethodID getMods = claseField
                            ? env->GetMethodID(claseField, "getModifiers", "()I")
                            : nullptr;
    jmethodID esEstatico =
        claseModifier
            ? env->GetStaticMethodID(claseModifier, "isStatic", "(I)Z")
            : nullptr;
    if (!obtenerCampos || !nombreClaseJava || !claseField || !claseModifier ||
        !getName || !getType || !getMods || !esEstatico ||
        env->ExceptionCheck()) {
        const std::string detalle = detalleExcepcion(env);
        if (claseField) env->DeleteLocalRef(claseField);
        if (claseModifier) env->DeleteLocalRef(claseModifier);
        delete datos;
        error = "No se pudo inspeccionar la clase Java '" + nombreClase + "'." +
                (detalle.empty() ? std::string() : "\n  motivo:  " + detalle);
        return false;
    }
    jobjectArray arreglo = static_cast<jobjectArray>(
        env->CallObjectMethod(clase, obtenerCampos));
    if (env->ExceptionCheck()) {
        const std::string detalle = detalleExcepcion(env);
        env->DeleteLocalRef(claseField);
        env->DeleteLocalRef(claseModifier);
        delete datos;
        error = "No se pudieron enumerar los campos de '" + nombreClase + "'." +
                (detalle.empty() ? std::string() : "\n  motivo:  " + detalle);
        return false;
    }

    const jsize total = arreglo ? env->GetArrayLength(arreglo) : 0;
    for (jsize i = 0; i < total; ++i) {
        jobject campo =
            env->GetObjectArrayElement(static_cast<jobjectArray>(arreglo), i);
        if (!campo) continue;
        jint mods = env->CallIntMethod(campo, getMods);
        if (env->CallBooleanMethod(claseModifier, esEstatico, mods)) {
            env->DeleteLocalRef(campo);
            continue;
        }

        jstring jnombre =
            static_cast<jstring>(env->CallObjectMethod(campo, getName));
        jclass tipo = static_cast<jclass>(env->CallObjectMethod(campo, getType));
        jstring jtipo =
            static_cast<jstring>(env->CallObjectMethod(tipo, nombreClaseJava));
        const std::string nombre = leerCadena(env, jnombre);
        const std::string tipoNombre = leerCadena(env, jtipo);
        if (!nombre.empty() && nombre[0] == '$') {
            if (jnombre) env->DeleteLocalRef(jnombre);
            if (jtipo) env->DeleteLocalRef(jtipo);
            if (tipo) env->DeleteLocalRef(tipo);
            env->DeleteLocalRef(campo);
            continue;
        }

        const std::string firma = firmarCaracter(tipoNombre);
        if (!firma.empty()) {
            jfieldID id = env->GetFieldID(clase, nombre.c_str(), firma.c_str());
            if (!id) {
                env->ExceptionClear();
            } else {
                ReflejoScripts::DefCampo def;
                def.nombre = nombre;
                def.tag = etiquetaDeTipo(tipoNombre);
                campos.push_back(std::move(def));
                datos->campos[nombre] = id;
            }
        }
        if (jnombre) env->DeleteLocalRef(jnombre);
        if (jtipo) env->DeleteLocalRef(jtipo);
        if (tipo) env->DeleteLocalRef(tipo);
        env->DeleteLocalRef(campo);
    }
    if (arreglo) env->DeleteLocalRef(arreglo);
    env->DeleteLocalRef(claseField);
    env->DeleteLocalRef(claseModifier);

    datos->clase = static_cast<jclass>(env->NewGlobalRef(clase));
    datos->cargador = env->NewGlobalRef(itCache->second.cargadorGlobal);
    if (!datos->clase || !datos->cargador) {
        const std::string detalle = detalleExcepcion(env);
        if (datos->clase) env->DeleteGlobalRef(datos->clase);
        if (datos->cargador) env->DeleteGlobalRef(datos->cargador);
        delete datos;
        error = "No se pudieron conservar las referencias JNI de '" +
                nombreClase + "'." +
                (detalle.empty() ? std::string() : "\n  motivo:  " + detalle);
        return false;
    }

    salida.fuente = fuente;
    salida.lenguaje = lenguaje ? lenguaje : "java";
    salida.artefacto = clasesDir;
    salida.manejador = jvm().jvm;
    salida.instancia = env->NewGlobalRef(objeto);
    if (!salida.instancia) {
        const std::string detalle = detalleExcepcion(env);
        env->DeleteGlobalRef(datos->cargador);
        env->DeleteGlobalRef(datos->clase);
        delete datos;
        salida = ComportamientoCargado{};
        error = "No se pudo conservar la instancia Java '" + nombreClase +
                "'." +
                (detalle.empty() ? std::string() : "\n  motivo:  " + detalle);
        return false;
    }
    salida.datos = datos;
    salida.campos = std::move(campos);
    salida.mtimeFuente = mtimeFuente;
    salida.cargado = true;
    error.clear();
    return true;
}
