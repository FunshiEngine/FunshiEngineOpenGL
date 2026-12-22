# FunshiEngineGL

[Español](README.md) · [English](README.en.md) · [Português](README.pt.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · **日本語**

<div align="center" style="background:#1a1a2e;padding:20px;border-radius:8px">
  <img src="FunshiEngineGL/Imagenes/Logo/FunshiEngineGL_Logo_Principal_Blanco.svg" alt="FunshiEngineGL Logo" width="400"/>
  <br/>
  <strong>リアルタイムゲームエンジンとエディター</strong>
  <br/>
  C++17 · Dear ImGui · OpenGL 3.3 Core で開発
</div>

---

## 必要環境

### OS
- **Linux**（Ubuntu 22.04/24.04、Debian 12 で動作確認）
- **Windows**（MSVC + vcpkg、CI を参照）
  - MinGW（MSYS2）でもビルド可能：ビルド時に必要な DLL を `FunshiEngineGL.exe` の横にコピーします（`FunshiEngineGL/cmake/CopiarDependenciasMinGW.cmake`）。そのため MSYS2 のターミナル外でも起動できます。ビルドで `no encontradas en ...` と表示された場合は、そのパッケージを `pacman` でインストールしてください。
- **macOS**（実験的、専用 CI なし）

### システム依存パッケージ（Linux）
```bash
sudo apt-get update && sudo apt-get install -y \
  libglfw3-dev \
  libgl1-mesa-dev \
  libglu1-mesa-dev \
  libglm-dev \
  libncurses-dev \
  libassimp-dev \
  libbullet-dev \
  libasound2-dev \
  libxrandr-dev \
  libxi-dev \
  glslang-tools \
  cmake ninja-build
```

### オプション
- **JDK 17 以降** — `FUNSHI_JAVA=ON`（JNI による Java スクリプト）に必要
- **CEF** — `FUNSHI_WEBUI=ON` + `FUNSHI_CEF=ON`（Web インターフェース）に必要

---

## インストールとビルド

```bash
# 1. Clonar el repositorio
git clone https://github.com/FunshiEngine/FunshiEngineOpenGL.git
cd FunshiEngineOpenGL

# 2. Configurar (Release, ASAN off, Java on)
cmake -B build -S FunshiEngineGL -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DENABLE_ASAN=OFF \
  -DFUNSHI_JAVA=ON

# 3. Compilar
cmake --build build -j$(nproc)
```

### 主な CMake オプション

| オプション | 既定値 | 説明 |
|------------|--------|------|
| `BUILD_ENGINE` | `ON` | エンジンのライブラリと実行ファイルをビルド |
| `FUNSHI_JAVA` | `ON` | Java スクリプトのサポート（JDK が必要） |
| `FUNSHI_WEBUI` | `ON` | Web インターフェースのサポート（CEF バックエンド） |
| `FUNSHI_CEF` | `OFF` | 実際の CEF バックエンドをビルド（約 200 MB） |
| `BUILD_RUNTIME` | `OFF` | エンジンのライブラリのみ（エディターとテストなし） |
| `USE_ASSIMP` | `ON` | Assimp によるモデル読み込み |
| `ENABLE_ASAN` | `OFF` | AddressSanitizer（Debug のみ） |

---

## 実行

```bash
# Desde la raíz del repo
cd FunshiEngineGL && ./build/FunshiEngineGL
```

エディターは空のシーンで開きます。**ファイル → 新規** を使うか、アセットをファイルビューにドラッグしてください。

---

## テスト

約 60 のテストスイート（ユニット、統合、ヘッドレスレンダリング、パーティクル、UI、オーディオ、スクリプトなど）があります。

```bash
# Ejecutar todas las pruebas
cd FunshiEngineGL/build && ctest --output-on-failure -j$(nproc)

# Ejecutar una suite concreta
./particulas-tests
./rendering-tests
./scripts-tests
```

CI（GitHub Actions）では Ubuntu、Windows（MSVC）、マルチ構成（Debug/Release/RelWithDebInfo/MinSizeRel）で実行されます。

---

## エディターのスクリーンショット

<div align="center">
  <img src="FunshiEngineGL/Imagenes/Logo/FunshiEngineGL_Demo_Escritorio.png" alt="FunshiEngineGL デモ - 実行中のエディター" width="800"/>
  <br/>
  <em>シーンを読み込んだ FunshiEngineGL エディター（参考画像）</em>
</div>

---

## ドキュメント

- [doc/MANUAL_DE_USO.ja.md](doc/MANUAL_DE_USO.ja.md) – エディターとスクリプトの使い方
- [doc/PROJECT_STRUCTURE.ja.md](doc/PROJECT_STRUCTURE.ja.md) – アーキテクチャとプロジェクト構成
- [doc/FLUJO_DE_RAMAS.ja.md](doc/FLUJO_DE_RAMAS.ja.md) – ブランチの運用ルール
- [doc/CANAL_CONTROL_EDITOR.ja.md](doc/CANAL_CONTROL_EDITOR.ja.md) – エディターのコントロールチャンネル（CLI からプレイとデバッグを操作）
- [doc/DocuTecnicoBugs.ja.md](doc/DocuTecnicoBugs.ja.md) – バグの技術記録

---

## ライセンス

**Copyright 2026 Gianfranco Ivan Enrique**

エンジン独自のコードは **Apache License 2.0** で配布されています（[LICENSE](LICENSE) と [NOTICE](NOTICE) を参照）。

同梱のサードパーティライブラリ（Dear ImGui、ImGuizmo、nlohmann/json、stb_image、GLM）は元のライセンス（主に MIT）のままで、**Apache License 2.0 の対象外**です。ライセンス、権利者、配置場所の詳細は [THIRD_PARTY_NOTICES.ja.md](THIRD_PARTY_NOTICES.ja.md) を参照してください。
