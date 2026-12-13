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
// Nativos de tareas para Java y Kotlin (Nativo.tareaEnSegundoPlano, ...).
// Cada Runnable se guarda como referencia global y se suelta al liberar la
// tarea. Los hilos del pool se adjuntan al JVM como daemon, asi el JVM no los
// espera al apagarse.

#include "BackendJavaDetalle.h"
#include "../ScriptRuntime.h"
#include "../../Hilos/HiloActual.h"
#include "../../Hilos/TareasScript.h"

#include <iostream>
#include <memory>

namespace {

JNIEnv* envDeEsteHilo() {
    JavaVM* vm = jvm().jvm;
    if (!vm) return nullptr;
    JNIEnv* env = nullptr;
    jint rc = vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6);
    if (rc == JNI_EDETACHED) {
#if defined(__ANDROID__)
        rc = vm->AttachCurrentThreadAsDaemon(&env, nullptr);
#else
        rc = vm->AttachCurrentThreadAsDaemon(reinterpret_cast<void**>(&env), nullptr);
#endif
    }
    return rc == JNI_OK ? env : nullptr;
}

void correr(jobject runnable) {
    if (!runnable) return;
    JNIEnv* env = envDeEsteHilo();
    if (!env) return;
    jclass clase = env->GetObjectClass(runnable);
    jmethodID run = clase ? env->GetMethodID(clase, "run", "()V") : nullptr;
    if (run) env->CallVoidMethod(runnable, run);
    if (env->ExceptionCheck()) {
        std::cerr << "[tareas] una tarea de Java lanzo una excepcion:\n";
        env->ExceptionDescribe();
        env->ExceptionClear();
    }
    if (clase) env->DeleteLocalRef(clase);
}

// Referencias globales de los Runnable de una tarea.
struct RunnablesTarea {
    jobject primero = nullptr;
    jobject segundo = nullptr;
};

std::shared_ptr<RunnablesTarea> guardar(JNIEnv* env, jobject a, jobject b) {
    auto r = std::make_shared<RunnablesTarea>();
    if (a) r->primero = env->NewGlobalRef(a);
    if (b) r->segundo = env->NewGlobalRef(b);
    return r;
}

TareasScript::Funcion liberador(std::shared_ptr<RunnablesTarea> r) {
    return [r] {
        JNIEnv* env = envDeEsteHilo();
        if (!env) return;
        if (r->primero) env->DeleteGlobalRef(r->primero);
        if (r->segundo) env->DeleteGlobalRef(r->segundo);
        r->primero = r->segundo = nullptr;
    };
}

}  // namespace

jint nativoTareaEnSegundoPlano(JNIEnv* env, jclass, jobject trabajo,
                               jobject alTerminar) {
    if (!trabajo) return 0;
    auto r = guardar(env, trabajo, alTerminar);
    TareasScript::Funcion fin;
    if (alTerminar) fin = [r] { correr(r->segundo); };
    return ScriptRuntime::tareas().enSegundoPlano(
        TareasScript::duenoActual(), [r] { correr(r->primero); }, std::move(fin),
        liberador(r));
}

jint nativoTareaEnHiloPrincipal(JNIEnv* env, jclass, jobject funcion) {
    if (!funcion) return 0;
    auto r = guardar(env, funcion, nullptr);
    return ScriptRuntime::tareas().enHiloPrincipal(
        TareasScript::duenoActual(), [r] { correr(r->primero); }, liberador(r));
}

jint nativoTareaDespues(JNIEnv* env, jclass, jfloat segundos, jobject funcion) {
    if (!funcion) return 0;
    auto r = guardar(env, funcion, nullptr);
    return ScriptRuntime::tareas().despues(TareasScript::duenoActual(), segundos,
                                           [r] { correr(r->primero); },
                                           liberador(r));
}

jboolean nativoTareaCancelar(JNIEnv*, jclass, jint id) {
    return ScriptRuntime::tareas().cancelar(static_cast<int>(id)) ? JNI_TRUE : JNI_FALSE;
}

jboolean nativoTareaCancelada(JNIEnv*, jclass) {
    return TareasScript::canceladaActual() ? JNI_TRUE : JNI_FALSE;
}

jboolean nativoEsHiloPrincipal(JNIEnv*, jclass) {
    const bool principal = !Hilos::hiloPrincipalFijado() || Hilos::esHiloPrincipal();
    return principal ? JNI_TRUE : JNI_FALSE;
}
