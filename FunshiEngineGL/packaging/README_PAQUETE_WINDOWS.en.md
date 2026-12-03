# Windows package: beta / alpha / demo

[Español](README_PAQUETE_WINDOWS.md) · **English** · [Português](README_PAQUETE_WINDOWS.pt.md) · [Русский](README_PAQUETE_WINDOWS.ru.md) · [Deutsch](README_PAQUETE_WINDOWS.de.md) · [日本語](README_PAQUETE_WINDOWS.ja.md)

This directory contains EVERYTHING needed to generate FunshiEngineGL's Windows
installer (the GitHub Actions pipeline also uses it).

## What it generates

```
packaging/
├── FunshiEngineGL_setup.iss      Script Inno Setup 6 (el instalador)
├── HacerInstalador.bat           UN CLIC: dependencias + build + dist + setup.exe
├── stage_dist_win.ps1            Monta packaging\dist\ (exe + dlls + Imagenes)
├── README_PAQUETE_WINDOWS.md     (este archivo)
└── dist\                         Montaje de lo que se instala (autogenerado)
└── instalador\                   Setup final: FunshiEngineGL-<version>-<canal>-setup.exe
```

## Requirements (only once, on your Windows PC)

1. Visual Studio 2022 (Desktop C++).
2. CMake in the PATH.
3. vcpkg cloned (http://vcpkg.io + `bootstrap-vcpkg.bat`). It is detected
   through `VCPKG_ROOT`, or `C:\Users\gianf\vcpkg`, or `C:\vcpkg`.
4. Inno Setup 6 (https://jrsoftware.org/isinfo.php) — **optional**: without it
   only `dist\` is built, not the installer.

## Building the installer

```bat
cd FunshiEngineGL\packaging
HacerInstalador.bat            REM build + dist + setup.exe
```

Steps it runs:

1. `vcpkg install glfw3 assimp bullet3 glm --triplet x64-windows`
   (downloads dependencies; the first time it takes several minutes).
2. `cmake` configures `build-win` with the vcpkg toolchain in **Release**.
3. It builds `FunshiEngineGL.exe` and runs `ctest` (if the tests fail, it does
   **not** generate the installer: nothing red is published).
4. `stage_dist_win.ps1` assembles `dist\`:
   - `FunshiEngineGL.exe`
   - vcpkg DLLs (`glfw3.dll`, `assimp-*.dll`, `Bullet*.dll`, `zlib1.dll`, ...)
   - VC++ runtime (`msvcp140.dll`, `vcruntime140*.dll`) if the redist exists
   - `Imagenes\` (editor icons, required)
5. If Inno Setup exists, it compiles
   `dist\instalador\FunshiEngineGL-<version>-<channel>-setup.exe` (the output
   folder is decided by the `.iss`: `OutputDir` is relative to `SourceDir`,
   which is `dist`). It is the same path the CI publishes, so a hand-made
   installer is uploaded as an artifact without moving anything.

## What setup.exe installs

- Program, DLLs and folders in `%LOCALAPPDATA%\Programs\FunshiEngineGL\` (the
  user's programs folder).
- Start menu and desktop shortcuts, which start in the app folder so that
  `IconosGUI` finds its images and C++ scripts find their headers.
- It creates the empty root `{app}\FunshiEngine-DATA\`: that is where the
  projects the user creates live (`<name>\Memory\Binarios\Scene`,
  `<name>\src<name>`) and the configuration (`Configuracion.json`,
  `imgui.ini`). No fixed `Modelos\Texturas\Imagenes` folders are installed.
- Optional, through the checkboxes on the components page: **FunshiEngineCLI**
  and **FunshiEngineAI**. They are not bundled in the installer: if checked,
  they are downloaded from the latest release of each repository and installed
  automatically in `{app}\FunshiEngineCLI\` (added to the user's `PATH`) and
  `{app}\FunshiEngineAI\` (with its Start menu shortcut). Without internet the
  engine still installs and a notice is shown at the end. Uninstalling removes
  them too.

The installation is **per user and without UAC** (`PrivilegesRequired=lowest`).
It does not ask for an administrator password or write anything to
`Program Files`.

> Only exception: if you accept the JDK download the installer offers, the
> Temurin MSI is installed machine-wide and that step may ask for elevation,
> because it sets `JAVA_HOME` in the machine's environment.

### Upgrading from a version installed with administrator permissions

Old installations with `PrivilegesRequired=admin` were left in
`C:\Program Files\FunshiEngineGL` and registered in HKLM. The new one is
registered per user (HKCU), so Inno does not see them as the same application:
**uninstall the previous version before installing the new one**, or you will
end up with two copies side by side. Your projects are not lost: they are in
the old installation's `FunshiEngine-DATA` folder, and the engine copies only
what is missing when it finds the original folder read-only (`ProjectPaths`
migration).

### Where the engine stores user data

Every write hangs from a single root, the one `ProjectPaths::directorioBase()`
resolves: `{app}\FunshiEngine-DATA` (next to the executable) if it is writable
there, and otherwise the user's data folder
(`%APPDATA%\FunshiEngineGL\FunshiEngine-DATA`). The engine picks the root by
actually testing whether it can write, not by assuming where it is.

With the per-user installation the first case is the usual one, because
`{app}` is in your profile. The second one shows up when the engine runs
elevated on an installation in `Program Files`, or if the executable's folder
is read-only.

The log goes to `logs\` inside that same root, so it is always written
(`FunshiEngineGL_<AAAAMMDD_HHMMSS>.log`, UTC time).

Verified with the real executable: with its folder read-only it writes nothing
there and the whole tree (`Configuraciones`, `Proyects`, `Exportaciones`,
`logs`) shows up in the user's data folder. This is not hypothetical: without
the fallback, writes failed silently —no caller checked the return value— and
the engine read fine but could save neither the configuration nor the scenes.

## Versioning for demo/alpha/beta

The product version has a single source: `FUNSHI_VERSION` in
`FunshiEngineGL/CMakeLists.txt`. The project version and the `.exe`'s
`VERSIONINFO` resource come from it. It can be changed without touching the
file:

```bash
cmake -B build -S FunshiEngineGL -DFUNSHI_VERSION=0.6.0
```

The `.iss` carries its own `MiVersion` for the installer name and the channel:

```iss
#define MiVersion "0.5.6"
#define MiCanal "alpha"   ; demo | alpha | beta | rc
```

It has to match the version of the `.exe` being packaged; otherwise the
installer announces one version and another one travels inside. When
publishing from GitHub Actions this does not need checking: the workflow passes
the tag number to `-DFUNSHI_VERSION` and rewrites the `.iss`'s `MiVersion` with
the same value (the Linux installer, made with Qt IFW, is versioned the same
way: the workflow rewrites the `Version` in `packaging/ifw/config/config.xml`
and the `Version` and `ReleaseDate` in
`packaging/ifw/packages/com.funshi.engine/meta/package.xml`). When building by
hand, change both places.

Each combination generates its own output file, so builds do not get mixed up
(for example `FunshiEngineGL-0.5.6-beta-setup.exe`).

## First start and demo scene

- The first time, the scene starts empty (the editor creates
  `SceneBBDDObjetos.txt` when loading).
- When a project is created, the folders are generated automatically in
  `{app}\FunshiEngine-DATA\<name>\` (`Memory\Binarios\Scene` + `src<name>`).
  Drag meshes from the file tree (root `src<name>`) onto the viewport to build
  your demo scene.
- Asset paths are saved **relative to the project root** (`src<name>`), so they
  survive the project folder being moved elsewhere.

## GitHub Actions (automatic installer)

The `.github/workflows/windows-release.yml` workflow builds the installer on a
Windows runner and publishes it as an artifact, without touching your PC:

- Manually: `Actions` -> `Windows (instalador)` -> `Run workflow`.
- Automatically: by creating a `v*` tag (for example `git tag v0.5.0-alpha`).

The first run takes ~10-15 min (it builds Assimp and Bullet from vcpkg);
afterwards it is cached and much faster.

## Known limitations (to fix on the way to 1.0)

1. **Absolute project paths**: asset paths are saved relative to the root of
   the open project (`src<name>`), not to the executable's folder. The project
   folder can be moved and they remain valid. What is not solved yet is a saved
   path coming from another computer.
2. **Scenes with Linux paths**: the `.db` files store the absolute paths that
   were loaded. A scene made on Linux (`/home/.../FunshiEngine-DATA/...`) will
   not resolve its assets on Windows as is; the models have to be reimported
   from the tree or the scene regenerated on Windows.
