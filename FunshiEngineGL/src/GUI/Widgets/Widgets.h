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
#ifndef GUI_WIDGETS_WIDGETS_H
#define GUI_WIDGETS_WIDGETS_H

// Controles compartidos del Inspector, para que todos los paneles se vean
// iguales: una columna de etiquetas a la izquierda y el valor a la derecha,
// vectores en una sola fila con X/Y/Z de colores y cada componente en una
// caja con su cabecera. Solo necesitan el contexto de ImGui (se prueban sin
// ventana, ver tests/WidgetsTests.cpp).

#include <cstdint>
#include <string>
#include <imgui.h>

namespace Widgets {

// Estado de una edicion: cambio en este cuadro, empezo (se activo el campo) o
// termino (se solto despues de cambiar). Con empezo/termino un panel arma un
// solo comando de deshacer por arrastre, no uno por cuadro.
struct Edicion {
    bool cambio = false;
    bool empezo = false;
    bool termino = false;
    Edicion& operator|=(const Edicion& otra) {
        cambio = cambio || otra.cambio;
        empezo = empezo || otra.empezo;
        termino = termino || otra.termino;
        return *this;
    }
    explicit operator bool() const { return cambio; }
};

// Contador global de ediciones disparadas por controles de Widgets (casillas,
// campos numericos, combos, ejes, colores, etc.). El Inspector lo lee antes y
// despues de dibujar cada panel para marcar automaticamente el objeto como
// modificado (dirty) y no perder cambios al guardar o cambiar de escena.
std::uint64_t contadorEdiciones() noexcept;
void notificarEdicion() noexcept;
void fijarFuenteTitulo(ImFont* fuente);
// Fuente de los titulos (negrita); la actual si no se fijo ninguna.
ImFont* fuenteNegrita();

// Grises neutros del Inspector: fondo del panel, cajas, campos y botones. El
// azul del acento queda para las casillas, la seleccion y el foco. Se derivan
// del tema vigente: con texto claro (tema oscuro) son grises oscuros y con
// texto oscuro (tema claro), grises claros.
struct Paleta {
    ImVec4 ventana;
    ImVec4 caja;
    ImVec4 cabecera;
    ImVec4 cabeceraEncima;
    ImVec4 borde;
    ImVec4 campo;
    ImVec4 campoEncima;
    ImVec4 campoActivo;
    ImVec4 bordeCampo;
    ImVec4 boton;
    ImVec4 botonEncima;
};
Paleta paleta();

// Aplica la paleta y las medidas compactas del Inspector (filas mas bajas,
// campos con borde). Se llama ANTES de ImGui::Begin de la ventana, porque el
// fondo y el margen de la ventana se toman al abrirla, y se cierra con
// terminarEstilo() despues de ImGui::End. Admite anidamiento (p. ej. un modal
// abierto dentro de un panel ya estilizado).
void comenzarEstilo();
void terminarEstilo();

// Color de fondo de las franjas fijas (barra de menu y barra de estado),
// adaptado automaticamente a tema oscuro y claro.
ImVec4 colorBarraFija();

// Ventana modal estandar: centrada en el viewport, con la paleta neutra del
// editor y PopupBg igual al fondo de ventana. Si devuelve true, cerrar con
// terminarModal(); si devuelve false, el estilo ya queda restaurado.
// Con AlwaysAutoResize el ancho queda fijo (tamanoInicial.x, o el estandar)
// y solo el alto se ajusta: los campos llegan al borde derecho y, ajustando
// tambien el ancho, la ventana creceria sin fin hacia la derecha.
float anchoModalEstandar();
bool comenzarModal(const char* titulo, bool* abierto = nullptr,
                   ImGuiWindowFlags flags = ImGuiWindowFlags_AlwaysAutoResize |
                                            ImGuiWindowFlags_NoSavedSettings,
                   const ImVec2& tamanoInicial = ImVec2(0.0f, 0.0f));
void terminarModal();

// Lado de los iconos de las cabeceras de las cajas.
float ladoIconoCabecera();

// Color de cada eje: 0 = X (rojo), 1 = Y (verde), 2 = Z (azul). En el modo
// blanco y negro devuelve tres grises distinguibles.
ImU32 colorEje(int eje);

// Proporcion del ancho que ocupa la columna de etiquetas.
constexpr float kProporcionEtiqueta = 0.38f;

// Borde derecho del contenido: el de la caja abierta o el de la ventana.
float bordeDerecho();

// Ancho de la columna de etiquetas en la fila actual.
float anchoEtiqueta();

// Dibuja la etiqueta de una fila (recortada con "..." si no entra, con el
// texto completo en el tooltip) y deja el cursor al inicio de la columna del
// valor. Lo que se dibuje despues debe usar anchoValor().
void etiqueta(const char* texto);

// Ancho que queda desde el cursor hasta el borde derecho.
float anchoValor();

// Filas listas: etiqueta + control. En campoVector y campoObjeto, texto
// nullptr dibuja solo el valor desde el cursor (para filas con su propia
// etiqueta, como los campos de un script).
Edicion campoFloat(const char* texto, float* valor, float paso = 0.05f, float minimo = 0.0f,
                   float maximo = 0.0f, const char* formato = "%.2f");
Edicion campoVector(const char* texto, float* valores, int componentes, float paso = 0.05f,
                    float minimo = 0.0f, float maximo = 0.0f, const char* formato = "%.2f");
inline Edicion campoVector3(const char* texto, float valores[3], float paso = 0.05f,
                            float minimo = 0.0f, float maximo = 0.0f,
                            const char* formato = "%.2f") {
    return campoVector(texto, valores, 3, paso, minimo, maximo, formato);
}
inline Edicion campoVector2(const char* texto, float valores[2], float paso = 0.05f,
                            float minimo = 0.0f, float maximo = 0.0f,
                            const char* formato = "%.2f") {
    return campoVector(texto, valores, 2, paso, minimo, maximo, formato);
}
bool casilla(const char* texto, bool* valor);
// Tres casillas X/Y/Z en una fila (por ejemplo, bloqueos de ejes).
bool ejesBool(const char* texto, bool* x, bool* y, bool* z);
// Fila con un entero que se arrastra o se escribe.
Edicion campoEntero(const char* texto, int* valor, float paso = 0.1f, int minimo = 0, int maximo = 0);
// Deslizador como en Unity: la barra ocupa el valor y el numero va en su
// propio campo a la derecha, asi la manija nunca tapa la cifra.
Edicion campoDeslizador(const char* texto, float* valor, float minimo, float maximo,
                        const char* formato = "%.2f", int banderas = 0);
// Igual que campoDeslizador, para enteros.
Edicion campoDeslizadorEntero(const char* texto, int* valor, int minimo, int maximo,
                              const char* formato = "%d");
// Fila con un minimo y un maximo lado a lado (por ejemplo, vida minima y
// maxima). El maximo no baja del minimo.
Edicion campoRango(const char* texto, float* minimo, float* maximo, float paso = 0.05f,
                   float limiteBajo = 0.0f, float limiteAlto = 0.0f, const char* formato = "%.2f");
// Fila con un desplegable de opciones fijas.
bool campoCombo(const char* texto, int* actual, const char* const* opciones, int cantidad);
// Fila con un campo de texto a todo el ancho del valor. Devuelve el resultado
// de InputText (true en cada tecla, o con Enter si se pasa esa bandera).
bool campoTexto(const char* texto, char* buffer, size_t tamano, int banderas = 0);
// Fila con un campo de texto multilinea editable sobre un std::string.
bool campoTextoMultilinea(const char* texto, std::string& valor, float alto = 0.0f);
// Barra de progreso redondeada con fondo de campo y relleno del acento.
// ancho <= 0 ocupa el ancho disponible.
void barraProgreso(float fraccion, const char* texto = nullptr, float ancho = -1.0f);
// Texto de ayuda en gris, a todo el ancho de la caja y con salto de linea.
void nota(const char* formato, ...) IM_FMTARGS(1);
// Texto gris que empieza en la columna del valor y se ajusta al borde derecho
// de la caja (para aclaraciones debajo de un campo).
void notaValor(const char* texto);

// Texto de solo lectura seleccionable (arrastre, doble clic, Ctrl+A, Ctrl+C
// y menu contextual para copiar). Si fondoTransparente es true se integra como
// texto plano sin marco.
void textoSeleccionable(const char* id, const std::string& texto,
                        float ancho = -1.0f, bool fondoTransparente = true,
                        const ImVec4* colorTexto = nullptr);

// Texto multilinea de solo lectura seleccionable con scroll, Ctrl+A/Ctrl+C y
// menu contextual para copiar. Si tamano.y <= 0 ajusta el alto al contenido
// hasta maxAlto.
void textoMultilineaSeleccionable(const char* id, const std::string& texto,
                                  const ImVec2& tamano = ImVec2(-1.0f, 0.0f),
                                  bool fondoTransparente = false,
                                  const ImVec4* colorTexto = nullptr,
                                  float maxAlto = 240.0f);

// Muestra de color y, si conHex, su valor hexadecimal editable al lado; al
// hacer clic en la muestra se abre el selector.
Edicion campoColor(const char* texto, float* rgb, bool conHex = true);

// Igual que campoColor con canal alfa (RGBA); la muestra deja ver el alfa.
Edicion campoColor4(const char* texto, float* rgba, bool conHex = true);

// Fila de botones que se reparten el ancho de la caja. Devuelve el indice del
// boton apretado o -1. deshabilitado deja todos grises.
int filaBotones(const char* const* textos, int cantidad, bool deshabilitado = false);

// Botones que se reparten el ancho de la caja y funcionan como una sola
// opcion (por ejemplo, los modos de un pincel). elegido = -1 deja ninguno
// resaltado. columnas = 0 los pone todos en una fila. Devuelve true el cuadro
// en que se apreta uno, con su indice en elegido.
bool segmentado(const char* const* textos, int cantidad, int* elegido, int columnas = 0,
                float ancho = 0.0f);

// Referencia a un asset u objeto: un campo hundido con icono y nombre, o
// "nombreVacio" en gris si no hay nada, y un boton redondo para elegir de una
// lista.
// Al volver, el ultimo item es el campo: el panel puede llamar a
// BeginDragDropTarget() para aceptar lo que se suelte encima.
struct CampoObjeto {
    const char* nombre = nullptr;      // nullptr o "" = vacio
    const char* nombreVacio = "";      // por ejemplo "Ninguno (Modelo)"
    const char* detalle = nullptr;     // tooltip (ruta completa)
    ImTextureID icono = ImTextureID_Invalid;
};
struct AccionCampoObjeto {
    bool elegir = false;   // se apreto el boton de la derecha
    bool doble = false;    // doble clic sobre el campo
};
AccionCampoObjeto campoObjeto(const char* texto, const CampoObjeto& campo);

// Subgrupo plegable dentro de una caja. Si devuelve true, cerrar con
// terminarSeccion().
bool seccion(const char* titulo, bool abiertaPorDefecto = false);
void terminarSeccion();

// Boton centrado y ancho (por ejemplo "Agregar componente").
bool botonAncho(const char* texto);

// Bloque cuadrado con el icono del objeto, del alto de dos filas, para la
// cabecera del Inspector. Deja el cursor a su derecha, en la primera fila.
void bloqueIcono(ImTextureID icono);

// Caja de un componente: cabecera con flecha, icono, casilla de activo
// opcional, titulo en negrita y menu (tres puntos) a la derecha, y debajo el
// contenido con fondo y borde. Despues de comenzarCaja el ultimo item es la
// cabecera, asi el panel puede colgarle el menu contextual y el arrastre
// igual que a un CollapsingHeader. Siempre cerrar con terminarCaja(), este
// abierta o no.
struct OpcionesCaja {
    ImTextureID icono = ImTextureID_Invalid;
    bool* activo = nullptr;          // nullptr = sin casilla
    bool abiertaPorDefecto = true;
    bool forzarAbierta = false;      // abre la caja en este cuadro
    // Estira el fondo hasta abajo de la ventana: en un panel con una sola
    // caja (Jerarquia, Proyecto) no queda una franja vacia debajo.
    bool hastaAbajo = false;
    // Sin el menu de tres puntos (cajas sin acciones, como las del menu de
    // inicio).
    bool sinMenu = false;
};
struct ResultadoCaja {
    bool abierta = false;
    bool abrirMenu = false;          // clic en los tres puntos
    bool cambioActivo = false;       // se toco la casilla
};
ResultadoCaja comenzarCaja(const char* titulo, const char* id, const OpcionesCaja& opciones = {});
void terminarCaja();

// ---------------------------------------------------------------------------
// Controles de los demas paneles (Jerarquia, Proyecto, Contenido, Consola y
// barras), con los mismos grises que el Inspector.
// ---------------------------------------------------------------------------

// Pestanas de las ventanas acopladas: grises, con una linea fina del acento
// arriba de la activa, sin el boton de menu del nodo y con la cruz de cerrar
// solo al pasar el mouse. Va alrededor del DockSpace, que es donde ImGui
// dibuja las pestanas.
void comenzarEstiloPestanas();
void terminarEstiloPestanas();

// Banderas de los nodos del DockSpace que acompanan a ese estilo.
int banderasNodosDock();

// Franja gris arriba de un panel, de borde a borde, con sus controles (boton
// "+", buscador, ...). Se llama justo despues de Begin.
void comenzarBarraPanel();
void terminarBarraPanel();

// Campo de busqueda con una lupa dibujada a la izquierda y la pista en gris.
// ancho <= 0 ocupa lo que queda de la fila. Devuelve true si cambio el texto.
bool campoBuscar(const char* id, char* buffer, size_t tamano, float ancho = 0.0f,
                 const char* pista = nullptr);

// Boton "+" con una flechita que indica que abre un menu.
bool botonMas(const char* id, const char* ayuda = nullptr);

// Boton cuadrado del alto de una fila con un icono centrado.
bool botonIcono(const char* id, ImTextureID icono, const char* ayuda = nullptr);

// Grupo de botones pegados (Mover|Rotar|Escalar, Registro|Terminal, ...),
// grises y con el acento en el elegido. Cada boton puede tener icono, texto o
// los dos.
struct Segmento {
    ImTextureID icono = ImTextureID_Invalid;
    const char* texto = nullptr;
    const char* ayuda = nullptr;
};
// Una sola opcion: devuelve true al elegir otra, con su indice en elegido.
bool grupoSegmentado(const char* id, const Segmento* segmentos, int cantidad, int* elegido);
// Ancho que ocupa un grupo segmentado (para centrarlo o alinearlo a la derecha).
float anchoGrupo(const Segmento* segmentos, int cantidad);
// Interruptores independientes (Grilla|Gizmos): devuelve el indice del que se
// apreto en este cuadro o -1; el panel cambia su estado.
int grupoInterruptores(const char* id, const Segmento* segmentos, int cantidad,
                       const bool* activos);

// Filas de las listas (Jerarquia y carpetas de Proyecto): alto comun, fondo
// de seleccion (acento suave con una marca a la izquierda) y contenido (icono
// chico, texto y un dato en gris a la derecha, por ejemplo la cantidad).
float altoFila();
void fondoFila(const ImVec2& minimo, const ImVec2& maximo, bool seleccionada, bool encima);
void contenidoFila(const ImVec2& inicio, float alto, ImTextureID icono, const char* texto,
                   const char* extra, float derecha);

// Ruta como migas en una caja hundida, con un icono de carpeta al principio.
// La ultima parte va en blanco; las anteriores en gris y se pueden apretar.
// Devuelve el indice de la parte apretada o -1.
int migas(const char* id, const char* const* partes, int cantidad, ImTextureID icono,
          float ancho);

// Tarjeta del panel Contenido: caja con el icono arriba, el nombre y el tipo
// en gris. Solo dibuja; el elemento (boton invisible) lo pone el panel.
// abierto/activo marcan los archivos actualmente abiertos en el editor.
void tarjeta(const ImVec2& minimo, const ImVec2& maximo, ImTextureID icono, const char* nombre,
             const char* tipo, bool seleccionada, bool encima, bool abierto = false,
             bool activo = false);

// Menus desplegables redondeados, con fondo gris y filas con aire. Va
// alrededor de la barra de menus (y de cualquier menu contextual).
void comenzarEstiloMenus();
void terminarEstiloMenus();
// Opcion de un menu: icono (o la marca si esta tildada), texto y el atajo en
// una pastilla gris a la derecha. Deshabilitada se ve atenuada. Devuelve true
// al elegirla (y el menu se cierra).
bool opcionMenu(const char* texto, ImTextureID icono = ImTextureID_Invalid,
                const char* atajo = nullptr, bool marcada = false, bool habilitada = true);

// Boton principal: fondo del acento y texto blanco, para la accion que se
// espera en la pantalla (Iniciar estudio, Crear proyecto). Ancho 0 = todo el
// ancho disponible.
bool botonPrincipal(const char* texto, const ImVec2& tamano);
// Fila grande del menu de inicio: icono, titulo, descripcion en gris y una
// flecha a la derecha. Ocupa todo el ancho disponible.
bool filaMenu(const char* id, ImTextureID icono, const char* titulo, const char* descripcion);
// Tarjeta para elegir entre opciones grandes (2D / 3D): zona de imagen arriba,
// titulo en negrita y texto envuelto. La elegida lleva borde del acento y una
// tilde. La imagen va centrada en su zona; sin imagen, la zona queda libre y
// quien llama puede dibujar en ella (el rectangulo de la tarjeta es el del
// ultimo item; la zona de imagen es su mitad de arriba).
bool tarjetaOpcion(const char* id, const ImVec2& tamano, const char* titulo, const char* texto,
                   bool elegida, ImTextureID imagen = ImTextureID_Invalid);

// Simbolo de nivel de un mensaje: circulo de color con una letra (i, !, x).
enum class Nivel { Info = 0, Aviso = 1, Error = 2 };
ImU32 colorNivel(Nivel nivel);
void simboloNivel(ImDrawList* lista, const ImVec2& centro, Nivel nivel, float radio);
// Color del texto de un mensaje: rojizo para errores, ambar para avisos y el
// normal para la informacion.
ImU32 colorTextoNivel(Nivel nivel);
// Tres botones pegados (informacion, avisos, errores) con su simbolo y la
// cantidad. El apagado se ve atenuado. Devuelve el que se apreto o -1.
int filtrosNivel(const char* id, const int* cantidades, const bool* activos);
// Insignia redonda con un numero (mensajes repetidos), alineada a la derecha.
void insigniaCantidad(ImDrawList* lista, float derecha, float centroY, int cantidad);

}  // namespace Widgets

#endif
