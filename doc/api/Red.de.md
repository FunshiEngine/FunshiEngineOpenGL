# API-Referenz — Red

[Español](Red.md) · [English](Red.en.md) · [Português](Red.pt.md) · [Русский](Red.ru.md) · **Deutsch** · [日本語](Red.ja.md)

Mehrspieler-Subsystem der Engine auf Basis von UDP. Definiert das Binärformat der Pakete und die Sitzung `SesionRed` (autoritativer Server oder Client mit Challenge-Handshake, zuverlässige und unzuverlässige Kanäle, ACK, Neuübertragung, Ping und Timeout) und darauf aufbauend die Netzwerk-API für Skripte `RedScripts` mit typisierten Nachrichten, geordneten Kanälen, fragmentierten Nachrichten, Hinweisen an Listener und synchronisiertem Szenenwechsel.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Red/ProtocoloRed.h`](../../FunshiEngineGL/src/Red/ProtocoloRed.h)

### `enum FunshiRed::TipoPaquete`

Pakettyp des UDP-Protokolls: Handshake (`HandshakeReq`, `Desafio`, `Respuesta`, `HandshakeAck`, `Rechazo`), Daten (`DatosUnreliable`, `DatosReliable`), Bestätigung (`Ack`), Heartbeat (`Ping`, `Pong`) und `Desconexion`.

### `enum FunshiRed::MotivoRed`

Grund, aus dem eine Verbindung geschlossen wurde oder nicht geöffnet werden konnte, etwa Schließen durch die Gegenseite oder lokal, ausbleibende Antwort, voller Server, abweichende Version oder abweichendes Spiel, falsches Passwort, verlorene zuverlässige Sendung, Ablehnung oder Ausschluss durch den Server, nicht aufgelöster Name oder nicht abgeschlossener Beitritt. Wird im Feld `ack` eines Pakets `Rechazo` oder `Desconexion` übertragen und steht den Skripten zur Verfügung.

### `struct FunshiRed::CabeceraPaquete`

14-Byte-Header jedes Pakets: magische Zahl `FNSH`, Typ, Kanal-Byte (Bit 0 zuverlässig, Bit 1 Nachricht der Skript-API), Sequenznummer, Feld `ack`, ID des Peers und Größe der Nutzlast.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `int codificarPaquete(const CabeceraPaquete & cab,const void * payload,std::uint8_t * outBuf,int maxOut)` | Serialisiert den Header in Little-Endian und kopiert die Nutzlast nach `outBuf`. Gibt die geschriebenen Bytes zurück oder 0, wenn der Puffer null ist, die Nutzlast das Maximum überschreitet oder nicht in `maxOut` passt. |
| `bool decodificarPaquete(const std::uint8_t * buf,int tam,CabeceraPaquete & outCab,const std::uint8_t * & outPayload)` | Liest den Header aus `buf`, prüft die magische Zahl sowie, dass die deklarierte Nutzlastgröße in das Maximum und in `tam` passt, und lässt `outPayload` auf die Nutzlast zeigen (oder `nullptr`, wenn sie leer ist). Gibt `false` zurück, wenn das Paket ungültig ist. |
| `inline void escribirU16(std::uint8_t * p,std::uint16_t v)` | Schreibt eine 16-Bit-Ganzzahl in Little-Endian nach `p`. |
| `inline void escribirU32(std::uint8_t * p,std::uint32_t v)` | Schreibt eine 32-Bit-Ganzzahl in Little-Endian nach `p`. |
| `inline void escribirU64(std::uint8_t * p,std::uint64_t v)` | Schreibt eine 64-Bit-Ganzzahl in Little-Endian nach `p`. |
| `inline std::uint16_t leerU16(const std::uint8_t * p)` | Liest eine 16-Bit-Little-Endian-Ganzzahl ab `p` und gibt sie zurück. |
| `inline std::uint32_t leerU32(const std::uint8_t * p)` | Liest eine 32-Bit-Little-Endian-Ganzzahl ab `p` und gibt sie zurück. |
| `inline std::uint64_t leerU64(const std::uint8_t * p)` | Liest eine 64-Bit-Little-Endian-Ganzzahl ab `p` und gibt sie zurück. |
| `std::uint64_t sipHash24(const std::uint8_t clave[16],const void * datos,std::size_t tam)` | Berechnet den 64-Bit-SipHash-2-4-Digest von `tam` Bytes aus `datos` mit dem 16-Byte-Schlüssel. Wird für die Challenges des Handshakes und die Passwortprüfung verwendet; verschlüsselt nicht. |
| `inline bool seqEsMasReciente(std::uint16_t a,std::uint16_t b)` | Gibt `true` zurück, wenn die Sequenz `a` unter Berücksichtigung des zirkulären 16-Bit-Überlaufs nach `b` liegt. |

## [`Red/ProtocoloRed.cpp`](../../FunshiEngineGL/src/Red/ProtocoloRed.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `inline std::uint64_t rotl(std::uint64_t x,int b)` | Gibt `x` um `b` Bits nach links rotiert zurück. |
| `inline void ronda(std::uint64_t & v0,std::uint64_t & v1,std::uint64_t & v2,std::uint64_t & v3)` | Wendet eine SipRound-Runde von SipHash auf die vier Zustände `v0` bis `v3` an und ändert sie direkt. |

## [`Red/RedScripts.h`](../../FunshiEngineGL/src/Red/RedScripts.h)

### `enum FunshiRed::CanalRed`

Kanal einer typisierten Nachricht: `NoConfiable` (kann verloren gehen, und nur die neueste jedes Spielers wird zugestellt), `Confiable` (kommt immer an, in beliebiger Reihenfolge) oder `EnOrden` (kommt immer an, und zwar in der Sendereihenfolge).

### `enum FunshiRed::AvisoRed`

Benachrichtigung, die die Listener von `RedScripts` erhalten: Beitritt und Austritt von Spielern auf dem Server (`ConectarJugador`, `DesconectarJugador`, `PedirEntrada`), Verbindung, Fehlschlag oder Verlust beim Client (`Conectarse`, `FallarConexion`, `PerderConexion`), Eintreffen einer Nachricht (`Recibir`) und bei allen geladene Szene (`EscenaListaEnTodos`).

### `enum FunshiRed::EstadoRed`

Zustand der Netzwerk-API für Skripte: `Desconectado`, `Servidor`, `Conectando` (löst den Namen auf, führt den Handshake durch oder wartet auf die Genehmigung) oder `Conectado`.

### `struct FunshiRed::DatosAvisoRed`

Daten, die ein Netzwerk-Listener erhält: die Benachrichtigung, der Spieler, der Grund, Typ, Bytes und Kanal einer Nachricht, der beim Beitrittsantrag gesendete Text oder der Name der Szene sowie `aceptar`, das der Listener von `PedirEntrada` auf `false` setzt, um abzulehnen. Die Zeiger gelten nur während des Aufrufs.

### `struct FunshiRed::OpcionesServidorRed`

Optionen beim Starten eines Servers: Spielpasswort (leer = ohne Passwort), Spielkennung, Abhör-IP und ob der Server einen lokalen Spieler hat (ID 0).

### `struct FunshiRed::OpcionesConexionRed`

Optionen beim Verbinden als Client: Spielpasswort, Beitrittstext für den Server (zum Beispiel der Spielername) und Spielkennung.

### `class FunshiRed::RedScripts`

Netzwerk-API für Skripte auf Basis einer `SesionRed`. Ergänzt einen zweistufigen Beitritt mit Passwortprüfung und manueller Genehmigung, typisierte Nachrichten auf drei Kanälen, zuverlässige Nachrichten von bis zu 64 KB, die in Stücke aufgeteilt werden, Benachrichtigungen, die die von jedem Skript registrierten Listener im Hauptthread aufrufen, Namensauflösung im Hintergrund und einen zwischen Server und Clients synchronisierten Szenenwechsel.

| Funktion | Beschreibung |
|---|---|
| `explicit RedScripts(SesionRed & sesion)` | Erzeugt die API auf der angegebenen Sitzung im Zustand `Desconectado`. |
| `~RedScripts()` | Schließt die Verbindung und entfernt alle Listener, wobei ihre Freigabefunktionen aufgerufen werden. |
| `RedScripts(const RedScripts &) = delete` | Gelöschter Kopierkonstruktor: `RedScripts` kann nicht kopiert werden. |
| `RedScripts & operator =(const RedScripts &) = delete` | Gelöschter Kopierzuweisungsoperator: `RedScripts` kann nicht kopiert werden. |
| `bool iniciarServidor(int puerto,int maxJugadores,const OpcionesServidorRed & opciones={})` | Schließt jede Verbindung, legt die Spiel-id fest und startet die Sitzung als Server auf `puerto` (0 = vom System gewählt) mit der maximalen Spielerzahl und den angegebenen Optionen. Gibt `false` zurück, wenn der Port ungültig ist oder nicht geöffnet werden konnte. |
| `bool conectar(const std::string & direccion,int puerto,const OpcionesConexionRed & opciones={})` | Schließt jede Verbindung und beginnt, sich als Client zu verbinden: mit einer IP wird der Handshake sofort gestartet; mit einem Namen wird ein abgekoppelter Thread gestartet, der ihn auflöst, und `true` zurückgegeben; existiert er nicht, trifft die Meldung `FallarConexion` ein. Gibt bei leerer Adresse oder ungültigem Port `false` zurück. |
| `void desconectar()` | Schließt die Sitzung, ohne Meldungen auszugeben, setzt den Zustand zurück und verwirft die zurückgehaltenen Meldungen und Nachrichten; die Listener bleiben registriert. |
| `bool expulsar(int jugador)` | Wirft auf dem Server den Spieler mit dem Grund `Expulsado` hinaus. Gibt `false` zurück, wenn es kein Server ist oder der Spieler nicht existiert. |
| `EstadoRed estado() const` | Gibt den aktuellen Zustand der Netzwerk-API zurück. |
| `bool esServidor() const` | Gibt `true` zurück, wenn es als Server fungiert. |
| `bool estaConectado() const` | Gibt `true` zurück, wenn es ein verbundener und genehmigter Client ist. |
| `int miId() const` | Gibt auf dem Server 0 zurück, bei einem verbundenen Client die zugewiesene id und andernfalls -1. |
| `std::vector<int> jugadores() const` | Gibt die ids der Spieler der Partie zurück: auf dem Server die 0, wenn ein lokaler Spieler vorhanden ist, und die zugelassenen Clients; auf dem Client den Server (0) und die eigene id. |
| `int cantidadConectados() const` | Gibt zurück, wie viele andere genehmigte Geräte verbunden sind: die genehmigten Clients auf dem Server, 1 bei einem verbundenen Client und 0, wenn keine Verbindung besteht. |
| `float ping(int jugador) const` | Gibt die Round-Trip-Zeit in Millisekunden zum Spieler zurück oder -1, wenn er nicht zugelassen ist oder dies nicht zutrifft (auf dem Client gilt nur Spieler 0). |
| `float perdida(int jugador) const` | Gibt den aktuellen Anteil der mit dem Spieler verlorenen Pakete zurück (0 bis 1) oder -1, wenn er nicht zugelassen ist oder dies nicht zutrifft. |
| `MotivoRed ultimoMotivo() const` | Gibt den Grund des letzten Schließens oder Verbindungsfehlers zurück. |
| `bool enviar(int destino,const std::string & tipo,const void * datos,int tam,CanalRed canal)` | Sendet eine typisierte Nachricht über den angegebenen Kanal an einen genehmigten Spieler, an alle (-1, vom Server) oder an den Server (vom Client). Gibt `false` zurück, wenn Typ oder Größe ungültig sind, das Ziel nicht passt oder eine Sendung nicht eingereiht werden konnte. |
| `int recibir(int * jugador,std::string * tipo,CanalRed * canal,void * buffer,int maxTam)` | Entnimmt die nächste typisierte Nachricht, die kein Listener übernommen hat, und schreibt Spieler, Typ und Kanal. Gibt ihre Größe zurück, 0, wenn keine vorhanden ist (oder die Nachricht leer ist), oder einen negativen Wert mit der erforderlichen Größe, wenn der Buffer nicht ausreicht, wobei die Nachricht in der Warteschlange bleibt. |
| `bool enviarCrudo(int destino,const void * datos,int tam,bool confiable)` | Sendet untypisierte Bytes außerhalb der Schicht typisierter Nachrichten, nur zwischen bereits genehmigten Rechnern: vom Client zum Server, vom Server zu einem Spieler oder an alle. Gibt `false` zurück, wenn kein gültiges Ziel vorhanden ist oder eine Sendung fehlgeschlagen ist. |
| `int recibirCrudo(int * jugador,void * buffer,int maxTam)` | Entnimmt die nächste untypisierte Nachricht und schreibt den Ursprungsspieler. Gibt ihre Größe zurück, 0, wenn keine vorhanden ist, oder einen negativen Wert mit der erforderlichen Größe, wenn der Buffer nicht ausreicht. |
| `int suscribir(Dueno dueno,AvisoRed aviso,const std::string & tipo,Oyente oyente,Funcion liberar={})` | Registriert einen Listener des Besitzers für den gegebenen Hinweis (bei `Recibir` nach `tipo` gefiltert, leer = beliebig) und gibt seine ID (> 0) zurück. Gibt 0 zurück und ruft `liberar` auf, wenn der Listener leer ist oder der Typ die maximale Länge übersteigt. |
| `bool desuscribir(int id)` | Entfernt den Listener mit dieser ID und ruft sein `liberar` auf (nach Ende des laufenden Aufrufs, wenn er gerade ausgeführt wird). Gibt `false` zurück, wenn er nicht existiert. |
| `void quitarDe(Dueno dueno)` | Entfernt alle Listener des Besitzers oder alle, wenn er `nullptr` ist. |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | Gibt die Anzahl der Listener des Besitzers zurück oder die Gesamtzahl, wenn er `nullptr` ist. |
| `void actualizar(float dt)` | Einmal pro Frame aufgerufen: stellt die zurückgehaltenen Benachrichtigungen zu, schließt eine laufende Namensauflösung ab, lässt die Sitzung voranschreiten, verarbeitet ihre Ereignisse und Nachrichten durch Aufruf der Listener und schließt Clients aus (oder lässt die eigene Verbindung fehlschlagen), die den Beitritt nicht innerhalb von `kTiempoEntrada` Sekunden abgeschlossen haben. |
| `void retenerAvisos(bool retener)` | Aktiviert oder deaktiviert das Zurückhalten von Hinweisen: Solange es aktiv ist (zum Beispiel bei pausiertem Spiel), werden die Hinweise mit Ausnahme von `PedirEntrada` in eine Warteschlange gestellt und beim Deaktivieren der Reihe nach zugestellt. |
| `std::size_t avisosRetenidos() const` | Gibt zurück, wie viele Benachrichtigungen auf die Zustellung warten. |
| `void fijarPedirEscena(PedirEscena pedir)` | Legt die Funktion fest, mit der die API das Spiel auffordert, eine Szene nach Namen zu laden; sie muss `false` zurückgeben, wenn die Szene nicht existiert oder bereits ein Wechsel angefordert ist. |
| `bool cambiarEscenaParaTodos(const std::string & nombre)` | Fordert auf dem Server an, die Szene lokal zu laden, und sendet jedem genehmigten Client die Anforderung, in sie zu wechseln; wenn alle fertig sind, wird `EscenaListaEnTodos` ausgegeben. Gibt `false` zurück, wenn es kein Server ist, der Name ungültig ist, ein anderer Wechsel läuft oder die Szene nicht angefordert werden konnte. |
| `bool cambiandoEscenaParaTodos() const` | Gibt `true` zurück, solange der Server darauf wartet, dass alle die angeforderte Szene fertig geladen haben. |
| `const std::string & escenaDeLaPartida() const` | Gibt die letzte Szene zurück, die der Server für alle angefordert hat, oder eine leere Zeichenkette, wenn er keine angefordert hat. |
| `void empezarCargaEscena()` | Markiert den Beginn des Ladens einer Szene: ab diesem Zeitpunkt werden eintreffende Nachrichten und Meldungen für die neue Szene zurückgehalten. |
| `void terminarCargaEscena()` | Markiert das Ende des Szenenladens: Ein Client teilt dem Server mit, dass er die angeforderte Szene geladen hat, und stellt das während des Ladens Zurückgehaltene zu; ein synchronisierender Server markiert sich als bereit und prüft, ob bereits alle geladen haben. |
| `bool cargandoEscena() const` | Gibt `true` zurück, solange ein Szenenladevorgang läuft. |
| `std::size_t retenidosPorEscena() const` | Gibt zurück, wie viele Nachrichten und Hinweise auf den Abschluss des Szenenladens warten. |
| `SesionRed & sesion()` | Gibt die zugrunde liegende `SesionRed` zurück. |
| `static RedScripts & global()` | Gibt die globale Instanz von `RedScripts` zurück, die auf Basis von `sesionRedGlobal()` konstruiert wird. |
| `void reiniciarEstado()` | Kehrt zu `Desconectado` zurück und leert die Namensauflösung, die Teams, die Nachrichtenwarteschlangen und den Synchronisationszustand der Szenen. |
| `void procesarEventosSesion()` | Verbraucht die Ereignisse der Sitzung: auf dem Server wird die Ausstattung eines neuen Spielers erstellt und ihm die Begrüßung gesendet, der gegangene entfernt und `DesconectarJugador` gemeldet, wenn er zugelassen war; auf dem Client wird beim Verbinden die Ausstattung des Servers vorbereitet und bei einem Abbruch `FallarConexion` oder `PerderConexion` gemeldet. |
| `void procesarMensajes()` | Übernimmt die Nachrichten der Sitzung und leitet sie an die Skriptebene oder an die Warteschlange für untypisierte Nachrichten; solange der Client auf die Zulassung wartet, werden nur die geordneten Nachrichten verarbeitet und der Rest zurückgehalten. |
| `void procesarCapa(Equipo & equipo,int jugador,MensajeRecibido & msg)` | Verarbeitet eine Nachricht der Skriptebene: trägt sie eine Sequenz (und ist sie zuverlässig), wird sie durch die Eingangsreihenfolge geleitet; andernfalls wird sie direkt entpackt. |
| `void procesarEnOrden(Equipo & equipo,int jugador,MensajeRecibido msg)` | Ist die Sequenz die erwartete, werden die Nachricht und die dahinter wartenden der Reihe nach entpackt; ist sie später, wird sie außer der Reihe gespeichert (bis zu einer Obergrenze), und ist sie früher, wird sie verworfen. |
| `void procesarDesempaquetado(Equipo & equipo,int jugador,const std::uint8_t * p,int tam,std::uint8_t marca)` | Interpretiert den Körper einer Nachricht gemäß ihrer Markierung: übergibt ihn an `procesarControl`, wenn es eine Steuernachricht ist, sammelt Teilstücke und liefert die zusammengesetzte Nachricht beim Empfang des letzten aus oder liefert eine einfache typisierte Nachricht aus. Verwirft die Daten nicht zugelassener Clients und inkonsistente Teilstücke. |
| `void procesarControl(Equipo & equipo,int jugador,const std::uint8_t * p,int tam)` | Verarbeitet eine Steuernachricht: auf dem Server wird der Beitritt des Clients mit dem Passwortnachweis validiert (bei Nichtübereinstimmung Hinauswurf mit `ClaveIncorrecta`) oder registriert, dass er die Szene geladen hat; auf dem Client wird auf die Begrüßung mit dem Nachweis und seinem Text geantwortet, bei Annahme beigetreten und Szenenanforderungen werden verarbeitet. |
| `void entregar(int jugador,std::string tipo,CanalRed canal,const std::uint8_t * datos,int tam)` | Übergibt eine typisierte Nachricht: hält sie zurück, wenn gerade eine Szene lädt, meldet `Recibir`, wenn ein Listener diesen Typ akzeptiert, oder reiht sie für `recibir` ein, wobei die älteste verworfen wird, wenn die Warteschlange voll ist. |
| `void entregarCrudo(MensajeRecibido msg)` | Reiht eine untypisierte Nachricht für `recibirCrudo` ein, wobei die älteste verworfen wird, wenn die Warteschlange voll ist. |
| `void avisar(DatosAvisoRed & datos)` | Gibt eine Benachrichtigung aus: hält sie zurück, wenn ein Szenenladevorgang läuft oder die Benachrichtigungen zurückgehalten werden (außer `PedirEntrada`), und ruft andernfalls die Listener auf. |
| `void llamarOyentes(DatosAvisoRed & datos)` | Ruft mit dem im Thread festgelegten Besitzer jeden aktiven Listener auf, der die Benachrichtigung (und bei `Recibir` den Typ) abonniert hat, wobei seine Ausnahmen abgefangen und protokolliert werden; gibt die Listener frei, die sich während ihres eigenen Aufrufs entfernt haben. |
| `void entregarRetenidos()` | Ist das Zurückhalten von Meldungen deaktiviert, werden die zurückgehaltenen Meldungen der Reihe nach zugestellt. |
| `void retenerPorEscena(bool mensaje,const DatosAvisoRed & datos)` | Speichert eine Kopie der Nachricht oder des Hinweises samt ihrer Bytes, um sie nach Abschluss des Szenenladens zuzustellen; beim Überschreiten der Obergrenze wird die älteste verworfen. |
| `void entregarRetenidosEscena()` | Solange kein Szenenladevorgang läuft, wird das währenddessen Zurückgehaltene der Reihe nach als Nachricht oder Meldung erneut zugestellt. |
| `bool mandarEscena(int jugador,const std::string & nombre)` | Sendet dem Spieler die Steuernachricht, die den Wechsel zur angegebenen Szene anfordert. Gibt zurück, ob sie in die Warteschlange gestellt werden konnte. |
| `void recibirPedidoEscena(const std::string & nombre)` | Beginnt auf dem Client, das Eintreffende zurückzuhalten, und fordert das Spiel auf, die vom Server angeforderte Szene zu laden; ist dies nicht möglich, wird das Laden beendet und in der aktuellen Szene fortgefahren. |
| `void marcarListo(int jugador)` | Entfernt den Spieler aus denen, die die Szene noch laden müssen, und prüft, ob bereits alle fertig sind. |
| `void comprobarEscenaLista()` | Synchronisiert der Server gerade, hat er lokal bereits geladen und fehlt kein Spieler, wird die Synchronisierung beendet und `EscenaListaEnTodos` mit dem Namen der Szene ausgegeben. |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | Deaktiviert das Abonnement und entfernt es aus der Registry; ist es nicht in Verwendung, wird sein `liberar` aufgerufen und werden seine Funktionen freigegeben, andernfalls geschieht dies am Ende des laufenden Aufrufs. |
| `bool enviarCapa(int jugador,Equipo & equipo,std::uint8_t marcaBase,const std::vector<std::uint8_t> & cuerpo,bool confiable)` | Setzt das Paket der Skriptschicht mit der Markierung, gegebenenfalls der Sequenz des Rechners und dem Inhalt zusammen und sendet es über die Sitzung. Gibt `false` zurück, wenn es nicht eingereiht werden konnte; die Sequenz wird nur weitergezählt, wenn gesendet wurde. |
| `bool enviarControl(int jugador,std::uint8_t codigo,const std::vector<std::uint8_t> & datos)` | Sendet dem Spieler eine zuverlässige, geordnete Steuernachricht mit dem angegebenen Code und den angegebenen Daten. Gibt `false` zurück, wenn der Rechner nicht existiert oder nicht eingereiht werden konnte. |
| `bool enviarA(int jugador,Equipo & equipo,const std::string & tipo,const void * datos,int tam,CanalRed canal)` | Sendet eine typisierte Nachricht an einen Rechner: in einem einzigen Paket, wenn sie hineinpasst, oder in geordnete zuverlässige Teilstücke aufgeteilt, wenn in der Warteschlange für zuverlässige Nachrichten Platz für alle ist. Gibt `false` zurück, wenn sie über einen unzuverlässigen Kanal nicht hineinpasst oder Platz fehlt. |
| `void empezarConexion(const DireccionUdp & direccion)` | Startet die Verbindung der Sitzung zur aufgelösten Adresse; bei einem Fehlschlag wird der Grund gespeichert und zu `Desconectado` zurückgekehrt. |
| `void fallar(MotivoRed motivo)` | Schließt die Sitzung, setzt den Zustand zurück, speichert den Grund und gibt die Meldung `FallarConexion` aus. |
| `void aprobar(int jugador,Equipo & equipo,const std::string & texto)` | Gibt `PedirEntrada` mit dem Text des Clients aus; lehnt der Listener ab, schließt sie ihn mit `RechazadoPorServidor` aus, andernfalls markiert sie ihn als genehmigt, bestätigt ihm den Beitritt, meldet `ConectarJugador` und fordert ihn, falls eine Spielszene vorhanden ist, auf, sie zu laden. |
| `void entrarCliente()` | Versetzt den Client in `Conectado`, gibt `Conectarse` aus und verarbeitet die Nachrichten, die vor der Genehmigung zurückgehalten wurden. |
| `std::uint64_t pruebaClave(const std::string & clave,std::uint64_t numero) const` | Gibt den Passwortnachweis zurück: leitet mit SipHash aus dem Passwort einen 16-Byte-Schlüssel ab und signiert damit die Nummer der Begrüßung, sodass das Passwort nicht über das Netzwerk übertragen wird. |

### `struct FunshiRed::RedScripts::MensajeTipado`

Typisierte Nachricht, die darauf wartet, dass ein Skript sie mit `recibir` liest: Ursprungsspieler, Typ, Kanal und Bytes.

### `struct FunshiRed::RedScripts::Armado`

Zustand des Zusammensetzens einer in Stücke aufgeteilten Nachricht: ob es aktiv ist, der Typ, der Kanal, die erwartete Gesamtgröße und die bisher empfangenen Bytes.

### `struct FunshiRed::RedScripts::Equipo`

Zustand pro entferntem Gerät: ob es genehmigt wurde, die Willkommensnummer, die Wartezeit für den Beitritt, die geordneten Sende- und Empfangssequenzen, die außer der Reihe eingetroffenen Nachrichten, das Zusammensetzen der Stücke und beim Client die vor der Genehmigung empfangenen Nachrichten.

### `struct FunshiRed::RedScripts::Suscripcion`

Eintrag eines Listeners: ID, Besitzer, gefilterte Benachrichtigung und gefilterter Typ, die Listener-Funktion, die Freigabefunktion, ob er noch aktiv ist und wie viele laufende Aufrufe ihn verwenden.

### `struct FunshiRed::RedScripts::AvisoRetenido`

Zurückgehaltene Benachrichtigung, während die Benachrichtigungen pausiert sind, mit einer eigenen Kopie der Bytes der Nachricht.

### `struct FunshiRed::RedScripts::RetenidoEscena`

Während eines Szenenladevorgangs zurückgehaltene Nachricht oder Benachrichtigung mit einer Kopie ihrer Bytes; `mensaje` gibt an, ob sie als Nachricht oder als Benachrichtigung erneut zugestellt wird.

## [`Red/RedScripts.cpp`](../../FunshiEngineGL/src/Red/RedScripts.cpp)

### `struct FunshiRed::RedScripts::Resolucion`

Gemeinsamer Zustand der Auflösung eines Hostnamens in einem separaten Thread: mutex, ob sie abgeschlossen ist, ob sie erfolgreich war, und die gefundene Adresse.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `bool usaOrden(std::uint8_t marca)` | Gibt `true` zurück, wenn die Marke einer Nachricht der Skriptschicht einen geordneten Kanal, eine Steuernachricht oder ein Fragment angibt, das heißt, wenn sie eine Sequenznummer trägt. |
| `std::uint64_t numeroAlAzar()` | Gibt eine von null verschiedene 64-Bit-Zufallszahl aus einem `mt19937_64`-Generator zurück, der einmalig mit `std::random_device` initialisiert wird. |
| `void agregar(std::vector<std::uint8_t> & v,const void * p,std::size_t n)` | Hängt am Ende des Vektors `n` Bytes ab `p` an. |

## [`Red/SesionRed.h`](../../FunshiEngineGL/src/Red/SesionRed.h)

### `enum FunshiRed::EstadoSesion`

Zustand einer `SesionRed`: `Desconectado`, `Host` (Server), `Conectando` (Client im Handshake) oder `Conectado`.

### `struct FunshiRed::MensajeRecibido`

Von der Sitzung empfangene Nachricht: ID des Ursprungs-Peers, ob sie über den zuverlässigen Kanal eintraf, ob sie zur Skriptschicht gehört (`capa`), und ihre Bytes.

### `enum FunshiRed::TipoEventoRed`

Ereignis der Sitzung: auf dem Server `JugadorConectado` und `JugadorDesconectado`; beim Client `Conectado`, `ConexionFallida` und `ConexionPerdida`.

### `struct FunshiRed::EventoRed`

Ereignis der Sitzung mit seinem Typ, dem betroffenen Peer (0 = der Server aus Sicht eines Clients) und dem Grund.

### `class FunshiRed::SesionRed`

UDP-Mehrspielersitzung als autoritativer Server (bis zu 16 Clients) oder als Client. Implementiert den Handshake mit Challenge, den sequenzierten unzuverlässigen Kanal und den zuverlässigen mit ACK, Neuübertragung und Duplikaterkennung, Heartbeats mit Messung von Ping und Verlust, Zeitüberschreitungen, Ausschluss sowie Warteschlangen für Nachrichten und Ereignisse. Nicht threadsicher: wird vom Hauptthread aus verwendet.

| Funktion | Beschreibung |
|---|---|
| `SesionRed() = default` | Standardkonstruktor: getrennte Sitzung und kein geöffneter Socket. |
| `~SesionRed()` | Ruft `cerrar` auf, wobei den Peers die Trennung mitgeteilt und der Socket geschlossen wird. |
| `SesionRed(const SesionRed &) = delete` | Gelöschter Kopierkonstruktor: `SesionRed` kann nicht kopiert werden. |
| `SesionRed & operator =(const SesionRed &) = delete` | Gelöschter Kopierzuweisungsoperator: `SesionRed` kann nicht kopiert werden. |
| `bool iniciarHost(std::uint16_t puerto,int maxClientes=10,const std::string & ipEscucha=std::string ())` | Schließt die vorherige Sitzung, öffnet den Socket als Server auf `puerto` über `ipEscucha` (leer = alle Schnittstellen), erzeugt das Geheimnis für die Challenges und wechselt zu `Host` mit bis zu `maxClientes` Clients (zwischen 1 und 16). Gibt `false` zurück, wenn die IP ungültig ist oder der Socket nicht geöffnet werden konnte. |
| `bool conectarCliente(const std::string & ip,std::uint16_t puerto)` | Löst `ip` auf (kann ein Name sein und während der Abfrage blockieren) und verbindet sich als Client. Gibt `false` mit dem Grund `NombreNoResuelto` zurück, wenn die Auflösung nicht möglich war. |
| `bool conectarCliente(const DireccionUdp & direccion)` | Schließt die vorherige Sitzung, öffnet einen Client-Socket, registriert den Server als Peer 0, wechselt zu `Conectando` und sendet den ersten Handshake. Gibt `false` zurück, wenn die Adresse ungültig ist oder der Socket nicht geöffnet werden konnte. |
| `void cerrar()` | Ist der Socket offen, wird `Desconexion` mit dem Token an jeden Client (als Server) oder an den Server (als verbundener Client) gesendet und der Grund `CerradaLocal` gesetzt; anschließend wird die Sitzung zurückgesetzt. |
| `bool expulsar(int peerId,MotivoRed motivo)` | Sendet auf dem Server dem Client zweimal ein `Desconexion` mit dem Grund und gibt ihn frei. Gibt `false` zurück, wenn es kein Server ist oder der Peer nicht aktiv ist. |
| `void actualizar(float dt)` | Lässt die Uhr voranschreiten (mit auf 0,25 s begrenztem `dt`) und verarbeitet die eingehenden Pakete; beim Client im Handshake sendet sie den Handshake erneut und schlägt bei Zeitüberschreitung fehl, und bei bestehender Verbindung sendet sie Pings, überträgt unbestätigte zuverlässige Pakete erneut und gibt wegen `SinRespuesta` oder `EnvioPerdido` frei oder schließt. |
| `bool enviar(int peerDestino,const void * datos,int tam,bool confiable,bool capa=false)` | Sendet Daten an einen Client (`peerDestino` > 0), an alle (-1 vom Server) oder an den Server (vom Client), über den zuverlässigen oder unzuverlässigen Kanal, und markiert die Nachricht mit `capa` als Nachricht der Skript-API. Gibt `false` zurück, wenn keine Verbindung besteht, die Größe ungültig ist oder ein Ziel fehlgeschlagen ist. |
| `int recibir(int * outPeerId,void * buffer,int maxTam)` | Verarbeitet die eingehenden Pakete und kopiert die nächste Nachricht in `buffer`. Gibt ihre Größe zurück, 0, wenn keine Nachrichten vorhanden sind, oder die erforderliche Größe als negativen Wert, wenn der Buffer nicht ausreicht oder null ist, wobei die Nachricht in der Warteschlange bleibt. |
| `bool tomarMensaje(MensajeRecibido & out)` | Verarbeitet die eingehenden Pakete und verschiebt die nächste vollständige Nachricht nach `out`. Gibt `false` zurück, wenn keine vorhanden ist. |
| `bool tomarEvento(EventoRed & out)` | Entnimmt das nächste Ereignis der Warteschlange nach `out`. Gibt `false` zurück, wenn keines vorhanden ist. |
| `void fijarIdJuego(std::uint32_t id)` | Legt die Spielkennung fest, die im Handshake übertragen wird; 0 akzeptiert jede. |
| `std::uint32_t idJuego() const` | Gibt die konfigurierte Spielkennung zurück. |
| `MotivoRed ultimoMotivo() const` | Gibt den Grund des letzten Schließens oder der letzten Ablehnung zurück. |
| `EstadoSesion estado() const` | Gibt den aktuellen Zustand der Sitzung zurück. |
| `int miPeerId() const` | Gibt die eigene id zurück: 0 auf dem Server, die zugewiesene bei einem verbundenen Client und -1, wenn keine vorhanden ist. |
| `int cantidadPeers() const` | Gibt die Anzahl der aktiven Clients auf dem Server zurück, 1 bei einem verbundenen Client und andernfalls 0. |
| `std::vector<int> peersActivos() const` | Gibt die ids der aktiven Clients auf dem Server zurück oder `{0}` bei einem verbundenen Client. |
| `float ping(int peerId) const` | Gibt die geglättete Round-Trip-Zeit zum Peer in Millisekunden zurück oder -1, wenn keine Messung vorliegt oder der Peer nicht vorhanden ist. |
| `float perdida(int peerId) const` | Gibt den gleitenden Mittelwert des Paketverlusts mit dem Peer zurück (0 bis 1) oder -1, wenn der Peer nicht vorhanden ist. |
| `std::uint16_t puertoLocal() const` | Gibt den lokalen Port des Sockets zurück. |
| `int espacioConfiable(int peerId) const` | Gibt zurück, wie viele zuverlässige Nachrichten für den Peer noch eingereiht werden können, bevor die Obergrenze `kMaxPendientes` erreicht ist, oder -1, wenn der Peer nicht vorhanden ist. |
| `int pendientesAck() const` | Gibt die Gesamtzahl der zuverlässigen Pakete zurück, die bei allen Peers auf Bestätigung warten. |
| `void simularPerdida(int porcentaje)` | Konfiguriert den Prozentsatz ausgehender Pakete, die zu Testzwecken ohne Senden verworfen werden; 0 deaktiviert die Simulation. |
| `void procesarEntrantes()` | Liest bis zu 256 Datagramme aus dem Socket, verwirft die nicht dekodierbaren und verteilt sie je nach Zustand an den Server- oder Client-Handler. |
| `void procesarPaqueteHost(const DireccionUdp & origen,const CabeceraPaquete & cab,const std::uint8_t * payload)` | Antwortet auf dem Server auf die Begrüßung mit einer an die Adresse gebundenen Challenge, validiert die Antwort (Version, Spiel und Challenge des aktuellen oder vorherigen Zeitfensters), um einen Platz zuzuweisen oder wegen vollen Servers abzulehnen, und verarbeitet für bekannte Peers ACK, Ping, Pong, Trennung mit Token und Daten. |
| `void procesarPaqueteCliente(const DireccionUdp & origen,const CabeceraPaquete & cab,const std::uint8_t * payload)` | Akzeptiert auf dem Client nur Pakete des Servers: antwortet auf die Challenge, schließt bei einer Ablehnung, wechselt mit der id und dem Token aus dem `HandshakeAck` zu `Conectado` und verarbeitet ACK, Ping, Pong, Trennung mit Token und Daten. |
| `void manejarDatosRecibidos(PeerRemoto & peer,const CabeceraPaquete & cab,const std::uint8_t * payload)` | Bestätigt zuverlässige Daten mit ACK und verwirft Duplikate, verwirft unzuverlässige Daten, die älter als die zuletzt empfangenen sind, und stellt die nicht leere Nachricht in die Warteschlange, wobei die älteste verworfen wird, wenn die Warteschlange voll ist. |
| `bool enviarAPeer(PeerRemoto & peer,const void * datos,int tam,bool confiable,bool capa)` | Kodiert ein Datenpaket mit der nächsten Sequenz des Kanals und sendet es an den Peer; ist es zuverlässig, wird es zur erneuten Übertragung gespeichert. Gibt `false` zurück, wenn der Peer nicht aktiv ist, die Größe ungültig ist oder die Warteschlange für zuverlässige Nachrichten voll ist. |
| `void enviarPaquete(const DireccionUdp & dest,TipoPaquete tipo,std::uint16_t peerId,std::uint16_t ack=0,const void * payload=nullptr,int tamPayload=0)` | Kodiert ein kleines Steuerpaket mit dem angegebenen Typ, der Peer-ID, dem Feld `ack` und der Nutzlast und sendet es. |
| `bool enviarCrudo(const DireccionUdp & dest,const void * datos,int tam)` | Sendet die Bytes über den Socket, sofern die Verlustsimulation nicht entscheidet, sie zu verwerfen (in diesem Fall wird `true` ohne Senden zurückgegeben). Gibt zurück, ob die Sendung vollständig war. |
| `void enviarSaludoCliente()` | Sendet dem Server den Handshake mit der Protokollversion und der Spiel-ID: als `Respuesta` mit der Challenge, wenn sie bereits empfangen wurde, andernfalls als `HandshakeReq`. |
| `PeerRemoto * buscarPeerPorDireccion(const DireccionUdp & dir)` | Gibt den aktiven Client mit dieser Adresse zurück oder `nullptr`, wenn keiner vorhanden ist. |
| `PeerRemoto * asignarNuevoPeer(const DireccionUdp & dir)` | Gibt den vorhandenen Peer mit dieser Adresse zurück oder weist ab dem zuletzt verwendeten den nächsten freien Platz mit einem zufälligen Token zu. Gibt `nullptr` zurück, wenn der Server voll ist. |
| `void confirmarAck(PeerRemoto & peer,std::uint16_t seqAck)` | Entfernt die zuverlässige Nachricht mit dieser Sequenz aus den ausstehenden Nachrichten des Peers und zählt sie, falls sie nicht erneut gesendet worden war, als verlustfrei zugestellt. |
| `bool yaRecibidoConfiable(PeerRemoto & peer,std::uint16_t seq)` | Registriert die Sequenz im Fenster der 1024 vom Peer empfangenen zuverlässigen Nachrichten und rückt es vor, wenn sie neuer ist. Gibt `true` zurück, wenn sie bereits empfangen wurde oder so alt ist, dass sie außerhalb des Fensters liegt. |
| `std::uint64_t desafioPara(const DireccionUdp & dir,std::uint64_t franja) const` | Berechnet die Challenge für die angegebene Adresse und das angegebene Zeitfenster als SipHash mit dem Sitzungsgeheimnis. |
| `MotivoRed validarSaludo(const CabeceraPaquete & cab,const std::uint8_t * payload,int tamMinimo) const` | Validiert Größe, Protokollversion und Spiel-ID eines Handshakes. Gibt `Ninguno` zurück, wenn er akzeptabel ist, oder `VersionDistinta` bzw. `JuegoDistinto`. |
| `void soltarPeerHost(PeerRemoto & peer,MotivoRed motivo)` | Gibt den Platz des Clients frei (wobei ihm die Trennung mitgeteilt wird, wenn der Grund `EnvioPerdido` ist), verwirft seine ungelesenen Nachrichten und reiht das Ereignis `JugadorDesconectado` mit dem Grund ein. |
| `const PeerRemoto * peerPorId(int peerId) const` | Gibt den aktiven Peer mit dieser id je nach Zustand zurück (Client 1 bis 16 auf dem Server, 0 bei einem verbundenen Client) oder `nullptr`. |
| `void recibirPong(PeerRemoto & peer,std::uint16_t seq)` | Setzt die Inaktivität des Peers zurück und aktualisiert, wenn der Pong zum wartenden Ping gehört, die geglättete RTT und den Verlust. |
| `static void anotarPerdida(PeerRemoto & peer,bool perdido)` | Aktualisiert den gleitenden Verlustdurchschnitt des Peers, wobei jedes Paket 10 % zählt. |
| `void cerrarPorMotivo(MotivoRed motivo)` | Schließt die Sitzung aus einem nicht angeforderten Grund: reiht `ConexionFallida` oder `ConexionPerdida` ein, wenn es ein Client war, benachrichtigt den Server, wenn eine Sendung verloren ging, speichert den Grund und setzt zurück. |
| `void reiniciar()` | Schließt den Socket, kehrt zu `Desconectado` zurück und leert die Peers, die Nachrichtenwarteschlange, die empfangene Challenge und das eigene Token. |

### `struct FunshiRed::SesionRed::EnvioConfiable`

Gesendetes und noch unbestätigtes zuverlässiges Paket: seine Sequenz, das bereits codierte Paket zur Neuübertragung, die Zeit seit dem letzten Senden, die Gesamtzeit und ob es bereits erneut gesendet wurde.

### `struct FunshiRed::SesionRed::PeerRemoto`

Zustand eines entfernten Peers: Adresse, Trennungstoken, Inaktivitäts- und Ping-Zeiten, Messung von RTT und Verlust, Sendesequenzen, zuletzt empfangene unzuverlässige Sequenz, Fenster der empfangenen zuverlässigen Pakete und Warteschlange ausstehender zuverlässiger Pakete.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `SesionRed & sesionRedGlobal()` | Gibt die globale Instanz von `SesionRed` zurück, die von der Skript-API verwendet wird. |

## [`Red/SesionRed.cpp`](../../FunshiEngineGL/src/Red/SesionRed.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::uint64_t aleatorio64()` | Gibt eine von null verschiedene 64-Bit-Zufallszahl aus einem `mt19937_64`-Generator zurück, der einmal mit `std::random_device` initialisiert wird. |

## [`Red/SocketUdp.h`](../../FunshiEngineGL/src/Red/SocketUdp.h)

### `struct FunshiRed::DireccionUdp`

IPv4-Adresse und UDP-Port (IP in Netzwerk-Byte-Reihenfolge, Port in Host-Byte-Reihenfolge) mit Umwandlung von und in Text.

| Funktion | Beschreibung |
|---|---|
| `bool operator ==(const DireccionUdp & o) const` | Gibt `true` zurück, wenn IP und Port übereinstimmen. |
| `bool operator !=(const DireccionUdp & o) const` | Gibt `true` zurück, wenn sich IP oder Port unterscheiden. |
| `bool valida() const` | Gibt `true` zurück, wenn IP und Port von null verschieden sind. |
| `static bool desdeTexto(const std::string & host,std::uint16_t puertoHost,DireccionUdp & out)` | Wandelt eine literale IP oder einen Hostnamen in eine Adresse mit dem angegebenen Port um; bei einem Namen wird `getaddrinfo` abgefragt, was blockieren kann. Gibt bei leerem Host, Port 0 oder nicht aufgelöstem Namen `false` zurück. |
| `static bool esIpLiteral(const std::string & host)` | Gibt `true` zurück, wenn der Text eine in Zahlen geschriebene IPv4-Adresse ist. |
| `std::string aTexto() const` | Gibt die Adresse als Text `ip:puerto` zurück. |

### `class FunshiRed::SocketUdp`

Plattformübergreifender, nicht blockierender IPv4-UDP-Socket (POSIX und Winsock2), den `SesionRed` verwendet: öffnet im Server- oder Client-Modus, sendet und empfängt Datagramme und schließt den Deskriptor.

| Funktion | Beschreibung |
|---|---|
| `SocketUdp() = default` | Standardkonstruktor: Socket geschlossen. |
| `~SocketUdp()` | Ruft `cerrar` auf, um den Deskriptor und unter Windows Winsock freizugeben. |
| `SocketUdp(const SocketUdp &) = delete` | Gelöschter Kopierkonstruktor: `SocketUdp` kann nicht kopiert werden. |
| `SocketUdp & operator =(const SocketUdp &) = delete` | Gelöschter Kopierzuweisungsoperator: `SocketUdp` kann nicht kopiert werden. |
| `bool abrirServidor(std::uint16_t puerto,std::uint32_t ipRed=0)` | Erzeugt einen nicht blockierenden Socket und bindet ihn an den angegebenen Port und die angegebene Schnittstelle (0 = alle); unter Windows macht sie ihn exklusiv und ignoriert Meldungen über unerreichbare Ports. Speichert den tatsächlichen lokalen Port und gibt `false` zurück, wenn dies fehlschlägt. |
| `bool abrirCliente()` | Öffnet den Socket auf einem vom System gewählten Port auf allen Schnittstellen. Gibt `false` zurück, wenn dies fehlschlägt. |
| `void cerrar()` | Schließt den Deskriptor, falls er offen ist, setzt den lokalen Port auf 0 und gibt unter Windows Winsock frei. |
| `bool abierto() const` | Gibt `true` zurück, wenn der Socket einen gültigen Deskriptor hat. |
| `std::uint16_t puertoLocal() const` | Gibt den gebundenen lokalen Port zurück oder 0, wenn er geschlossen ist. |
| `bool enviar(const DireccionUdp & destino,const void * datos,int tam) const` | Sendet das Datagramm an `destino`. Gibt `true` zurück, wenn alle Bytes gesendet wurden, und `false`, wenn der Socket geschlossen ist, Daten oder Ziel ungültig sind oder das Senden fehlgeschlagen ist. |
| `int recibir(DireccionUdp & origen,void * buffer,int maxTam) const` | Liest ein verfügbares Datagramm und schreibt seinen Ursprung. Gibt die gelesenen Bytes zurück, 0, wenn keine Pakete vorhanden waren (oder unter Windows bei einer Meldung über einen nicht erreichbaren Port), und -1 bei einem Fehler. |
| `bool crearNoBloqueante()` | Schließt den vorherigen Socket, initialisiert unter Windows Winsock und erstellt einen UDP-Socket im nicht blockierenden Modus. Gibt bei einem Fehlschlag `false` zurück. |

## [`Red/SocketUdp.cpp`](../../FunshiEngineGL/src/Red/SocketUdp.cpp)

### `struct FunshiRed::DireccionUdp::desdeTexto::LimpiarWsa`

Lokaler Windows-Guard in `DireccionUdp::desdeTexto`, der beim Verlassen der Funktion `WSACleanup` aufruft.

| Funktion | Beschreibung |
|---|---|
| `~LimpiarWsa()` | Ruft `WSACleanup` auf, um die Winsock-Initialisierung freizugeben. |
