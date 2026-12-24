# グローバルイベントおよび衝突通知 API

[Español](API_EVENTOS.md) · [English](API_EVENTOS.en.md) · [Português](API_EVENTOS.pt.md) · [Русский](API_EVENTOS.ru.md) · [Deutsch](API_EVENTOS.de.md) · **日本語**

FunshiEngine は、Java および Kotlin スクリプト向けに公開クラス `Eventos`、`Evento`、`EventoColision`、`FiltroColision` を通じて利用可能なネイティブ C++ グローバルイベントシステム（`EventosScript`）を提供します。

任意のスクリプトが、発生元の GameObject に紐づくことなくエンジンイベント（GameObject 間の衝突やシーン遷移）を受信し、カスタムイベントを発行・購読できます。

## 1. 公開 API クラス

### `Eventos`

| 定数 / メソッド | 説明 |
|---|---|
| `Eventos.COLISION_INICIO` (`"ColisionInicio"`) | 2 つのコライダー間の接触開始（RigidBody の有無を問わず動作。RigidBody なしでは物理応答なし）。 |
| `Eventos.COLISION_PERSISTENCIA` (`"ColisionPersistencia"`) | 2 つのコライダー間の接触継続。 |
| `Eventos.COLISION_FIN` (`"ColisionFin"`) | 2 つのコライダー間の接触終了。 |
| `Eventos.ESCENA_CARGADA` (`"EscenaCargada"`) | エンジンがシーンの読み込みと初期化を完了した通知。 |
| `Eventos.ESCENA_DESCARGADA` (`"EscenaDescargada"`) | エンジンが現在のシーンをアンロードする直前の通知。 |
| `Eventos.PASO_FIJO` (`"PasoFijo"`) | 物理の固定サブステップ（プロジェクトの 1/hz）の開始。`datos` にはサブステップの秒数が入ります。シミュレーションと同じ間隔で動かす力やロジック向けです。 |
| `Eventos.ORIGEN_MOTOR` (`1`) / `Eventos.ORIGEN_PERSONALIZADO` (`2`) | エンジン内部イベントとスクリプト発行イベントを区別します。 |
| `Eventos.suscribir(String nombre, AlEvento oyente)` | 一般またはカスタムイベントを購読し、識別子（`long`）を返します。 |
| `Eventos.suscribir(String nombre, long filtroObjeto, AlEvento oyente)` | 送信元または関連オブジェクトのハンドルで絞り込んで購読します。 |
| `Eventos.suscribirUnico(String nombre, String clave, AlEvento oyente)` | 同一スクリプトインスタンスと `clave` の重複を防いで購読します。 |
| `Eventos.suscribirColision(String tipo, AlColisionar oyente)` | `COLISION_INICIO`、`COLISION_PERSISTENCIA`、`COLISION_FIN` を `EventoColision` 型で購読します。 |
| `Eventos.suscribirColision(String tipo, FiltroColision filtro, AlColisionar oyente)` | JNI 呼び出し前に C++ 側でフィルタリングして衝突イベントを購読します。 |
| `Eventos.suscribirColisionUnico(String tipo, String clave, FiltroColision filtro, AlColisionar oyente)` | フィルタとキー重複排除付きの衝突購読。 |
| `Eventos.alColisionInicio(...)` / `alColisionPersistencia(...)` / `alColisionFin(...)` | `FiltroColision` の有無に対応するショートカットメソッド。 |
| `Eventos.alPasoFijo(AlPasoFijo oyente)` | ショートカット: 固定サブステップごとに `oyente.paso(秒)` を呼びます。C++ では `alPasoFijo<MyScript, &MyScript::method>(this)`。 |
| `Eventos.desuscribir(long idSuscripcion)` | 購読を手動で解除します。 |
| `Eventos.publicar(String nombre [, String datos [, long emisor]])` | カスタムイベントを発行します（エンジン予約名の場合は `false`）。 |
| `Eventos.esEventoDelMotor(String nombre)` | 指定名がエンジン予約イベントかどうかを返します。 |
| `Eventos.objetoValido(long objeto)` | ハンドルが現在シーン内の有効な GameObject かどうかを返します。 |
| `Eventos.cantidadSuscriptores(String nombre)` | 対象イベントの有効な購読者数（`""` の場合は合計）を返します。 |

### `EventoColision`

- フィールド: `nombre`、`tipo`（`INICIO`、`PERSISTENCIA`、`FIN`）、`objetoA`、`objetoB`、`colliderA`、`colliderB`、`idObjetoA`、`idObjetoB`、`nombreA`、`nombreB`、`etiquetaA`、`etiquetaB`、`puntoX/Y/Z`、`normalX/Y/Z`、`impulso`、`esSensor`。
- メソッド: `involucraObjeto(long)`、`involucraEtiqueta(String)`、`entreEtiquetas(String, String)`、`otroObjeto(long)`、`objetoConEtiqueta(String)`。

### `FiltroColision`

- `FiltroColision.todos()`
- `FiltroColision.porObjeto(long objeto)`
- `FiltroColision.porEtiqueta(String etiqueta)`
- `FiltroColision.entreEtiquetas(String etiquetaA, String etiquetaB)`

### `Evento`

- フィールド: `nombre`、`origen`、`datos`（UTF-8）、`emisor`（`long`）、`colision`（`EventoColision` または `null`）。
- メソッド: `esDelMotor()`、`esPersonalizado()`、`esColision()`、`comoColision()`。

## 2. Java スクリプトからの使用

### 衝突の購読とイベント発行

```java
public class GestorColisiones implements Comportamiento {
    private long subColision;

    @Override
    public void iniciar(long objeto) {
        FiltroColision filtro = FiltroColision.entreEtiquetas("EntidadA", "EntidadB");
        subColision = Eventos.alColisionInicio(filtro, this::procesarColision);
    }

    private void procesarColision(EventoColision ev) {
        long objetivo = ev.objetoConEtiqueta("EntidadB");
        long emisor = ev.objetoConEtiqueta("EntidadA");
        if (!Eventos.objetoValido(objetivo) || !Eventos.objetoValido(emisor)) return;

        String nombre = Nativo.nombre(objetivo);
        Eventos.publicar("EventoPersonalizado", "{\"objetivo\":\"" + nombre + "\"}", emisor);
    }

    @Override
    public void actualizar(long objeto, double dt) {}

    @Override
    public void detener(long objeto) {
        Eventos.desuscribir(subColision);
    }
}
```

### カスタムイベントの購読

```java
public class ReceptorEvento implements Comportamiento {
    private long subEvento;

    @Override
    public void iniciar(long objeto) {
        subEvento = Eventos.suscribirUnico("EventoPersonalizado", "clave_unica", this::alRecibir);
    }

    private void alRecibir(Evento ev) {
        Nativo.imprimir(ev.nombre + ": " + ev.datos);
    }

    @Override
    public void actualizar(long objeto, double dt) {}

    @Override
    public void detener(long objeto) {
        Eventos.desuscribir(subEvento);
    }
}
```

## 3. ライフサイクルと保証

- **自動クリーンアップ:** すべての購読は登録したスクリプトインスタンスに紐づきます。スクリプトの停止・再読み込み・アンロード時にリスナーと JNI 参照は自動的に解放されます。
- **シーンを跨ぐ永続オブジェクト:** `Escena.mantenerEntreEscenas(obj, true)` を設定したオブジェクト上のスクリプトはシーン遷移後も購読を保持し、シミュレーション終了時にすべてのグローバル購読が解放されます。
- **順序と再入性:** コールバックはメインスレッド上で決定的な FIFO 順に実行されます。配信中の購読・解除は安全であり、再帰深度には上限があります。
- **発生元の分離:** `Eventos.publicar(...)` はエンジン予約イベント名（`ColisionInicio`、`ColisionPersistencia`、`ColisionFin`、`EscenaCargada`、`EscenaDescargada`、`PasoFijo`）を拒否します。
