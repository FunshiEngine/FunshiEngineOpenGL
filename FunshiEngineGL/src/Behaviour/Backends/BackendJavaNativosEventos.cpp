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
// Nativos del sistema global de eventos para Java y Kotlin (clase Eventos).
// Pasan por la tabla de servicios v24 (solo hilo principal). Los oyentes se
// retienen como GlobalRef y se liberan cuando el motor quita la suscripcion
// (al desuscribir, detener/recargar el script o finalizar la simulacion).

#include "BackendJavaDetalle.h"

#include <iostream>
#include <string>

namespace {

const MotorScript::ScriptServices* srv() {
    const MotorScript::ScriptServices* s = MotorScript::tablaServicios();
    return (s && s->version >= 24) ? s : nullptr;
}

JNIEnv* envPrincipal() {
    JavaVM* vm = jvm().jvm;
    if (!vm) return nullptr;
    JNIEnv* env = nullptr;
    return vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) == JNI_OK
               ? env
               : nullptr;
}

std::u16string aUtf16(const char* s) {
    std::u16string salida;
    if (!s) return salida;
    const auto* p = reinterpret_cast<const unsigned char*>(s);
    while (*p) {
        unsigned cp = 0xFFFD;
        int largo = 1;
        if (*p < 0x80) {
            cp = *p;
        } else if ((*p >> 5) == 0x6 && (p[1] & 0xC0) == 0x80) {
            cp = ((p[0] & 0x1Fu) << 6) | (p[1] & 0x3Fu);
            largo = cp >= 0x80 ? 2 : 1;
            if (largo == 1) cp = 0xFFFD;
        } else if ((*p >> 4) == 0xE && (p[1] & 0xC0) == 0x80 &&
                   (p[2] & 0xC0) == 0x80) {
            cp = ((p[0] & 0x0Fu) << 12) | ((p[1] & 0x3Fu) << 6) |
                 (p[2] & 0x3Fu);
            largo = 3;
            if (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF)) cp = 0xFFFD;
        } else if ((*p >> 3) == 0x1E && (p[1] & 0xC0) == 0x80 &&
                   (p[2] & 0xC0) == 0x80 && (p[3] & 0xC0) == 0x80) {
            cp = ((p[0] & 0x07u) << 18) | ((p[1] & 0x3Fu) << 12) |
                 ((p[2] & 0x3Fu) << 6) | (p[3] & 0x3Fu);
            largo = 4;
            if (cp < 0x10000 || cp > 0x10FFFF) cp = 0xFFFD;
        }
        p += largo;
        if (cp >= 0x10000) {
            cp -= 0x10000;
            salida.push_back(static_cast<char16_t>(0xD800 + (cp >> 10)));
            salida.push_back(static_cast<char16_t>(0xDC00 + (cp & 0x3FF)));
        } else {
            salida.push_back(static_cast<char16_t>(cp));
        }
    }
    return salida;
}

jstring nuevaCadena(JNIEnv* env, const char* s) {
    const std::u16string u = aUtf16(s);
    return env->NewString(reinterpret_cast<const jchar*>(u.data()),
                          static_cast<jsize>(u.size()));
}

std::string leerTexto(JNIEnv* env, jstring s) {
    std::string salida;
    if (!env || !s) return salida;
    const jsize n = env->GetStringLength(s);
    const jchar* c = env->GetStringChars(s, nullptr);
    if (!c) return salida;
    for (jsize i = 0; i < n; ++i) {
        unsigned cp = c[i];
        if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < n && c[i + 1] >= 0xDC00 &&
            c[i + 1] <= 0xDFFF) {
            cp = 0x10000 + ((cp - 0xD800) << 10) + (c[i + 1] - 0xDC00u);
            ++i;
        } else if (cp >= 0xD800 && cp <= 0xDFFF) {
            cp = 0xFFFD;
        }
        if (cp < 0x80) {
            salida.push_back(static_cast<char>(cp));
        } else if (cp < 0x800) {
            salida.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            salida.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            salida.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            salida.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            salida.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            salida.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            salida.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            salida.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            salida.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    env->ReleaseStringChars(s, c);
    return salida;
}

jlong aHandle(const void* ptr) {
    return static_cast<jlong>(reinterpret_cast<std::intptr_t>(ptr));
}

void llamarOyenteEvento(void* datos, const MotorScript::EventoScriptC* ev) {
    jobject oyente = static_cast<jobject>(datos);
    JNIEnv* env = envPrincipal();
    if (!env || !oyente || !ev) return;

    MarcoLocalJNI marco(env);
    if (!marco.abrir(32)) return;

    jclass clase = env->GetObjectClass(oyente);
    static constexpr const char* kFirma =
        "(Ljava/lang/String;ILjava/lang/String;JZIJJJJII"
        "Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;"
        "FFFFFFFZ)V";
    jmethodID metodo =
        clase ? env->GetMethodID(clase, "aviso", kFirma) : nullptr;
    if (!metodo) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return;
    }

    jstring jNombre = nuevaCadena(env, ev->nombre ? ev->nombre : "");
    jstring jDatos = nuevaCadena(env, ev->datos ? ev->datos : "");
    jstring jNombreA = nuevaCadena(env, ev->nombreA ? ev->nombreA : "");
    jstring jNombreB = nuevaCadena(env, ev->nombreB ? ev->nombreB : "");
    jstring jEtiquetaA = nuevaCadena(env, ev->etiquetaA ? ev->etiquetaA : "");
    jstring jEtiquetaB = nuevaCadena(env, ev->etiquetaB ? ev->etiquetaB : "");

    env->CallVoidMethod(
        oyente, metodo, jNombre, static_cast<jint>(ev->origen), jDatos,
        aHandle(ev->emisor), ev->esColision ? JNI_TRUE : JNI_FALSE,
        static_cast<jint>(ev->tipoContacto), aHandle(ev->objetoA),
        aHandle(ev->objetoB), aHandle(ev->colliderA), aHandle(ev->colliderB),
        static_cast<jint>(ev->idObjetoA), static_cast<jint>(ev->idObjetoB),
        jNombreA, jNombreB, jEtiquetaA, jEtiquetaB,
        static_cast<jfloat>(ev->puntoX), static_cast<jfloat>(ev->puntoY),
        static_cast<jfloat>(ev->puntoZ), static_cast<jfloat>(ev->normalX),
        static_cast<jfloat>(ev->normalY), static_cast<jfloat>(ev->normalZ),
        static_cast<jfloat>(ev->impulso),
        ev->esSensor ? JNI_TRUE : JNI_FALSE);

    if (env->ExceptionCheck()) {
        std::cerr << "[eventos] un oyente de Java lanzo una excepcion:\n";
        env->ExceptionDescribe();
        env->ExceptionClear();
    }
}

void soltarOyenteEvento(void* datos) {
    JNIEnv* env = envPrincipal();
    if (env && datos) env->DeleteGlobalRef(static_cast<jobject>(datos));
}

jboolean jb(bool v) { return v ? JNI_TRUE : JNI_FALSE; }

}  // namespace

jlong nativoEventoSuscribir(JNIEnv* env, jclass, jstring nombreEvento,
                            jlong filtroObjeto, jstring etiquetaA,
                            jstring etiquetaB, jstring claveUnica,
                            jobject oyente) {
    const auto* s = srv();
    if (!s || !nombreEvento || !oyente) return 0;

    const std::string nombre = leerTexto(env, nombreEvento);
    if (nombre.empty()) return 0;
    const std::string etA = leerTexto(env, etiquetaA);
    const std::string etB = leerTexto(env, etiquetaB);
    const std::string clave = leerTexto(env, claveUnica);

    MotorScript::FiltroEventoScriptC filtro{};
    filtro.nombreEvento = nombre.c_str();
    filtro.objeto = reinterpret_cast<void*>(static_cast<std::intptr_t>(filtroObjeto));
    filtro.etiquetaA = etA.empty() ? nullptr : etA.c_str();
    filtro.etiquetaB = etB.empty() ? nullptr : etB.c_str();
    filtro.claveUnica = clave.empty() ? nullptr : clave.c_str();

    jobject global = env->NewGlobalRef(oyente);
    return static_cast<jlong>(s->eventoSuscribir(
        &filtro, &llamarOyenteEvento, &soltarOyenteEvento, global));
}

jboolean nativoEventoDesuscribir(JNIEnv*, jclass, jlong id) {
    const auto* s = srv();
    return jb(s && s->eventoDesuscribir(static_cast<std::int64_t>(id)));
}

jboolean nativoEventoPublicar(JNIEnv* env, jclass, jstring nombre,
                              jstring datos, jlong emisor) {
    const auto* s = srv();
    if (!s || !nombre) return JNI_FALSE;
    const std::string n = leerTexto(env, nombre);
    const std::string d = leerTexto(env, datos);
    return jb(s->eventoPublicar(
        n.c_str(), d.c_str(),
        reinterpret_cast<void*>(static_cast<std::intptr_t>(emisor))));
}

jboolean nativoEventoEsDelMotor(JNIEnv* env, jclass, jstring nombre) {
    const auto* s = srv();
    if (!s || !nombre) return JNI_FALSE;
    const std::string n = leerTexto(env, nombre);
    return jb(s->eventoEsDelMotor(n.c_str()));
}

jint nativoEventoCantidadSuscriptores(JNIEnv* env, jclass, jstring nombre) {
    const auto* s = srv();
    if (!s) return 0;
    const std::string n = leerTexto(env, nombre);
    return static_cast<jint>(s->eventoCantidadSuscriptores(n.c_str()));
}

jboolean nativoObjetoValido(JNIEnv*, jclass, jlong objeto) {
    const auto* s = srv();
    if (!s || objeto == 0) return JNI_FALSE;
    return jb(s->objetoValido(
        reinterpret_cast<const void*>(static_cast<std::intptr_t>(objeto))));
}
