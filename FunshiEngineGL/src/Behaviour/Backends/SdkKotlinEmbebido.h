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

object Escenas {
    // Pasa a la escena (nombre o id) al terminar el frame. Solo vale el
    // primer pedido de cada frame.
    fun cargar(nombre: String): Boolean = Nativo.cargarEscena(nombre)
    fun cargar(nombre: String, entidad: Entidad): Boolean =
        entidad.valida && llevar(entidad) && cargar(nombre)
    fun cargar(nombre: String, handle: Long): Boolean =
        handle != 0L && llevar(handle) && cargar(nombre)
    // Por posicion en la lista de escenas del proyecto.
    fun cargarIndice(indice: Int): Boolean = Escena.cargar(indice)
    fun cargarIndice(indice: Int, entidad: Entidad): Boolean =
        entidad.valida && llevar(entidad) && cargarIndice(indice)
    fun cargarIndice(indice: Int, handle: Long): Boolean =
        handle != 0L && llevar(handle) && cargarIndice(indice)
    // Marca una instancia (y sus hijos) para llevarla en el proximo cambio de escena.
    fun llevar(entidad: Entidad): Boolean = entidad.valida && Escena.llevar(entidad.handle)
    fun llevar(handle: Long): Boolean = Escena.llevar(handle)
    // Marca o desmarca una instancia para que sobreviva a todos los cambios de escena.
    fun mantenerEntreEscenas(entidad: Entidad, mantener: Boolean = true): Boolean =
        entidad.valida && Escena.mantenerEntreEscenas(entidad.handle, mantener)
    fun mantenerEntreEscenas(handle: Long, mantener: Boolean = true): Boolean =
        Escena.mantenerEntreEscenas(handle, mantener)
    fun mantenerUnico(entidad: Entidad, clave: String): Boolean =
        entidad.valida && Escena.mantenerUnico(entidad.handle, clave)
    fun mantenerUnico(handle: Long, clave: String): Boolean =
        Escena.mantenerUnico(handle, clave)
    fun esPersistente(entidad: Entidad): Boolean =
        entidad.valida && Escena.esPersistente(entidad.handle)
    fun esPersistente(handle: Long): Boolean = Escena.esPersistente(handle)
    // Vuelve a cargar la escena abierta desde el principio.
    fun recargar(): Boolean = Escena.recargar()
    fun actual(): String = Nativo.escenaActual() ?: ""
    fun actualId(): String = Escena.actualId()
    fun actualIndice(): Int = Escena.actualIndice()
    fun cantidad(): Int = Nativo.cantidadEscenas()
    fun nombre(indice: Int): String = Nativo.nombreEscena(indice) ?: ""
    fun nombres(): List<String> = (0 until cantidad()).map { nombre(it) }
    fun existe(nombreOId: String): Boolean = Escena.existe(nombreOId)

    // La escena nueva esta abierta y todos sus scripts pasaron por iniciar
    // (tambien al entrar en Play). anterior es "" al entrar en Play. Los
    // oyentes son del script: se quitan solos al detenerlo o recargarlo.
    fun alCargarEscena(f: (escena: String, anterior: String) -> Unit): Int =
        Escena.alCargar { escena, anterior -> f(escena, anterior) }
    // Se deja la escena; llega antes de detener sus scripts.
    fun alDescargarEscena(f: (escena: String, siguiente: String) -> Unit): Int =
        Escena.alDescargar { escena, siguiente -> f(escena, siguiente) }
    fun quitarOyente(id: Int): Boolean = Escena.quitarOyente(id)

    // Propiedades de la escena abierta. Colores de 0 a 1 como (r, g, b).
    fun luzAmbiente(): Triple<Float, Float, Float> =
        Triple(Nativo.luzAmbiente(0), Nativo.luzAmbiente(1), Nativo.luzAmbiente(2))
    fun fijarLuzAmbiente(r: Float, g: Float, b: Float) = Nativo.fijarLuzAmbiente(r, g, b)
    fun nieblaActiva(): Boolean = Nativo.nieblaActiva()
    fun fijarNieblaActiva(activa: Boolean) = Nativo.fijarNieblaActiva(activa)
    fun colorNiebla(): Triple<Float, Float, Float> =
        Triple(Nativo.colorNiebla(0), Nativo.colorNiebla(1), Nativo.colorNiebla(2))
    fun fijarColorNiebla(r: Float, g: Float, b: Float) = Nativo.fijarColorNiebla(r, g, b)
    // Donde empieza la niebla y donde ya tapa todo, medido desde la camara.
    fun distanciaNiebla(): Pair<Float, Float> = Pair(Nativo.nieblaInicio(), Nativo.nieblaFin())
    fun fijarDistanciaNiebla(inicio: Float, fin: Float) = Nativo.fijarDistanciaNiebla(inicio, fin)
}

// Tareas del script: trabajo en otro hilo, vuelta al hilo principal y
// esperas. Todo se cancela al detener o recargar el script y al cambiar de
// escena. En el trabajo no se usan Entidad, Input ni Escenas (no hacen
// nada): se calcula y el resultado llega a alTerminar, en el hilo principal.
//
//   Tareas.enSegundoPlano({ buscarCamino(destino) }) { ruta -> seguir(ruta) }
object Tareas {
    fun <T> enSegundoPlano(trabajo: () -> T, alTerminar: (T) -> Unit = {}): Int {
        val resultado = java.util.concurrent.atomic.AtomicReference<Any?>()
        return Nativo.tareaEnSegundoPlano(
            Runnable { resultado.set(trabajo()) },
            Runnable {
                @Suppress("UNCHECKED_CAST")
                alTerminar(resultado.get() as T)
            })
    }
    // Corre en el hilo principal antes del proximo actualizar; se puede
    // llamar desde un trabajo en segundo plano.
    fun enHiloPrincipal(funcion: () -> Unit): Int = Nativo.tareaEnHiloPrincipal(Runnable { funcion() })
    // Pasados esos segundos de juego (la pausa no cuenta).
    fun despues(segundos: Float, funcion: () -> Unit): Int =
        Nativo.tareaDespues(segundos, Runnable { funcion() })
    fun cancelar(id: Int): Boolean = Nativo.tareaCancelar(id)
    // Dentro de un trabajo largo: true si se cancelo, para cortar antes.
    fun cancelada(): Boolean = Nativo.tareaCancelada()
    fun esHiloPrincipal(): Boolean = Nativo.esHiloPrincipal()
}

// Datos de la partida: se usa la clase Partida del SDK (la misma que en Java).
// Pasan de una escena a otra y se borran al detener el juego:
//
//   Partida.fijar("vidas", 3)
//   val vidas = Partida.numero("vidas", 3.0).toInt()
//
// Red: se usa la clase Red del SDK (la misma que en Java) con lambdas:
//
//   Red.iniciarServidor(7777)
//   Red.alRecibir("disparo") { jugador, m -> val x = m.real() }
//   Red.enviarATodos("disparo", EscritorMensaje().real(x), Red.EN_ORDEN)

abstract class ScriptFunshi : Comportamiento {
    override fun iniciar(objeto: Long) {
        iniciar(Entidad(objeto))
    }

    override fun alActivar(objeto: Long) {
        alActivar(Entidad(objeto))
    }

    override fun alDesactivar(objeto: Long) {
        alDesactivar(Entidad(objeto))
    }

    override fun actualizar(objeto: Long, deltaTime: Double) {
        actualizar(Entidad(objeto), deltaTime.toFloat())
    }

    override fun detener(objeto: Long) {
        detener(Entidad(objeto))
    }

    open fun iniciar(objeto: Entidad) {}
    open fun alActivar(objeto: Entidad) {}
    open fun alDesactivar(objeto: Entidad) {}
    open fun actualizar(objeto: Entidad, dt: Float) {}
    open fun detener(objeto: Entidad) {}

    protected fun imprimir(texto: String) = Nativo.imprimir(texto)
    protected fun reproducirSonido(ruta: String, volumen: Float = 1f, bucle: Boolean = false): Int =
        Nativo.reproducirSonido(ruta, volumen, bucle)
    protected fun reproducirMusica(ruta: String, volumen: Float = 1f, fundido: Float = 0f, bucle: Boolean = false): Boolean =
        Nativo.reproducirMusicaBucle(ruta, volumen, fundido, bucle)
    protected fun musicaActual(): String = Nativo.musicaActual() ?: ""
    protected fun musicaSonando(): Boolean = Nativo.musicaSonando()
    protected fun fijarEfectoPantalla(nombre: String, intensidad: Float, segundos: Float = 0f): Boolean =
        Nativo.fijarEfectoPantalla(nombre, intensidad, segundos)
    protected fun efectoPantalla(nombre: String): Float = Nativo.efectoPantalla(nombre)
    protected fun fijarParametroEfectoPantalla(nombre: String, indice: Int, valor: Float): Boolean =
        Nativo.fijarParametroEfectoPantalla(nombre, indice, valor)
    protected fun quitarEfectosPantalla() = Nativo.quitarEfectosPantalla()
    // Capas, cuerpos dormidos y calidad (v29). raycastCapas da la distancia o -1.
    protected fun raycastCapas(ox: Float, oy: Float, oz: Float, dx: Float, dy: Float, dz: Float,
                               alcance: Float, mascara: Int): Float =
        Nativo.raycastCapas(ox, oy, oz, dx, dy, dz, alcance, mascara)
    protected fun mascaraDeCapa(nombre: String): Int = Nativo.mascaraDeCapa(nombre)
    protected fun cuerpoDormido(objeto: Entidad): Boolean = Nativo.cuerpoDormido(objeto.handle)
    protected fun despertarCuerpo(objeto: Entidad): Boolean = Nativo.despertarCuerpo(objeto.handle)
    protected fun calidadPerfil(): String = Nativo.calidadPerfil() ?: "personalizado"
    protected fun calidadFijarPerfil(perfil: String): Boolean = Nativo.calidadFijarPerfil(perfil)
    protected fun objetoPorNombre(nombre: String): Entidad = Entidad(Nativo.objetoPorNombre(nombre))
    protected fun objetoActivoPorNombre(nombre: String): Entidad = Entidad(Nativo.objetoActivoPorNombre(nombre))
    protected fun objetosPorNombre(nombre: String): List<Entidad> =
        Nativo.objetosPorNombre(nombre).map { Entidad(it) }
    protected fun objetoPorEtiqueta(etiqueta: String): Entidad = Entidad(Nativo.objetoPorEtiqueta(etiqueta))
}

// ============================================================================
// Kotlin UI Declarativa (InterfazKotlin DSL -> reconciliacion a LienzoUI)
// Ligera, reactiva y multiplataforma (Linux, Windows y Android).
// ============================================================================

enum class AnclaUI(val codigo: Int) {
    ArribaIzquierda(0),
    ArribaCentro(1),
    ArribaDerecha(2),
    MedioIzquierda(3),
    Centro(4),
    MedioDerecha(5),
    AbajoIzquierda(6),
    AbajoCentro(7),
    AbajoDerecha(8)
}

enum class AlineacionUI(val codigo: Int) {
    Izquierda(0),
    Centro(1),
    Derecha(2)
}

data class ColorUI(
    val r: Float = 1f,
    val g: Float = 1f,
    val b: Float = 1f,
    val a: Float = 1f
)

class EstadoUI<T>(inicial: T, private val alCambiar: () -> Unit) {
    private var _valor: T = inicial
    var valor: T
        get() = _valor
        set(nuevo) {
            if (_valor != nuevo) {
                _valor = nuevo
                alCambiar()
            }
        }
}

data class WidgetKotlin(
    val id: String,
    val tipo: Int,
    val ancla: Int,
    val x: Float,
    val y: Float,
    val ancho: Float,
    val alto: Float,
    val color: ColorUI,
    val colorTexto: ColorUI,
    val texto: String = "",
    val rutaTextura: String = "",
    val tamanoTexto: Float = 18f,
    val visible: Boolean = true,
    val alineacion: Int = 0,
    val ajustarLinea: Boolean = false
)

class ConstructorUI(
    val anchoPantalla: Float,
    val altoPantalla: Float
) {
    private val widgets = mutableListOf<WidgetKotlin>()
    private val callbacksClick = mutableMapOf<String, () -> Unit>()
    private val callbacksHover = mutableMapOf<String, () -> Unit>()

    private data class ContextoContenedor(
        var x: Float,
        var y: Float,
        val ancla: AnclaUI,
        val horizontal: Boolean,
        val espaciado: Float,
        val padding: Float
    )
    private val pila = mutableListOf<ContextoContenedor>()

    private fun posEfectiva(x: Float, y: Float, ancla: AnclaUI): Triple<Float, Float, AnclaUI> {
        if (pila.isEmpty()) return Triple(x, y, ancla)
        val top = pila.last()
        return Triple(top.x + x, top.y + y, top.ancla)
    }

    private fun avanzarCursor(ancho: Float, alto: Float) {
        if (pila.isEmpty()) return
        val top = pila.last()
        if (top.horizontal) {
            top.x += ancho + top.espaciado
        } else {
            top.y += alto + top.espaciado
        }
    }

    fun panel(
        id: String,
        ancla: AnclaUI = AnclaUI.ArribaIzquierda,
        x: Float = 0f,
        y: Float = 0f,
        ancho: Float = 300f,
        alto: Float = 200f,
        color: ColorUI = ColorUI(0.1f, 0.11f, 0.14f, 0.9f),
        visible: Boolean = true,
        bloque: (ConstructorUI.() -> Unit)? = null
    ) {
        val (px, py, anc) = posEfectiva(x, y, ancla)
        widgets.add(WidgetKotlin(id, 0, anc.codigo, px, py, ancho, alto, color, ColorUI(), "", "", 18f, visible, 0, false))
        if (bloque != null) {
            pila.add(ContextoContenedor(px, py, anc, false, 6f, 0f))
            this.bloque()
            pila.removeAt(pila.lastIndex)
        }
        avanzarCursor(ancho, alto)
    }

    fun columna(
        x: Float = 0f,
        y: Float = 0f,
        padding: Float = 8f,
        espaciado: Float = 6f,
        ancla: AnclaUI = AnclaUI.ArribaIzquierda,
        bloque: ConstructorUI.() -> Unit
    ) {
        val (px, py, anc) = posEfectiva(x, y, ancla)
        val ctx = ContextoContenedor(px + padding, py + padding, anc, false, espaciado, padding)
        pila.add(ctx)
        this.bloque()
        pila.removeAt(pila.lastIndex)
    }

    fun fila(
        x: Float = 0f,
        y: Float = 0f,
        espaciado: Float = 8f,
        altoFila: Float = 32f,
        ancla: AnclaUI = AnclaUI.ArribaIzquierda,
        bloque: ConstructorUI.() -> Unit
    ) {
        val (px, py, anc) = posEfectiva(x, y, ancla)
        val ctx = ContextoContenedor(px, py, anc, true, espaciado, 0f)
        pila.add(ctx)
        this.bloque()
        pila.removeAt(pila.lastIndex)
        avanzarCursor(0f, altoFila)
    }

    fun etiqueta(
        id: String,
        texto: String,
        x: Float = 0f,
        y: Float = 0f,
        ancho: Float = 220f,
        alto: Float = 28f,
        tamanoTexto: Float = 18f,
        colorTexto: ColorUI = ColorUI(1f, 1f, 1f, 1f),
        ancla: AnclaUI = AnclaUI.ArribaIzquierda,
        alineacion: AlineacionUI = AlineacionUI.Izquierda,
        ajustarLinea: Boolean = false,
        visible: Boolean = true
    ) {
        val (px, py, anc) = posEfectiva(x, y, ancla)
        widgets.add(WidgetKotlin(id, 1, anc.codigo, px, py, ancho, alto, ColorUI(0f, 0f, 0f, 0f), colorTexto, texto, "", tamanoTexto, visible, alineacion.codigo, ajustarLinea))
        avanzarCursor(ancho, alto)
    }

    fun boton(
        id: String,
        texto: String,
        x: Float = 0f,
        y: Float = 0f,
        ancho: Float = 140f,
        alto: Float = 36f,
        color: ColorUI = ColorUI(0.22f, 0.45f, 0.78f, 1f),
        colorTexto: ColorUI = ColorUI(1f, 1f, 1f, 1f),
        tamanoTexto: Float = 16f,
        ancla: AnclaUI = AnclaUI.ArribaIzquierda,
        visible: Boolean = true,
        alSobre: (() -> Unit)? = null,
        alPulsar: (() -> Unit)? = null
    ) {
        val (px, py, anc) = posEfectiva(x, y, ancla)
        widgets.add(WidgetKotlin(id, 3, anc.codigo, px, py, ancho, alto, color, colorTexto, texto, "", tamanoTexto, visible, AlineacionUI.Centro.codigo, false))
        if (alPulsar != null) callbacksClick[id] = alPulsar
        if (alSobre != null) callbacksHover[id] = alSobre
        avanzarCursor(ancho, alto)
    }

    fun imagen(
        id: String,
        rutaTextura: String,
        x: Float = 0f,
        y: Float = 0f,
        ancho: Float = 64f,
        alto: Float = 64f,
        color: ColorUI = ColorUI(1f, 1f, 1f, 1f),
        ancla: AnclaUI = AnclaUI.ArribaIzquierda,
        visible: Boolean = true
    ) {
        val (px, py, anc) = posEfectiva(x, y, ancla)
        widgets.add(WidgetKotlin(id, 2, anc.codigo, px, py, ancho, alto, color, ColorUI(), "", rutaTextura, 18f, visible, 0, false))
        avanzarCursor(ancho, alto)
    }

    fun ejecutarClick(id: String): Boolean {
        val cb = callbacksClick[id] ?: return false
        cb()
        return true
    }

    fun ejecutarHover(id: String): Boolean {
        val cb = callbacksHover[id] ?: return false
        cb()
        return true
    }

    private fun esc(s: String): String =
        s.replace("\\", "\\\\").replace("\"", "\\\"").replace("\n", "\\n").replace("\r", "")

    fun serializarWidgetsJson(): String {
        val sb = StringBuilder()
        sb.append("[")
        for (i in widgets.indices) {
            if (i > 0) sb.append(",")
            val w = widgets[i]
            sb.append("{")
            sb.append("\"id\":\"").append(esc(w.id)).append("\",")
            sb.append("\"tipo\":").append(w.tipo).append(",")
            sb.append("\"ancla\":").append(w.ancla).append(",")
            sb.append("\"x\":").append(w.x).append(",")
            sb.append("\"y\":").append(w.y).append(",")
            sb.append("\"w\":").append(w.ancho).append(",")
            sb.append("\"h\":").append(w.alto).append(",")
            sb.append("\"color\":[").append(w.color.r).append(",").append(w.color.g).append(",").append(w.color.b).append(",").append(w.color.a).append("],")
            sb.append("\"colorTexto\":[").append(w.colorTexto.r).append(",").append(w.colorTexto.g).append(",").append(w.colorTexto.b).append(",").append(w.colorTexto.a).append("],")
            sb.append("\"texto\":\"").append(esc(w.texto)).append("\",")
            sb.append("\"rutaTextura\":\"").append(esc(w.rutaTextura)).append("\",")
            sb.append("\"tamanoTexto\":").append(w.tamanoTexto).append(",")
            sb.append("\"visible\":").append(w.visible).append(",")
            sb.append("\"alineacion\":").append(w.alineacion).append(",")
            sb.append("\"ajustarLinea\":").append(w.ajustarLinea)
            sb.append("}")
        }
        sb.append("]")
        return sb.toString()
    }
}

abstract class InterfazKotlin {
    private var sucio: Boolean = true
    private var ultimoAncho: Float = -1f
    private var ultimoAlto: Float = -1f
    private var ultimoEstadoExterno: String = ""
    private var ultimoConstructor: ConstructorUI? = null
    private val cambiosEmitidos = mutableMapOf<String, String>()

    fun marcarSucio() { sucio = true }

    protected fun <T> estado(inicial: T): EstadoUI<T> = EstadoUI(inicial) { sucio = true }

    protected fun emitirEstado(clave: String, valorJson: String) {
        cambiosEmitidos[clave] = valorJson
    }

    protected fun estadoExternoJson(): String = ultimoEstadoExterno

    abstract fun construir(ui: ConstructorUI)

    fun sincronizarSiSucio(ancho: Float, alto: Float, estadoCompartidoJson: String): String? {
        if (!sucio && ancho == ultimoAncho && alto == ultimoAlto && estadoCompartidoJson == ultimoEstadoExterno) {
            return null
        }
        ultimoAncho = ancho
        ultimoAlto = alto
        ultimoEstadoExterno = estadoCompartidoJson
        sucio = false
        val ui = ConstructorUI(ancho, alto)
        construir(ui)
        ultimoConstructor = ui
        return ui.serializarWidgetsJson()
    }

    fun despacharEvento(idWidget: String, tipoEvento: String): Boolean {
        val ui = ultimoConstructor ?: return false
        return when (tipoEvento) {
            "click" -> ui.ejecutarClick(idWidget)
            "hover" -> ui.ejecutarHover(idWidget)
            else -> false
        }
    }

    fun extraerCambiosEstadoJson(): String {
        if (cambiosEmitidos.isEmpty()) return ""
        val sb = StringBuilder("{")
        var primero = true
        for ((k, v) in cambiosEmitidos) {
            if (!primero) sb.append(",")
            primero = false
            val ke = k.replace("\\", "\\\\").replace("\"", "\\\"")
            sb.append("\"").append(ke).append("\":").append(v)
        }
        sb.append("}")
        cambiosEmitidos.clear()
        return sb.toString()
    }
}
)KOTLIN";

}  // namespace SdkKotlinEmbebido

#endif  // SDK_KOTLIN_EMBEBIDO_H
