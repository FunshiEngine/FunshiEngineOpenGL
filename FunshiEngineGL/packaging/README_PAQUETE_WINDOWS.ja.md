# Windows パッケージ：beta / alpha / demo

[Español](README_PAQUETE_WINDOWS.md) · [English](README_PAQUETE_WINDOWS.en.md) · [Português](README_PAQUETE_WINDOWS.pt.md) · [Русский](README_PAQUETE_WINDOWS.ru.md) · [Deutsch](README_PAQUETE_WINDOWS.de.md) · **日本語**

このディレクトリーには、FunshiEngineGL の Windows インストーラーを作るのに必要なものが
**すべて** 入っています（GitHub Actions のパイプラインも使います）。

## 生成されるもの

```
packaging/
├── FunshiEngineGL_setup.iss      Script Inno Setup 6 (el instalador)
├── HacerInstalador.bat           UN CLIC: dependencias + build + dist + setup.exe
├── stage_dist_win.ps1            Monta packaging\dist\ (exe + dlls + Imagenes)
├── README_PAQUETE_WINDOWS.md     (este archivo)
└── dist\                         Montaje de lo que se instala (autogenerado)
└── instalador\                   Setup final: FunshiEngineGL-<version>-<canal>-setup.exe
```

## 必要なもの（Windows PC で 1 回だけ）

1. Visual Studio 2022（Desktop C++）。
2. PATH の通った CMake。
3. クローンした vcpkg（http://vcpkg.io + `bootstrap-vcpkg.bat`）。`VCPKG_ROOT`、
   `C:\Users\gianf\vcpkg`、`C:\vcpkg` のいずれかで検出します。
4. Inno Setup 6（https://jrsoftware.org/isinfo.php）— **任意**：なければ `dist\` だけを
   作り、インストーラーは作りません。

## インストーラーを作る

```bat
cd FunshiEngineGL\packaging
HacerInstalador.bat            REM build + dist + setup.exe
```

実行される手順：

1. `vcpkg install glfw3 assimp bullet3 glm --triplet x64-windows`
   （依存ライブラリーをダウンロードします。初回は数分かかります）。
2. `cmake` が vcpkg のツールチェーンで `build-win` を **Release** で構成します。
3. `FunshiEngineGL.exe` をビルドし、`ctest` を実行します（テストが失敗したらインストーラーは
   **作りません**。失敗したものは公開しません）。
4. `stage_dist_win.ps1` が `dist\` を組み立てます：
   - `FunshiEngineGL.exe`
   - vcpkg の DLL（`glfw3.dll`、`assimp-*.dll`、`Bullet*.dll`、`zlib1.dll`、...）
   - redist があれば VC++ ランタイム（`msvcp140.dll`、`vcruntime140*.dll`）
   - `Imagenes\`（エディターのアイコン、必須）
5. Inno Setup があれば
   `dist\instalador\FunshiEngineGL-<バージョン>-<チャンネル>-setup.exe` をコンパイル
   します（出力フォルダーは `.iss` が決めます。`OutputDir` は `SourceDir`、つまり `dist` からの
   相対パスです）。CI が公開するのと同じパスなので、手で作ったインストーラーも何も動かさずに
   成果物としてアップロードできます。

## setup.exe がインストールするもの

- プログラム、DLL、フォルダーを `%LOCALAPPDATA%\Programs\FunshiEngineGL\`（ユーザーの
  プログラムフォルダー）に。
- スタートメニューとデスクトップのショートカット。アプリのフォルダーで起動するので、
  `IconosGUI` は画像を、C++ スクリプトはヘッダーを見つけられます。
- 空のルート `{app}\FunshiEngine-DATA\` を作ります。ユーザーが作るプロジェクト
  （`<名前>\Memory\Binarios\Scene`、`<名前>\src<名前>`）と設定（`Configuracion.json`、
  `imgui.ini`）はここに置かれます。`Modelos\Texturas\Imagenes` のような固定フォルダーは
  インストールしません。
- 任意で、コンポーネント画面のチェックボックスから **FunshiEngineCLI** と
  **FunshiEngineAI** を選べます。インストーラーには含まれていません。チェックすると、
  各リポジトリの最新リリースからダウンロードされ、`{app}\FunshiEngineCLI\`
  (ユーザーの `PATH` に追加)と `{app}\FunshiEngineAI\`(スタートメニューの
  ショートカット付き)に自動でインストールされます。インターネットがなくてもエンジンは
  インストールされ、最後に通知が表示されます。アンインストール時にはこれらも削除されます。

インストールは **ユーザー単位で UAC なし**（`PrivilegesRequired=lowest`）です。管理者の
パスワードを求めず、`Program Files` にも何も書き込みません。

> 唯一の例外：インストーラーが提案する JDK のダウンロードを受け入れると、Temurin の MSI は
> マシン全体にインストールされ、その手順では昇格を求められることがあります。コンピューターの
> 環境に `JAVA_HOME` を設定するためです。

### 管理者権限でインストールしたバージョンからの更新

`PrivilegesRequired=admin` の古いインストールは `C:\Program Files\FunshiEngineGL` にあり、
HKLM に登録されています。新しいものはユーザー単位（HKCU）で登録されるので、Inno はそれらを
同じアプリケーションとみなしません：**新しいものをインストールする前に以前のバージョンを
アンインストールしてください**。そうしないと 2 つのコピーが並存します。プロジェクトは失われません。
古いインストールの `FunshiEngine-DATA` フォルダーにあり、エンジンは元のフォルダーが書き込み
できないとわかると、足りないものだけをコピーします（`ProjectPaths` の移行）。

### エンジンがユーザーのデータを保存する場所

書き込みはすべて 1 つのルート、`ProjectPaths::directorioBase()` が決めるルートの下に行きます。
書き込めるなら `{app}\FunshiEngine-DATA`（実行ファイルの隣）、そうでなければユーザーのデータ
フォルダー（`%APPDATA%\FunshiEngineGL\FunshiEngine-DATA`）です。エンジンは場所を推測する
のではなく、実際に書き込めるかを試してルートを選びます。

ユーザー単位のインストールでは、`{app}` がプロファイル内にあるので、ふつうは前者になります。
後者になるのは、`Program Files` のインストールからエンジンを昇格して実行した場合や、実行ファイルの
フォルダーが読み取り専用の場合です。

ログは同じルートの `logs\` に書かれるので、必ず残ります
（`FunshiEngineGL_<AAAAMMDD_HHMMSS>.log`、UTC 時刻）。

実際の実行ファイルで確認済みです。フォルダーを読み取り専用にすると、そこには何も書かず、
ツリー全体（`Configuraciones`、`Proyects`、`Exportaciones`、`logs`）がユーザーのデータ
フォルダーに現れます。これは仮定の話ではありません。この代替先がなかったころは書き込みが
黙って失敗し —戻り値を確認する呼び出し元がなかったため— エンジンは読み込みはできても、設定も
シーンも保存できませんでした。

## demo/alpha/beta のバージョン付け

製品のバージョンの情報源は 1 つ、`FunshiEngineGL/CMakeLists.txt` の `FUNSHI_VERSION` です。
プロジェクトのバージョンと `.exe` の `VERSIONINFO` リソースはここから作られます。ファイルに
触れずに変更できます：

```bash
cmake -B build -S FunshiEngineGL -DFUNSHI_VERSION=0.6.0
```

`.iss` はインストーラー名とチャンネルのために独自の `MiVersion` を持っています：

```iss
#define MiVersion "0.5.6"
#define MiCanal "alpha"   ; demo | alpha | beta | rc
```

パッケージ化する `.exe` のバージョンと一致させる必要があります。そうしないと、インストーラーが
告げるバージョンと中身のバージョンが食い違います。GitHub Actions から公開する場合は気にする
必要はありません。ワークフローがタグの番号を `-DFUNSHI_VERSION` に渡し、`.iss` の
`MiVersion` を同じ値に書き換えます（Qt IFW による Linux のインストーラーも同じように
バージョン付けされます。ワークフローは `packaging/ifw/config/config.xml` の `Version` と、
`packaging/ifw/packages/com.funshi.engine/meta/package.xml` の `Version` と `ReleaseDate` を
書き換えます）。手でビルドするときは両方を変えてください。

組み合わせごとに別の出力ファイルができるので、ビルドが混ざりません（例：
`FunshiEngineGL-0.5.6-beta-setup.exe`）。

## 初回起動とデモシーン

- 初回はシーンが空で始まります（エディターは読み込み時に `SceneBBDDObjetos.txt` を作ります）。
- プロジェクトを作ると、フォルダーは `{app}\FunshiEngine-DATA\<名前>\`
  （`Memory\Binarios\Scene` + `src<名前>`）に自動で作られます。ファイルツリー（ルート
  `src<名前>`）からメッシュをビューポートにドラッグして、デモシーンを組み立ててください。
- アセットのパスは **プロジェクトのルートからの相対パス**（`src<名前>`）で保存されるので、
  プロジェクトのフォルダーを移動しても有効です。

## GitHub Actions（自動インストーラー）

ワークフロー `.github/workflows/windows-release.yml` は、Windows のランナーでインストーラーを
ビルドし、成果物として公開します。あなたの PC には触れません：

- 手動：`Actions` -> `Windows (instalador)` -> `Run workflow`。
- 自動：`v*` タグを作る（例：`git tag v0.5.0-alpha`）。

初回の実行は約 10〜15 分かかります（vcpkg から Assimp と Bullet をビルドするため）。その後は
キャッシュされ、ずっと速くなります。

## 既知の制限（1.0 に向けて修正予定）

1. **プロジェクトの絶対パス**：アセットのパスは実行ファイルのフォルダーではなく、開いている
   プロジェクトのルート（`src<名前>`）からの相対パスで保存されます。プロジェクトのフォルダーを
   移動しても有効なままです。まだ解決していないのは、別のコンピューターから来た保存済みの
   パスです。
2. **Linux のパスを持つシーン**：`.db` ファイルは読み込んだ絶対パスを保存します。Linux で
   作ったシーン（`/home/.../FunshiEngine-DATA/...`）は、そのままでは Windows でアセットを
   見つけられません。ツリーからモデルを読み込み直すか、Windows でシーンを作り直す必要が
   あります。
