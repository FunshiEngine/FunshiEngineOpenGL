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
// Nativos de escenas y de datos de la partida para Java y Kotlin (clases
// Escena y Partida). Pasan por la tabla de servicios v22, asi que fuera del
// hilo principal no hacen nada y avisan. Cada oyente de escena se guarda como
// referencia global y se suelta cuando el motor lo quita (al detener o
// recargar el script, o con quitarOyente).
//
// Los textos de la partida pueden traer cualquier caracter, asi que cruzan la
// frontera en UTF-16 (NewString y GetStringChars) y no en el UTF-8 modificado
// de JNI, que cambia los emojis y el caracter nulo.

#include "BackendJavaDetalle.h"

#include <iostream>
#include <string>

namespace {

const MotorScript::ScriptServices* srv() {
    const MotorScript::ScriptServices* s = MotorScript::tablaServicios();
    return (s && s->version >= 22) ? s : nullptr;
}

JNIEnv* envPrincipal() {
    JavaVM* vm = jvm().jvm;
    if (!vm) return nullptr;
    JNIEnv* env = nullptr;
    return vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) == JNI_OK ? env
                                                                                 : nullptr;
}

// UTF-8 a UTF-16. Las secuencias rotas pasan como U+FFFD.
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
        } else if ((*p >> 4) == 0xE && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
            cp = ((p[0] & 0x0Fu) << 12) | ((p[1] & 0x3Fu) << 6) | (p[2] & 0x3Fu);
            largo = 3;
            if (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF)) cp = 0xFFFD;
        } else if ((*p >> 3) == 0x1E && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 &&
                   (p[3] & 0xC0) == 0x80) {
            cp = ((p[0] & 0x07u) << 18) | ((p[1] & 0x3Fu) << 12) | ((p[2] & 0x3Fu) << 6) |
                 (p[3] & 0x3Fu);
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

// UTF-16 de Java a UTF-8. Un sustituto suelto pasa como U+FFFD.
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

jstring textoONulo(JNIEnv* env, const char* s) { return s ? nuevaCadena(env, s) : nullptr; }

void llamarOyenteEscena(void* datos, const MotorScript::AvisoEscenaScript* a) {
    jobject oyente = static_cast<jobject>(datos);
    JNIEnv* env = envPrincipal();
    if (!env || !oyente || !a) return;
    jclass clase = env->GetObjectClass(oyente);
    jmethodID metodo = clase ? env->GetMethodID(clase, "aviso",
                                                "(Ljava/lang/String;Ljava/lang/String;)V")
                             : nullptr;
    if (!metodo) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        if (clase) env->DeleteLocalRef(clase);
        return;
    }
    jstring escena = nuevaCadena(env, a->escena ? a->escena : "");
    jstring otra = nuevaCadena(env, a->otra ? a->otra : "");
    env->CallVoidMethod(oyente, metodo, escena, otra);
    if (env->ExceptionCheck()) {
        std::cerr << "[escenas] un oyente de escena de Java lanzo una excepcion:\n";
        env->ExceptionDescribe();
        env->ExceptionClear();
    }
    if (otra) env->DeleteLocalRef(otra);
    if (escena) env->DeleteLocalRef(escena);
    env->DeleteLocalRef(clase);
}

void soltarOyenteEscena(void* datos) {
    JNIEnv* env = envPrincipal();
    if (env && datos) env->DeleteGlobalRef(static_cast<jobject>(datos));
}

jboolean jb(bool v) { return v ? JNI_TRUE : JNI_FALSE; }

}  // namespace

jboolean nativoCargarEscenaIndice(JNIEnv*, jclass, jint indice) {
    const auto* s = srv();
    return jb(s && s->cargarEscenaIndice(indice));
}

jboolean nativoRecargarEscena(JNIEnv*, jclass) {
    const auto* s = srv();
    return jb(s && s->recargarEscena());
}

jstring nativoEscenaActualId(JNIEnv* env, jclass) {
    const auto* s = srv();
    const char* id = s ? s->escenaActualId() : nullptr;
    return nuevaCadena(env, id ? id : "");
}

jint nativoEscenaActualIndice(JNIEnv*, jclass) {
    const auto* s = srv();
    return s ? s->escenaActualIndice() : -1;
}

jboolean nativoExisteEscena(JNIEnv* env, jclass, jstring nombreOId) {
    const auto* s = srv();
    if (!s || !nombreOId) return JNI_FALSE;
    const std::string n = leerTexto(env, nombreOId);
    return jb(s->existeEscena(n.c_str()));
}

jint nativoEscenaSuscribir(JNIEnv* env, jclass, jint aviso, jobject oyente) {
    const auto* s = srv();
    if (!s || !oyente) return 0;
    jobject global = env->NewGlobalRef(oyente);
    return s->escenaSuscribir(aviso, &llamarOyenteEscena, &soltarOyenteEscena, global);
}

jboolean nativoEscenaDesuscribir(JNIEnv*, jclass, jint id) {
    const auto* s = srv();
    return jb(s && s->escenaDesuscribir(id));
}

jboolean nativoRedCambiarEscenaParaTodos(JNIEnv* env, jclass, jstring nombre) {
    const auto* s = srv();
    if (!s || !nombre) return JNI_FALSE;
    const std::string n = leerTexto(env, nombre);
    return jb(s->redCambiarEscenaParaTodos(n.c_str()));
}

jboolean nativoPartidaFijarNumero(JNIEnv* env, jclass, jstring clave, jdouble valor) {
    const auto* s = srv();
    if (!s || !clave) return JNI_FALSE;
    const std::string c = leerTexto(env, clave);
    return jb(s->partidaFijarNumero(c.c_str(), valor));
}

jboolean nativoPartidaFijarTexto(JNIEnv* env, jclass, jstring clave, jstring valor) {
    const auto* s = srv();
    if (!s || !clave || !valor) return JNI_FALSE;
    const std::string c = leerTexto(env, clave);
    const std::string v = leerTexto(env, valor);
    return jb(s->partidaFijarTexto(c.c_str(), v.c_str()));
}

jboolean nativoPartidaFijarLogico(JNIEnv* env, jclass, jstring clave, jboolean valor) {
    const auto* s = srv();
    if (!s || !clave) return JNI_FALSE;
    const std::string c = leerTexto(env, clave);
    return jb(s->partidaFijarLogico(c.c_str(), valor == JNI_TRUE));
}

jboolean nativoPartidaFijarJson(JNIEnv* env, jclass, jstring clave, jstring json) {
    const auto* s = srv();
    if (!s || !clave || !json) return JNI_FALSE;
    const std::string c = leerTexto(env, clave);
    const std::string j = leerTexto(env, json);
    return jb(s->partidaFijarJson(c.c_str(), j.c_str()));
}

jint nativoPartidaTipo(JNIEnv* env, jclass, jstring clave) {
    const auto* s = srv();
    if (!s || !clave) return 0;
    const std::string c = leerTexto(env, clave);
    return s->partidaTipo(c.c_str());
}

jdouble nativoPartidaNumero(JNIEnv* env, jclass, jstring clave, jdouble porDefecto) {
    const auto* s = srv();
    if (!s || !clave) return porDefecto;
    const std::string c = leerTexto(env, clave);
    return s->partidaNumero(c.c_str(), porDefecto);
}

jstring nativoPartidaTexto(JNIEnv* env, jclass, jstring clave) {
    const auto* s = srv();
    if (!s || !clave) return nullptr;
    const std::string c = leerTexto(env, clave);
    return textoONulo(env, s->partidaTexto(c.c_str()));
}

jboolean nativoPartidaLogico(JNIEnv* env, jclass, jstring clave, jboolean porDefecto) {
    const auto* s = srv();
    if (!s || !clave) return porDefecto;
    const std::string c = leerTexto(env, clave);
    return jb(s->partidaLogico(c.c_str(), porDefecto == JNI_TRUE));
}

jstring nativoPartidaJson(JNIEnv* env, jclass, jstring clave) {
    const auto* s = srv();
    if (!s || !clave) return nullptr;
    const std::string c = leerTexto(env, clave);
    return textoONulo(env, s->partidaJson(c.c_str()));
}

jboolean nativoPartidaBorrar(JNIEnv* env, jclass, jstring clave) {
    const auto* s = srv();
    if (!s || !clave) return JNI_FALSE;
    const std::string c = leerTexto(env, clave);
    return jb(s->partidaBorrar(c.c_str()));
}

void nativoPartidaLimpiar(JNIEnv*, jclass) {
    if (const auto* s = srv()) s->partidaLimpiar();
}

jint nativoPartidaCantidad(JNIEnv*, jclass) {
    const auto* s = srv();
    return s ? s->partidaCantidad() : 0;
}

jstring nativoPartidaClave(JNIEnv* env, jclass, jint indice) {
    const auto* s = srv();
    return s ? textoONulo(env, s->partidaClave(indice)) : nullptr;
}

jboolean nativoPartidaGuardar(JNIEnv* env, jclass, jstring ruta) {
    const auto* s = srv();
    if (!s || !ruta) return JNI_FALSE;
    const std::string r = leerTexto(env, ruta);
    return jb(s->partidaGuardar(r.c_str()));
}

jboolean nativoPartidaCargar(JNIEnv* env, jclass, jstring ruta) {
    const auto* s = srv();
    if (!s || !ruta) return JNI_FALSE;
    const std::string r = leerTexto(env, ruta);
    return jb(s->partidaCargar(r.c_str()));
}

jboolean nativoLlevarObjetoAEscena(JNIEnv*, jclass, jlong objeto) {
    const auto* s = srv();
    if (!s || s->version < 23 || objeto == 0) return JNI_FALSE;
    return jb(s->llevarObjetoAEscena(reinterpret_cast<void*>(static_cast<std::intptr_t>(objeto))));
}

jboolean nativoMantenerObjetoEntreEscenas(JNIEnv*, jclass, jlong objeto, jboolean mantener) {
    const auto* s = srv();
    if (!s || s->version < 23 || objeto == 0) return JNI_FALSE;
    return jb(s->mantenerObjetoEntreEscenas(
        reinterpret_cast<void*>(static_cast<std::intptr_t>(objeto)), mantener == JNI_TRUE));
}

jboolean nativoEsObjetoPersistente(JNIEnv*, jclass, jlong objeto) {
    const auto* s = srv();
    if (!s || s->version < 23 || objeto == 0) return JNI_FALSE;
    return jb(s->esObjetoPersistente(
        reinterpret_cast<const void*>(static_cast<std::intptr_t>(objeto))));
}

jboolean nativoMantenerObjetoUnicoEntreEscenas(JNIEnv* env, jclass, jlong objeto,
                                               jstring clave) {
    const auto* s = srv();
    if (!s || s->version < 26 || !s->mantenerObjetoUnicoEntreEscenas ||
        objeto == 0 || !clave)
        return JNI_FALSE;
    const std::string k = leerTexto(env, clave);
    return jb(s->mantenerObjetoUnicoEntreEscenas(
        reinterpret_cast<void*>(static_cast<std::intptr_t>(objeto)), k.c_str()));
}

jstring nativoDirectorioGuardado(JNIEnv* env, jclass) {
    const auto* s = srv();
    const char* d = (s && s->version >= 26 && s->directorioGuardado)
                        ? s->directorioGuardado()
                        : nullptr;
    return nuevaCadena(env, d ? d : "");
}

jboolean nativoPartidaGuardarEnUsuario(JNIEnv* env, jclass,
                                       jstring nombreArchivoRelativo) {
    const auto* s = srv();
    if (!s || s->version < 26 || !s->partidaGuardarEnUsuario ||
        !nombreArchivoRelativo)
        return JNI_FALSE;
    const std::string r = leerTexto(env, nombreArchivoRelativo);
    return jb(s->partidaGuardarEnUsuario(r.c_str()));
}

jboolean nativoPartidaCargarDeUsuario(JNIEnv* env, jclass,
                                      jstring nombreArchivoRelativo) {
    const auto* s = srv();
    if (!s || s->version < 26 || !s->partidaCargarDeUsuario ||
        !nombreArchivoRelativo)
        return JNI_FALSE;
    const std::string r = leerTexto(env, nombreArchivoRelativo);
    return jb(s->partidaCargarDeUsuario(r.c_str()));
}

namespace {

void llamarAlGuardarJava(void* datos, bool ok) {
    jobject cb = static_cast<jobject>(datos);
    JNIEnv* env = envPrincipal();
    if (!env || !cb) return;
    jclass clase = env->GetObjectClass(cb);
    jmethodID metodo = clase ? env->GetMethodID(clase, "listo", "(Z)V") : nullptr;
    if (!metodo) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        if (clase) env->DeleteLocalRef(clase);
        return;
    }
    env->CallVoidMethod(cb, metodo, ok ? JNI_TRUE : JNI_FALSE);
    if (env->ExceptionCheck()) {
        std::cerr << "[partida] el callback AlGuardar de Java lanzo una excepcion:\n";
        env->ExceptionDescribe();
        env->ExceptionClear();
    }
    env->DeleteLocalRef(clase);
}

void soltarAlGuardarJava(void* datos) {
    JNIEnv* env = envPrincipal();
    if (env && datos) env->DeleteGlobalRef(static_cast<jobject>(datos));
}

}  // namespace

jint nativoPartidaGuardarEnUsuarioAsincrono(JNIEnv* env, jclass,
                                            jstring nombreArchivoRelativo,
                                            jobject alTerminar) {
    const auto* s = srv();
    if (!s || s->version < 26 || !s->partidaGuardarEnUsuarioAsincrono ||
        !nombreArchivoRelativo)
        return 0;
    const std::string r = leerTexto(env, nombreArchivoRelativo);
    if (!alTerminar) {
        return s->partidaGuardarEnUsuarioAsincrono(r.c_str(), nullptr, nullptr,
                                                   nullptr);
    }
    jobject global = env->NewGlobalRef(alTerminar);
    return s->partidaGuardarEnUsuarioAsincrono(r.c_str(), &llamarAlGuardarJava,
                                               &soltarAlGuardarJava, global);
}

namespace {

void llamarAlCambiarDatoJava(void* datos, const char* clave) {
    jobject oyente = static_cast<jobject>(datos);
    JNIEnv* env = envPrincipal();
    if (!env || !oyente) return;
    jclass clase = env->GetObjectClass(oyente);
    jmethodID metodo =
        clase ? env->GetMethodID(clase, "cambio", "(Ljava/lang/String;)V")
              : nullptr;
    if (!metodo) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        if (clase) env->DeleteLocalRef(clase);
        return;
    }
    jstring jClave = nuevaCadena(env, clave ? clave : "");
    env->CallVoidMethod(oyente, metodo, jClave);
    if (env->ExceptionCheck()) {
        std::cerr << "[partida] el oyente AlCambiarDato de Java lanzo una excepcion:\n";
        env->ExceptionDescribe();
        env->ExceptionClear();
    }
    if (jClave) env->DeleteLocalRef(jClave);
    env->DeleteLocalRef(clase);
}

}  // namespace

jboolean nativoMantenerObjetoUnicoEntreEscenasOpciones(
    JNIEnv* env, jclass, jlong objeto, jstring clave,
    jboolean reemplazarCopiasPorNombre) {
    const auto* s = srv();
    if (!s || objeto == 0 || !clave) return JNI_FALSE;
    const std::string k = leerTexto(env, clave);
    void* ptr = reinterpret_cast<void*>(static_cast<std::intptr_t>(objeto));
    if (s->version >= 27 && s->mantenerObjetoUnicoEntreEscenasOpciones) {
        return jb(s->mantenerObjetoUnicoEntreEscenasOpciones(
            ptr, k.c_str(), reemplazarCopiasPorNombre == JNI_TRUE));
    }
    if (reemplazarCopiasPorNombre == JNI_FALSE && s->version >= 26 &&
        s->mantenerObjetoUnicoEntreEscenas) {
        return jb(s->mantenerObjetoUnicoEntreEscenas(ptr, k.c_str()));
    }
    return JNI_FALSE;
}

jboolean nativoPartidaGuardarEnUsuarioPorPrefijo(JNIEnv* env, jclass,
                                                 jstring nombreArchivoRelativo,
                                                 jstring prefijo) {
    const auto* s = srv();
    if (!s || s->version < 27 || !s->partidaGuardarEnUsuarioPorPrefijo ||
        !nombreArchivoRelativo)
        return JNI_FALSE;
    const std::string r = leerTexto(env, nombreArchivoRelativo);
    const std::string p = prefijo ? leerTexto(env, prefijo) : std::string();
    return jb(s->partidaGuardarEnUsuarioPorPrefijo(r.c_str(), p.c_str()));
}

jint nativoPartidaGuardarEnUsuarioPorPrefijoAsincrono(
    JNIEnv* env, jclass, jstring nombreArchivoRelativo, jstring prefijo,
    jobject alTerminar) {
    const auto* s = srv();
    if (!s || s->version < 27 ||
        !s->partidaGuardarEnUsuarioPorPrefijoAsincrono || !nombreArchivoRelativo)
        return 0;
    const std::string r = leerTexto(env, nombreArchivoRelativo);
    const std::string p = prefijo ? leerTexto(env, prefijo) : std::string();
    if (!alTerminar) {
        return s->partidaGuardarEnUsuarioPorPrefijoAsincrono(
            r.c_str(), p.c_str(), nullptr, nullptr, nullptr);
    }
    jobject global = env->NewGlobalRef(alTerminar);
    return s->partidaGuardarEnUsuarioPorPrefijoAsincrono(
        r.c_str(), p.c_str(), &llamarAlGuardarJava, &soltarAlGuardarJava,
        global);
}

jboolean nativoPartidaCargarDeUsuarioOpciones(JNIEnv* env, jclass,
                                              jstring nombreArchivoRelativo,
                                              jboolean mezclar) {
    const auto* s = srv();
    if (!s || !nombreArchivoRelativo) return JNI_FALSE;
    const std::string r = leerTexto(env, nombreArchivoRelativo);
    if (s->version >= 27 && s->partidaCargarDeUsuarioOpciones) {
        return jb(s->partidaCargarDeUsuarioOpciones(r.c_str(),
                                                    mezclar == JNI_TRUE));
    }
    if (mezclar == JNI_FALSE && s->version >= 26 && s->partidaCargarDeUsuario) {
        return jb(s->partidaCargarDeUsuario(r.c_str()));
    }
    return JNI_FALSE;
}

jlong nativoPartidaSuscribirCambio(JNIEnv* env, jclass, jstring claveOPrefijo,
                                   jboolean esPrefijo, jobject oyente) {
    const auto* s = srv();
    if (!s || s->version < 27 || !s->partidaSuscribirCambio || !claveOPrefijo ||
        !oyente)
        return 0;
    const std::string pat = leerTexto(env, claveOPrefijo);
    jobject global = env->NewGlobalRef(oyente);
    return static_cast<jlong>(s->partidaSuscribirCambio(
        pat.c_str(), esPrefijo == JNI_TRUE, &llamarAlCambiarDatoJava,
        &soltarAlGuardarJava, global));
}

jboolean nativoPartidaDesuscribirCambio(JNIEnv*, jclass, jlong id) {
    const auto* s = srv();
    if (!s || s->version < 27 || !s->partidaDesuscribirCambio || id <= 0)
        return JNI_FALSE;
    return jb(s->partidaDesuscribirCambio(static_cast<std::uint64_t>(id)));
}
