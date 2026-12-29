# Szene, Physik, Animation, Navigation, Partikel, Audio und UI — FunshiEngineOpenGL

[Español](EscenaFisicaAudioAnimacion.md) · [English](EscenaFisicaAudioAnimacion.en.md) · [Português](EscenaFisicaAudioAnimacion.pt.md) · [Русский](EscenaFisicaAudioAnimacion.ru.md) · **Deutsch** · [日本語](EscenaFisicaAudioAnimacion.ja.md)

Technische Schritt-für-Schritt-Dokumentation der Entity-Component-Hierarchie, der Persistenz von Szenen und Prefabs, des Simulationszyklus von `GameScene::update`, der Bullet-Physik + Sensoren + Ebenen, der Animation, der Navigation `NavGrid2D`, der Partikel, von Audio/Musik sowie der nativen/3D-/Kotlin-UI.

---

## 1. Entity-Component-Modell, `SceneRegistry` und Komponentenkatalog

Speicherort: `src/Entity/`, `src/Objetos/`, `src/Scenes/Registro/`, `src/Events/EventBus.{h,cpp}`.

```mermaid
graph TD
    REG["SceneRegistry<br/>std::vector aus unique_ptr GameObject (ownedGameObjects)<br/>ArbolEnlazado entitys · ListaDE gameObjects<br/>O(1)-Indizes: ObjetoHandle, Posicion, ID, Tag (lazy) · idsLibres_"]
    ROOT["ObjetoEscena (id=0, 'Scene')<br/>PropiedadesEscena"]
    GO["GameObject : Comparable, Entity<br/>ObjetoHandle (atomar) · id · inputName[256] · tag_ · state · dirty_"]
    ENT["Entity<br/>std::vector aus unique_ptr Component (componentOwners)<br/>ListaDE components · cacheGlobal_"]
    CAT["CatalogoComponentes (Singleton)<br/>38 DescriptorComponente + ComponentFactory"]
    BUS["EventBus (Eigentum von GameScene)<br/>ObjetoHandle · max. Tiefe 16"]

    REG -->|besitzt| ROOT
    REG -->|besitzt| GO
    GO -->|erbt von| ENT
    ENT -->|prüft Eindeutigkeit und esCollider| CAT
    REG -.->|benachrichtigt via EditorController| BUS
```

### Technische Regeln für `Entity`, `GameObject` und `SceneRegistry`
- **Eigentümerschaft und Ansichten**: `SceneRegistry::ownedGameObjects` ist der alleinige Eigentümer der `GameObject`-Instanzen. `ArbolEnlazado<GameObject*>` und `ListaDE<GameObject*>` sind nicht-besitzende Ansichten, die bei Bedarf (`viewDirty`) neu aufgebaut und beim Batch-Laden (`iniciarCargaLote()`/`finalizarCargaLote()`) zusammengefasst werden.
- **Globales Transform (`Entity::getGlobalTransform()`)**:
  1. Besitzt die Entität ein aktives `SocketHueso` und ihr Elternteil ein `AnimadorEsqueletico`, wird `obtenerMatrizHueso()` abgefragt und `mGlobal = mParent * mHueso * mLocal` berechnet.
  2. Ist das Elternteil die Identität, greift ein O(1)-Schnellpfad; andernfalls werden die 10 lokalen und Eltern-Floats per `memcmp` mit `cacheGlobal_` verglichen und `mParent * mLocal` nur bei einer Änderung neu berechnet und zerlegt.
- **Eindeutigkeit von Komponenten (`Entity::addComponent`)**:
  - Nur eine von `Collider` abgeleitete Komponente pro Entität (`esCollider == true`).
  - Mehrere Instanzen sind nur dann erlaubt, wenn `permiteMultiples == true`: `Script`, `EfectoPantalla`, `InterfaceComponent`, `InterfazGrafica`.
  - Übrige der 38 Deskriptoren in `CatalogoComponentes`: eindeutig pro Entität.
- **Vollständiger Katalog (38 Deskriptoren in `CatalogoComponentes`)**:
  - Kern: `Transform`, `Color`, `CameraComponent` (Alias `"Camera"`), `PropiedadesEscena` (`soloRaiz`).
  - 3D-Rendering: `Material`, `Materiales`, `Light`, `Model`, `Grid`, `Skybox`, `Terreno`, `Sombras` (erfordert `Light`).
  - 2D-Rendering: `SpriteRenderer`, `Animador2D` (erfordert `SpriteRenderer`), `Tilemap`.
  - Collider (`esCollider`): `EsfereCollider`, `CubeCollider`, `CapsuleCollider`, `MallaCollider`, `TilemapCollider` (erfordert `Tilemap`), `TerrenoCollider` (erfordert `Terreno`).
  - Physik: `RigidBody` (erfordert `Collider`).
  - Scripting/Audio/Effekte: `Script`, `AudioSource`, `Musica`, `EmisorParticulas`, `EfectoPantalla`, `AnimadorTransform`, `AnimadorEsqueletico`, `SocketHueso`.
  - UI: `InterfaceComponent`, `InterfazGrafica`, `Canvas` sowie (unterhalb eines `Canvas`) `RectTransformUI`, `ImagenUI`, `PanelUI`, `TextoUI`, `BotonUI`, `GrupoUI`, `DeslizadorUI`, `CasillaUI`, `DesplegableUI`.

---

## 2. Binäre Serialisierung v2 (`FOB2`), `SceneAssets.json`, `Prefab` v3 und Multi-Szene

Speicherort: `src/Entity/EntitySerializacion.cpp`, `src/Objetos/{GameObject,Prefab,PrefabLibrary,ClonadorObjetos}.{h,cpp}`, `src/Scenes/Serializacion/`, `src/Scenes/Indice/`.

```mermaid
flowchart TD
    SAVE["GameScene::saveScene(prefijo)"] --> CLEAN["SceneSerializer: limpiarBinariosHuerfanos()<br/>(löscht veraltete ObjectN#.db, niemals ObjectN0.db)"]
    CLEAN --> IDX["BBDDObjetos.txt schreiben<br/># FUNSHI_SCENE_VERSION 2 + Preorder mit => und <="]
    IDX --> BIN["Für jedes GameObject: ObjectN&lt;id&gt;.db (FOB2 v2)<br/>1. Magic FOB2 + version=2 + flags (kObjetoFlagNombreExtendido)<br/>2. TransformOrigin (mit payloadLen)<br/>3. Lokale Attribute (state, id, tam, nombreLegacy[25])<br/>4. Komponenten in 2 Durchläufen (Pass 0: Rest; Pass 1: PropiedadesEscena und RigidBody)<br/>5. Block TAG1 (tag_) + optional NAM1 (Name > 24 Bytes)"]
    BIN --> MAN["ManifiestoAssets::guardar(SceneAssets.json v2)<br/>relative Pfade zu src&lt;Proyecto&gt;/ (Mesh, 4 Texturen, scripts[],<br/>6 Skybox-Seiten, interfazHtml, uiTexturas[], Partikel, Animation)"]

    LOAD["GameScene::loadScene(pathTxt, semiPath)"] --> L1["BBDDObjetos.txt in std::ios::binary öffnen (exaktes Look-Ahead)<br/>GuardCargaLote + ObjectN&lt;int&gt;.db validieren"]
    L1 --> L2["loadEntity(): FOB2 v2 vs. Legacy v1 erkennen<br/>ComponentFactory::create(nombreSimpleTipo) + unbekannte per payloadLen überspringen<br/>onLoaded(owner) auf allen Komponenten nach Registrierung aufrufen"]
    L2 --> L3["PropiedadesEscenaRaiz::garantizar() + ManifiestoAssets::cargar() (Vorrang vor .db)"]
    L3 --> L4["EditorController::registerSceneRigidBodies() + sanarRutasInexistentes() + Caches bereinigen"]
```

- **Warum zwei Durchläufe bei der Komponenten-Serialisierung**: Das Schreiben von `RigidBody` und `PropiedadesEscena` in Pass 1 garantiert, dass beim Laden der Geschwister-`Collider` bereits existiert, bevor `RigidBody` deserialisiert wird.
- **`Prefab`-Format v3 (`Objetos/Prefab.cpp`)**: Header `PREFAB_MAGIC` (`"PREB"`) + Version `3`, rekursiver Baum mit Eigenschaften (`TAG1` + `NAM1`), Komponentenliste mit `payloadLen` und rekursiven Kindern. Bei der Instanziierung (`id = 0`) vergibt `SceneRegistry` neue IDs. `PrefabLibrary` cached nach Name und kanonischem Pfad.
- **Multi-Szene (`Scenes/Indice/`)**: `Memory/Escenas.json` (`IndiceEscenas`) speist `CatalogoEscenasJuego`; während der Simulation stellen Skripte Szenenwechsel über `CambioEscenaJuego` in die Warteschlange (nur die erste Anfrage des Frames wird ausgeführt).

---

## 3. Simulationszyklus von `GameScene::update(float dt)`

Speicherort: `src/Scenes/GameSceneUpdate.cpp`, `GameSceneSimulacion.cpp`, `GameSceneEscenasJuego.cpp`, `VigilanteEscenaExterna.{h,cpp}`.

```mermaid
flowchart TD
    U1["1. dtJuego = dt * (enSimulacion && !pausada ? obtenerEscalaTiempo() : 1.0) berechnen"]
    U2["2. audioEngine->actualizarMusica(dt) (immer mit unskaliertem dt)"]
    U3["3. Editor ohne Play: VigilanteEscenaExterna::actualizarFrame() -> neu laden bei Dateiänderung ohne dirty"]
    U4["4. actualizarInterfazNativa() (VOR Skripten, um Klicks im selben Frame zu erkennen)"]
    U5["5. sistemaParticulas.actualizar(dtPart) + emitirParticulas(dtPart)"]
    U6{"6. Flanke oder Reset?"}
    R_RST["Reset: restaurarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> limpiarRuntimeSimulacion -> restaurarSnapshotSimulacion -> Undo kürzen"]
    R_IN["Play-Start (start && !prev): capturarEstadoVentanaEditor -> guardarSnapshot (/dev/shm oder tmp) -> syncGameObjectToPhysics -> sincronizarAudioPlay -> inyectarServiciosScript -> encolarScriptsIniciales"]
    R_OUT["Play-Ende (prev && !start): restaurarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> limpiarRuntimeSimulacion(true) -> restaurarSnapshot -> Undo kürzen -> tmp löschen"]
    U7["7. aplicarPropiedadesEscena() (Umgebungslicht + Schwerkraft bei Änderung)"]
    U8["8. Falls start && !gizmoInUse && !pausada:<br/>phisics->stepSimulation(dtJuego) + detectorColisionesSinCuerpo_->detectar()<br/>onCollision* und EventosScript::emitirColision() dispatchen"]
    U9["9. procesarColaCompilacion() + RedScripts::global().actualizar(dt)"]
    U10["10. Falls start && !gizmoInUse && !pausada:<br/>ScriptRuntime::tareas().procesar(dtJuego) -> sincronizarScriptsActivosEscena()<br/>-> GameObject::update(dtJuego) (syncPhysics + Script + Component::onUpdate)<br/>-> procesarPeticionesObjetos() -> avisarEscenaCargadaSiCorresponde()<br/>-> aplicarCambioEscenaPendiente()"]
    U11["11. Ladebildschirm, Kompilierungs-Overlay und inputScripts.avanzarFrame() aktualisieren"]

    U1 --> U2 --> U3 --> U4 --> U5 --> U6
    U6 -->|Reset| R_RST --> U11
    U6 -->|Start| R_IN --> U7
    U6 -->|Ende| R_OUT --> U7
    U6 -->|Stabil| U7
    U7 --> U8 --> U9 --> U10 --> U11
```

- **Szenenwechsel im laufenden Betrieb (`aplicarCambioEscenaPendiente`)**: sendet `DescargarEscena`, extrahiert persistente Teilbäume (`takeSubtree`), leert die ausgehende Szene, lädt die neue Szene, entfernt Duplikate eindeutiger persistenter Objekte, fügt Teilbäume wieder ein (`restoreSubtree`), aktualisiert `RigidBody`-Instanzen und ruft unmittelbar im selben Frame `inicializarSimulacionEscena(true)` + `onStart` + `actualizarInterfazNativa()` auf.

---

## 4. Physik- und Kollisionspipeline (`Fisicas/` + `Colliders/` + `RigidBody/`)

Speicherort: `src/Fisicas/{IPhysicsBackend,PhysicsEngine,BulletPhysicsAdapter,ContactoFisico,DetectorColisionesSinCuerpo,CascoConvexo,FormaFisicaTerreno}.{h,cpp}`, `src/Objetos/Componentes/{Colliders,RigidBody}/`.

```mermaid
sequenceDiagram
    participant GS as "GameScene::update"
    participant PE as "PhysicsEngine -> BulletPhysicsAdapter"
    participant BW as "btDiscreteDynamicsWorld + FiltroCapasFisica"
    participant DET as "DetectorColisionesSinCuerpo"
    participant EVT as "Skripte + EventosScript"

    GS->>PE: stepSimulation(dtJuego)
    Note over PE: 1. aplicarConfiguracion(): fügt Körper neu ein bei Änderung von firmaCapas (32 Ebenen)<br/>   oder Matrix noChocan; aktiviert pisoInvisible / Schlafen<br/>2. sincronizarTodosEnMundo(): Hinzufügen/Entfernen nach Aktivzustand, actualizarSubShapesCompuestas,<br/>   updateSingleAabb falls aabbSucia_
    PE->>BW: stepSimulation(dtJuego, Limit=subpasosMaximos, Schritt=1/hz)
    loop Jeder interne Bullet-Substep
        BW->>EVT: alEmpezarSubpaso -> EventosScript::emitirPasoFijo(paso)
    end
    Note over BW: FiltroCapasFisica: (groupA & maskB) && (groupB & maskA)<br/>und verwirft Paare statisch/kinematisch vs. statisch/kinematisch
    Note over PE: 3. Extrahiert Manifolds (Distanz <= 0.01f), markiert enSuelo (|normal.y|>0.5),<br/>   sortiert kanonische Paare (min, max), wählt größten Impuls,<br/>   vergleicht gegen contactosAnteriores_ -> Inicio / Persistencia / Fin
    GS->>PE: tomarEventosContacto()
    GS->>DET: detectar(objetosFisica)
    Note over DET: X-Sweep (Sweep-and-Prune) + Ebenenmaske + btCollisionWorld::contactPairTest<br/>für Paare, bei denen mindestens ein Collider keinen RigidBody besitzt (esSensor=true)
    GS->>EVT: notificarContacto() bei beiden Eigentümern + EventosScript::emitirColision()
```

- **Kollisionsformen**:
  - `CubeCollider` (`btBoxShape`), `EsfereCollider` (`btSphereShape`), `CapsuleCollider` (`btCapsuleShape*` nach X/Y/Z-Achse).
  - `MallaCollider`: konvex (`Fisicas::crearCascoConvexo`: `optimizeConvexHull()` + `btShapeHull`-Vereinfachung bei `> 64` Punkten) oder konkav (`btBvhTriangleMeshShape`, `soloEstatico() = true`).
  - `TilemapCollider`: `btCompoundShape` aus verschmolzenen Boxen und extrudierten Hüllen, neu aufgebaut bei Änderung von `Tilemap::revision()`.
  - `TerrenoCollider` (`FormaFisicaTerreno`, `soloEstatico() = true`): blockbasiertes `btCompoundShape` (`btHeightfieldTerrainShape` für Blöcke ohne Löcher, `btBvhTriangleMeshShape` für Blöcke mit Löchern, inkrementelle Regionsaktualisierung über `reconstruirRegion`).
  - Zusammengesetzter `RigidBody`: Wenn Kinder des Objekts einen `Collider` ohne eigenen `RigidBody` besitzen (z. B. Hitboxen an Knochen), wird ein `btCompoundShape` erstellt und `ClosestSubShapeCallback` bildet `m_localShapeInfo->m_shapePart` bei Raycasts auf den exakten Kind-`Collider*` ab.
- **Sensoren**: `RigidBody` mit `sensor == true` setzt `btCollisionObject::CF_NO_CONTACT_RESPONSE`.
- **Sicherheit ohne RTTI**: `TiposShapeBullet` prüft `btCollisionShape::getShapeType()` anstelle von `dynamic_cast`.

---

## 5. Animation (`Animacion/`), Navigation (`Navegacion/`) und Partikel (`Particulas/`)

### 5.1 Animationsauswertung und Zustandsautomat

Speicherort: `src/Animacion/`, `src/Objetos/Componentes/Juego2D/Animador2D.*`, `src/Objetos/Componentes/Efectos/{AnimadorTransform,AnimadorEsqueletico,SocketHueso}.*`.

```mermaid
flowchart LR
    FSM["MaquinaEstadosAnimacion::evaluarTransiciones(clipFinalizado)<br/>1. Übergänge ab estadoActualId_<br/>2. Übergänge ab kIdCualquierEstado (-1)<br/>Prüft esperarFinClip + UND der Bedingungen -> konsumiert Trigger"]
    A2D["Animador2D::onUpdate()<br/>schaltet Frame [primerFrame..ultimoFrame] weiter<br/>schreibt uvRect und Textur in SpriteRenderer"]
    ATR["AnimadorTransform::onUpdate()<br/>ClipAnimacion::evaluar() unabhängige Kanäle Pos/Rot(slerp)/Skalierung<br/>schreibt Transform + RigidBody::syncGameObjectToPhysics(false)"]
    ASK["AnimadorEsqueletico::evaluar()<br/>RitmoFueraDeCamara (Normal / Reducir 1:4 / Pausar)<br/>EvaluadorEsqueleto::evaluarPose / evaluarPoseConBlend (Preorder)<br/>ignorarRootMotion -> transformsGlobalesHuesos_ (SocketHueso)<br/>-> matricesHuesosCompletas_ (Schatten) -> huesosOcultos_ kollabieren (matricesHuesos_)"]

    FSM --> A2D
    FSM --> ATR
    FSM --> ASK
```

### 5.2 2.5D-Navigation (`NavGrid2D`)

Speicherort: `src/Navegacion/NavGrid2D.{h,cpp}`.

1. **Baking (`hornear`)**: Gitter mit `tamCelda` in `[0.25, 4.0]` (max. `256×256` Zellen). Pro Zelle wird ein vertikaler Strahl ab `alturaRef + 5.5` (Länge `12.0`, akzeptiert Normale `Y >= 0.55`, ignoriert dynamische Tags wie `Jugador`/`Enemigo`) sowie 4 horizontale Strahlen (`±X`, `±Z`, Länge `2 * radioAgente`) bei `ySuelo + 0.52` und `+ 1.42` ausgesendet und als `Libre`, `Puerta` oder `Bloqueada` klassifiziert. `calcularCostesBorde()` wendet `1.55×` auf Türen und `1.25×` neben Wänden an.
2. **Pfadsuche (`buscarCamino`)**: passt blockierten Start/Ziel ringförmig an (`celdaLibreMasCercana`), führt **A\* in 8 Richtungen** mit Oktil-Heuristik aus, verhindert diagonales Eckenabschneiden sowie Stufen mit `|Δy| > 1.15f`, merkt sich den Knoten `mejorCercano` bei unerreichbarem Ziel und glättet den Pfad per **String-Pulling** (Bresenham `lineaLibreEnGrid`).

### 5.3 Partikelsimulation (`Particulas/`)

Speicherort: `src/Particulas/{ParametrosEmisor,Particula,ParticulasBuilder,SistemaParticulas}.{h,cpp}`, `src/Particulas/Perfil/`.

- `SistemaParticulas`: deterministische reine CPU-Simulation mit `std::mt19937` und begrenzter FIFO-Warteschlange (`kPresupuestoPorDefecto = 4000`; bei Überlauf wird der älteste Partikel entfernt).
- Jeder Schritt `actualizar(dt)` integriert Dämpfung `v /= (1 + rozamiento * dt)`, Schwerkraft `v += g * dt`, Position sowie Rotation und wertet die Größen- und Farbkurven des `shared_ptr<const PerfilParticula>` aus (unterstützt die Atlas-Modi `Vida`/`Azar`/`Bucle` sowie Alpha- oder additives Blending).

---

## 6. 3D-Audio und Musik mit Crossfade (`Audio/`)

Speicherort: `src/Audio/{AudioEngine,IAudioBackend,IMusicaBackend,MiniAudioBackend,NullAudioBackend,GestorMusica,ExtensionesAudio}.{h,cpp}`.

```mermaid
sequenceDiagram
    participant MAIN as "Hauptthread (GameScene / Skripte / GUI)"
    participant AE as "AudioEngine (Mutex-Queue + cv)"
    participant THR as "Dedizierter Thread bucleAudio"
    participant GM as "GestorMusica"
    participant MA as "MiniAudioBackend (ma_engine)"

    MAIN->>AE: reproducir() / setListenerOrientacion() / reproducirMusica() / actualizarMusica(dt)
    Note over AE: Validiert Pfad (Cache archivosValidados), vergibt monotones Handle,<br/>dedupliziert Listener (Delta kleiner als 1e-4), reiht Comando ein + cv.notify_one()
    AE-->>THR: wacht auf (oder Timeout 200 ms)
    THR->>MA: SFX -> 1x in cacheEfectos[ruta] dekodiert -> ma_sound_init_copy(&busEfectos)<br/>3D: inverse Dämpfung (min=4, rolloff=0.5, max=150)
    THR->>GM: Musik -> abrirPista (MA_SOUND_FLAG_STREAM auf eigenem Bus)<br/>Lineares Crossfade ausgehend->0 und eingehend->Ziel; automatischer Playlist-Fortschritt
    THR->>MA: despachar(0.2f) — gibt beendete SFX-Sounds frei
```

---

## 7. Native UI (`UI/`), 3D-Canvas und `InterfazGrafica` (`Scenes/Juego/`)

Speicherort: `src/UI/{TiposUI,EntradaUI,EstiloWidgetUI,WidgetUI,LienzoUI,SistemaUI,LayoutCanvas,EdicionRectUI}.{h,cpp}`, `src/UI/KotlinUI/MotorInterfazKotlin.{h,cpp}`, `src/Scenes/Juego/{CapaInterfazJuego,RecolectorCanvas,Canvas3D,PlanoCanvas,InterfacesJuego,OverlayInterfaces}.{h,cpp}`.

```mermaid
flowchart TD
    INP["CapaInterfazJuego::actualizarNativa()<br/>Erzeugt EntradaUI (Maus + Multi-Touch-Zeiger + Safe Area / SimuladorTelefono)"]
    S1["Schritt 1: InterfazGrafica (absteigendes z)<br/>MotorInterfazKotlin::sincronizarCapa() falls Kotlin-Schicht<br/>lienzoNativo.layout() -> sistemaNativo.actualizar() -> filtrarNoTapados()<br/>EstadoInterfazCompartido -> Web-Schichten synchronisieren"]
    S2["Schritt 2: Bildschirm-Canvas (absteigende Reihenfolge)<br/>RecolectorCanvas::construir(): EscaladoCanvas::factor (logarithmische Mischung)<br/>+ resolverRectUI (Anker min/max + Pivot) + GrupoUI (Alpha/interaktiv)<br/>SistemaUI::actualizar() (aktiver Slider -> offenes Dropdown -> umgekehrtes z)<br/>RecolectorCanvas::sincronizarDesdeSistema() + filtrarNoTapados()"]
    S3["Schritt 3: 3D-Canvas (Camara und Mundo, falls nicht in 2D abgefangen)<br/>RayoPantalla::desdePixel() -> PlanoCanvasUtil::cortar()<br/>Verwerfen falls distanciaColisionador() &lt; impacto.t<br/>Sortieren (Camara vor Mundo, dann t aufsteigend) -> SistemaUI::actualizar()"]
    REND["Rendering:<br/>Web-HUD (OverlayInterfaces) + 2D-Canvas / InterfazGrafica (UIRenderer auf ImDrawList)<br/>3D-Canvas innerhalb von SceneRenderer gezeichnet (CanvasRenderer3D + SDF ui3d)"]

    INP --> S1 --> S2 --> S3 --> REND
```
