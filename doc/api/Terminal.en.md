# API Reference — Terminal

[Español](Terminal.md) · **English** · [Português](Terminal.pt.md) · [Русский](Terminal.ru.md) · [Deutsch](Terminal.de.md) · [日本語](Terminal.ja.md)

The editor's integrated terminal. `TerminalSession` runs a shell in a pseudoterminal (ConPTY on Windows, `openpty` on POSIX) and reads its output on its own thread; `TerminalEmulator` interprets the xterm/VT sequences of that output over a cell grid and `TerminalUnicode` decodes UTF-8 and computes the width of each character.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Terminal/BufferSalidaTerminal.h`](../../FunshiEngineGL/src/Terminal/BufferSalidaTerminal.h)

### `class BufferSalidaTerminal`

Terminal output not read yet, bounded to the last `maximo` bytes (1 MiB by default) in a ring: with the buffer full, each new block overwrites the oldest bytes without shifting the rest. When the maximum is exceeded, the first byte kept is the one `maximo` bytes from the end; if the bytes preceding it are UTF-8 continuation bytes (`0x80`-`0xBF`), the cut moves back over them, up to `kRetrocesoMaximo` (3), and they are kept as well.

| Function | Description |
|---|---|
| `explicit BufferSalidaTerminal(std::size_t maximo=kMaximoPorDefecto)` | Creates the empty buffer with the given maximum (at least 1); the capacity of the full ring is `maximo` plus `kRetrocesoMaximo`. It does not allocate memory until the first `agregar`. |
| `void agregar(const char * datos,std::size_t cantidad)` | Appends `cantidad` bytes at the end. If the stored data exceeds the maximum, discards the beginning according to the cut rule; with the ring full it only copies the new bytes. |
| `std::string extraer()` | Returns the stored data in order and leaves the buffer empty; if the ring grew beyond 64 KiB, it releases it. |
| `std::size_t tamano() const` | Returns the number of stored bytes. |
| `bool vacio() const` | Indicates whether no bytes are stored. |
| `std::size_t maximo() const` | Returns the number of bytes kept when trimming. |
| `std::uint64_t bytesMovidos() const` | Returns the bytes copied inside the buffer while growing, not counting those entering with `agregar` or leaving with `extraer`. |
| `void asegurarCapacidad(std::size_t necesaria)` | Grows the ring (doubling it, from 4 KiB up to the capacity) so that `necesaria` bytes fit, leaving the stored data at the start of the new ring. |
| `char byteEn(std::uint64_t posicion) const` | Returns the byte at the absolute stream position `posicion`. |
| `void copiarDesde(std::uint64_t posicion,const char * datos,std::size_t cantidad)` | Copies `cantidad` bytes into the ring starting at the absolute position `posicion`, in one or two spans. |

## [`Terminal/BufferSalidaTerminal.cpp`](../../FunshiEngineGL/src/Terminal/BufferSalidaTerminal.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `bool esContinuacionUtf8(char c)` | Indicates whether the byte is a UTF-8 continuation byte (`0x80`-`0xBF`). |

## [`Terminal/TerminalEmulator.h`](../../FunshiEngineGL/src/Terminal/TerminalEmulator.h)

### `class TerminalEmulator`

Terminal emulator compatible with xterm/VT sequences: interprets the output bytes of a shell and keeps the cell grid with its attributes, the cursor, scroll margins, alternate screen, a history of up to 2000 lines, synchronized output (DEC 2026), and the cursor, paste and mouse modes. Accumulates the responses that must be sent back to the shell.

| Function | Description |
|---|---|
| `TerminalEmulator()` | Constructor: creates the grid with the initial size filled with empty cells. |
| `void redimensionar(unsigned columnas,unsigned filas)` | Changes the grid size (clamped to 1–500 columns and 1–300 rows) keeping the content of the top-left corner, also on the saved main screen; restores the margins, discards the synchronized frame and clamps the cursors. Does nothing if the size does not change. |
| `void procesar(const std::string & bytes)` | Processes a block of bytes with a state machine: writes text, executes ESC sequences (save and restore cursor, indices, reset `ESC c`, character sets), CSI and OSC (terminated by BEL or ST) and ignores the content of DCS, APC, PM and SOS. |
| `std::string tomarRespuestas()` | Returns and clears the pending responses to send to the shell (cursor reports, device attributes, queried colors). |
| `const std::vector<Celda> & celdas() const` | Returns the current internal grid, always up to date. |
| `const std::vector<Celda> & celdasVisibles() const` | Returns the grid that should be drawn: the last complete frame, frozen while synchronized output (DEC 2026) is active, or the current grid otherwise. |
| `const std::deque<std::vector<Celda>> & historial() const` | Returns the history of lines scrolled off the main screen. |
| `void limpiarHistorial()` | Clears the line history. |
| `unsigned columnas() const` | Returns the number of columns in the grid. |
| `unsigned filas() const` | Returns the number of rows in the grid. |
| `unsigned cursorX() const` | Returns the cursor column. |
| `unsigned cursorY() const` | Returns the cursor row. |
| `bool cursorVisible() const` | Returns `true` if the application left the cursor visible (DEC mode 25). |
| `FormaCursor formaCursor() const` | Returns the cursor shape requested by the application. |
| `bool enPantallaAlternativa() const` | Returns `true` if the alternate screen is active (modes 47, 1047 or 1049). |
| `bool cursorAplicacion() const` | Returns `true` if application cursor mode (DECCKM) is active, which changes the sequences sent by the arrow keys. |
| `bool pegadoCorchetes() const` | Returns `true` if bracketed paste (mode 2004) is active. |
| `int modoRaton() const` | Returns the active mouse tracking mode (1000, 1002 or 1003), or 0 if it is disabled. |
| `bool ratonSgr() const` | Returns `true` if the mouse must be reported with SGR encoding (mode 1006). |
| `bool salidaSincronizada() const` | Returns `true` if synchronized output (DEC 2026) is active. |
| `static void resolverColor256(int indice,std::uint8_t & r,std::uint8_t & g,std::uint8_t & b)` | Converts an index of the 256-color palette into RGB: the 16 base colors, the 6 × 6 × 6 cube and the 24-step gray ramp. |
| `Celda celdaConFondoActual() const` | Returns an empty cell that keeps the current background color, used when erasing or scrolling. |
| `void reiniciarAtributos()` | Resets the drawing attributes to their default values. |
| `void guardarCursor()` | Saves the cursor position and the current attributes. |
| `void restaurarCursor()` | Restores the saved cursor position (clamped to the grid) and attributes; does nothing if nothing is saved. |
| `void poner(unsigned char byte)` | Processes a byte of text: completes multi-byte UTF-8 sequences, interprets carriage return, line feeds, backspace and tabulation every 8 columns, discards other controls and writes the printable characters, translating the DEC graphics set if it is active. |
| `void escribirGrafico(const std::string & utf8)` | Writes a UTF-8 glyph at the cursor position with the current attributes: zero-width marks are appended to the previous cell and double-width glyphs occupy two cells. Handles automatic line wrapping and advances the cursor. |
| `void limpiarMitadAncha(unsigned x,unsigned y)` | If cell (`x`, `y`) is part of a double-width glyph, clears both halves so as not to leave half a glyph in the grid. |
| `void ajustarCursorEscritura(int anchoNecesario)` | Prepares the cursor for writing a glyph of `anchoNecesario` columns: if it does not fit, it jumps to the next line (scrolling if it is at the bottom margin) or, without auto-wrap, keeps it at the right edge. |
| `void ejecutarCsi(char final)` | Executes a CSI sequence according to its final character: cursor movement, screen and line erasure, character and line insertion and deletion, scrolling, SGR attributes, status and device reports, cursor shape, window size, margins, private modes (cursor, wrapping, visibility, paste, mouse, synchronized output, alternate screen) and saving or restoring the cursor. |
| `void ejecutarSgr(const std::string & cuerpo)` | Interprets the parameters of an SGR sequence separated by `;` and `:`: reset, text styles and their cancellation, 16 normal and bright colors, 256 colors and RGB color in their `;` and `:` variants, and default colors. |
| `void ejecutarOsc()` | Answers the OSC 10 and 11 foreground and background color queries with the terminal's default colors; other OSC sequences are ignored. |
| `void limpiarLinea(unsigned modo)` | Clears part of the cursor's line with the current background: from the cursor to the end (mode 0), from the start to the cursor (1) or the whole line (2). |
| `void limpiarPantalla(unsigned modo)` | Clears part of the screen with the current background: from the cursor to the end (mode 0), from the start to the cursor (1), the whole screen (2) or the screen and the history (3). |
| `void borrarCaracteres(unsigned n)` | Erases `n` cells starting at the cursor without shifting the rest, clearing affected double-width glyphs. |
| `void insertarCaracteres(unsigned n)` | Inserts `n` empty cells at the cursor, shifting the rest of the line to the right; what goes past the edge is lost. |
| `void eliminarCaracteres(unsigned n)` | Deletes `n` cells at the cursor, shifting the rest of the line to the left, and fills the end with empty cells. |
| `void insertarLineas(unsigned n)` | Inserts `n` empty lines at the cursor's row within the scroll region, pushing the following ones down; does nothing if the cursor is outside the margins. |
| `void eliminarLineas(unsigned n)` | Deletes `n` lines at the cursor row within the scrolling region, moving the following ones up and filling the bottom with empty lines; does nothing if the cursor is outside the margins. |
| `void desplazarArriba(unsigned lineas)` | Scrolls the scrolling region up `lineas` times, filling the bottom with empty lines; if the region is the full main screen, saves the lines that scroll out into the scrollback (maximum 2000). |
| `void desplazarAbajo(unsigned lineas)` | Scrolls the scrolling region down `lineas` times, filling the top with empty lines. |
| `void indiceReverso()` | Performs the reverse index (`ESC M`): moves the cursor up one row or, if it is at the top margin, scrolls the region down. |
| `unsigned indice(unsigned x,unsigned y) const` | Returns the linear index of cell (`x`, `y`) in the grid, clamping the coordinates to the current size. |
| `unsigned parametro(std::size_t indice,unsigned defecto) const` | Returns the numeric parameter `idx` of the current CSI sequence, or `defecto` if it does not exist or is 0. |
| `std::vector<unsigned> parametros() const` | Returns the numeric parameters of the current CSI sequence separated by `;`, ignoring the private prefix (`?`, `>`, `<`, `=`) and the final intermediate bytes. |

### `enum TerminalEmulator::FormaCursor`

Cursor shape requested by the application with DECSCUSR: `Bloque`, `Subrayado` or `Barra`.

### `struct TerminalEmulator::Celda`

Terminal grid cell: UTF-8 text of the glyph, foreground and background colors (256-color index or RGB), bold, faint, italic, underline, inverse and strikethrough attributes, and whether it is the second half of a double-width glyph.

### `enum TerminalEmulator::Estado`

State of the byte-interpreting machine: text, escape, escape with intermediate, CSI, OSC, DCS and APC, plus the escape states within OSC, DCS and APC for detecting the ST terminator.

### `struct TerminalEmulator::Atributos`

Current drawing attributes applied to each written character: foreground and background colors (index or RGB) and text styles.

### `struct TerminalEmulator::CursorGuardado`

Cursor position and attributes saved by DECSC or `CSI s`, with a validity flag.

## [`Terminal/TerminalEmulator.cpp`](../../FunshiEngineGL/src/Terminal/TerminalEmulator.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `TerminalEmulator::Celda celdaVacia()` | Returns an empty cell with the default attributes (space, foreground 7, no background set). |
| `std::string mapearGraficoDec(char c)` | Converts a character of the DEC Special Graphics set into its UTF-8 glyph (box corners and lines, `▒`, `◆`, `·`); other characters are returned unchanged. |
| `std::vector<unsigned> dividirSubparametros(const std::string & token)` | Splits an SGR parameter by `:` into numeric subparameters; empty ones are 0. |

## [`Terminal/TerminalSession.h`](../../FunshiEngineGL/src/Terminal/TerminalSession.h)

### `class TerminalSession`

Shell session over a pseudoterminal: launches the shell in the given directory with `TERM=xterm-256color` and `COLORTERM=truecolor` (ConPTY with a Job Object on Windows, `openpty` and `fork` on POSIX), reads its output on its own thread into a mutex-protected buffer, and allows writing input, resizing and stopping it. The platform details are in `Impl`.

| Function | Description |
|---|---|
| `TerminalSession()` | Constructor: creates the internal session state with no running process. |
| `~TerminalSession()` | Destructor: stops the shell, waits for the reader thread and releases the pseudoterminal resources. |
| `TerminalSession(const TerminalSession &) = delete` | Deleted copy constructor: `TerminalSession` cannot be copied. |
| `TerminalSession & operator =(const TerminalSession &) = delete` | Deleted copy assignment operator: `TerminalSession` cannot be assigned. |
| `bool iniciar(const std::string & shell,const std::string & directorio,unsigned columnas,unsigned filas,std::string & error)` | Stops any previous session and launches `shell` in `directorio` inside a pseudoterminal of `columnas` × `filas`, with the terminal environment configured, and starts the reader thread. Returns `false` with the reason in `error` if the shell or the directory is missing, the latter does not exist or creating the pseudoterminal or the process fails. |
| `bool escribir(const std::string & texto)` | Writes the full text to the pseudoterminal's input while holding the control mutex; on POSIX it retries up to 3 times on `EAGAIN` with short waits and ignores `SIGPIPE`. Returns `false` if the session is not active or the write fails. |
| `void redimensionar(unsigned columnas,unsigned filas)` | Changes the pseudoterminal size (minimum 1 × 1) with `ResizePseudoConsole` on Windows or `TIOCSWINSZ` on POSIX, under the control mutex. |
| `std::string leerSalida()` | Returns and clears the output accumulated by the reader thread (at most the last MiB), taking the output mutex. |
| `bool estaActiva() const` | Returns `true` while the shell is running and its output is still being read. |
| `void detener()` | Stops the session: on Windows it closes the pseudoconsole, waits for the reader thread and terminates the Job Object if the process does not exit within 2 seconds; on POSIX it sends `SIGHUP` to the shell's group, waits for the reader with time limits, sends `SIGKILL` if it has not finished, closes the pseudoterminal and reaps the child process. May block for a few seconds. |

## [`Terminal/TerminalSessionDetalle.h`](../../FunshiEngineGL/src/Terminal/TerminalSessionDetalle.h)

### `struct TerminalSession::Impl`

Internal state of `TerminalSession`: output buffer and mutex, activity flag, reader thread and the platform handles (pseudoconsole, pipes, process and Job Object on Windows; master descriptor, PID, stop and end-of-read signals and condition variable on POSIX).

| Function | Description |
|---|---|
| `void leer(HANDLE pipeLectura)` | Reader thread loop on Windows: reads 4 KiB blocks from the ConPTY output pipe and appends them to the buffer until it is closed; when finished it marks the session as inactive. |
| `void leer(int fdTerminal,pid_t pidHijo)` | Reader thread loop on POSIX: waits for data with `poll` every 50 ms, appends what was read to the buffer and, after a stop is requested, keeps reading for up to 350 ms and drains the rest. On reaching end of file it tries to reap the child process without blocking and notifies the end of reading. |
| `void drenarResto(int fdTerminal,char * bloque,std::size_t tam)` | Reads whatever is available in the pseudoterminal, with a limit of 64 KiB and 20 ms, and appends it to the output buffer. |

### Free and internal functions

| Function | Description |
|---|---|
| `void agregarSalida(std::mutex & mutex,BufferSalidaTerminal & destino,const char * datos,std::size_t cantidad)` | Appends bytes to the output `BufferSalidaTerminal` under the mutex; the buffer keeps the last MiB. |
| `std::wstring convertirAncho(const std::string & texto)` | Converts UTF-8 text to `std::wstring` with `MultiByteToWideChar`; returns an empty string if the input is empty or not valid UTF-8. Only exists on Windows. |
| `inline void ignorarSigpipeUnaVez()` | Configures, only once per process, `SIGPIPE` to be ignored, so that writing to a closed pseudoterminal does not terminate the program. |

## [`Terminal/TerminalUnicode.h`](../../FunshiEngineGL/src/Terminal/TerminalUnicode.h)

### Free and internal functions

| Function | Description |
|---|---|
| `inline char32_t decodificarUtf8(const std::string & s)` | Decodes the first UTF-8 character of the string and returns its code point; returns 0 if it is empty and `U+FFFD` if the sequence is invalid or incomplete. |
| `inline int anchoColumnas(char32_t cp)` | Returns the width in columns of a Unicode code point: 0 for controls, combining marks and zero-width characters, 2 for East Asian wide or fullwidth ranges and main emojis, and 1 for the rest. |
