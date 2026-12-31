# Referencia de API — Localizacion

**Español** · [English](Localizacion.en.md) · [Português](Localizacion.pt.md) · [Русский](Localizacion.ru.md) · [Deutsch](Localizacion.de.md) · [日本語](Localizacion.ja.md)

Sistema de textos multilingües del motor. Todos los textos se definen en `Textos.inc` como bloques posicionales por idioma que se expanden con macros en una tabla única; expone la consulta de textos por idioma, el idioma vigente del editor, etiquetas ImGui con ID independiente del idioma y formateo estilo `printf`.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`Localizacion/Localizacion.h`](../../FunshiEngineGL/src/Localizacion/Localizacion.h)

### `enum Localizacion::Texto`

Enumeración generada a partir del bloque 0 de `Textos.inc` con un valor por cada texto del motor; su valor numérico es la posición del texto dentro de cada bloque de idioma.

### `struct Localizacion::Idioma`

Descripción de un idioma disponible: número de bloque en `Textos.inc`, código que se guarda en la configuración (por ejemplo `es`) y nombre visible en el selector.

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `std::size_t cantidadIdiomas()` | Devuelve la cantidad de idiomas definidos en `Textos.inc`. |
| `const Idioma & idioma(std::size_t numero)` | Devuelve la descripción del idioma con ese número; un número fuera de rango devuelve el idioma 0. |
| `std::size_t numeroIdioma(const std::string & codigo)` | Devuelve el número del idioma cuyo código coincide exactamente con `codigo`, o 0 si no se conoce. |
| `std::string normalizarIdioma(const std::string & valor)` | Devuelve un código de idioma válido a partir de un código o un nombre, sin distinguir mayúsculas; también acepta los alias `espanol`, `spanish`, `castellano` e `ingles`. Un valor desconocido o vacío devuelve el idioma base `es`. |
| `std::string nombreIdioma(const std::string & codigo)` | Devuelve el nombre visible del idioma con ese código, o el propio código si no se conoce. |
| `const char * texto(std::size_t numeroIdioma,Texto texto)` | Devuelve el texto de la posición `numeroIdioma * N + texto` de la tabla; si el idioma no existe o deja el texto vacío, devuelve el del idioma 0, y si el valor de `Texto` está fuera de rango devuelve una cadena vacía. Nunca devuelve `nullptr`. |
| `const char * texto(const std::string & codigoIdioma,Texto texto)` | Devuelve el texto en el idioma identificado por su código, resolviendo el número con `numeroIdioma`. |
| `std::size_t textosSinTraducir(std::size_t numeroIdioma)` | Cuenta los textos que el idioma indicado deja vacíos y que por lo tanto se muestran en el idioma 0. Devuelve 0 para el idioma 0 o un número fuera de rango. |
| `const char * nombre(Texto texto)` | Devuelve el nombre simbólico del texto en `Textos.inc` (por ejemplo `IniciarEstudio`), usado como ID estable de ImGui y en diagnósticos; cadena vacía si está fuera de rango. |
| `void fijarIdiomaActual(const std::string & codigo)` | Normaliza el código o nombre recibido y lo guarda de forma atómica como idioma vigente del editor. |
| `std::size_t idiomaActual()` | Devuelve el número del idioma vigente del editor, leído de forma atómica. |
| `const char * tr(Texto texto)` | Devuelve el texto en el idioma vigente del editor. |
| `std::string etiqueta(Texto texto,const char * sufijo="")` | Construye una etiqueta de widget ImGui con el texto en el idioma vigente y un ID independiente del idioma, `<texto>###<Nombre><sufijo>`; si `sufijo` empieza con `###` se usa tal cual como ID. |
| `std::string formato(Texto texto,...)` | Formatea con `vsnprintf` los argumentos variables usando como patrón el texto en el idioma vigente y devuelve la cadena resultante (vacía si el formateo no produce caracteres). |

## [`Localizacion/Localizacion.cpp`](../../FunshiEngineGL/src/Localizacion/Localizacion.cpp)

### Funciones libres e internas

| Función | Descripción |
|---|---|
| `static_assert (,"Textos.inc: los IDIOMA deben numerarse 0, 1, 2... en orden") idiomasEnOrden()` | Función `constexpr` que comprueba que los idiomas definidos en `Textos.inc` estén numerados 0, 1, 2... en orden; se usa en un `static_assert`. |
| `static_assert (,"Textos.inc: un bloque tiene los textos en otro orden que el bloque 0") bloquesAlineados()` | Función `constexpr` que comprueba que cada bloque de idioma tenga los mismos textos en las mismas posiciones que el bloque 0; se usa en un `static_assert`. |
| `std::string minusculas(std::string s)` | Devuelve una copia de la cadena convertida a minúsculas con `std::tolower`. |
