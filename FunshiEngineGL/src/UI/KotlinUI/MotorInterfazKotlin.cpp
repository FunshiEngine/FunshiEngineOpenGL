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
#if defined(FUNSHI_JAVA)
#include "../../Behaviour/Backends/BackendJavaDetalle.h"
#include "../../Behaviour/Backends/BackendKotlin.h"
#include "../../Behaviour/Backends/ResolucionKotlin.h"
#include "../../FileManager/Procesos/Proceso.h"
#endif

#include "MotorInterfazKotlin.h"

#include <atomic>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <unordered_map>

#include "../../Configuracion/EditorConfig.h"
#include "../../Objetos/Componentes/Interfaz/InterfazGrafica.h"

namespace fs = std::filesystem;

namespace MotorInterfazKotlin {

namespace {

bool aplicarJsonWidgetsALienzo(const std::string& jsonWidgets,
                               LienzoUI& lienzo) {
    try {
        const nlohmann::json arr = nlohmann::json::parse(jsonWidgets);
        if (!arr.is_array()) return false;
        LienzoUI nuevo;
        for (const auto& jw : arr) {
            if (!jw.is_object()) continue;
            WidgetUI w;
            w.id = jw.value("id", std::string());
            const int tipo = jw.value("tipo", 0);
            w.tipo = (tipo >= 0 && tipo <= 3) ? static_cast<TipoWidgetUI>(tipo)
                                              : TipoWidgetUI::Etiqueta;
            const int anc = jw.value("ancla", 0);
            w.ancla = (anc >= 0 && anc < static_cast<int>(kTotalAnclasUI))
                          ? static_cast<AnclaUI>(anc)
                          : AnclaUI::ArribaIzquierda;
            w.desplazamiento.x = jw.value("x", 0.0f);
            w.desplazamiento.y = jw.value("y", 0.0f);
            w.tamano.x = jw.value("w", 100.0f);
            w.tamano.y = jw.value("h", 30.0f);
            if (jw.contains("color") && jw["color"].is_array() &&
                jw["color"].size() >= 4) {
                w.color.r = jw["color"][0].get<float>();
                w.color.g = jw["color"][1].get<float>();
                w.color.b = jw["color"][2].get<float>();
                w.color.a = jw["color"][3].get<float>();
            }
            if (jw.contains("colorTexto") && jw["colorTexto"].is_array() &&
                jw["colorTexto"].size() >= 4) {
                w.colorTexto.r = jw["colorTexto"][0].get<float>();
                w.colorTexto.g = jw["colorTexto"][1].get<float>();
                w.colorTexto.b = jw["colorTexto"][2].get<float>();
                w.colorTexto.a = jw["colorTexto"][3].get<float>();
            }
            w.texto = jw.value("texto", std::string());
            const std::string rutaTex = jw.value("rutaTextura", std::string());
            if (!rutaTex.empty()) {
                w.rutaTextura = EditorConfig::absolutizarRuta(rutaTex);
            }
            w.tamanoTexto = jw.value("tamanoTexto", 18.0f);
            w.visible = jw.value("visible", true);
            const int al = jw.value("alineacion", 0);
            w.alineacionTexto =
                (al >= 0 && al < static_cast<int>(kTotalAlineacionesTextoUI))
                    ? static_cast<AlineacionTextoUI>(al)
                    : AlineacionTextoUI::Izquierda;
            w.ajustarLinea = jw.value("ajustarLinea", false);
            nuevo.agregar(std::move(w));
        }
        lienzo = std::move(nuevo);
        return true;
    } catch (...) {
        return false;
    }
}

#if defined(FUNSHI_JAVA)

struct InstanciaKotlinUI {
    jobject objeto = nullptr;
    jobject cargador = nullptr;
    jclass clase = nullptr;
    jmethodID mSincronizar = nullptr;
    jmethodID mEvento = nullptr;
    jmethodID mExtraerCambios = nullptr;
    std::string rutaFuente;
    std::string mtimeFuente;
    std::string nombreClase;
};

std::unordered_map<std::uint64_t, InstanciaKotlinUI>& instancias() {
    static std::unordered_map<std::uint64_t, InstanciaKotlinUI> mapa;
    return mapa;
}

std::atomic<std::uint64_t>& siguienteHandle() {
    static std::atomic<std::uint64_t> contador{1};
    return contador;
}

std::string mtimeDe(const std::string& ruta) {
    std::error_code ec;
    const auto t = fs::last_write_time(ruta, ec);
    if (ec) return {};
    return std::to_string(t.time_since_epoch().count());
}

std::string leerLog(const std::string& ruta) {
    std::ifstream f(ruta);
    return std::string((std::istreambuf_iterator<char>(f)),
                       std::istreambuf_iterator<char>());
}

void liberarInstanciaInterna(InstanciaKotlinUI& inst) {
    JNIEnv* env = entorno();
    if (env) {
        if (inst.objeto) env->DeleteGlobalRef(inst.objeto);
        if (inst.cargador) env->DeleteGlobalRef(inst.cargador);
        if (inst.clase) env->DeleteGlobalRef(inst.clase);
    }
    inst = InstanciaKotlinUI{};
}

bool compilarYCargarInterfaz(CapaInterfaz& capa) {
    std::error_code ec;
    const std::string fuente =
        EditorConfig::absolutizarRuta(capa.kotlin.rutaScriptKt);
    if (fuente.empty() || !fs::exists(fuente, ec)) {
        capa.errorKotlinRuntime =
            "El archivo Kotlin UI no existe: " + capa.kotlin.rutaScriptKt;
        return false;
    }

    std::string nombreClase = capa.kotlin.nombreClase;
    if (nombreClase.empty()) {
        nombreClase = fs::path(fuente).stem().string();
    }

    std::string clasesDir;
    std::string err;
    if (!BackendKotlin::asegurarSdkKotlinCompilado(clasesDir, err)) {
        capa.errorKotlinRuntime = err;
        return false;
    }

    const fs::path classPath = fs::path(clasesDir) / (nombreClase + ".class");
    bool recompilar = !fs::exists(classPath, ec);
    if (!recompilar) {
        const auto tClass = fs::last_write_time(classPath, ec);
        std::error_code ecSrc;
        const auto tSrc = fs::last_write_time(fuente, ecSrc);
        if (ec || ecSrc || tClass < tSrc) recompilar = true;
    }

    if (recompilar) {
        const std::string kotlinc = BackendKotlin::kotlincRuta();
        if (!ResolucionKotlin::compiladorEjecutable(kotlinc)) {
            capa.errorKotlinRuntime =
                "No se encontro kotlinc para compilar Kotlin UI.";
            return false;
        }
        const std::string logPath =
            (fs::path(clasesDir).parent_path() / "kotlinc_ui.log").string();
        const std::vector<std::string> argv = {
            kotlinc, "-cp", clasesDir, "-d", clasesDir, fuente};
        if (Proceso::ejecutar(argv, logPath) != 0) {
            capa.errorKotlinRuntime =
                "Error compilando Kotlin UI:\n" + leerLog(logPath);
            return false;
        }
    }

    if (!arrancarJvm(clasesDir, err)) {
        capa.errorKotlinRuntime = err;
        return false;
    }
    JNIEnv* env = entorno();
    if (!env) {
        capa.errorKotlinRuntime = "JNIEnv nulo al cargar Kotlin UI.";
        return false;
    }
    if (!registrarNativos(clasesDir, err)) {
        capa.errorKotlinRuntime = err;
        return false;
    }

    jclass claseCargador = env->FindClass("Cargador");
    if (!claseCargador) {
        capa.errorKotlinRuntime =
            "No se encontro Cargador JVM: " + detalleExcepcion(env);
        return false;
    }
    jmethodID ctorCargador =
        env->GetMethodID(claseCargador, "<init>", "(Ljava/lang/String;)V");
    jmethodID mCargar =
        env->GetMethodID(claseCargador, "cargar",
                         "(Ljava/lang/String;)Ljava/lang/Class;");
    if (!ctorCargador || !mCargar) {
        env->DeleteLocalRef(claseCargador);
        capa.errorKotlinRuntime = "Cargador JVM incompleto.";
        return false;
    }

    jstring jDir = env->NewStringUTF(nuevoNombreUTF8(clasesDir).c_str());
    jobject cargadorObj = env->NewObject(claseCargador, ctorCargador, jDir);
    env->DeleteLocalRef(jDir);
    env->DeleteLocalRef(claseCargador);
    if (!cargadorObj) {
        capa.errorKotlinRuntime =
            "Fallo creando Cargador: " + detalleExcepcion(env);
        return false;
    }

    jstring jNombre = env->NewStringUTF(nombreClase.c_str());
    jclass cls = static_cast<jclass>(
        env->CallObjectMethod(cargadorObj, mCargar, jNombre));
    env->DeleteLocalRef(jNombre);
    if (!cls || env->ExceptionCheck()) {
        capa.errorKotlinRuntime = "No se pudo cargar la clase Kotlin UI '" +
                                  nombreClase + "': " + detalleExcepcion(env);
        env->DeleteLocalRef(cargadorObj);
        return false;
    }

    jmethodID ctor = env->GetMethodID(cls, "<init>", "()V");
    jmethodID mSinc = env->GetMethodID(
        cls, "sincronizarSiSucio", "(FFLjava/lang/String;)Ljava/lang/String;");
    jmethodID mEv = env->GetMethodID(
        cls, "despacharEvento", "(Ljava/lang/String;Ljava/lang/String;)Z");
    jmethodID mExt = env->GetMethodID(cls, "extraerCambiosEstadoJson",
                                      "()Ljava/lang/String;");
    if (!ctor || !mSinc || !mEv || !mExt || env->ExceptionCheck()) {
        capa.errorKotlinRuntime =
            "La clase '" + nombreClase +
            "' debe heredar de InterfazKotlin: " + detalleExcepcion(env);
        env->DeleteLocalRef(cls);
        env->DeleteLocalRef(cargadorObj);
        return false;
    }

    jobject obj = env->NewObject(cls, ctor);
    if (!obj || env->ExceptionCheck()) {
        capa.errorKotlinRuntime = "No se pudo instanciar '" + nombreClase +
                                  "': " + detalleExcepcion(env);
        env->DeleteLocalRef(cls);
        env->DeleteLocalRef(cargadorObj);
        return false;
    }

    InstanciaKotlinUI inst;
    inst.objeto = env->NewGlobalRef(obj);
    inst.cargador = env->NewGlobalRef(cargadorObj);
    inst.clase = static_cast<jclass>(env->NewGlobalRef(cls));
    inst.mSincronizar = mSinc;
    inst.mEvento = mEv;
    inst.mExtraerCambios = mExt;
    inst.rutaFuente = fuente;
    inst.mtimeFuente = mtimeDe(fuente);
    inst.nombreClase = nombreClase;

    env->DeleteLocalRef(obj);
    env->DeleteLocalRef(cls);
    env->DeleteLocalRef(cargadorObj);

    if (capa.handleKotlinRuntime != 0) {
        destruirInstancia(capa.handleKotlinRuntime);
    }
    const std::uint64_t handle = siguienteHandle().fetch_add(1);
    instancias()[handle] = inst;
    capa.handleKotlinRuntime = handle;
    capa.errorKotlinRuntime.clear();
    return true;
}

void drenarCambiosEstado(JNIEnv* env, const InstanciaKotlinUI& inst,
                         EstadoInterfazCompartido& estado) {
    if (!env || !inst.objeto || !inst.mExtraerCambios) return;
    jstring jCambios = static_cast<jstring>(
        env->CallObjectMethod(inst.objeto, inst.mExtraerCambios));
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return;
    }
    if (jCambios) {
        const std::string texto = leerCadena(env, jCambios);
        env->DeleteLocalRef(jCambios);
        if (!texto.empty()) {
            estado.deserializarJson(texto);
        }
    }
}

#endif  // FUNSHI_JAVA

}  // namespace

bool sincronizarCapa(CapaInterfaz& capa,
                     EstadoInterfazCompartido& estadoCompartido,
                     float anchoPantalla, float altoPantalla) {
#if !defined(FUNSHI_JAVA)
    (void)estadoCompartido;
    (void)anchoPantalla;
    (void)altoPantalla;
    capa.errorKotlinRuntime = "El motor fue compilado sin soporte JVM/Kotlin.";
    return false;
#else
    if (capa.tipo != TipoCapaInterfaz::Kotlin ||
        capa.kotlin.rutaScriptKt.empty()) {
        return false;
    }

    const std::string fuenteAbs =
        EditorConfig::absolutizarRuta(capa.kotlin.rutaScriptKt);
    bool necesitaCarga = (capa.handleKotlinRuntime == 0);
    if (!necesitaCarga) {
        const auto it = instancias().find(capa.handleKotlinRuntime);
        if (it == instancias().end()) {
            necesitaCarga = true;
        } else {
            const std::string mtimeActual = mtimeDe(fuenteAbs);
            if (it->second.rutaFuente != fuenteAbs ||
                (!mtimeActual.empty() && it->second.mtimeFuente != mtimeActual)) {
                necesitaCarga = true;
            }
        }
    }

    if (necesitaCarga) {
        if (!compilarYCargarInterfaz(capa)) return false;
    }

    const auto it = instancias().find(capa.handleKotlinRuntime);
    if (it == instancias().end()) return false;
    const InstanciaKotlinUI& inst = it->second;
    JNIEnv* env = entorno();
    if (!env || !inst.objeto) return false;

    const std::string estadoJson = estadoCompartido.serializarJson();
    jstring jEstado = env->NewStringUTF(nuevoNombreUTF8(estadoJson).c_str());
    jstring jWidgets = static_cast<jstring>(env->CallObjectMethod(
        inst.objeto, inst.mSincronizar, anchoPantalla, altoPantalla, jEstado));
    env->DeleteLocalRef(jEstado);
    if (env->ExceptionCheck()) {
        capa.errorKotlinRuntime =
            "Excepcion en InterfazKotlin.construir: " + detalleExcepcion(env);
        return false;
    }

    if (jWidgets) {
        const std::string jsonWidgets = leerCadena(env, jWidgets);
        env->DeleteLocalRef(jWidgets);
        aplicarJsonWidgetsALienzo(jsonWidgets, capa.lienzoNativo);
    }

    drenarCambiosEstado(env, inst, estadoCompartido);
    return true;
#endif
}

bool despacharEvento(CapaInterfaz& capa,
                     EstadoInterfazCompartido& estadoCompartido,
                     const std::string& idWidget,
                     const std::string& tipoEvento) {
#if !defined(FUNSHI_JAVA)
    (void)capa;
    (void)estadoCompartido;
    (void)idWidget;
    (void)tipoEvento;
    return false;
#else
    if (capa.handleKotlinRuntime == 0 || idWidget.empty()) return false;
    const auto it = instancias().find(capa.handleKotlinRuntime);
    if (it == instancias().end()) return false;
    const InstanciaKotlinUI& inst = it->second;
    JNIEnv* env = entorno();
    if (!env || !inst.objeto || !inst.mEvento) return false;

    jstring jId = env->NewStringUTF(nuevoNombreUTF8(idWidget).c_str());
    jstring jTipo = env->NewStringUTF(nuevoNombreUTF8(tipoEvento).c_str());
    const jboolean manejado =
        env->CallBooleanMethod(inst.objeto, inst.mEvento, jId, jTipo);
    env->DeleteLocalRef(jId);
    env->DeleteLocalRef(jTipo);
    if (env->ExceptionCheck()) {
        capa.errorKotlinRuntime = "Excepcion en evento Kotlin UI '" + idWidget +
                                  "': " + detalleExcepcion(env);
        return false;
    }

    drenarCambiosEstado(env, inst, estadoCompartido);
    return manejado == JNI_TRUE;
#endif
}

void destruirInstancia(std::uint64_t handle) {
#if !defined(FUNSHI_JAVA)
    (void)handle;
#else
    if (handle == 0) return;
    auto& mapa = instancias();
    const auto it = mapa.find(handle);
    if (it == mapa.end()) return;
    liberarInstanciaInterna(it->second);
    mapa.erase(it);
#endif
}

void limpiarTodas() {
#if defined(FUNSHI_JAVA)
    auto& mapa = instancias();
    for (auto& par : mapa) {
        liberarInstanciaInterna(par.second);
    }
    mapa.clear();
#endif
}

}  // namespace MotorInterfazKotlin
