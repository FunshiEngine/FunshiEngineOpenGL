# API リファレンス — Matematicas

[Español](Matematicas.md) · [English](Matematicas.en.md) · [Português](Matematicas.pt.md) · [Русский](Matematicas.ru.md) · [Deutsch](Matematicas.de.md) · **日本語**

エンジンの基本的な数学型。`vec3` と `vec2` は `float` のベクトルであり、別ライブラリとしてコンパイルされた C++ スクリプトがエンジンのシンボルに依存せずに使えるよう、ヘッダー内で完全に定義されている。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Matematicas/StructVec3.h`](../../FunshiEngineGL/src/Matematicas/StructVec3.h)

### `struct vec3`

加算、減算、スケーリング、大きさ、正規化、距離、外積、内積を備えた 3 成分の `float` ベクトル（`x`、`y`、`z`）。動的に読み込まれる C++ スクリプトが使えるようヘッダー内で完全に定義される。`Mesh` やその他のジオメトリ型が使用する。

| 関数 | 説明 |
|---|---|
| `vec3()` | ゼロベクトル (0, 0, 0) を構築する。 |
| `vec3(float x_,float y_,float z_)` | 指定された成分でベクトルを構築する。 |
| `vec3 operator +(const vec3 & v) const` | `v` との成分ごとの和を返す。 |
| `vec3 operator -(const vec3 & v) const` | `v` との成分ごとの差を返す。 |
| `vec3 operator *(float k) const` | スカラー `k` を掛けたベクトルを返す。 |
| `float mag()` | ベクトルのユークリッド長を返す。 |
| `void normaliza()` | 各成分をベクトルの長さで割って単位ベクトルにする。ゼロベクトルの場合、成分は NaN になる。 |
| `float magnitude() const` | ベクトルのユークリッド長を返す（`mag` の `const` 版）。 |
| `float distance(const vec3 & v) const` | この点と `v` の間のユークリッド距離を返す。 |
| `vec3 prodVetorial(vec3 v)` | このベクトルと `v` のベクトル積（外積）を返す。 |
| `float dot(const vec3 & v) const` | `v` とのスカラー積を返す。 |
| `void print()` | ベクトルを `(x,y,z)` 形式で `std::cout` に書き込む。 |

### `struct vec2`

主に UV 座標に使用される 2 成分の `float` ベクトル（`x`、`y`）。

| 関数 | 説明 |
|---|---|
| `vec2()` | ゼロベクトル (0, 0) を構築する。 |
| `vec2(float x_,float y_)` | 指定された成分でベクトルを構築する。 |
