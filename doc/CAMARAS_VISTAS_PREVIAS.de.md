# Kameras und Live-Vorschauen (Phase 2)

[Español](CAMARAS_VISTAS_PREVIAS.md) · [English](CAMARAS_VISTAS_PREVIAS.en.md) · [Português](CAMARAS_VISTAS_PREVIAS.pt.md) · [Русский](CAMARAS_VISTAS_PREVIAS.ru.md) · **Deutsch** · [日本語](CAMARAS_VISTAS_PREVIAS.ja.md)

Dokumentation von Phase 2: Die Kamera ist von einem globalen Objekt (`Camera`)
zu einer **Komponente** (`CameraComponent`) geworden, die an ein `GameObject`
gebunden ist, mit **Live-Vorschauen**: Jede Kamera mit aktiviertem
Kontrollkästchen *Vorschau* rendert die Szene in eine Textur (FBO) und zeigt sie
in einem eigenen ImGui-Fenster („Vorschau: \<Name\>“).

Enthalten sind der Bearbeitungsablauf (Fenster „Kameras“), die Lösung der
gefundenen Abstürze und die Diagnose des Fehlers mit dem schwarzen
Vorschaufenster.

---

## 1. Zusammenfassung des Gebauten

| Baustein | Was er löst |
|---|---|
| `CameraComponent` | Kamera als Komponente, die an jedes `GameObject` angehängt werden kann; die Ansicht wird aus dem globalen `Transform` des Besitzers abgeleitet. Eigene FPS-Navigation, View-/Projektionsmatrizen, Flag `pintar` für die Live-Vorschau. |
| `RenderTarget` | Render-to-Texture mit FBO (Framebuffer + Farbtextur + Tiefen-Renderbuffer), ohne GLAD/glew: Die Funktionen werden per Zeiger mit `glfwGetProcAddress` geladen. |
| Fenster „Kameras“ | Kameras aus der aktiven Ansicht erstellen, die Navigationskamera wählen, ihre Vorschau ein-/ausschalten und sie löschen. |
| Vorschauen | Passives ImGui-Fenster pro Kamera, das live zeigt, was diese Kamera sieht. |
| Absturzkorrekturen | Beschädigte Serialisierung mit `CameraComponent` und Stack-Buffer-Overflow im Frustum-Marker (≥2 Kameras). |
| Renderkorrektur | Schwarzes Vorschaufenster wegen des Zustands des Zielpuffers des FBO (`glDrawBuffer`). |

---

## 2. `CameraComponent` — die Kamera als Komponente

Datei: `src/Objetos/Componentes/CameraComponent.h` (+ `.cpp`).

Dasselbe Muster wie bei `Light`: Sie wird an ein `GameObject` angehängt,
meistens an ein leeres Objekt mit `Transform`. Position/Ausrichtung der Ansicht
werden aus dem **globalen** `Transform` des Besitzers abgeleitet, sodass Gizmo
und Inspektor die Kamera wie jedes andere Objekt bearbeiten können.

Interner Zustand:

- `m_pos[3]`, `m_dir[3]`, `m_left[3]`, `m_up[3]` — Basis der Ansicht.
- `yawX` / `yawY` — Akkumulatoren der Mausdrehung (FPS-Navigation).
- `speed` (5.0), `fov` (45°), `nearPlane` (0.1), `farPlane` (1000).
  - Hinweis: Der Hauptdurchgang verwendete früher `gluPerspective(far=500)`;
    jetzt wird immer `farPlane = 1000` verwendet.
- `pintar` (bool, Standard `false`) — Flag der Live-Vorschau. Es wird zusammen
  mit dem Rest der Komponente serialisiert.

Relevante API:

- `setUp(GameObject*)` — bindet die Kamera an ihren Besitzer.
- `getViewMatrix(float*)` / `getProjectionMatrix(float*, float aspect)` —
  ungecachte Matrizen; die Ansicht wird aus dem aktuellen `Transform` neu
  berechnet (Gizmo, Picking und Rendering teilen dieselbe Quelle der Wahrheit).
- `forward/back/left/right/up/down/diagonales(float dt)` und
  `updateYaw(dx, dy)` — FPS-Navigation (dieselbe API wie die alte `Camera`).
- `getPintar()/setPintar(bool)` — Steuerung der Vorschau.

---

## 3. `RenderTarget` — Rendern in eine Textur (FBO)

Neue Datei: `src/Rendering/RenderTarget.h` (+ `.cpp`).

Ziel: die Szene aus jeder Kamera in eine Textur zeichnen, ohne von GLAD/glew
abzuhängen. FBOs sind eine Erweiterung, die das `gl.h` des Systems nicht auf
allen Plattformen deklariert; sie werden per Zeiger mit demselben Mechanismus
geladen, den GLFW verwendet:

```cpp
typedef void (GLAPIENTRY* FN_BindFramebuffer)(GLenum, GLuint);
// ... 10 punteros: Gen/Delete/Bind Framebuffer y Renderbuffer,
//     FramebufferTexture2D, FramebufferRenderbuffer, RenderbufferStorage,
//     CheckFramebufferStatus ...
template <typename T>
void cargar(const char* nombre, T& destino) {
    if (!destino) destino = reinterpret_cast<T>(glfwGetProcAddress(nombre));
}
bool funcionesCargadas() {
    cargar("glGenFramebuffers", pfnGenFramebuffers);
    cargar("glBindFramebuffer", pfnBindFramebuffer);
    // ...
    return /* todos no nulos */;
}
```

Lebenszyklus / Operationen:

- `resize(w, h)` — erstellt FBO + RGBA8-Textur (Filter `GL_LINEAR`,
  `GL_CLAMP_TO_EDGE`) + Tiefen-Renderbuffer `GL_DEPTH_COMPONENT24`, hängt Farbe
  an `GL_COLOR_ATTACHMENT0` und die Tiefe an und prüft
  `glCheckFramebufferStatus`. Tut nichts, wenn sich die Größe nicht ändert (so
  wird die Textur zwischen Frames wiederverwendet).
- `bind()` — `glBindFramebuffer(GL_FRAMEBUFFER, fbo)` **und erzwingt zusätzlich
  den Schreib-/Lesepuffer des FBO** (siehe §6.3, das ist die Korrektur des
  schwarzen Fensters):

```cpp
void RenderTarget::bind() {
    if (!fbo || !pfnBindFramebuffer) return;
    pfnBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
}
```

- `unbind()` — kehrt zu Framebuffer 0 (dem Fenster) zurück.
- FBOs werden **pro Objekt zwischen Frames wiederverwendet**: Sie werden nur
  neu erstellt, wenn sich die Größe ändert. Das vermeidet ständiges Neuanlegen
  von Texturen auf der GPU.
- Schlägt `funcionesCargadas()` fehl (GPU ohne FBO), wird
  `[RenderTarget] FBO no disponible en este GPU.` ausgegeben, und die
  Vorschauen werden einfach nicht gezeichnet.

---

## 4. Vorschau-Pipeline in `GameScene`

### 4.1 `dibujarViewportsPrevios()` — Durchgang in den FBO

Läuft **vor** dem Hauptdurchgang, in jedem Frame:

1. Durchläuft die `GameObject`s mit `CameraComponent` und
   `getPintar() == true`.
2. `camara->setUp(objeto)` (bindet an den Besitzer).
3. Nimmt oder erstellt den wiederverwendeten `RenderTarget` für dieses Objekt.
4. `resize(400, 250)` → `bind()` → `glViewport(0,0,400,250)` →
   `glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)` (analog zur Korrektur
   mit dem sauberen Puffer; vermeidet Müll im ersten Frame).
5. Berechnet View/Projection dieser Kamera mit `aspect = 400/250`.
6. `dibujarEscena(view, projection, objeto)` — der zusätzliche Parameter ist
   das **„Auge“**: die Kamera, die schaut. Der Frustum-Marker dieser Kamera wird
   nicht gezeichnet (sie zeichnet sich nicht selbst).
7. `RenderTarget::unbind()`.

```cpp
camara->setUp(objeto);
// reutilizar el FBO del frame anterior del mismo objeto...
target->resize(kPreviewW, kPreviewH);
target->bind();
glViewport(0, 0, kPreviewW, kPreviewH);
glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

float view[16], projection[16];
camara->getViewMatrix(view);
camara->getProjectionMatrix(projection,
                            kPreviewW / (float)kPreviewH);
dibujarEscena(view, projection, objeto);
RenderTarget::unbind();
```

Konstanten: `kPreviewW = 400`, `kPreviewH = 250` (`GameScene.h`).

### 4.2 Umbau des Zeichnens mit „Auge“

`dibujarEscena(view, projection, camaraOjo)` → `dibujarGameObjectsConOjo(...)`
→ `dibujarObjectConOjo(...)`. Früher wurde direkt aus der `Camera`
gezeichnet. Heute teilt das Rendering die Matrizen der aktiven Kamera, und
Frustum-Marker werden nur für die Kameras gezeichnet, die **nicht** das Auge
sind.

Hauptdurchgang (`gameScene()`):

```cpp
dibujarViewportsPrevios();
RenderTarget::unbind();          // volver al framebuffer de la ventana
glViewport(0, 0, fbW, fbH);
// view/projection de getActiveCamera()
dibujarEscena(view, projection, activeCameraObject);
```

### 4.3 `pintarViewportsGUI()` — die Texturen anzeigen

Innerhalb von `GUI()` (nur wenn der Editor aktiv ist, siehe §7):

- Für jede Vorschau wird `ImGui::Begin("Vorschau: <inputName>")` gezeichnet.
- Ein `ImGui::Image` mit 400×250 und **vertikal gespiegelten UVs**
  `(0,1) → (1,0)`: Die FBO-Textur hat ihren Ursprung unten links.
- Die Umwandlung der Textur-ID in `ImTextureID` verwendet `(intptr_t)`, damit
  64-Bit-Zeiger nicht abgeschnitten werden.
- Feste Anfangsgröße mit `ImGui::SetNextWindowSize(..., ImGuiCond_Once)`
  (schwebende/einklappbare Fenster, mit der nativen Docking-Erweiterung von
  ImGui).

---

## 5. Fenster „Kameras“ — Bearbeitungsablauf

Innerhalb von `GUI()`: `pintarVentanaCamaras()` (ein einziges Fenster
`ventanaCamarasAbierta`, standardmäßig geöffnet).

### 5.1 `agregarCamaraEnVistaActiva()` — Kamera erstellen

1. Stellt eine aktive Kamera sicher (`getActiveCamera()`); nimmt ihren
   globalen `Transform`.
2. Erstellt ein leeres `GameObject` (`Modelos3D(nullptr)`) über
   `editorController->createGameObject`.
3. Kopiert **Verschiebung und Rotation** des globalen `Transform` der aktiven
   Kamera (die neue Kamera schaut beim Entstehen auf dasselbe).
4. Eindeutiger Name wie `"Camara N"` (`N` stammt aus `contadorCamaras`, mit
   Kollisionsprüfung) — nötig, weil ImGui Fenster über den Titel identifiziert
   und die Vorschauen den Objektnamen verwenden.
5. `pintar = true` (ihre Vorschau erscheint von selbst),
   `setActiveCamera(creada)` und `selectObject(creada)`, damit sie mit dem
   Gizmo platziert werden kann.

### 5.2 Elemente des Fensters

- Schaltfläche **„Kamera hinzufügen“** → erstellt die Kamera in der aktiven
  Ansicht (siehe oben).
- Liste der Objekte mit Kamera; jede Zeile hat:
  - `Selectable "Verwenden"` → `setActiveCamera(objeto)` (Navigation und
    Hauptansicht wechseln zu dieser Kamera). Tooltip: *„Diese Kamera verwenden
    (Navigation + Ansicht)“*.
  - `Checkbox "Vorschau"` → `camara->setPintar(...)` (schaltet ihr
    Vorschaufenster ein/aus).
  - `SmallButton "Löschen"` → löscht die Kamera. War sie die
    `requestedActiveCamera`, wird diese geleert (damit `getActiveCamera` neu
    berechnet). Nach dem Ändern der Liste folgt ein `break` (nicht weiter über
    Knoten iterieren, die nicht mehr existieren).

### 5.3 Bestimmung der aktiven Kamera

`getActiveCamera()` (ohne Endlosrekursion; der Fall des Anlegens tritt nur
einmal auf):

1. Lebt `requestedActiveCamera` noch in `sceneRegistry` und behält ihre
   `CameraComponent` → sie ist die aktive. Existiert sie nicht mehr, wird sie
   auf `nullptr` zurückgesetzt.
2. Andernfalls die **erste** Kamera der Szene (lineare Suche).
3. Hat die Szene keine → wird ein leeres Objekt `"CamaraPrincipal"` mit
   `Transform` angelegt (Position `(0, 8, 40)`, Blick entlang `-Z` zum
   Ursprung, wo das Raster liegt; die historische Position `(1, 1, -50)` stand
   mit dem Rücken dazu) + `CameraComponent`, und es wird erneut versucht.

`setActiveCamera(object)` prüft, dass das Objekt in `sceneRegistry` existiert
und eine `CameraComponent` hat; erst dann wird es `requestedActiveCamera`
zugewiesen.

---

## 6. In Phase 2 gefundene und behobene Fehler

### 6.1 Beschädigung beim Speichern/Laden mit Kameras (Serialisierung)

**Symptom:** Die Anwendung schloss sich beim Hinzufügen von Kameras und beim
Speichern/Neuladen der Szene.

**Ursache:** Die Szene wird beim Beenden automatisch gespeichert und beim Start
automatisch geladen (`main.cpp`). `ComponentFactory` erkannte nur den Typ
`"Camera"`, aber der RTTI-Name, den die Serialisierung hinterlässt, ist
`"CameraComponent"` (Ergebnis von `demangle(typeid(...).name())`). Da der Name
nicht erkannt wurde, übersprang `loadComponent` die Komponente, und der
Binärstrom geriet **aus dem Takt** → beschädigte Daten und Absturz beim Laden
von Szenen mit Kameras.

**Korrektur** in `src/Objetos/Componentes/ComponentFactory.cpp`:

```cpp
if (typeName == "CameraComponent" || typeName == "Camera")
    return std::make_unique<CameraComponent>();
```

`"Camera"` bleibt als abwärtskompatibler Alias erhalten.

### 6.2 Stack-Buffer-Overflow im Frustum-Marker

**Symptom:** Absturz (Stack-Buffer-Overflow) mit ≥2 Kameras in der Szene.

**Ursache:** `dibujarMarcadorCamara` zeichnet das Frustum-Oktaeder jeder Kamera
mit einer Tabelle `edges[12][2]`, deren Indizes von 0 bis 7 reichen, aber die
Eckpunkte lagen in zwei getrennten Arrays `vN[4][3]` / `vF[4][3]` mit je 4
Elementen. Der Zugriff auf `vN[7]` ist ein Lesen außerhalb des Stacks. Er wurde
mit gdb + ASan reproduziert (Build mit Sanitizern, siehe §8).

**Korrektur:** ein einziges Array mit 8 Eckpunkten:

```cpp
float vFrustum[8][3];   // se llena con los 4 del near + 4 del far
// edges[12][2] indexa 0..7 sobre vFrustum
```

### 6.3 Schwarzes Vorschaufenster / „es tut nichts“

**Symptom (Meldung des Benutzers):** *„Das Vorschaufenster tut nichts, die
Idee ist, dass die Kamera in diesem Fenster ist“*: Das Fenster erschien, aber
leer/untätig.

**Diagnose (wie es gefunden wurde):** In den Vorschaudurchgang wurde
vorübergehend eine Pixelsonde eingebaut (den FBO mit `glReadPixels` auslesen
und nicht schwarze Pixel zählen). Aufschlussreiches Ergebnis:

| Szenario | Nicht schwarze Pixel (von 100 000) |
|---|---|
| `dibujarEscena` in den FBO, ohne explizites `glDrawBuffer` | **0** (leere Textur) |
| Mit einem Kontroll-`glClear` (blau) vor dem Zeichnen | 23 180 (der FBO **zeichnet** also) |
| Mit `glDrawBuffer(GL_COLOR_ATTACHMENT0)` + `glClear` | **92 330** |

Der FBO schrieb korrekt; das Problem war der **Zustand des Zielpuffers**: In
Legacy-GL-Kontexten kann der `DRAW_BUFFER` des FBO auf `GL_BACK` stehen
bleiben, sodass alle Draws verworfen werden und die Textur schwarz bleibt —
genau das Fenster, „das nichts tut“.

**Korrektur** (doppelt):

1. `RenderTarget::bind()` erzwingt das richtige Ziel des FBO:
   ```cpp
   glDrawBuffer(GL_COLOR_ATTACHMENT0);
   glReadBuffer(GL_COLOR_ATTACHMENT0);
   ```
2. Der Vorschaudurchgang führt nach `bind()` + `glViewport` ein explizites
   `glClear(COLOR | DEPTH)` aus (erster Frame ohne Müll).

**Kleiner Fund (vorerst nicht behoben):** `mallaScene` ruft `glEndList()` ohne
vorheriges `glNewList` auf → das erzeugt ein harmloses
`glGetError() == 0x0502` (GL_INVALID_OPERATION), das die feste Pipeline
toleriert. Außerdem bleibt eine **harmlose** UBSan-Warnung in
`ImGuizmo.cpp:1029-1031` (Wert `4294967295` als `OPERATION` gelesen); sie bricht
die Ausführung nicht ab.

---

## 7. Wie der Frame funktioniert (Zusammenfassung)

```
gameScene()                                   (cada frame)
  ├─ getActiveCamera()                          → cámara activa (+ "ojo")
  ├─ dibujarViewportsPrevios()                  → pasada FBO por cámara con "pintar"
  │    ├─ bind FBO reutilizado + viewport 400x250 + glClear
  │    ├─ getViewMatrix/getProjectionMatrix(400/250)
  │    └─ dibujarEscena(view, proj, ojo)        → escena + marcadores (menos el ojo)
  ├─ RenderTarget::unbind() + glViewport(0,0,fbW,fbH)
  ├─ dibujarEscena(view, proj, activeCameraObject)  ← pasada principal (ventana)
  ├─ picking + gizmo ImGuizmo (sobremirada)
  └─ si isEditorActivo():
       GUI()
         ├─ pintarViewportsGUI()                → ventanas "Vista previa: <nombre>"
         └─ pintarVentanaCamaras()              → ventana "Cámaras"
```

- Die **Vorschauen** werden in jedem Frame gerendert (günstiger Durchgang mit
  400×250); die **Fenster** werden nur bei aktivem Editor gezeichnet.
- Der Hauptdurchgang kehrt immer zu Framebuffer 0 mit dem vollen Viewport
  zurück, damit die Arbeit mit den FBOs das Hauptfenster nicht verunreinigt.

---

## 8. Prüfung und Reproduktion

**Build (Debug mit Sanitizern, wichtiges Detail):** CMake aktiviert
standardmäßig AddressSanitizer + UBSan — so wurde der Overflow aus §6.2
entdeckt.

```bash
cmake --build build --target FunshiEngineGL -j4
```

> Historischer Hinweis: Zum Reproduzieren dieser Fehler wurde vorübergehend
> eine Diagnose-Instrumentierung verwendet (eine fest verdrahtete Kamera beim
> Start und eine über Umgebungsvariablen gesteuerte Pixelsonde). Beide Zweige
> wurden zurückgenommen, und der endgültige Code enthält sie nicht; die
> Korrekturen wurden mit den Sanitizern des Debug-Builds geprüft.

---

## 9. Erstellte / geänderte Dateien

| Datei | Änderung |
|---|---|
| `src/Rendering/RenderTarget.h` / `.cpp` | **Neu.** Render-to-Texture-FBO mit Zeigern aus `glfwGetProcAddress`. |
| `FunshiEngineGL/FunshiEngineGL.vcxproj` / `.filters` | **Entfernt.** Enthielt absolute Pfade einer anderen Maschine (`glad.c` in einem Download-Ordner), und CMake erzeugt die Visual-Studio-Projekte ohnehin: Die `.sln` des Builds genügt. |
| `src/Objetos/Componentes/CameraComponent.h` / `.cpp` | Kamera als Komponente + Flag `pintar`. |
| `src/GUI/ObjetosGUI/Camera/SettingsCamera.h` / `.cpp` (und Registrierung in der GUI) | Inspiziert `CameraComponent`, zeigt FOV / Ebenen / speed und das Vorschau-Kontrollkästchen. |
| `src/Objetos/Componentes/ComponentFactory.cpp` | Akzeptiert `"CameraComponent"` (Korrektur §6.1). |
| `src/Scenes/GameScene.h` / `.cpp` | `dibujarEscena`/`dibujar*ConOjo` mit Auge; `dibujarViewportsPrevios`; `pintarViewportsGUI`; `pintarVentanaCamaras`; `getActiveCamera`/`setActiveCamera`/`agregarCamaraEnVistaActiva`; Marker mit `vFrustum[8][3]` (Korrektur §6.2); Vorschaudurchgang mit `glClear` (Korrektur §6.3). `GUI()` im Header wiederhergestellt. |
| `src/Rendering/RenderTarget.cpp` | `glDrawBuffer`/`glReadBuffer` in `bind()` (Korrektur §6.3). |

---

## 10. Verwendung (Ablauf im Editor)

1. Den Editor öffnen und `E` drücken (Menü/Editor aktiv → das Fenster
   „Kameras“ und die Vorschauen erscheinen).
2. Die aktuelle Ansicht positionieren (WASD + Maus im FPS-Stil).
3. In „Kameras“ → **Kamera hinzufügen**: An dieser Position/Ausrichtung wird ein
   leeres Objekt mit Kamera erstellt, es bleibt ausgewählt (wird mit dem Gizmo
   bewegt: `1`/`T` für Verschiebung, `2`/`R` für Rotation, `3`/`U` für
   Skalierung), seine Vorschau „Vorschau: Camara N“ erscheint aktiviert, und es
   wird zur aktiven Kamera.
4. **Verwenden** bei einer anderen Kamera → Navigation und Hauptansicht
   wechseln zu ihr.
5. **Vorschau** (Kontrollkästchen) → schaltet jedes Vorschaufenster ein/aus.
6. **Löschen** → löscht die Kamera (und ihr Fenster).
7. Beim Schließen wird die Szene automatisch gespeichert, beim Öffnen
   automatisch geladen (ohne Beschädigung).

---

## 11. Offene Punkte / mögliche nächste Schritte

- [ ] Das Vorschaufenster mit der **Auswahl** verbinden: Ein Klick in eine
      Vorschau wählt diese Kamera (heute ist es passiv).
- [ ] Die Vorschaufenster während des Spiels als „Kameramonitor“ zeigen: Der
      FBO-Durchgang läuft bereits in jedem Frame, aber die Fenster werden nur
      bei aktivem Editor gezeichnet.
- [ ] Das verwaiste `glEndList()` in `mallaScene` bereinigen.
- [ ] Versionierung/Validierung der binären Serialisierung (würde
      Desynchronisationen wie in §6.1 bei künftigen Komponentenänderungen
      verhindern).

> Nach dieser Phase gelöst: Die UBSan-Warnung von `ImGuizmo` (ungültige
> Operation 4294967295) wurde behoben, indem `mOperation` am Anfang von
> `Manipulate` initialisiert wird; die Physik simuliert nicht mehr außerhalb
> des Play-Modus; und das Gizmo erzeugt keine optischen Doppelungen mehr mit dem
> Drahtgitter des Colliders.
