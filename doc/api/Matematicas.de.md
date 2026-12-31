# API-Referenz — Matematicas

[Español](Matematicas.md) · [English](Matematicas.en.md) · [Português](Matematicas.pt.md) · [Русский](Matematicas.ru.md) · **Deutsch** · [日本語](Matematicas.ja.md)

Grundlegende mathematische Typen der Engine. `vec3` und `vec2` sind `float`-Vektoren, die vollständig im Header definiert sind, damit als separate Bibliotheken kompilierte C++-Skripte sie verwenden können, ohne von Engine-Symbolen abzuhängen.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Matematicas/StructVec3.h`](../../FunshiEngineGL/src/Matematicas/StructVec3.h)

### `struct vec3`

Vektor mit drei `float`-Komponenten (`x`, `y`, `z`) mit Addition, Subtraktion, Skalierung, Betrag, Normalisierung, Abstand, Kreuzprodukt und Skalarprodukt. Wird vollständig im Header definiert, damit ihn die dynamisch geladenen C++-Skripte verwenden können; verwendet von `Mesh` und anderen Geometrietypen.

| Funktion | Beschreibung |
|---|---|
| `vec3()` | Erstellt den Nullvektor (0, 0, 0). |
| `vec3(float x_,float y_,float z_)` | Erstellt den Vektor mit den angegebenen Komponenten. |
| `vec3 operator +(const vec3 & v) const` | Gibt die komponentenweise Summe mit `v` zurück. |
| `vec3 operator -(const vec3 & v) const` | Gibt die komponentenweise Differenz mit `v` zurück. |
| `vec3 operator *(float k) const` | Gibt den mit dem Skalar `k` multiplizierten Vektor zurück. |
| `float mag()` | Gibt die euklidische Länge des Vektors zurück. |
| `void normaliza()` | Teilt jede Komponente durch die Länge des Vektors und macht ihn so zum Einheitsvektor; bei einem Nullvektor werden die Komponenten NaN. |
| `float magnitude() const` | Gibt die euklidische Länge des Vektors zurück (`const`-Version von `mag`). |
| `float distance(const vec3 & v) const` | Gibt den euklidischen Abstand zwischen diesem Punkt und `v` zurück. |
| `vec3 prodVetorial(vec3 v)` | Gibt das Vektorprodukt (Kreuzprodukt) dieses Vektors mit `v` zurück. |
| `float dot(const vec3 & v) const` | Gibt das Skalarprodukt mit `v` zurück. |
| `void print()` | Schreibt den Vektor im Format `(x,y,z)` nach `std::cout`. |

### `struct vec2`

Vektor mit zwei `float`-Komponenten (`x`, `y`), hauptsächlich für UV-Koordinaten verwendet.

| Funktion | Beschreibung |
|---|---|
| `vec2()` | Erstellt den Nullvektor (0, 0). |
| `vec2(float x_,float y_)` | Erstellt den Vektor mit den angegebenen Komponenten. |
