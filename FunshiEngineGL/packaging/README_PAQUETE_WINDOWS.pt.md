# Pacote Windows: beta / alpha / demo

[Español](README_PAQUETE_WINDOWS.md) · [English](README_PAQUETE_WINDOWS.en.md) · **Português** · [Русский](README_PAQUETE_WINDOWS.ru.md) · [Deutsch](README_PAQUETE_WINDOWS.de.md) · [日本語](README_PAQUETE_WINDOWS.ja.md)

Este diretório contém TUDO o que é necessário para gerar o instalador de
Windows do FunshiEngineGL (o pipeline do GitHub Actions também o usa).

## O que gera

```
packaging/
├── FunshiEngineGL_setup.iss      Script Inno Setup 6 (el instalador)
├── HacerInstalador.bat           UN CLIC: dependencias + build + dist + setup.exe
├── stage_dist_win.ps1            Monta packaging\dist\ (exe + dlls + Imagenes)
├── README_PAQUETE_WINDOWS.md     (este archivo)
└── dist\                         Montaje de lo que se instala (autogenerado)
└── instalador\                   Setup final: FunshiEngineGL-<version>-<canal>-setup.exe
```

## Requisitos (uma única vez, no seu PC Windows)

1. Visual Studio 2022 (Desktop C++).
2. CMake no PATH.
3. vcpkg clonado (http://vcpkg.io + `bootstrap-vcpkg.bat`). É detectado via
   `VCPKG_ROOT`, ou `C:\Users\gianf\vcpkg`, ou `C:\vcpkg`.
4. Inno Setup 6 (https://jrsoftware.org/isinfo.php) — **opcional**: sem ele só
   se monta `dist\`, não o instalador.

## Gerar o instalador

```bat
cd FunshiEngineGL\packaging
HacerInstalador.bat            REM build + dist + setup.exe
```

Passos que executa:

1. `vcpkg install glfw3 assimp bullet3 glm --triplet x64-windows`
   (baixa dependências; na primeira vez demora vários minutos).
2. O `cmake` configura `build-win` com o toolchain do vcpkg em **Release**.
3. Compila `FunshiEngineGL.exe` e roda `ctest` (se os testes falharem, **não**
   gera o instalador: nada vermelho é publicado).
4. `stage_dist_win.ps1` monta `dist\`:
   - `FunshiEngineGL.exe`
   - DLLs do vcpkg (`glfw3.dll`, `assimp-*.dll`, `Bullet*.dll`, `zlib1.dll`, ...)
   - runtime VC++ (`msvcp140.dll`, `vcruntime140*.dll`) se o redist existir
   - `Imagenes\` (ícones do editor, obrigatórios)
5. Se o Inno Setup existir, compila
   `dist\instalador\FunshiEngineGL-<versão>-<canal>-setup.exe` (a pasta de
   saída é decidida pelo `.iss`: `OutputDir` é relativo a `SourceDir`, que é
   `dist`). É o mesmo caminho que a CI publica, então um instalador feito à mão
   é enviado como artefato sem mover nada.

## O que o setup.exe instala

- Programa, DLLs e pastas em `%LOCALAPPDATA%\Programs\FunshiEngineGL\` (a pasta
  de programas do usuário).
- Atalhos no menu Iniciar e na área de trabalho, que iniciam na pasta do app
  para que o `IconosGUI` encontre suas imagens e os scripts em C++ seus
  cabeçalhos.
- Cria a raiz vazia `{app}\FunshiEngine-DATA\`: ali ficam os projetos que o
  usuário cria (`<nome>\Memory\Binarios\Scene`, `<nome>\src<nome>`) e a
  configuração (`Configuracion.json`, `imgui.ini`). Não são instaladas pastas
  fixas de `Modelos\Texturas\Imagenes`.
- Opcional, com as caixas da tela de componentes: **FunshiEngineCLI** e
  **FunshiEngineAI**. Não vão dentro do instalador: se marcadas, são baixadas
  da última release de cada repositório e instaladas sozinhas em
  `{app}\FunshiEngineCLI\` (adicionada ao `PATH` do usuário) e
  `{app}\FunshiEngineAI\` (com seu atalho no menu iniciar). Sem internet o
  motor é instalado mesmo assim e um aviso aparece no final. Ao desinstalar,
  também são removidos.

A instalação é **por usuário e sem UAC** (`PrivilegesRequired=lowest`). Não
pede senha de administrador nem escreve nada em `Program Files`.

> Única exceção: se você aceitar o download do JDK que o instalador oferece, o
> MSI do Temurin é instalado no nível da máquina e esse passo pode pedir
> elevação, porque define `JAVA_HOME` no ambiente do computador.

### Atualizar a partir de uma versão instalada com permissões de administrador

As instalações antigas com `PrivilegesRequired=admin` ficaram em
`C:\Program Files\FunshiEngineGL` e registradas em HKLM. A nova é registrada por
usuário (HKCU), então o Inno não as vê como o mesmo aplicativo: **desinstale a
versão anterior antes de instalar a nova**, ou vão coexistir duas cópias. Seus
projetos não se perdem: estão na pasta `FunshiEngine-DATA` da instalação antiga
e o motor copia só o que falta quando encontra a pasta original sem permissão de
escrita (migração do `ProjectPaths`).

### Onde o motor guarda os dados do usuário

Toda escrita sai de uma única raiz, a que `ProjectPaths::directorioBase()`
resolve: `{app}\FunshiEngine-DATA` (ao lado do executável) se ali for possível
escrever, e senão a pasta de dados do usuário
(`%APPDATA%\FunshiEngineGL\FunshiEngine-DATA`). O motor escolhe a raiz testando
de verdade se consegue escrever, não supondo onde ela está.

Com a instalação por usuário, o normal é o primeiro caso, porque `{app}` está
no seu perfil. O segundo aparece quando o motor roda elevado sobre uma
instalação em `Program Files`, ou se a pasta do executável estiver somente
leitura.

O log vai para `logs\` dentro dessa mesma raiz, então sempre é escrito
(`FunshiEngineGL_<AAAAMMDD_HHMMSS>.log`, hora UTC).

Comprovado com o executável real: com sua pasta somente leitura, ele não
escreve nada ali e toda a árvore (`Configuraciones`, `Proyects`,
`Exportaciones`, `logs`) aparece na pasta de dados do usuário. Isso não é
hipotético: sem o fallback, as escritas falhavam em silêncio —nenhum chamador
verificava o retorno— e o motor lia bem, mas não conseguia salvar nem a
configuração nem as cenas.

## Versionar para demo/alpha/beta

A versão do produto tem uma única fonte: `FUNSHI_VERSION` em
`FunshiEngineGL/CMakeLists.txt`. Dela saem a versão do projeto e o recurso
`VERSIONINFO` do `.exe`. Pode ser alterada sem mexer no arquivo:

```bash
cmake -B build -S FunshiEngineGL -DFUNSHI_VERSION=0.6.0
```

O `.iss` tem seu próprio `MiVersion` para o nome do instalador e o canal:

```iss
#define MiVersion "0.5.6"
#define MiCanal "alpha"   ; demo | alpha | beta | rc
```

Tem que coincidir com a do `.exe` que está sendo empacotado; senão, o
instalador anuncia uma versão e dentro vai outra. Ao publicar pelo GitHub
Actions isso não precisa ser controlado: o workflow passa o número da tag para
`-DFUNSHI_VERSION` e reescreve o `MiVersion` do `.iss` com o mesmo valor (o
instalador de Linux, do Qt IFW, é versionado igual: o workflow reescreve o
`Version` de `packaging/ifw/config/config.xml` e o `Version` e o `ReleaseDate`
de `packaging/ifw/packages/com.funshi.engine/meta/package.xml`). Compilando à
mão, altere os dois lugares.

Cada combinação gera seu próprio arquivo de saída, assim as builds não se
misturam (por exemplo `FunshiEngineGL-0.5.6-beta-setup.exe`).

## Primeira execução e cena demo

- Na primeira vez a cena começa vazia (o editor cria `SceneBBDDObjetos.txt` ao
  carregar).
- Ao criar um projeto, as pastas são geradas sozinhas em
  `{app}\FunshiEngine-DATA\<nome>\` (`Memory\Binarios\Scene` + `src<nome>`).
  Arraste meshes da árvore de arquivos (raiz `src<nome>`) para o viewport para
  montar sua cena demo.
- Os caminhos de assets são salvos **relativos à raiz do projeto**
  (`src<nome>`), então sobrevivem a a pasta do projeto ser movida.

## GitHub Actions (instalador automático)

O workflow `.github/workflows/windows-release.yml` constrói o instalador num
runner Windows e o publica como artefato, sem mexer no seu PC:

- Manualmente: `Actions` -> `Windows (instalador)` -> `Run workflow`.
- Automaticamente: criando uma tag `v*` (por exemplo `git tag v0.5.0-alpha`).

A primeira execução demora ~10-15 min (compila Assimp e Bullet a partir do
vcpkg); depois fica em cache e é muito mais rápida.

## Limitações conhecidas (a corrigir rumo à 1.0)

1. **Caminhos absolutos do projeto**: os caminhos de assets são salvos
   relativos à raiz do projeto aberto (`src<nome>`), não à pasta do
   executável. A pasta do projeto pode ser movida e eles continuam valendo. O
   que ainda não se resolve é um caminho salvo que venha de outro computador.
2. **Cenas com caminhos Linux**: os `.db` guardam os caminhos absolutos que
   foram carregados. Uma cena feita no Linux (`/home/.../FunshiEngine-DATA/...`)
   não resolverá seus assets no Windows tal como está; é preciso reimportar os
   modelos pela árvore ou regenerar a cena no Windows.
