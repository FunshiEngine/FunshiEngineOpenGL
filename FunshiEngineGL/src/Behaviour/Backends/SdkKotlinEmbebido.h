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
#ifndef SDK_KOTLIN_EMBEBIDO_H
#define SDK_KOTLIN_EMBEBIDO_H

// SDK Kotlin embebido: se compila una vez por version del runtime en el cache
// compartido de la JVM, sobre la misma tabla JNI `Nativo` y `Comportamiento`.
namespace SdkKotlinEmbebido {

inline constexpr const char* kCodigoSdk = R"KOTLIN(
data class Vector3(var x: Float = 0f, var y: Float = 0f, var z: Float = 0f)

class Entidad(val handle: Long) {
    val valida: Boolean get() = handle != 0L
    val nombre: String get() = if (valida) Nativo.nombre(handle) else ""
    val etiqueta: String get() = if (valida) Nativo.etiqueta(handle) else ""

    var activo: Boolean
        get() = valida && Nativo.estaActivo(handle)
        set(v) { if (valida) Nativo.fijarActivo(handle, v) }

    fun posicion(): Vector3 = if (valida) Vector3(
        Nativo.posicionX(handle),
        Nativo.posicionY(handle),
        Nativo.posicionZ(handle)
    ) else Vector3()

    fun fijarPosicion(x: Float, y: Float, z: Float) {
        if (valida) Nativo.fijarPosicion(handle, x, y, z)
    }

    fun fijarPosicion(p: Vector3) = fijarPosicion(p.x, p.y, p.z)

    fun trasladar(dx: Float, dy: Float, dz: Float) {
        if (!valida) return
        val p = posicion()
        Nativo.fijarPosicion(handle, p.x + dx, p.y + dy, p.z + dz)
    }

    fun escala(): Vector3 = if (valida) Vector3(
        Nativo.escalaX(handle),
        Nativo.escalaY(handle),
        Nativo.escalaZ(handle)
    ) else Vector3(1f, 1f, 1f)

    fun fijarEscala(x: Float, y: Float, z: Float) {
        if (valida) Nativo.fijarEscala(handle, x, y, z)
    }

    fun fijarRotacion(angulo: Float, ex: Float, ey: Float, ez: Float) {
        if (valida) Nativo.fijarRotacion(handle, angulo, ex, ey, ez)
    }

    fun tieneEtiqueta(tag: String): Boolean = valida && Nativo.tieneEtiqueta(handle, tag)

    fun fijarVelocidadHorizontal(vx: Float, vz: Float): Boolean =
        valida && Nativo.fijarVelocidadHorizontal(handle, vx, vz)

    fun saltar(velocidad: Float): Boolean = valida && Nativo.saltar(handle, velocidad)

    fun terrenoAltura(x: Float, z: Float): Float =
        if (valida) Nativo.terrenoObtenerAltura(handle, x, z) else 0f

    fun spriteFijarTextura(ruta: String): Boolean =
        valida && Nativo.spriteFijarTextura(handle, ruta)
}

object Input {
    fun sostiene(tecla: String): Boolean = Nativo.teclaSostiene(tecla)
    fun presionada(tecla: String): Boolean = Nativo.teclaPresionada(tecla)
    fun soltada(tecla: String): Boolean = Nativo.teclaSoltada(tecla)
    fun deltaMouseX(): Float = Nativo.deltaMouseX()
    fun deltaMouseY(): Float = Nativo.deltaMouseY()
    fun botonMouseSostiene(boton: Int): Boolean = Nativo.botonMouseSostiene(boton)
    fun botonMousePresionado(boton: Int): Boolean = Nativo.botonMousePresionado(boton)
    fun botonMouseSoltado(boton: Int): Boolean = Nativo.botonMouseSoltado(boton)

    fun accionActiva(nombre: String): Boolean = Nativo.accionActiva(nombre)
    fun accionPresionada(nombre: String): Boolean = Nativo.accionPresionada(nombre)
    fun accionSoltada(nombre: String): Boolean = Nativo.accionSoltada(nombre)
    fun accionValor(nombre: String): Float = Nativo.accionValor(nombre)
    fun eje2D(nombre: String): Pair<Float, Float> {
        val arr = Nativo.accionEje2D(nombre)
        return if (arr != null && arr.size >= 2) Pair(arr[0], arr[1]) else Pair(0f, 0f)
    }
    fun definirAccion(nombre: String, tipo: Int): Boolean = Nativo.accionDefinir(nombre, tipo)
    fun agregarBinding(
        nombre: String,
        dispositivo: String,
        codigo: String,
        escala: Float = 1f,
        componente: Int = 0
    ): Boolean = Nativo.accionAgregarBinding(nombre, dispositivo, codigo, escala, componente)
    fun reemplazarBindings(nombre: String, dispositivo: String, codigo: String): Boolean =
        Nativo.accionReemplazarBindings(nombre, dispositivo, codigo)
    fun ultimaTeclaPresionada(): String = Nativo.accionUltimaTeclaPresionada() ?: ""
    fun listarAccionesJson(): String = Nativo.accionListarJson() ?: "{}"
    fun guardarPerfil(rutaOpcional: String = ""): Boolean = Nativo.accionGuardarPerfil(rutaOpcional)
    fun restablecer(): Boolean = Nativo.accionRestablecer()
}

abstract class ScriptFunshi : Comportamiento {
    override fun iniciar(objeto: Long) {
        iniciar(Entidad(objeto))
    }

    override fun actualizar(objeto: Long, deltaTime: Double) {
        actualizar(Entidad(objeto), deltaTime.toFloat())
    }

    override fun detener(objeto: Long) {
        detener(Entidad(objeto))
    }

    open fun iniciar(objeto: Entidad) {}
    open fun actualizar(objeto: Entidad, dt: Float) {}
    open fun detener(objeto: Entidad) {}

    protected fun imprimir(texto: String) = Nativo.imprimir(texto)
    protected fun reproducirSonido(ruta: String, volumen: Float = 1f, bucle: Boolean = false): Int =
        Nativo.reproducirSonido(ruta, volumen, bucle)
    protected fun objetoPorNombre(nombre: String): Entidad = Entidad(Nativo.objetoPorNombre(nombre))
    protected fun objetoPorEtiqueta(etiqueta: String): Entidad = Entidad(Nativo.objetoPorEtiqueta(etiqueta))
}
)KOTLIN";

}  // namespace SdkKotlinEmbebido

#endif  // SDK_KOTLIN_EMBEBIDO_H
