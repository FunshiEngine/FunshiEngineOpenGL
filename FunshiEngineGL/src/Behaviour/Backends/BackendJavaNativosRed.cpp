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
// Nativos de red para Java y Kotlin (clase Red). Pasan por la tabla de
// servicios v21, asi que fuera del hilo principal no hacen nada y avisan. Cada
// oyente se guarda como referencia global y se suelta cuando el motor lo
// quita (al detener o recargar el script, o con quitarOyente).

#include "BackendJavaDetalle.h"

#include <iostream>
#include <string>
#include <vector>

namespace {

const MotorScript::ScriptServices* srv() {
    const MotorScript::ScriptServices* s = MotorScript::tablaServicios();
    return (s && s->version >= 21) ? s : nullptr;
}

JNIEnv* envPrincipal() {
    JavaVM* vm = jvm().jvm;
    if (!vm) return nullptr;
    JNIEnv* env = nullptr;
    return vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) == JNI_OK ? env
                                                                                 : nullptr;
}

std::string cadena(JNIEnv* env, jstring s) { return s ? leerCadena(env, s) : std::string(); }

void llamarOyente(void* datos, MotorScript::AvisoRedScript* a) {
    jobject oyente = static_cast<jobject>(datos);
    JNIEnv* env = envPrincipal();
    if (!env || !oyente || !a) return;
    jclass clase = env->GetObjectClass(oyente);
    jmethodID metodo =
        clase ? env->GetMethodID(clase, "aviso", "(II[BLjava/lang/String;)Z") : nullptr;
    if (!metodo) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        if (clase) env->DeleteLocalRef(clase);
        return;
    }
    jbyteArray bytes = nullptr;
    if (a->aviso == 7) {
        bytes = env->NewByteArray(a->tam > 0 ? a->tam : 0);
        if (bytes && a->tam > 0 && a->datos)
            env->SetByteArrayRegion(bytes, 0, a->tam, static_cast<const jbyte*>(a->datos));
    }
    jstring texto = env->NewStringUTF(a->texto ? a->texto : "");
    const jboolean acepta =
        env->CallBooleanMethod(oyente, metodo, a->jugador, a->motivo, bytes, texto);
    if (env->ExceptionCheck()) {
        std::cerr << "[red] un oyente de red de Java lanzo una excepcion:\n";
        env->ExceptionDescribe();
        env->ExceptionClear();
    } else if (a->aviso == 6) {
        a->aceptar = acepta == JNI_TRUE;
    }
    if (texto) env->DeleteLocalRef(texto);
    if (bytes) env->DeleteLocalRef(bytes);
    env->DeleteLocalRef(clase);
}

void soltarOyente(void* datos) {
    JNIEnv* env = envPrincipal();
    if (env && datos) env->DeleteGlobalRef(static_cast<jobject>(datos));
}

}  // namespace

jboolean nativoRedIniciarServidor(JNIEnv* env, jclass, jint puerto, jint maxJugadores,
                                  jstring clave, jint idJuego, jstring ipEscucha,
                                  jboolean jugadorLocal) {
    const auto* s = srv();
    if (!s) return JNI_FALSE;
    const std::string c = cadena(env, clave);
    const std::string ip = cadena(env, ipEscucha);
    return s->redIniciarServidor(puerto, maxJugadores, c.c_str(),
                                 static_cast<unsigned>(idJuego), ip.c_str(),
                                 jugadorLocal == JNI_TRUE)
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoRedConectar(JNIEnv* env, jclass, jstring direccion, jint puerto, jstring clave,
                           jstring datosEntrada, jint idJuego) {
    const auto* s = srv();
    if (!s || !direccion) return JNI_FALSE;
    const std::string d = cadena(env, direccion);
    const std::string c = cadena(env, clave);
    const std::string e = cadena(env, datosEntrada);
    return s->redConectarA(d.c_str(), puerto, c.c_str(), e.c_str(),
                           static_cast<unsigned>(idJuego))
               ? JNI_TRUE
               : JNI_FALSE;
}

void nativoRedDesconectar(JNIEnv*, jclass) {
    if (const auto* s = srv()) s->redCerrar();
}

jboolean nativoRedExpulsar(JNIEnv*, jclass, jint jugador) {
    const auto* s = srv();
    return (s && s->redExpulsar(jugador)) ? JNI_TRUE : JNI_FALSE;
}

jint nativoRedEstado(JNIEnv*, jclass) {
    const auto* s = srv();
    return s ? s->redEstado() : 0;
}

jint nativoRedMiId(JNIEnv*, jclass) {
    const auto* s = srv();
    return s ? s->redMiPeerId() : -1;
}

jintArray nativoRedJugadores(JNIEnv* env, jclass) {
    const auto* s = srv();
    std::vector<int> ids;
    if (s) {
        const int n = s->redJugadores(nullptr, 0);
        if (n > 0) {
            ids.resize(static_cast<std::size_t>(n));
            const int m = s->redJugadores(ids.data(), n);
            ids.resize(static_cast<std::size_t>(m < n ? (m > 0 ? m : 0) : n));
        }
    }
    jintArray salida = env->NewIntArray(static_cast<jsize>(ids.size()));
    if (salida && !ids.empty())
        env->SetIntArrayRegion(salida, 0, static_cast<jsize>(ids.size()),
                               reinterpret_cast<const jint*>(ids.data()));
    return salida;
}

jfloat nativoRedPing(JNIEnv*, jclass, jint jugador) {
    const auto* s = srv();
    return s ? s->redPing(jugador) : -1.0f;
}

jfloat nativoRedPerdida(JNIEnv*, jclass, jint jugador) {
    const auto* s = srv();
    return s ? s->redPerdida(jugador) : 0.0f;
}

jint nativoRedUltimoMotivo(JNIEnv*, jclass) {
    const auto* s = srv();
    return s ? s->redUltimoMotivo() : 0;
}

jboolean nativoRedEnviar(JNIEnv* env, jclass, jint destino, jstring tipo, jbyteArray datos,
                         jint canal) {
    const auto* s = srv();
    if (!s || !tipo) return JNI_FALSE;
    const std::string t = cadena(env, tipo);
    std::vector<jbyte> bytes;
    if (datos) {
        bytes.resize(static_cast<std::size_t>(env->GetArrayLength(datos)));
        if (!bytes.empty())
            env->GetByteArrayRegion(datos, 0, static_cast<jsize>(bytes.size()), bytes.data());
    }
    return s->redEnviarMensaje(destino, t.c_str(), bytes.empty() ? nullptr : bytes.data(),
                               static_cast<int>(bytes.size()), canal)
               ? JNI_TRUE
               : JNI_FALSE;
}

jint nativoRedSuscribir(JNIEnv* env, jclass, jint aviso, jstring tipo, jobject oyente) {
    const auto* s = srv();
    if (!s || !oyente) return 0;
    const std::string t = cadena(env, tipo);
    jobject global = env->NewGlobalRef(oyente);
    return s->redSuscribir(aviso, t.c_str(), &llamarOyente, &soltarOyente, global);
}

jboolean nativoRedDesuscribir(JNIEnv*, jclass, jint id) {
    const auto* s = srv();
    return (s && s->redDesuscribir(id)) ? JNI_TRUE : JNI_FALSE;
}
