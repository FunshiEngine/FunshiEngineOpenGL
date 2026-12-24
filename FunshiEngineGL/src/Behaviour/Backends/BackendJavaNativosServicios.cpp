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

jboolean nativoTieneEtiqueta(JNIEnv* env, jclass, jlong objeto,
                             jstring etiqueta) {
    if (!etiqueta) return JNI_FALSE;
    const std::string texto = leerCadena(env, etiqueta);
    return MotorScript::tablaApi()->tieneEtiqueta(comoObjeto(objeto),
                                                   texto.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

void nativoFijarRotacion(JNIEnv*, jclass, jlong o, jfloat a, jfloat x, jfloat y,
                         jfloat z) {
    MotorScript::tablaApi()->fijarRotacionEjes(comoObjeto(o), a, x, y, z);
}

jint nativoReproducirSonido(JNIEnv* env, jclass, jstring ruta, jfloat volumen,
                            jboolean bucle) {
    if (!ruta) return -1;
    const std::string archivo = leerCadena(env, ruta);
    return MotorScript::tablaServicios()->reproducirSonido(
        archivo.c_str(), volumen, bucle == JNI_TRUE);
}

void nativoDetenerSonido(JNIEnv*, jclass, jint handle) {
    MotorScript::tablaServicios()->detenerSonido(handle);
}

jboolean nativoReproducirMusica(JNIEnv* env, jclass, jstring ruta, jfloat volumen,
                                jfloat fundido) {
    if (!ruta) return JNI_FALSE;
    const std::string archivo = leerCadena(env, ruta);
    return MotorScript::tablaServicios()->reproducirMusica(
               archivo.c_str(), volumen, fundido)
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoReproducirMusicaBucle(JNIEnv* env, jclass, jstring ruta,
                                     jfloat volumen, jfloat fundido,
                                     jboolean bucle) {
    const auto* srv = MotorScript::tablaServicios();
    if (!srv || srv->version < 26 || !srv->reproducirMusicaBucle || !ruta)
        return JNI_FALSE;
    const std::string archivo = leerCadena(env, ruta);
    return srv->reproducirMusicaBucle(archivo.c_str(), volumen, fundido,
                                      bucle == JNI_TRUE)
               ? JNI_TRUE
               : JNI_FALSE;
}

jstring nativoMusicaActual(JNIEnv* env, jclass) {
    const auto* srv = MotorScript::tablaServicios();
    const char* ruta =
        (srv && srv->version >= 26 && srv->musicaActual) ? srv->musicaActual()
                                                         : "";
    return env->NewStringUTF(ruta ? nuevoNombreUTF8(ruta).c_str() : "");
}

jboolean nativoMusicaSonando(JNIEnv*, jclass) {
    const auto* srv = MotorScript::tablaServicios();
    return (srv && srv->version >= 26 && srv->musicaSonando &&
            srv->musicaSonando())
               ? JNI_TRUE
               : JNI_FALSE;
}

// Efectos de pantalla (v28).
jboolean nativoFijarEfectoPantalla(JNIEnv* env, jclass, jstring nombre,
                                   jfloat intensidad, jfloat segundos) {
    const auto* srv = MotorScript::tablaServicios();
    if (!srv || srv->version < 28 || !srv->fijarEfectoPantalla || !nombre)
        return JNI_FALSE;
    const std::string n = leerCadena(env, nombre);
    return srv->fijarEfectoPantalla(n.c_str(), intensidad, segundos) ? JNI_TRUE
                                                                     : JNI_FALSE;
}

jfloat nativoEfectoPantalla(JNIEnv* env, jclass, jstring nombre) {
    const auto* srv = MotorScript::tablaServicios();
    if (!srv || srv->version < 28 || !srv->efectoPantalla || !nombre) return 0.0f;
    const std::string n = leerCadena(env, nombre);
    return srv->efectoPantalla(n.c_str());
}

jboolean nativoFijarParametroEfectoPantalla(JNIEnv* env, jclass, jstring nombre,
                                            jint indice, jfloat valor) {
    const auto* srv = MotorScript::tablaServicios();
    if (!srv || srv->version < 28 || !srv->fijarParametroEfectoPantalla || !nombre)
        return JNI_FALSE;
    const std::string n = leerCadena(env, nombre);
    return srv->fijarParametroEfectoPantalla(n.c_str(), indice, valor) ? JNI_TRUE
                                                                       : JNI_FALSE;
}

void nativoQuitarEfectosPantalla(JNIEnv*, jclass) {
    const auto* srv = MotorScript::tablaServicios();
    if (srv && srv->version >= 28 && srv->quitarEfectosPantalla)
        srv->quitarEfectosPantalla();
}

// Capas, cuerpos dormidos y calidad (v29).
jfloat nativoRaycastCapas(JNIEnv*, jclass, jfloat ox, jfloat oy, jfloat oz, jfloat dx,
                          jfloat dy, jfloat dz, jfloat alcance, jint mascara) {
    const auto* srv = MotorScript::tablaServicios();
    if (!srv || srv->version < 29 || !srv->raycastCapas) return -1.0f;
    float distancia = -1.0f;
    const bool toca = srv->raycastCapas(ox, oy, oz, dx, dy, dz, alcance,
                                        static_cast<unsigned int>(mascara), &distancia,
                                        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
                                        nullptr);
    return toca ? distancia : -1.0f;
}

jint nativoMascaraDeCapa(JNIEnv* env, jclass, jstring nombre) {
    const auto* srv = MotorScript::tablaServicios();
    if (!srv || srv->version < 29 || !srv->mascaraDeCapa || !nombre) return 0;
    const std::string n = leerCadena(env, nombre);
    return static_cast<jint>(srv->mascaraDeCapa(n.c_str()));
}

jboolean nativoCuerpoDormido(JNIEnv*, jclass, jlong objeto) {
    const auto* srv = MotorScript::tablaServicios();
    if (!srv || srv->version < 29 || !srv->cuerpoDormido || objeto == 0) return JNI_FALSE;
    return srv->cuerpoDormido(reinterpret_cast<const void*>(objeto)) ? JNI_TRUE : JNI_FALSE;
}

jboolean nativoDespertarCuerpo(JNIEnv*, jclass, jlong objeto) {
    const auto* srv = MotorScript::tablaServicios();
    if (!srv || srv->version < 29 || !srv->despertarCuerpo || objeto == 0) return JNI_FALSE;
    return srv->despertarCuerpo(reinterpret_cast<void*>(objeto)) ? JNI_TRUE : JNI_FALSE;
}

jstring nativoCalidadPerfil(JNIEnv* env, jclass) {
    const auto* srv = MotorScript::tablaServicios();
    const char* p = (srv && srv->version >= 29 && srv->calidadPerfil) ? srv->calidadPerfil()
                                                                       : "personalizado";
    return env->NewStringUTF(p ? p : "personalizado");
}

jboolean nativoCalidadFijarPerfil(JNIEnv* env, jclass, jstring perfil) {
    const auto* srv = MotorScript::tablaServicios();
    if (!srv || srv->version < 29 || !srv->calidadFijarPerfil || !perfil) return JNI_FALSE;
    const std::string p = leerCadena(env, perfil);
    return srv->calidadFijarPerfil(p.c_str()) ? JNI_TRUE : JNI_FALSE;
}

void nativoDetenerMusica(JNIEnv*, jclass, jfloat fundido) {
    MotorScript::tablaServicios()->detenerMusica(fundido);
}

void nativoVolumenMusica(JNIEnv*, jclass, jfloat volumen) {
    MotorScript::tablaServicios()->volumenMusica(volumen);
}

jlong nativoObjetoPorNombre(JNIEnv* env, jclass, jstring nombre) {
    if (!nombre) return 0;
    const std::string texto = leerCadena(env, nombre);
    return static_cast<jlong>(reinterpret_cast<intptr_t>(
        MotorScript::tablaServicios()->objetoPorNombre(texto.c_str())));
}

jlong nativoObjetoActivoPorNombre(JNIEnv* env, jclass, jstring nombre) {
    const auto* srv = MotorScript::tablaServicios();
    if (!srv || srv->version < 26 || !srv->objetoActivoPorNombre || !nombre)
        return 0;
    const std::string texto = leerCadena(env, nombre);
    return static_cast<jlong>(reinterpret_cast<intptr_t>(
        srv->objetoActivoPorNombre(texto.c_str())));
}

jlong nativoObjetoPorId(JNIEnv*, jclass, jint id) {
    return static_cast<jlong>(reinterpret_cast<intptr_t>(
        MotorScript::tablaServicios()->objetoPorId(static_cast<int>(id))));
}

jlong nativoObjetoPorEtiqueta(JNIEnv* env, jclass, jstring etiqueta) {
    if (!etiqueta) return 0;
    const std::string texto = leerCadena(env, etiqueta);
    return static_cast<jlong>(reinterpret_cast<intptr_t>(
        MotorScript::tablaServicios()->objetoPorEtiqueta(texto.c_str())));
}

jboolean nativoTecla(JNIEnv* env, jstring tecla, int consulta) {
    if (!tecla) return JNI_FALSE;
    const std::string nombre = leerCadena(env, tecla);
    const auto* servicios = MotorScript::tablaServicios();
    bool resultado = false;
    if (consulta == 0) resultado = servicios->teclaSostiene(nombre.c_str());
    else if (consulta == 1)
        resultado = servicios->teclaPresionada(nombre.c_str());
    else
        resultado = servicios->teclaSoltada(nombre.c_str());
    return resultado ? JNI_TRUE : JNI_FALSE;
}

jboolean nativoTeclaSostiene(JNIEnv* env, jclass, jstring tecla) {
    return nativoTecla(env, tecla, 0);
}

jboolean nativoTeclaPresionada(JNIEnv* env, jclass, jstring tecla) {
    return nativoTecla(env, tecla, 1);
}

jboolean nativoTeclaSoltada(JNIEnv* env, jclass, jstring tecla) {
    return nativoTecla(env, tecla, 2);
}

jfloat nativoDeltaMouseX(JNIEnv*, jclass) {
    return MotorScript::tablaServicios()->deltaMouseX();
}

jfloat nativoDeltaMouseY(JNIEnv*, jclass) {
    return MotorScript::tablaServicios()->deltaMouseY();
}

jlong nativoCrearObjeto(JNIEnv* env, jclass, jstring nombre, jlong padre) {
    const auto* servicios = MotorScript::tablaServicios();
    if (!nombre)
        return static_cast<jlong>(reinterpret_cast<intptr_t>(
            servicios->crearObjeto(nullptr, comoObjeto(padre))));
    const std::string texto = leerCadena(env, nombre);
    return static_cast<jlong>(reinterpret_cast<intptr_t>(
        servicios->crearObjeto(texto.c_str(), comoObjeto(padre))));
}

jboolean nativoDestruirObjeto(JNIEnv*, jclass, jlong o) {
    return MotorScript::tablaServicios()->destruirObjeto(comoObjeto(o))
                ? JNI_TRUE
                : JNI_FALSE;
}

jlong nativoClonarObjeto(JNIEnv*, jclass, jlong original, jlong padre) {
    return static_cast<jlong>(reinterpret_cast<intptr_t>(
        MotorScript::tablaServicios()->clonarObjeto(comoObjeto(original),
                                                   comoObjeto(padre))));
}

jboolean nativoAgregarColliderEsfera(JNIEnv*, jclass, jlong o, jfloat radio) {
    return MotorScript::tablaServicios()->agregarColliderEsfera(comoObjeto(o),
                                                               radio)
                ? JNI_TRUE
                : JNI_FALSE;
}

jboolean nativoAgregarColliderCubo(JNIEnv*, jclass, jlong o, jfloat radio) {
    return MotorScript::tablaServicios()->agregarColliderCubo(comoObjeto(o),
                                                             radio)
                ? JNI_TRUE
                : JNI_FALSE;
}

jboolean nativoAgregarRigidBody(JNIEnv*, jclass, jlong o, jfloat masa) {
    return MotorScript::tablaServicios()->agregarRigidBody(comoObjeto(o), masa)
                ? JNI_TRUE
                : JNI_FALSE;
}

jlong nativoInstanciarPrefab(JNIEnv* env, jclass, jstring nombre, jlong padre) {
    if (!nombre) return 0;
    const std::string texto = leerCadena(env, nombre);
    void* res = MotorScript::tablaServicios()->instanciarPrefab(texto.c_str(),
                                                               comoObjeto(padre));
    return static_cast<jlong>(reinterpret_cast<intptr_t>(res));
}

jobjectArray nativoListarPrefabs(JNIEnv* env, jclass) {
    const char** nombres = MotorScript::tablaServicios()->listarPrefabs();
    if (!nombres) return nullptr;
    int count = 0;
    while (nombres[count]) ++count;
    jclass stringClass = env->FindClass("java/lang/String");
    jobjectArray arr = env->NewObjectArray(count, stringClass, nullptr);
    for (int i = 0; i < count; ++i) {
        env->SetObjectArrayElement(arr, i, env->NewStringUTF(nombres[i]));
    }
    return arr;
}

// --- Interfaces web (HUD): el handle es opaco(la direccion del
// InterfaceComponent del objeto), viaja como long igual que los objetos.
jlong nativoInterfazDeObjeto(JNIEnv* env, jclass, jstring nombreObjeto) {
    if (!nombreObjeto) return 0;
    const std::string texto = leerCadena(env, nombreObjeto);
    void* interfaz =
        MotorScript::tablaServicios()->interfazDeObjeto(texto.c_str());
    return static_cast<jlong>(reinterpret_cast<intptr_t>(interfaz));
}

jboolean nativoInterfazActiva(JNIEnv*, jclass, jlong interfaz) {
    return MotorScript::tablaServicios()->interfazActiva(comoObjeto(interfaz))
               ? JNI_TRUE
               : JNI_FALSE;
}

void nativoInterfazEstablecerActiva(JNIEnv*, jclass, jlong interfaz,
                                    jboolean activa) {
    MotorScript::tablaServicios()->interfazEstablecerActiva(
        comoObjeto(interfaz), activa == JNI_TRUE);
}

jboolean nativoInterfazEstablecerEstado(JNIEnv* env, jclass, jlong interfaz,
                                        jstring jsonEstado) {
    if (!jsonEstado) return JNI_FALSE;
    const std::string texto = leerCadena(env, jsonEstado);
    return MotorScript::tablaServicios()->interfazEstablecerEstado(
               comoObjeto(interfaz), texto.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoInterfazEstablecerValor(JNIEnv* env, jclass, jlong interfaz,
                                       jstring clave, jstring valorJson) {
    if (!clave || !valorJson) return JNI_FALSE;
    const std::string k = leerCadena(env, clave);
    const std::string v = leerCadena(env, valorJson);
    return MotorScript::tablaServicios()->interfazEstablecerValor(
               comoObjeto(interfaz), k.c_str(), v.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jstring nativoInterfazValor(JNIEnv* env, jclass, jlong interfaz,
                            jstring rutaJson) {
    if (!rutaJson) return nullptr;
    const std::string r = leerCadena(env, rutaJson);
    const char* valor = MotorScript::tablaServicios()->interfazValor(
        comoObjeto(interfaz), r.c_str());
    if (!valor) return nullptr;
    return env->NewStringUTF(nuevoNombreUTF8(valor).c_str());
}

// --- Interfaz de juego NATIVA (Canvas que dibuja el motor): el handle viaja como
// long igual que el de la interfaz web, pero apunta al objeto del Canvas.
jlong nativoInterfazNativaDeObjeto(JNIEnv* env, jclass, jstring nombreObjeto) {
    if (!nombreObjeto) return 0;
    const std::string texto = leerCadena(env, nombreObjeto);
    void* interfaz =
        MotorScript::tablaServicios()->interfazNativaDeObjeto(texto.c_str());
    return static_cast<jlong>(reinterpret_cast<intptr_t>(interfaz));
}

jboolean nativoInterfazNativaVisible(JNIEnv*, jclass, jlong interfaz) {
    return MotorScript::tablaServicios()->interfazNativaVisible(
               comoObjeto(interfaz))
               ? JNI_TRUE
               : JNI_FALSE;
}

void nativoInterfazNativaEstablecerVisible(JNIEnv*, jclass, jlong interfaz,
                                            jboolean visible) {
    MotorScript::tablaServicios()->interfazNativaEstablecerVisible(
        comoObjeto(interfaz), visible == JNI_TRUE);
}

jboolean nativoInterfazNativaEstablecerTexto(JNIEnv* env, jclass,
                                              jlong interfaz, jstring idWidget,
                                              jstring texto) {
    if (!idWidget || !texto) return JNI_FALSE;
    const std::string id = leerCadena(env, idWidget);
    const std::string contenido = leerCadena(env, texto);
    return MotorScript::tablaServicios()->interfazNativaEstablecerTexto(
               comoObjeto(interfaz), id.c_str(), contenido.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoInterfazNativaEstablecerVisibleWidget(JNIEnv* env, jclass,
                                                      jlong interfaz,
                                                      jstring idWidget,
                                                      jboolean visible) {
    if (!idWidget) return JNI_FALSE;
    const std::string id = leerCadena(env, idWidget);
    return MotorScript::tablaServicios()->interfazNativaEstablecerVisibleWidget(
               comoObjeto(interfaz), id.c_str(), visible == JNI_TRUE)
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoInterfazNativaBotonPulsado(JNIEnv* env, jclass, jlong interfaz,
                                          jstring idWidget) {
    if (!idWidget) return JNI_FALSE;
    const std::string id = leerCadena(env, idWidget);
    return MotorScript::tablaServicios()->interfazNativaBotonPulsado(
               comoObjeto(interfaz), id.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoInterfazNativaBotonSostiene(JNIEnv* env, jclass, jlong interfaz,
                                           jstring idWidget) {
    if (!idWidget) return JNI_FALSE;
    const std::string id = leerCadena(env, idWidget);
    return MotorScript::tablaServicios()->interfazNativaBotonSostiene(
               comoObjeto(interfaz), id.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoInterfazNativaBotonSobre(JNIEnv* env, jclass, jlong interfaz,
                                        jstring idWidget) {
    if (!idWidget) return JNI_FALSE;
    const std::string id = leerCadena(env, idWidget);
    return MotorScript::tablaServicios()->interfazNativaBotonSobre(
               comoObjeto(interfaz), id.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoInterfazNativaEstablecerTamanoWidget(JNIEnv* env, jclass,
                                                    jlong interfaz,
                                                    jstring idWidget, jfloat w,
                                                    jfloat h) {
    if (!idWidget) return JNI_FALSE;
    const std::string id = leerCadena(env, idWidget);
    return MotorScript::tablaServicios()->interfazNativaEstablecerTamanoWidget(
               comoObjeto(interfaz), id.c_str(), w, h)
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoInterfazNativaEstablecerColorWidget(JNIEnv* env, jclass,
                                                   jlong interfaz,
                                                   jstring idWidget, jfloat r,
                                                   jfloat g, jfloat b,
                                                   jfloat a) {
    if (!idWidget) return JNI_FALSE;
    const std::string id = leerCadena(env, idWidget);
    return MotorScript::tablaServicios()->interfazNativaEstablecerColorWidget(
               comoObjeto(interfaz), id.c_str(), r, g, b, a)
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoInterfazNativaEstablecerPosicionWidget(JNIEnv* env, jclass,
                                                      jlong interfaz,
                                                      jstring idWidget,
                                                      jfloat x, jfloat y) {
    if (!idWidget) return JNI_FALSE;
    const std::string id = leerCadena(env, idWidget);
    return MotorScript::tablaServicios()
                   ->interfazNativaEstablecerPosicionWidget(
                       comoObjeto(interfaz), id.c_str(), x, y)
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoBotonMouseSostiene(JNIEnv*, jclass, jint boton) {
    return MotorScript::tablaServicios()->botonMouseSostiene(
               static_cast<int>(boton))
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoBotonMousePresionado(JNIEnv*, jclass, jint boton) {
    return MotorScript::tablaServicios()->botonMousePresionado(
               static_cast<int>(boton))
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoBotonMouseSoltado(JNIEnv*, jclass, jint boton) {
    return MotorScript::tablaServicios()->botonMouseSoltado(
               static_cast<int>(boton))
               ? JNI_TRUE
               : JNI_FALSE;
}

void nativoFijarCursorBloqueado(JNIEnv*, jclass, jboolean bloqueado) {
    MotorScript::tablaServicios()->fijarCursorBloqueado(bloqueado == JNI_TRUE);
}

jboolean nativoCursorBloqueado(JNIEnv*, jclass) {
    return MotorScript::tablaServicios()->cursorBloqueado() ? JNI_TRUE
                                                            : JNI_FALSE;
}

jboolean nativoFijarCamaraActiva(JNIEnv*, jclass, jlong objetoCamara) {
    return MotorScript::tablaServicios()->fijarCamaraActiva(
               comoObjeto(objetoCamara))
               ? JNI_TRUE
               : JNI_FALSE;
}

jlongArray nativoObjetosPorEtiqueta(JNIEnv* env, jclass, jstring etiqueta) {
    if (!etiqueta) return env->NewLongArray(0);
    const std::string texto = leerCadena(env, etiqueta);
    const auto* srv = MotorScript::tablaServicios();
    const int total = srv->objetosPorEtiqueta(texto.c_str(), nullptr, 0);
    if (total <= 0) return env->NewLongArray(0);
    std::vector<void*> punteros(static_cast<std::size_t>(total), nullptr);
    const int leidos = srv->objetosPorEtiqueta(texto.c_str(), punteros.data(), total);
    const int n = leidos < total ? leidos : total;
    jlongArray arr = env->NewLongArray(n);
    std::vector<jlong> handles(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        handles[static_cast<std::size_t>(i)] =
            static_cast<jlong>(reinterpret_cast<intptr_t>(punteros[static_cast<std::size_t>(i)]));
    }
    if (n > 0) env->SetLongArrayRegion(arr, 0, n, handles.data());
    return arr;
}

jlongArray nativoObjetosPorNombre(JNIEnv* env, jclass, jstring nombre) {
    if (!nombre) return env->NewLongArray(0);
    const std::string texto = leerCadena(env, nombre);
    const auto* srv = MotorScript::tablaServicios();
    const int total = srv->objetosPorNombre(texto.c_str(), nullptr, 0);
    if (total <= 0) return env->NewLongArray(0);
    std::vector<void*> punteros(static_cast<std::size_t>(total), nullptr);
    const int leidos = srv->objetosPorNombre(texto.c_str(), punteros.data(), total);
    const int n = leidos < total ? leidos : total;
    jlongArray arr = env->NewLongArray(n);
    std::vector<jlong> handles(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        handles[static_cast<std::size_t>(i)] =
            static_cast<jlong>(reinterpret_cast<intptr_t>(punteros[static_cast<std::size_t>(i)]));
    }
    if (n > 0) env->SetLongArrayRegion(arr, 0, n, handles.data());
    return arr;
}

jfloat nativoDistanciaEntreObjetos(JNIEnv*, jclass, jlong a, jlong b) {
    return MotorScript::tablaServicios()->distanciaEntreObjetos(comoObjeto(a),
                                                                comoObjeto(b));
}

jstring nativoInterfazNativaListarWidgets(JNIEnv* env, jclass, jlong interfaz) {
    const char* lista = MotorScript::tablaServicios()->interfazNativaListarWidgets(
        comoObjeto(interfaz));
    return env->NewStringUTF(lista ? nuevoNombreUTF8(lista).c_str() : "");
}

jboolean nativoAccionActiva(JNIEnv* env, jclass, jstring nombre) {
    if (!nombre) return JNI_FALSE;
    const std::string n = leerCadena(env, nombre);
    return MotorScript::tablaServicios()->accionActiva(n.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoAccionPresionada(JNIEnv* env, jclass, jstring nombre) {
    if (!nombre) return JNI_FALSE;
    const std::string n = leerCadena(env, nombre);
    return MotorScript::tablaServicios()->accionPresionada(n.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoAccionSoltada(JNIEnv* env, jclass, jstring nombre) {
    if (!nombre) return JNI_FALSE;
    const std::string n = leerCadena(env, nombre);
    return MotorScript::tablaServicios()->accionSoltada(n.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jfloat nativoAccionValor(JNIEnv* env, jclass, jstring nombre) {
    if (!nombre) return 0.0f;
    const std::string n = leerCadena(env, nombre);
    return MotorScript::tablaServicios()->accionValor(n.c_str());
}

jfloatArray nativoAccionEje2D(JNIEnv* env, jclass, jstring nombre) {
    float xy[2] = {0.0f, 0.0f};
    if (nombre) {
        const std::string n = leerCadena(env, nombre);
        MotorScript::tablaServicios()->accionEje2D(n.c_str(), &xy[0], &xy[1]);
    }
    jfloatArray arr = env->NewFloatArray(2);
    if (arr) env->SetFloatArrayRegion(arr, 0, 2, xy);
    return arr;
}

jboolean nativoAccionDefinir(JNIEnv* env, jclass, jstring nombre, jint tipo) {
    if (!nombre) return JNI_FALSE;
    const std::string n = leerCadena(env, nombre);
    return MotorScript::tablaServicios()->accionDefinir(n.c_str(),
                                                        static_cast<int>(tipo))
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoAccionAgregarBinding(JNIEnv* env, jclass, jstring nombre,
                                    jstring dispositivo, jstring codigo,
                                    jfloat escala, jint componente) {
    if (!nombre || !codigo) return JNI_FALSE;
    const std::string n = leerCadena(env, nombre);
    const std::string d = dispositivo ? leerCadena(env, dispositivo) : "";
    const std::string c = leerCadena(env, codigo);
    return MotorScript::tablaServicios()->accionAgregarBinding(
               n.c_str(), d.c_str(), c.c_str(), escala,
               static_cast<int>(componente))
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoAccionReemplazarBindings(JNIEnv* env, jclass, jstring nombre,
                                        jstring dispositivo, jstring codigo) {
    if (!nombre || !codigo) return JNI_FALSE;
    const std::string n = leerCadena(env, nombre);
    const std::string d = dispositivo ? leerCadena(env, dispositivo) : "";
    const std::string c = leerCadena(env, codigo);
    return MotorScript::tablaServicios()->accionReemplazarBindings(
               n.c_str(), d.c_str(), c.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jstring nativoAccionUltimaTeclaPresionada(JNIEnv* env, jclass) {
    const char* s =
        MotorScript::tablaServicios()->accionUltimaTeclaPresionada();
    return env->NewStringUTF(s ? nuevoNombreUTF8(s).c_str() : "");
}

jstring nativoAccionListarJson(JNIEnv* env, jclass) {
    const char* s = MotorScript::tablaServicios()->accionListarJson();
    return env->NewStringUTF(s ? nuevoNombreUTF8(s).c_str() : "{}");
}

jboolean nativoAccionGuardarPerfil(JNIEnv* env, jclass, jstring rutaOpcional) {
    const std::string r = rutaOpcional ? leerCadena(env, rutaOpcional) : "";
    return MotorScript::tablaServicios()->accionGuardarPerfil(
               r.empty() ? nullptr : r.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoAccionRestablecer(JNIEnv*, jclass) {
    return MotorScript::tablaServicios()->accionRestablecer() ? JNI_TRUE
                                                              : JNI_FALSE;
}

jlong nativoInterfazGraficaDeObjeto(JNIEnv* env, jclass, jstring nombreObjeto) {
    if (!nombreObjeto) return 0;
    const std::string n = leerCadena(env, nombreObjeto);
    void* res = MotorScript::tablaServicios()->interfazGraficaDeObjeto(n.c_str());
    return static_cast<jlong>(reinterpret_cast<intptr_t>(res));
}

jboolean nativoInterfazCapaActiva(JNIEnv* env, jclass, jlong ig,
                                  jstring idCapa) {
    if (!idCapa) return JNI_FALSE;
    const std::string c = leerCadena(env, idCapa);
    return MotorScript::tablaServicios()->interfazCapaActiva(comoObjeto(ig),
                                                             c.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoInterfazCapaEstablecerActiva(JNIEnv* env, jclass, jlong ig,
                                            jstring idCapa, jboolean activa) {
    if (!idCapa) return JNI_FALSE;
    const std::string c = leerCadena(env, idCapa);
    return MotorScript::tablaServicios()->interfazCapaEstablecerActiva(
               comoObjeto(ig), c.c_str(), activa == JNI_TRUE)
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoInterfazEstadoFijar(JNIEnv* env, jclass, jlong ig, jstring clave,
                                   jstring valorJson) {
    if (!clave || !valorJson) return JNI_FALSE;
    const std::string k = leerCadena(env, clave);
    const std::string v = leerCadena(env, valorJson);
    return MotorScript::tablaServicios()->interfazEstadoFijar(
               comoObjeto(ig), k.c_str(), v.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jstring nativoInterfazEstadoLeer(JNIEnv* env, jclass, jlong ig, jstring clave) {
    if (!clave) return env->NewStringUTF("");
    const std::string k = leerCadena(env, clave);
    const char* s =
        MotorScript::tablaServicios()->interfazEstadoLeer(comoObjeto(ig), k.c_str());
    return env->NewStringUTF(s ? nuevoNombreUTF8(s).c_str() : "");
}

jboolean nativoInterfazCapaBotonPulsado(JNIEnv* env, jclass, jlong ig,
                                        jstring idCapa, jstring idWidget) {
    if (!idCapa || !idWidget) return JNI_FALSE;
    const std::string c = leerCadena(env, idCapa);
    const std::string w = leerCadena(env, idWidget);
    return MotorScript::tablaServicios()->interfazCapaBotonPulsado(
               comoObjeto(ig), c.c_str(), w.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoInterfazCapaBotonSostiene(JNIEnv* env, jclass, jlong ig,
                                         jstring idCapa, jstring idWidget) {
    if (!idCapa || !idWidget) return JNI_FALSE;
    const std::string c = leerCadena(env, idCapa);
    const std::string w = leerCadena(env, idWidget);
    return MotorScript::tablaServicios()->interfazCapaBotonSostiene(
               comoObjeto(ig), c.c_str(), w.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoInterfazCapaBotonSobre(JNIEnv* env, jclass, jlong ig,
                                      jstring idCapa, jstring idWidget) {
    if (!idCapa || !idWidget) return JNI_FALSE;
    const std::string c = leerCadena(env, idCapa);
    const std::string w = leerCadena(env, idWidget);
    return MotorScript::tablaServicios()->interfazCapaBotonSobre(
               comoObjeto(ig), c.c_str(), w.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoCargarEscena(JNIEnv* env, jclass, jstring nombre) {
    if (!nombre) return JNI_FALSE;
    const std::string n = leerCadena(env, nombre);
    return MotorScript::tablaServicios()->cargarEscena(n.c_str()) ? JNI_TRUE
                                                                  : JNI_FALSE;
}

jstring nativoEscenaActual(JNIEnv* env, jclass) {
    const char* s = MotorScript::tablaServicios()->escenaActual();
    return env->NewStringUTF(s ? nuevoNombreUTF8(s).c_str() : "");
}

jint nativoCantidadEscenas(JNIEnv*, jclass) {
    return static_cast<jint>(MotorScript::tablaServicios()->cantidadEscenas());
}

jstring nativoNombreEscena(JNIEnv* env, jclass, jint indice) {
    const char* s =
        MotorScript::tablaServicios()->nombreEscena(static_cast<int>(indice));
    return env->NewStringUTF(s ? nuevoNombreUTF8(s).c_str() : "");
}

jfloat nativoLuzAmbiente(JNIEnv*, jclass, jint canal) {
    return MotorScript::tablaServicios()->luzAmbiente(static_cast<int>(canal));
}

void nativoFijarLuzAmbiente(JNIEnv*, jclass, jfloat r, jfloat g, jfloat b) {
    MotorScript::tablaServicios()->fijarLuzAmbiente(r, g, b);
}

jboolean nativoNieblaActiva(JNIEnv*, jclass) {
    return MotorScript::tablaServicios()->nieblaActiva() ? JNI_TRUE : JNI_FALSE;
}

void nativoFijarNieblaActiva(JNIEnv*, jclass, jboolean activa) {
    MotorScript::tablaServicios()->fijarNieblaActiva(activa == JNI_TRUE);
}

jfloat nativoColorNiebla(JNIEnv*, jclass, jint canal) {
    return MotorScript::tablaServicios()->colorNiebla(static_cast<int>(canal));
}

void nativoFijarColorNiebla(JNIEnv*, jclass, jfloat r, jfloat g, jfloat b) {
    MotorScript::tablaServicios()->fijarColorNiebla(r, g, b);
}

jfloat nativoNieblaInicio(JNIEnv*, jclass) {
    return MotorScript::tablaServicios()->nieblaInicio();
}

jfloat nativoNieblaFin(JNIEnv*, jclass) {
    return MotorScript::tablaServicios()->nieblaFin();
}

void nativoFijarDistanciaNiebla(JNIEnv*, jclass, jfloat inicio, jfloat fin) {
    MotorScript::tablaServicios()->fijarDistanciaNiebla(inicio, fin);
}

jboolean nativoInterfazNativaAlgunBotonSostenido(JNIEnv*, jclass,
                                                 jlong interfaz) {
    const auto* srv = MotorScript::tablaServicios();
    if (!srv || srv->version < 26 || !srv->interfazNativaAlgunBotonSostenido)
        return JNI_FALSE;
    return srv->interfazNativaAlgunBotonSostenido(comoObjeto(interfaz))
               ? JNI_TRUE
               : JNI_FALSE;
}

jboolean nativoInterfazCapaAlgunBotonSostenido(JNIEnv* env, jclass, jlong ig,
                                               jstring idCapa) {
    const auto* srv = MotorScript::tablaServicios();
    if (!srv || srv->version < 26 || !srv->interfazCapaAlgunBotonSostenido ||
        !idCapa)
        return JNI_FALSE;
    const std::string capa = leerCadena(env, idCapa);
    return srv->interfazCapaAlgunBotonSostenido(comoObjeto(ig), capa.c_str())
               ? JNI_TRUE
               : JNI_FALSE;
}
