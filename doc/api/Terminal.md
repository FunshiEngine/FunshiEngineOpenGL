# Referencia de API — Terminal

**Español** · [English](Terminal.en.md) · [Português](Terminal.pt.md) · [Русский](Terminal.ru.md) · [Deutsch](Terminal.de.md) · [日本語](Terminal.ja.md)

Terminal integrada del editor. `TerminalSession` ejecuta una shell en un pseudoterminal (ConPTY en Windows, `openpty` en POSIX) y lee su salida en un hilo propio; `TerminalEmulator` interpreta las secuencias xterm/VT de esa salida sobre una rejilla de celdas y `TerminalUnicode` decodifica UTF-8 y calcula el ancho de cada carácter.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Terminal/BufferSalidaTerminal.h`](../../FunshiEngineGL/src/Terminal/BufferSalidaTerminal.h)

### `class BufferSalidaTerminal`

Salida de la terminal que todavía no se leyó, acotada a los últimos `maximo` bytes (1 MiB por defecto) en un anillo: con el búfer lleno, cada bloque nuevo pisa los bytes más viejos sin desplazar el resto. Al pasarse del máximo, el primer byte conservado es el que queda a `maximo` bytes del final; si los bytes que lo preceden son de continuación UTF-8 (`0x80`-`0xBF`), el corte retrocede sobre ellos, hasta `kRetrocesoMaximo` (3), y también se conservan.

| Función | Descripción |
|---|---|
| `explicit BufferSalidaTerminal(std::size_t maximo=kMaximoPorDefecto)` | Crea el búfer vacío con el máximo indicado (al menos 1); la capacidad del anillo lleno es `maximo` más `kRetrocesoMaximo`. No reserva memoria hasta el primer `agregar`. |
| `void agregar(const char * datos,std::size_t cantidad)` | Agrega `cantidad` bytes al final. Si lo guardado supera el máximo, descarta el principio según la regla del recorte; con el anillo lleno solo copia los bytes nuevos. |
| `std::string extraer()` | Devuelve lo guardado en orden y deja el búfer vacío; si el anillo creció por encima de 64 KiB, lo libera. |
| `std::size_t tamano() const` | Devuelve la cantidad de bytes guardados. |
| `bool vacio() const` | Indica si no hay bytes guardados. |
| `std::size_t maximo() const` | Devuelve la cantidad de bytes que se conservan al recortar. |
| `std::uint64_t bytesMovidos() const` | Devuelve los bytes copiados dentro del búfer al crecer, sin contar los que entran con `agregar` ni los que salen con `extraer`. |
| `void asegurarCapacidad(std::size_t necesaria)` | Hace crecer el anillo (duplicándolo, desde 4 KiB y hasta la capacidad) para que quepan `necesaria` bytes, dejando lo guardado al principio del anillo nuevo. |
| `char byteEn(std::uint64_t posicion) const` | Devuelve el byte de la posición absoluta `posicion` del flujo. |
| `void copiarDesde(std::uint64_t posicion,const char * datos,std::size_t cantidad)` | Copia `cantidad` bytes en el anillo a partir de la posición absoluta `posicion`, en uno o dos tramos. |

## [`Terminal/BufferSalidaTerminal.cpp`](../../FunshiEngineGL/src/Terminal/BufferSalidaTerminal.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `bool esContinuacionUtf8(char c)` | Indica si el byte es de continuación UTF-8 (`0x80`-`0xBF`). |

## [`Terminal/TerminalEmulator.h`](../../FunshiEngineGL/src/Terminal/TerminalEmulator.h)

### `class TerminalEmulator`

Emulador de terminal compatible con secuencias xterm/VT: interpreta los bytes de salida de una shell y mantiene la rejilla de celdas con sus atributos, el cursor, márgenes de desplazamiento, pantalla alternativa, historial de hasta 2000 líneas, salida sincronizada (DEC 2026) y los modos de cursor, pegado y ratón. Acumula las respuestas que deben enviarse de vuelta a la shell.

| Función | Descripción |
|---|---|
| `TerminalEmulator()` | Constructor: crea la rejilla con el tamaño inicial lleno de celdas vacías. |
| `void redimensionar(unsigned columnas,unsigned filas)` | Cambia el tamaño de la rejilla (acotado a 1–500 columnas y 1–300 filas) conservando el contenido de la esquina superior izquierda, también en la pantalla principal guardada; restablece los márgenes, descarta el cuadro sincronizado y acota los cursores. No hace nada si el tamaño no cambia. |
| `void procesar(const std::string & bytes)` | Procesa un bloque de bytes con una máquina de estados: escribe texto, ejecuta secuencias ESC (guardar y restaurar cursor, índices, reinicio `ESC c`, juegos de caracteres), CSI y OSC (terminadas por BEL o ST) e ignora el contenido de DCS, APC, PM y SOS. |
| `std::string tomarRespuestas()` | Devuelve y vacía las respuestas pendientes de enviar a la shell (informes de cursor, atributos de dispositivo, colores consultados). |
| `const std::vector<Celda> & celdas() const` | Devuelve la rejilla interna actual, siempre actualizada. |
| `const std::vector<Celda> & celdasVisibles() const` | Devuelve la rejilla que conviene dibujar: el último cuadro completo congelado mientras la salida sincronizada (DEC 2026) está activa, o la rejilla actual en otro caso. |
| `const std::deque<std::vector<Celda>> & historial() const` | Devuelve el historial de líneas desplazadas fuera de la pantalla principal. |
| `void limpiarHistorial()` | Borra el historial de líneas. |
| `unsigned columnas() const` | Devuelve la cantidad de columnas de la rejilla. |
| `unsigned filas() const` | Devuelve la cantidad de filas de la rejilla. |
| `unsigned cursorX() const` | Devuelve la columna del cursor. |
| `unsigned cursorY() const` | Devuelve la fila del cursor. |
| `bool cursorVisible() const` | Devuelve `true` si la aplicación dejó el cursor visible (modo DEC 25). |
| `FormaCursor formaCursor() const` | Devuelve la forma del cursor solicitada por la aplicación. |
| `bool enPantallaAlternativa() const` | Devuelve `true` si está activa la pantalla alternativa (modos 47, 1047 o 1049). |
| `bool cursorAplicacion() const` | Devuelve `true` si está activo el modo de cursor de aplicación (DECCKM), que cambia las secuencias que envían las flechas. |
| `bool pegadoCorchetes() const` | Devuelve `true` si está activo el pegado entre corchetes (modo 2004). |
| `int modoRaton() const` | Devuelve el modo de seguimiento del ratón activo (1000, 1002 o 1003), o 0 si está desactivado. |
| `bool ratonSgr() const` | Devuelve `true` si el ratón debe informarse con codificación SGR (modo 1006). |
| `bool salidaSincronizada() const` | Devuelve `true` si la salida sincronizada (DEC 2026) está activa. |
| `static void resolverColor256(int indice,std::uint8_t & r,std::uint8_t & g,std::uint8_t & b)` | Convierte un índice de la paleta de 256 colores en RGB: los 16 colores base, el cubo 6 × 6 × 6 y la rampa de 24 grises. |
| `Celda celdaConFondoActual() const` | Devuelve una celda vacía que conserva el color de fondo vigente, usada al borrar o desplazar. |
| `void reiniciarAtributos()` | Restablece los atributos de dibujo a sus valores por defecto. |
| `void guardarCursor()` | Guarda la posición del cursor y los atributos vigentes. |
| `void restaurarCursor()` | Restaura la posición del cursor (acotada a la rejilla) y los atributos guardados; no hace nada si no hay nada guardado. |
| `void poner(unsigned char byte)` | Procesa un byte de texto: completa secuencias UTF-8 de varios bytes, interpreta retorno de carro, saltos de línea, retroceso y tabulación cada 8 columnas, descarta otros controles y escribe los caracteres imprimibles, traduciendo el juego gráfico DEC si está activo. |
| `void escribirGrafico(const std::string & utf8)` | Escribe un glifo UTF-8 en la posición del cursor con los atributos vigentes: las marcas de ancho cero se anexan a la celda anterior y los glifos de ancho doble ocupan dos celdas. Ajusta el salto de línea automático y avanza el cursor. |
| `void limpiarMitadAncha(unsigned x,unsigned y)` | Si la celda (`x`, `y`) forma parte de un glifo de ancho doble, borra las dos mitades para no dejar medio glifo en la rejilla. |
| `void ajustarCursorEscritura(int anchoNecesario)` | Prepara el cursor para escribir un glifo de `anchoNecesario` columnas: si no entra, salta a la línea siguiente (desplazando si está en el margen inferior) o, sin ajuste automático, lo mantiene en el borde derecho. |
| `void ejecutarCsi(char final)` | Ejecuta una secuencia CSI según su carácter final: movimiento del cursor, borrado de pantalla y línea, inserción y eliminación de caracteres y líneas, desplazamientos, atributos SGR, informes de estado y de dispositivo, forma del cursor, tamaño de ventana, márgenes, modos privados (cursor, ajuste, visibilidad, pegado, ratón, salida sincronizada, pantalla alternativa) y guardar o restaurar el cursor. |
| `void ejecutarSgr(const std::string & cuerpo)` | Interpreta los parámetros de una secuencia SGR separados por `;` y `:`: reinicio, estilos de texto y su anulación, 16 colores normales y brillantes, 256 colores y color RGB en sus variantes con `;` y con `:`, y colores por defecto. |
| `void ejecutarOsc()` | Responde las consultas OSC 10 y 11 de color de primer plano y fondo con los colores por defecto del terminal; otras secuencias OSC se ignoran. |
| `void limpiarLinea(unsigned modo)` | Borra parte de la línea del cursor con el fondo vigente: desde el cursor hasta el final (modo 0), desde el inicio hasta el cursor (1) o la línea completa (2). |
| `void limpiarPantalla(unsigned modo)` | Borra parte de la pantalla con el fondo vigente: desde el cursor hasta el final (modo 0), desde el inicio hasta el cursor (1), la pantalla completa (2) o la pantalla y el historial (3). |
| `void borrarCaracteres(unsigned n)` | Borra `n` celdas a partir del cursor sin desplazar el resto, limpiando glifos de ancho doble afectados. |
| `void insertarCaracteres(unsigned n)` | Inserta `n` celdas vacías en el cursor desplazando el resto de la línea a la derecha; lo que sale por el borde se pierde. |
| `void eliminarCaracteres(unsigned n)` | Elimina `n` celdas en el cursor desplazando el resto de la línea a la izquierda y rellena el final con celdas vacías. |
| `void insertarLineas(unsigned n)` | Inserta `n` líneas vacías en la fila del cursor dentro de la región de desplazamiento, empujando hacia abajo las siguientes; no hace nada si el cursor está fuera de los márgenes. |
| `void eliminarLineas(unsigned n)` | Elimina `n` líneas en la fila del cursor dentro de la región de desplazamiento, subiendo las siguientes y rellenando abajo con líneas vacías; no hace nada si el cursor está fuera de los márgenes. |
| `void desplazarArriba(unsigned lineas)` | Desplaza hacia arriba la región de desplazamiento `lineas` veces rellenando abajo con líneas vacías; si la región es la pantalla principal completa, guarda las líneas que salen en el historial (máximo 2000). |
| `void desplazarAbajo(unsigned lineas)` | Desplaza hacia abajo la región de desplazamiento `lineas` veces rellenando arriba con líneas vacías. |
| `void indiceReverso()` | Ejecuta el índice reverso (`ESC M`): sube el cursor una fila o, si está en el margen superior, desplaza la región hacia abajo. |
| `unsigned indice(unsigned x,unsigned y) const` | Devuelve el índice lineal de la celda (`x`, `y`) en la rejilla, acotando las coordenadas al tamaño actual. |
| `unsigned parametro(std::size_t indice,unsigned defecto) const` | Devuelve el parámetro numérico `idx` de la secuencia CSI actual, o `defecto` si no existe o vale 0. |
| `std::vector<unsigned> parametros() const` | Devuelve los parámetros numéricos de la secuencia CSI actual separados por `;`, ignorando el prefijo privado (`?`, `>`, `<`, `=`) y los bytes intermedios finales. |

### `enum TerminalEmulator::FormaCursor`

Forma del cursor solicitada por la aplicación con DECSCUSR: `Bloque`, `Subrayado` o `Barra`.

### `struct TerminalEmulator::Celda`

Celda de la rejilla del terminal: texto UTF-8 del glifo, colores de primer plano y fondo (índice de 256 colores o RGB), atributos negrita, tenue, cursiva, subrayado, inverso y tachado, y si es la segunda mitad de un glifo de ancho doble.

### `enum TerminalEmulator::Estado`

Estado de la máquina que interpreta los bytes: texto, escape, escape con intermedio, CSI, OSC, DCS y APC, más los estados de escape dentro de OSC, DCS y APC para detectar el terminador ST.

### `struct TerminalEmulator::Atributos`

Atributos de dibujo vigentes que se aplican a cada carácter escrito: colores de primer plano y fondo (índice o RGB) y estilos de texto.

### `struct TerminalEmulator::CursorGuardado`

Posición del cursor y atributos guardados por DECSC o `CSI s`, con indicador de validez.

## [`Terminal/TerminalEmulator.cpp`](../../FunshiEngineGL/src/Terminal/TerminalEmulator.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `TerminalEmulator::Celda celdaVacia()` | Devuelve una celda vacía con los atributos por defecto (espacio, primer plano 7, sin fondo definido). |
| `std::string mapearGraficoDec(char c)` | Convierte un carácter del juego gráfico DEC Special Graphics en su glifo UTF-8 (esquinas y líneas de caja, `▒`, `◆`, `·`); los demás caracteres se devuelven sin cambios. |
| `std::vector<unsigned> dividirSubparametros(const std::string & token)` | Divide un parámetro SGR por `:` en subparámetros numéricos; los vacíos valen 0. |

## [`Terminal/TerminalSession.h`](../../FunshiEngineGL/src/Terminal/TerminalSession.h)

### `class TerminalSession`

Sesión de shell sobre un pseudoterminal: lanza la shell en el directorio indicado con `TERM=xterm-256color` y `COLORTERM=truecolor` (ConPTY con un Job Object en Windows, `openpty` y `fork` en POSIX), lee su salida en un hilo propio hacia un búfer protegido por mutex, permite escribir entrada, redimensionar y detenerla. Los detalles de plataforma están en `Impl`.

| Función | Descripción |
|---|---|
| `TerminalSession()` | Constructor: crea el estado interno de la sesión sin proceso en ejecución. |
| `~TerminalSession()` | Destructor: detiene la shell, espera al hilo lector y libera los recursos del pseudoterminal. |
| `TerminalSession(const TerminalSession &) = delete` | Constructor de copia eliminado: `TerminalSession` no se puede copiar. |
| `TerminalSession & operator =(const TerminalSession &) = delete` | Operador de asignación por copia eliminado: `TerminalSession` no se puede asignar. |
| `bool iniciar(const std::string & shell,const std::string & directorio,unsigned columnas,unsigned filas,std::string & error)` | Detiene cualquier sesión previa y lanza `shell` en `directorio` dentro de un pseudoterminal de `columnas` × `filas`, con el entorno de terminal configurado, y arranca el hilo lector. Devuelve `false` con el motivo en `error` si falta la shell o el directorio, este no existe o la creación del pseudoterminal o del proceso falla. |
| `bool escribir(const std::string & texto)` | Escribe el texto completo en la entrada del pseudoterminal tomando el mutex de control; en POSIX reintenta hasta 3 veces ante `EAGAIN` con esperas cortas e ignora `SIGPIPE`. Devuelve `false` si la sesión no está activa o la escritura falla. |
| `void redimensionar(unsigned columnas,unsigned filas)` | Cambia el tamaño del pseudoterminal (mínimo 1 × 1) con `ResizePseudoConsole` en Windows o `TIOCSWINSZ` en POSIX, bajo el mutex de control. |
| `std::string leerSalida()` | Devuelve y vacía la salida acumulada por el hilo lector (como máximo el último MiB), tomando el mutex de salida. |
| `bool estaActiva() const` | Devuelve `true` mientras la shell está en ejecución y su salida se sigue leyendo. |
| `void detener()` | Detiene la sesión: en Windows cierra la pseudoconsola, espera al hilo lector y termina el Job Object si el proceso no sale en 2 segundos; en POSIX envía `SIGHUP` al grupo de la shell, espera al lector con límites de tiempo, envía `SIGKILL` si no terminó, cierra el pseudoterminal y recoge el proceso hijo. Puede bloquear unos segundos. |

## [`Terminal/TerminalSessionDetalle.h`](../../FunshiEngineGL/src/Terminal/TerminalSessionDetalle.h)

### `struct TerminalSession::Impl`

Estado interno de `TerminalSession`: búfer de salida y mutex, indicador de actividad, hilo lector y los manejadores de plataforma (pseudoconsola, tuberías, proceso y Job Object en Windows; descriptor del maestro, PID, señales de parada y fin de lectura y variable de condición en POSIX).

| Función | Descripción |
|---|---|
| `void leer(HANDLE pipeLectura)` | Bucle del hilo lector en Windows: lee bloques de 4 KiB de la tubería de salida de ConPTY y los agrega al búfer hasta que se cierra; al terminar marca la sesión como inactiva. |
| `void leer(int fdTerminal,pid_t pidHijo)` | Bucle del hilo lector en POSIX: espera datos con `poll` cada 50 ms, agrega lo leído al búfer y, tras pedirse la parada, sigue leyendo hasta 350 ms y drena el resto. Al llegar al fin de archivo intenta recoger el proceso hijo sin bloquear y notifica el fin de lectura. |
| `void drenarResto(int fdTerminal,char * bloque,std::size_t tam)` | Lee lo que quede disponible en el pseudoterminal, con un límite de 64 KiB y 20 ms, y lo agrega al búfer de salida. |

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `void agregarSalida(std::mutex & mutex,BufferSalidaTerminal & destino,const char * datos,std::size_t cantidad)` | Agrega bytes al `BufferSalidaTerminal` de salida bajo el mutex; el búfer conserva el último MiB. |
| `std::wstring convertirAncho(const std::string & texto)` | Convierte texto UTF-8 a `std::wstring` con `MultiByteToWideChar`; devuelve una cadena vacía si la entrada está vacía o no es UTF-8 válido. Solo existe en Windows. |
| `inline void ignorarSigpipeUnaVez()` | Configura una sola vez en el proceso que `SIGPIPE` se ignore, para que escribir en un pseudoterminal cerrado no termine el programa. |

## [`Terminal/TerminalUnicode.h`](../../FunshiEngineGL/src/Terminal/TerminalUnicode.h)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `inline char32_t decodificarUtf8(const std::string & s)` | Decodifica el primer carácter UTF-8 de la cadena y devuelve su código; devuelve 0 si está vacía y `U+FFFD` si la secuencia no es válida o está incompleta. |
| `inline int anchoColumnas(char32_t cp)` | Devuelve el ancho en columnas de un código Unicode: 0 para controles, marcas combinables y caracteres de ancho cero, 2 para los rangos de Asia oriental anchos o de ancho completo y emojis principales, y 1 para el resto. |
