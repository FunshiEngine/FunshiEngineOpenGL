# DocuTecnicoBugs — Registro técnico de bugs por limitações de ferramentas

[Español](DocuTecnicoBugs.md) · [English](DocuTecnicoBugs.en.md) · **Português** · [Русский](DocuTecnicoBugs.ru.md) · [Deutsch](DocuTecnicoBugs.de.md) · [日本語](DocuTecnicoBugs.ja.md)

> **Propósito**: Documentar bugs cuja origem não é um erro lógico do código, mas uma **limitação, comportamento não óbvio ou latência de uma ferramenta externa** (sistema de arquivos, compilador, API gráfica, dependência, SO etc.). Serve para que agentes (e humanos) reconheçam o padrão, apliquem a mitigação conhecida e evitem reinvestigar o que já foi resolvido.

---

## 1. Primeiro conceito: **Invalidação diferida de cache por latência do `mtime` no sistema de arquivos**

### 1.1 Descrição do problema
Ao apagar um arquivo ou pasta por meio de `std::filesystem::remove/remove_all`, o **`mtime` (modification time) do diretório pai não é atualizado imediatamente** em certos sistemas de arquivos / SO / configurações. Isso quebra a invalidação de caches que dependem de comparar o `mtime` para decidir se releem o diretório.

### 1.2 Sintomas
- A UI **não se atualiza após a primeira exclusão** (o item "fantasma" continua visível).
- O item desaparece **ao trocar de janela**, **ao criar outro arquivo** ou **ao forçar um reescaneamento manual** (ações que atualizam o `mtime` ou invalidam o cache por outra via).
- Não há erro no console; a operação de exclusão **teve sucesso no disco**.

### 1.3 Causa raiz
```cpp
// Lógica de cache típica (vulnerable):
const auto mtime = FileManager::mtimeDirectorio(path);
if (path != cacheCarpeta || mtime != cacheMtime) {
    // Re-lee directorio
} else {
    // Usa cache ANTIGUO → muestra entrada borrada
}
```
`std::filesystem::last_write_time(dir)` pode devolver o valor **anterior à exclusão** durante uma janela de tempo indeterminada (de ms a segundos, conforme o FS/SO).

### 1.4 Solução canônica (Padrão R7 — Invalidação explícita)
**Forçar a invalidação do cache imediatamente após a operação mutante**, antes de voltar a ler:

```cpp
// En contentGUI() / equivalente, ANTES de recorrer()/re-leer:
if (!archivoAEliminarConfirmado.empty()) {
    fileManager->eliminarArchivo(archivoAEliminarConfirmado);
    // >>> INVALIDACIÓN EXPLÍCITA <<<
    cacheCarpeta.clear();
    cacheMtime = std::filesystem::file_time_type{}; // epoch = "nunca visto"
    archivoAEliminarConfirmado.clear();
}
if (!carpetaAEliminarGridConfirmada.empty()) {
    if (fileManager->eliminarCarpeta(carpetaAEliminarGridConfirmada)) {
        sel->contadorCambios++; // rescanea árbol
    }
    // >>> INVALIDACIÓN EXPLÍCITA <<<
    cacheCarpeta.clear();
    cacheMtime = std::filesystem::file_time_type{};
    carpetaAEliminarGridConfirmada.clear();
}

recorrer(destFolder); // Ahora SÍ re-lee porque cache inválido
```

**Chave**: a invalidação é **síncrona, determinística e não depende do FS**.

---

## 2. Registro de instâncias conhecidas do primeiro conceito

| # | Localização | Operação | Ferramenta/FS | Correção aplicada | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `ContentFolderInterface::contentGUI()` | Excluir arquivo (grade) | `std::filesystem` / NTFS / MSYS2 | Invalidação manual `cacheCarpeta.clear()` + `cacheMtime = {}` | `feat(gui): eliminar archivos y carpetas desde el grid del explorador` |
| 2 | `ContentFolderInterface::contentGUI()` | Excluir pasta (grade) | Idem | Idem + `contadorCambios++` para a árvore | Idem |
| 3 | `TreeFilesInterface::contentGUI()` | Excluir pasta (árvore) | Idem | Já usava o padrão R7: `carpetaAEliminar` diferida + reescaneamento via `contadorCambios` | Preexistente |
| 4 | `SoltarEnCarpeta.h` + `ContentFolderInterface` | **Drop entre painéis** (grade → árvore / grade → grade em pasta diferente) | `std::filesystem` / NTFS / MSYS2 | `contadorCambios++` sempre (arquivo ou pasta) + invalidação explícita do cache da grade de origem **e** de destino (`cacheCarpeta.clear(); cacheMtime = {}`) | `fix(explorador): invalidar cache grid al mover entre paneles` |
| 5 | `ContentFolderInterface::initGUI()` (menu "Copy Exist File") | Copiar um arquivo do sistema para a pasta visível | `std::filesystem` / NTFS / MSYS2 | Invalidação explícita do cache da grade (`invalidarCache()`) após a cópia | `feat(explorador): arrastrar y pegar archivos del sistema` |
| 6 | `ContentFolderInterface::contentGUI()` | Importar arquivos do sistema (arrastados sobre a janela ou colados com Ctrl+V) | Idem | `ImportarArchivos::pegar` + `invalidarCache()` explícito; `contadorCambios++` só se foram copiadas pastas (os arquivos não aparecem na árvore) | Idem |

> **Nota**: `TreeFilesInterface` **não tinha este bug** porque seu padrão R7 já forçava `contadorCambios++` → `refrescarArbol()` → reconstrução completa da árvore (que não usa o `mtime` do diretório). O bug apareceu ao replicar a lógica em `ContentFolderInterface` **sem portar a invalidação explícita do cache da grade**.

---

## 3. Guia para agentes: como documentar um novo bug desta classe

### 3.1 Quando este modelo se aplica
Use-o quando o bug cumpre **TODAS** estas condições:
- [ ] A operação **funciona** (arquivo apagado, compilação OK, draw call enviado etc.).
- [ ] A falha é **visível/latente**: a UI, o teste ou o log mostram um estado antigo.
- [ ] O estado só se corrige **ao forçar** uma atualização externa (mudança de foco, resize, nova operação, timer).
- [ ] A causa é **latência ou consistência eventual de uma API externa** (FS, driver de GPU, compilador, JNI etc.), não lógica própria.

### 3.2 Formato da entrada (acrescentar ao final da tabela em §2)

```markdown
| N | <Archivo::Método> | <Operación> | <Herramienta/FS/SO> | <Fix> | <Commit/PR> |
```

### 3.3 Checklist de mitigação (aplicar antes de fechar)
- [ ] **Identificar o cache/estado intermediário** que retém o dado antigo.
- [ ] **Invalidar explicitamente** esse cache **imediatamente após a operação mutante**, no mesmo frame / contexto de execução.
- [ ] **Não confiar em `mtime`, timestamps, callbacks, eventos ou polling** da ferramenta externa para a invalidação crítica.
- [ ] **Testar**: operação → verificação visual/assert no mesmo frame → sem ação extra do usuário.
- [ ] **Documentar** neste arquivo (§2) com padrão, localização e correção.

---

## 4. Padrões relacionados (para referência cruzada)

| Padrão | Descrição | Onde fica |
|--------|-------------|------------|
| **R7 — Exclusão diferida com confirmação** | Enfileira o caminho → um modal confirma → apaga fora do percurso / na próxima fase segura | `TreeFilesInterface`, `ContentFolderInterface` |
| **Cache por `mtime` de diretório (R5)** | Relê só se o caminho ou o `mtime` mudaram; vulnerável à latência do FS | `ContentFolderInterface::recorrer()` |
| **Invalidação explícita pós-mutação** | `cache.clear(); timestamp = {};` após `remove/remove_all/write` | **Este documento** |
| **Contador de mudanças (`contadorCambios`)** | Sinal simples para forçar o reescaneamento de estruturas complexas (árvores) | `FileSelection`, `TreeFilesInterface` |
| **R8 — Resolver o caminho e testar a escrita** | Não supor que o destino é gravável: testar criando e apagando um arquivo; se falhar, usar a pasta de dados do usuário e avisar | `ProjectPaths::directorioBase()` (ver §6.4) |
| **R9 — Texto estruturado com seek em binário** | Se o leitor faz `seekg(tellg())` para reler (look-ahead/peek), abrir em **binário** e normalizar as linhas (cortar `\r`): em modo texto o CRT do Windows traduz CRLF e os offsets deixam de ser bytes exatos | `SceneSerializer::load()` + `getlineLimpio()` (ver §7.4) |
| **R10 — A flag de encoding viaja junto com o dado** | Se uma API aceita um bloco/string cujo encoding depende de uma flag (`CREATE_UNICODE_ENVIRONMENT`), a flag é decidida **dentro** da função que recebe o dado, nunca no chamador | `Proceso::lanzar()` (ver §8.4) |
| **R11 — Manda a atualidade do artefato, não o estado de quem pede** | Antes de reescrever uma saída, decidir pelos tempos de **arquivo** (existe e não é mais velho que sua fonte); uma `.dll` carregada no processo não pode ser reescrita no Windows | `BackendCpp::compilarYCargar()` (ver §9.4) |
| **R12 — Quem desenha possui seu VAO** | Num contexto core todo `glDraw*` precisa de um VAO ligado, mesmo que a passada não leia atributos (`gl_VertexID`); o VAO é criado e ligado pelo backend, não pelo chamador | `OpenGL3Backend::drawFullscreenTriangle()` (ver §10.4) |
| **R13 — Toda pasta do motor na raiz de dados é um nome reservado** | Uma migração de compatibilidade que move "o que houver na raiz" leva também as pastas do motor; é preciso declará-las reservadas ao criar a pasta, não depois | `ProjectPaths::esReservado()` (ver §11.4) |
| **R14 — Um valor embutido é uma pista, não uma verdade** | O que o CMake embute (caminhos de compilador, de cabeçalhos, de toolchain) é da máquina que compilou: verificar que existe antes de usá-lo, deixar um override por ambiente que prevaleça, procurar a ferramenta na máquina e degradar para um nome que o PATH resolva | `BackendCpp::compilador()`, `vcvars64EnRaices()` (ver §12.4) |
| **R15 — Manda o separador nativo ao comparar caminhos** | Quem monta um caminho com `std::filesystem` (ou com `PATH_SEP`) produz o separador da sua plataforma: no Windows, `base / "logs"` é `\logs`, não `/logs`. Um teste que compare contra um literal com `/` só passa no Linux; comparar contra `(fs::path(base) / ...).string()` ou refazer o cálculo com a mesma ferramenta do código sob teste | `tests/EditorConfigTests.cpp` (bloco `RutasLog::candidatas` e `relativizarRuta`) |
| **R16 — A resolução do `mtime` depende do toolchain, não do FS** | O NTFS registra o mtime com 100ns, mas a leitura de `std::filesystem::last_write_time` no CRT do MinGW vem de `stat` (1 segundo) e seu setter não se aplica a diretórios: uma criação no mesmo segundo da marca salva não é observável ali, enquanto com MSVC (FILETIME) é. Quem compara mtimes para decidir (polling, invalidação de cache, hot reload) não deve depender de subsegundos, e um teste que exercite essa comparação deve tornar a mudança visível nas duas granularidades ou constatar a limitação | `FileSystemWatcher` (fallback de polling), `tests/FileManagerTests.cpp` (bloco de polling) |
| **R17 — Seu binário também é o subprocesso** | Um motor multiprocesso (CEF) relança o **mesmo executável** com `--type=...`: `CefExecuteProcess` deve rodar no começo do `main`, antes de log/janela/GL; retorna -1 quando o processo não é subprocesso e o motor continua. Se não for cortado ali, o subprocesso inicia a inicialização completa do motor em paralelo ao processo principal | `WebUIRuntime::ejecutarSubproceso` em `main.cpp` e `main_juego.cpp` (ver §13.4) |
| **R18 — Gerar por configuração o que depende da configuração** | Um gerador multi-config (Visual Studio, Ninja Multi-Config) avalia o que é gerado uma vez por configuração: o que depender da configuração (o caminho de um binário, `$<TARGET_FILE:...>`) não pode viver num único arquivo compartilhado, ou o CMake aborta com `Evaluation file to be written multiple times with different content`. O arquivo vai para `.../$<CONFIG>/...` e o include do consumidor para a pasta da sua configuração | `FunshiEngineGL/CMakeLists.txt` (cabeçalho gerado dos plugins de teste; ver §14.4) |
| **R19 — Declarar cada tipo com o mesmo class-key na definição e na declaração antecipada** | O MSVC põe o class-key (`class`/`struct`) no nome do símbolo: se um cabeçalho antecipa o tipo com um key e outro o define com o outro, a definição e a referência ficam com nomes diferentes e a linkagem falha com LNK2019 mesmo que o código seja idêntico (GCC e Clang o ignoram). A declaração antecipada copia o key da definição e o aviso que o antecipa (C4099 no MSVC, `-Wmismatched-tags` no GCC e no Clang) vira erro | `FunshiEngineGL/src/Rendering/MeshRenderer.h`, `FunshiEngineGL/src/Rendering/DibujoModelo.h` (ver §15.4) |
| **R21 — Identificar pelo tipo próprio da biblioteca, não por RTTI** | Uma biblioteca compilada sem informação de tipos (`/GR-` no MSVC) emite suas tabelas de métodos virtuais sem ponteiro para typeinfo: o `dynamic_cast` lê esse ponteiro e o processo aborta com um *access violation* dentro de `__RTDynamicCast`. O pacote do Bullet do vcpkg é compilado assim de propósito (a feature `rtti` está invertida). Para reconhecer uma classe é preciso usar a API própria da biblioteca (no Bullet, o "shape type" que `getShapeType()` devolve) e um `static_cast` após a verificação | `FunshiEngineGL/src/Objetos/Componentes/Colliders/TiposShapeBullet.h` (ver §17.4) |
| **R22 — Limitar todo comprimento lido do disco** | O comprimento de um bloco é controlado pelo arquivo: usá-lo como está como tamanho de reserva lança `std::length_error` ou esgota a memória, e os dois terminam em `std::terminate`. Todo comprimento é limitado por um máximo por tipo **e** comparado com o conteúdo que resta no stream; um dado inválido interrompe a leitura com um erro, nunca aborta | `FunshiEngineGL/src/Herramientas/LimitesSerializacion.h` (ver §18.4) |
| **R23 — A etiqueta manda sobre o dado salvo** | Um `std::variant` só admite uma alternativa ativa: se o tipo do campo mudou desde que foi salvo, o valor salvo já não pode ser reinterpretado e lê-lo lança `std::bad_variant_access`. Ao emparelhar pelo nome, se a etiqueta não coincidir com a do campo, usa-se o valor padrão do campo | `FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp` (ver §19.4) |
| **R24 — O avanço do iterador vai na cláusula de incremento** | Num laço sobre uma lista encadeada, com o avanço no final do corpo, um `continue` o pula e o laço gira sobre o mesmo elemento para sempre. Com o avanço na cláusula de incremento do `for`, nenhuma instrução do corpo pode pulá-lo | `FunshiEngineGL/src/Rendering/SceneRenderer.cpp` (ver §20.4) |
| **R25 — A consulta de disponibilidade é o resultado da carga** | Se a carga de ponteiros para funções verifica trinta funções e a consulta de disponibilidade olha só uma, existe um estado em que a carga falhou e a consulta diz que está tudo bem: o motor chama um ponteiro nulo. A consulta devolve o resultado da carga | `FunshiEngineGL/src/Rendering/Backend/GLFuncs.h` (ver §21.4) |
| **R26 — O frame começa limpo** | Desenhar no framebuffer sem limpar cor e profundidade supõe que o driver deixou o buffer de profundidade em 1.0: nem todos fazem isso. O teste de profundidade então descarta tudo o que se desenha e a janela fica preta, sem erro nem aviso. Cada frame limpa cor e profundidade com a cor do perfil de aparência, e o editor e o jogo exportado usam o mesmo helper | `FunshiEngineGL/src/Rendering/FondoEscena.h` (ver §22.4) |
| **R27 — O que só outra ferramenta compila, compile também no motor** | Uma unidade de tradução que o build do motor exclui porque outra ferramenta a compila (o exportador gera seu próprio projeto) fica sem compilar na suíte e na CI: seus erros só aparecem quando o usuário exporta, e só na plataforma que exporta. O motor a compila num target próprio, e a ferramenta gerada declara as flags de que precisa em vez de herdar as do build de trabalho | `FunshiEngineGL/CMakeLists.txt` (target `runtime-compile-check`) e `FunshiEngineGL/src/Exportador/GameExporter.cpp` (ver §23.4) |
| **R28 — O resultado de uma operação é mantido e mostrado** | Se a interface decide o que desenhar com a flag «em andamento», a mensagem final (sucesso ou erro) só é desenhada enquanto a operação roda: ao terminar, a flag se apaga, o formulário reaparece e o usuário não vê nem a falha nem a confirmação. O estado da operação tem fases explícitas (configuração → em andamento → resultado) e a interface desenha o que a fase diz; o motivo de uma rejeição prévia fica no estado, e os dados de que a operação precisa chegam por **todos** os caminhos que podem abri-la | `FunshiEngineGL/src/Exportador/EstadoExportacion.h` (ver §24.4) |
| **R29 — O fechamento de dependências é transitivo** | Se o executável importa uma biblioteca e essa biblioteca importa outra, as duas têm de estar ao lado do executável: empacotar só as dependências diretas deixa o processo pedindo ao sistema bibliotecas que não estão lá | `FunshiEngineGL/src/Exportador/ImportacionesPE.h` (ver §25.4) |
| **R30 — Cada operação que compila, com seu diretório** | Um diretório de trabalho com nome fixo é esvaziado pela segunda operação que compila enquanto a primeira continua, e a primeira falha com erros que não são do seu código. O diretório é reservado de forma atômica e é descartável | `FunshiEngineGL/src/Exportador/GameExporter.cpp` (ver §26.4) |
| **R31 — Um leitor por plataforma atrás de um contrato** | A área de transferência de arquivos do sistema não é texto: o Windows publica um bloco `CF_HDROP` binário e o Linux um `text/uri-list`. O domínio pede os caminhos a um contrato e cada plataforma traduz seu formato, com a tradução em funções puras que são testadas sem área de transferência | `FunshiEngineGL/src/FileManager/PortapapelesParsers.h` (ver §27.4) |
| **R32 — O sistema enfileira, a vista drena** | O drop de arquivos é entregue pela biblioteca de janelas no seu laço de eventos, fora do frame: ali a vista ainda não sabe que pasta está mostrando. O serviço enfileira os caminhos e a vista os drena no seu frame, que é quando conhece o destino | `FunshiEngineGL/src/FileManager/ReceptorDropGlfw.h` (ver §28.4) |

---

## 5. Princípio norteador

> **"Não espere que a ferramenta avise você; invalide você mesmo o estado que controla."**

Quando seu código **escreve** num recurso externo (FS, GPU, processo filho, rede), **você** é a fonte de verdade de quando esse recurso mudou. Invalide seus caches **no mesmo ponto da escrita**, não no próximo frame, não num callback, não num timer.

O segundo conceito (§6) segue o mesmo espírito pelo outro lado: **não suponha
nada sobre o recurso externo**. Se a escrita pode falhar sem avisar,
verifique-a; se o caminho pode não ser gravável, teste-o antes de construir
todo o trabalho sobre ele.

---

## 6. Segundo conceito: **Escrita rejeitada no diretório de instalação**

Diferente do conceito de §1: aqui a operação **não** funciona, e o motivo é que
o processo não tem permissão de escrita sobre o caminho de destino. É
documentado à parte porque a causa não é latência, mas o modelo de permissões
do Windows combinado com um instalador que roda elevado e um executável que
não.

### 6.1 Descrição do problema

O motor guardava **todos** os seus dados de usuário (projetos, cenas,
configurações, `imgui.ini`) em `<directorioEjecutable>/FunshiEngine-DATA`. Com
o instalador do Windows isso resolve para
`C:\Program Files\FunshiEngineGL\FunshiEngine-DATA`, onde o processo **não pode
escrever**.

### 6.2 Sintomas

- Abrir, navegar e ler no motor funciona normalmente (as leituras não falham).
- Criar um projeto, salvar a configuração ou salvar a cena **não produzem
  nenhum erro visível**: o estado em memória muda e, ao reabrir, nada ficou.
- O sintoma visível chega mais tarde e por outra via: ao abrir o inspetor de um
  script, o motor terminava com `std::bad_variant_access` (`std::get: wrong
  index for variant`). A causa era a divergência entre o que o motor
  **acreditava ter escrito** e o que realmente havia no disco, que
  desalinhava a árvore de `SerializeField`.
- O build de desenvolvimento, numa pasta de usuário, **não reproduzia nada**,
  porque ali é possível escrever.

### 6.3 Causa raiz

Eram três fatos que separadamente pareciam inócuos e juntos fechavam a porta:

| # | Fato | Consequência |
|---|-------|--------------|
| 1 | `PrivilegesRequired=admin` no `.iss` | O instalador roda como administrador e instala em `Program Files`. |
| 2 | O `.iss` cria `{app}\FunshiEngine-DATA` **sem diretiva `Permissions:`** | A pasta herda as ACLs de `Program Files`: `Users` tem leitura e execução, **não** escrita. |
| 3 | O `.exe` não tem manifesto `requestedExecutionLevel` | O motor roda como usuário normal, sem elevação, e portanto sem essas permissões. |

O agravante: **nenhum chamador verificava o retorno das escritas**
(`crearArchivo`, `guardarGeneral`, `saveScene`, … retornavam `bool` e era
ignorado). Por isso a falha foi silenciosa em vez de um erro reportado.

Hoje o instalador é **por usuário** (`PrivilegesRequired=lowest`, com o que o
Inno Setup mapeia `{autopf}` para `%LOCALAPPDATA%\Programs`), então a pasta do
executável está no perfil e o problema já não se reproduz numa instalação nova.
Os três fatos continuam possíveis por outras vias (uma cópia do motor em
`Program Files`, uma pasta de dados montada como somente leitura, um processo
elevado), então o padrão da seção seguinte é mantido como rede de segurança e
não como o caminho normal. Além disso, como o motor resolve a raiz testando a
escrita de verdade, uma mudança no destino é detectada sozinha: se `{app}`
deixar de aceitar escrita, os dados vão para a pasta do usuário sem mexer em
nada.

### 6.4 Solução canônica (Padrão R8 — Resolver o caminho, testar a escrita)

**Não supor que o diretório de destino é gravável: testá-lo, e ter um plano
B.** A verificação tem de ser de escrita real, não de existência nem de
legibilidade, porque em `Program Files` a pasta existe e é legível e mesmo
assim não é possível criar nada dentro.

```cpp
// NO alcanza: la carpeta existe y es legible, pero escribir falla.
if (fs::exists(dir)) return dir;

// Sí alcanza: se abre y se cierra un archivo; se borra acto seguido.
std::error_code ec;
fs::create_directories(fs::path(dir), ec);
if (ec) return fallback;
const fs::path prueba = fs::path(dir) / ".funshi_prueba_escritura";
{
    std::ofstream salida(prueba, std::ios::binary | std::ios::trunc);
    if (!salida.is_open()) return fallback;
}
fs::remove(prueba, ec);
return dir;
```

Regras complementares:

- **Decidir uma vez por processo**, não por chamada: o teste toca o disco e a
  resposta é a mesma durante toda a vida do processo.
- **Guardar a decisão em cache** com um `static` de escopo de função.
- **Expor se o plano B foi ativado** (`datosEnRutaDeUsuario()`) para poder
  informá-lo pelo console ou pela barra de estado, em vez de deixar que o
  usuário descubra a mudança de localização às cegas.
- **Migrar sem sobrescrever**: se houver dados no caminho anterior, copiá-los
  **só se o destino estiver vazio**, nunca por cima do que já existe.
- **Verificar os retornos das escritas** quando o caminho de destino não é
  confiável. A regra R7 continua valendo, mas não cobre o caso de "escrevi e
  nada aconteceu".
- **Preferir que o caminho seja gravável antes de depender do plano B**:
  instalar por usuário (`PrivilegesRequired=lowest`) faz o destino ser do
  próprio usuário e elimina o UAC de quebra. O padrão continua obrigatório
  porque o destino pode mudar sem que ninguém decida (pasta montada como
  somente leitura, cópia para outro lugar, processo que roda elevado).
- **Poder testar a decisão sem o executável**: a escolha entre as duas
  candidatas foi isolada em `ProjectPathsDetalle::elegirRaizDeDatos`, sem cache
  e com os caminhos por parâmetro, para que os testes a exercitem com caminhos
  falsos. "Não gravável" é simulado com um caminho sob um arquivo regular:
  falha igual no Linux e no Windows e não depende de permissões.

### 6.5 Registro de instâncias

| # | Localização | Operação | Ferramenta/SO | Correção aplicada | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `ProjectPaths::directorioBase()` | Salvar projeto, cena, config e `imgui.ini` | Windows / `Program Files` / ACLs do instalador | Padrão R8: teste de escrita + recurso a `%APPDATA%` / `$XDG_DATA_HOME`, decisão em cache, migração sem sobrescrever | `fix(configuracion): resolver la raiz de datos cuando no se puede escribir` |
| 2 | `SettingsScript.cpp` (leitura de `SerializeField`) | Editar um campo do inspetor | `std::variant` (efeito, não causa) | Índice limitado ao menor dos dois cardinais | Idem |
| 3 | `Script::cargarSiNecesario()` | Carregar os valores salvos de um script | `std::variant` (efeito, não causa) | `ReflejoScripts::alinearValores()` emparelha pelo nome ao compilar | Idem |
| 4 | `redirigirSalidaALog()` em `main.cpp` | Escrever o log de inicialização | Windows / `Program Files` / ACLs do instalador | Padrão R8 aplicado ao log: lista ordenada de candidatas (`RutasLog::candidatas()`) —raiz de dados, pasta do executável e temporária do sistema— e usa-se a **primeira que aceitar escrita**; só com a pasta do executável não havia log e toda a saída ia para o console | `fix(ventana): escribir el log de arranque en una carpeta escribible` |
| 5 | Instalador do Windows (`.iss`) | Instalar sem UAC | UAC / ACLs de `Program Files` | `PrivilegesRequired=lowest`: instalação por usuário, com `{autopf}` mapeado para `%LOCALAPPDATA%\Programs`. Verificado com o executável real numa pasta somente leitura: não escreve ali e tudo vai para a pasta de dados do usuário. A escolha da raiz foi isolada em `ProjectPathsDetalle::elegirRaizDeDatos` para poder testá-la | `fix(paquete): instalar por usuario sin pedir privilegios de administrador` |

> **Nota**: as instâncias #2 e #3 não são a causa do crash, mas o ponto onde ele
> se manifesta. A causa é a instância #1: sem ela não haveria divergência entre
> a árvore de valores salva e os campos que o script expõe. As três foram
> corrigidas porque o acesso fora do intervalo é um defeito real por si só: a
> cena salva e a reflexão atual podem discordar sempre, não só quando a
> escrita falha.
>
> A instância #4 tem ainda um arremate que não é de permissões: ao escrever o
> log na raiz de dados, a pasta `logs/` acabou sendo mais uma pasta da raiz e
> `migrarProyectosAntiguos()` a arrastou para dentro de `Proyects/`. É
> documentado à parte em §11 (Padrão R13).

---

## 7. Terceiro conceito: **Offsets enganosos em streams de texto (`tellg`/`seekg` com CRLF)**

Diferente de §1 (latência de `mtime`) e de §6 (permissões de escrita): aqui a
leitura **funciona**, byte a byte, até que o código volta no arquivo para reler
uma linha e o stream não retorna ao mesmo lugar. A causa é que em modo texto o
CRT do Windows traduz `CRLF`↔`LF`, e nessa tradução `tellg()` deixa de devolver
um offset físico coerente com o que `seekg()` interpreta depois.

### 7.1 Descrição do problema

`SceneSerializer::load()` abria `SceneBBDDObjetos.txt` em **modo texto**. O
`look-ahead` de `loadPreOrder` faz o seguinte com cada linha:

```cpp
const std::streampos markerPosition = file.tellg();  // ¿posición exacta?
std::getline(file, marker);
if (marker no es "=>" ni "<=")
    file.seekg(markerPosition);                      // volver a leerla como línea
```

Em modo texto, esse `seekg(tellg())` **não é idempotente** no MinGW/libstdc++
sobre Windows: a releitura começa num offset errado.

### 7.2 Sintomas

- A linha do **próximo irmão** no bloco de filhos é relida **truncada** pela
  esquerda (`"ObjectN2.db"` → `"ectN2.db"`, `"basura"` → `"sura"`). Medido com
  sondas: o desvio vai de **+2 a +6 bytes** e depende do buffer; não é
  constante nem cumulativo de forma previsível.
- **Só com ≥2 irmãos no mesmo nível**: com um filho por nível o look-ahead
  sempre vê `"=>"` ou `"<="` e o `seekg` nunca é executado (por isso as idas e
  voltas com hierarquia em escada não o reproduziam).
- Efeito em H-17 (bug dos objetos fantasma "Scene", ver
  `PLAN GENERAL DE FIX.md` §20): com o código anterior, a linha truncada não
  continha `"ObjectN"` → o id ficava no padrão `0` → `loadEntity` lia
  `ObjectN0.db` (o binário da **raiz**) → nascia um filho `Modelos3D` com o
  nome "Scene" que, ao ser salvo com id próprio, **se autopropagava**. Nenhum
  erro no log: o código nem sequer avisava.
- O índice no disco **parece limpo** (o salvamento escreve sequencialmente, sem
  `seekg`), então inspecionar o arquivo não revela nada.

### 7.3 Causa raiz

A tradução `CRLF`↔`LF` do CRT em modo texto faz com que a posição que
`tellg()` devolve e a que `seekg()` interpreta não meçam a mesma coisa. A
única garantia de ida e volta exata é o modo **binário**, onde os offsets são
bytes literais. (Os demais `tellg`/`seekg` do motor —`Script`, `Model`,
`Material`, `Transform`, `Modelos3D`— leem via `Binario`, que já abre com
`std::ios::binary`: o problema era exclusivo do índice de cena.)

### 7.4 Solução canônica (Padrão R9 — texto estruturado com seek em binário)

**Se o leitor volta (`seekg(tellg())`, peek, releitura), abrir em binário e
normalizar as linhas ao lê-las:**

```cpp
// load(): apertura en binario — offsets de bytes exactos.
std::ifstream file(pathTxt, std::ios::binary);

// helper: getline + recorte del '\r' que en binario ya no traduce nadie.
bool getlineLimpio(std::ifstream& file, std::string& line) {
    if (!std::getline(file, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return true;
}
```

Regras complementares:

- O corte do `\r` tem de estar em **todas** as leituras desse arquivo (laço
  principal, look-ahead, saltos de bloco): uma só leitura sem normalizar quebra
  `line == "<="`.
- **Testar com ≥2 irmãos consecutivos**: é o único caso que exercita o `seekg`
  de releitura; uma ida e volta em escada (1 filho por nível) não o toca.
- Validar também o padrão de cada linha (`ObjectN<inteiro>.db`) e pulá-la com
  aviso se não cumprir: é a rede de segurança para índices que **já** ficaram
  corrompidos com o formato antigo.

### 7.5 Registro de instâncias

| # | Localização | Operação | Ferramenta/SO | Correção aplicada | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `SceneSerializer::load()` / `loadPreOrder` (look-ahead, linha ≈518/563) | Carregar a cena do projeto | MinGW/libstdc++ sobre Windows, CRT em modo texto com CRLF | R9: abertura em binário + `getlineLimpio()`; validação estrita de linhas com aviso | `fix(escena): impedir los objetos fantasma Scene y leer el indice en binario` |

---

## 8. Quarto conceito: **Blocos de ambiente UTF-16 rejeitados por falta de `CREATE_UNICODE_ENVIRONMENT`**

Diferente de §1 (cache antigo), §6 (permissões de escrita) e §7 (offsets de
texto): aqui a chamada **falha na hora**, com um código de erro genérico, e o
enganoso é que *todo* bloco parece inválido —até o que o próprio sistema
forneceu. A suspeita vai para o conteúdo do bloco ("meu parser corrompe o
UTF-16") quando o problema está numa flag que não foi passada.

### 8.1 Descrição do problema

`CreateProcessW(..., lpEnvironment, ...)` interpreta `lpEnvironment` como
**ANSI a menos que se passe `CREATE_UNICODE_ENVIRONMENT` (0x400)** em
`dwCreationFlags`. O contrato está documentado no MSDN, mas é invisível na
assinatura da função: não há parâmetro de encoding, só a flag. Sem ela, um
bloco UTF-16 perfeitamente formado é lido byte a byte:

```text
bloque UTF-16:   'P' 00 'A' 00 'T' 00 'H' 00 ...
leído como ANSI: "P"      ← termina en el primer NUL
```

fica uma "chave" sem `=` (ou diretamente uma string vazia) e o sistema
responde `ERROR_INVALID_PARAMETER` (87).

### 8.2 Sintomas

- `CreateProcessW` retorna **87** com **qualquer** bloco que contenha
  variáveis, inclusive uma **cópia literal** do bloco do próprio processo pai e
  o bloco **oficial** de `CreateEnvironmentBlock` (userenv): o conteúdo não
  importa, então "revisar o parser" é um beco sem saída.
- Um bloco **vazio** (dois NULs) **funciona** —parece uma falha intermitente ou
  dependente de alguma variável específica.
- O mesmo bloco passado por `CreateProcessA` (ANSI é o padrão dele)
  **funciona**, e o .NET (`ProcessStartInfo.Environment`, que acrescenta a
  flag) também: só falha a combinação *W + UTF-16 + sem flag*.
- Como `lpEnvironment=NULL` (herdar o ambiente) nunca falha, o bug permanece
  latente até aparecer um único código que passe um bloco (ambiente extra,
  coleta do vcvars).

### 8.3 Causa raiz

Falta a flag na chamada. Diagnóstico por redução (sonda
`FunshiEngineGL/sondas/sonda_bloque.cpp`): bloco vazio ✓ / `A` com bloco ✓ /
sem bloco ✓ / `.NET` ✓ / cópia literal ✗ / userenv ✗ / qualquer mapa ✗ → o
único diferenciador era `dwCreationFlags=0`.

### 8.4 Solução canônica (Padrão R10 — a flag de encoding viaja junto com o dado)

```cpp
const DWORD flags = bloque ? CREATE_UNICODE_ENVIRONMENT : 0;
CreateProcessW(nullptr, linea, nullptr, nullptr, heredar, flags,
               bloque, cwd, &si, &pi);
```

Regras complementares:

- A flag é decidida **dentro** da função que recebe o bloco: uma API que aceita
  blocos não pode delegar o encoding ao chamador —se o chamador pode errar,
  esse erro não tem teste possível na camada que chama.
- `CreateProcessA` com bloco ANSI não precisa de flag; ao portar de `A` para
  `W` é preciso lembrar de acrescentá-la (o compilador não avisa).
- **Testar com um filho que receba e informe a variável** (não só `rc==0`): um
  bloco aceito mas ignorado daria `rc=0` com o ambiente herdado e passaria
  despercebido.

### 8.5 Registro de instâncias

| # | Localização | Operação | Ferramenta/SO | Correção aplicada | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `Proceso::lanzar()` (`src/FileManager/Proceso.cpp`) | Spawn com ambiente próprio (variável extra e bloco do vcvars) | Win32 `CreateProcessW` | R10: `CREATE_UNICODE_ENVIRONMENT` condicionado a haver bloco | `fix(scripts): invocar el compilador y los sondajes sin cmd.exe` |

---

## 9. Quinto conceito: **Uma imagem carregada bloqueia seu arquivo (Windows)**

Diferente de §1 (cache com `mtime` antigo), §6 (permissões da pasta) e §8
(encoding do ambiente): aqui o arquivo é gravável, o processo tem permissão e a
operação dá certo nas outras vezes. O que muda é que **outra parte do processo
já tem a imagem carregada** e o sistema mantém o arquivo enquanto essa carga
durar. O erro —permissão negada— aponta justamente para o que não falta, e
perde-se uma tarde testando permissões, antivírus e exclusão de temporários.

### 9.1 Descrição do problema

`dlopen`/`LoadLibrary` mapeia a `.dll` no processo e o sistema deixa o arquivo
com bloqueio de escrita enquanto a imagem continuar carregada (no POSIX não há
bloqueio: reescrever um arquivo mapeado é permitido). Se o processo voltar a
invocar o linker com **o mesmo caminho de saída** —recompilar o mesmo
artefato—, o `ld` não consegue abrir seu arquivo de saída e aborta:

```text
ld.exe: cannot open output file C:\...\script_<hash>.dll: Permission denied
collect2.exe: error: ld returned 1 exit status
```

A chave do artefato é calculada por caminho do fonte + compilador + flags,
então todos os componentes que apontam para o mesmo fonte compartilham a mesma
saída: recompilar para o segundo componente é, inevitavelmente, tentar
reescrever o que o primeiro já carregou. `FreeLibrary`/`dlclose` é a única
coisa que libera o arquivo.

### 9.2 Sintomas

- A falha **não é de compilação, mas de linkagem**, e aparece onde o `ld` abre
  sua saída: o código traduzido do fonte está certo.
- Só ocorre quando **dois componentes compartilham o mesmo fonte** e o primeiro
  já carregou o artefato; com um único componente por fonte não se reproduz.
- O mesmo arquivo, com as mesmas permissões, é escrito sem problemas segundos
  antes e segundos depois (fora da janela em que a imagem está carregada):
  parece um problema de permissões ou de antivírus e não é.
- No POSIX não se manifesta, o que sugere um problema do sistema de arquivos
  quando é do sistema operacional.

### 9.3 Causa raiz

1. A recompilação era decidida pelo `mtime` **guardado no componente**
   (`salida.mtimeFuente`), vazio num componente recém-carregado da cena:
   recompila sempre, mesmo que o artefato tenha sido escrito há
   milissegundos.
2. A fila de compilação enfileira **por componente**, sem agrupar por fonte,
   então os dois chegam na mesma passada e em série.
3. O primeiro linka, faz `dlopen` e deixa o arquivo bloqueado; o segundo volta
   a linkar sobre esse mesmo caminho: negado.

### 9.4 Solução canônica (Padrão R11 — decidir pela atualidade do artefato, não pelo estado de quem pede para compilar)

- A recompilação é condicionada a que **falte o artefato ou ele seja mais velho
  que seu fonte** (`last_write_time(artefato) < last_write_time(fonte)`). É uma
  propriedade do **arquivo**, não do componente que pede a carga: um artefato
  atualizado é usado como está e o segundo componente só volta a abri-lo (a
  biblioteca é referenciada, não duplicada), sem passar pelo linker.
- A chave do artefato continua levando o contrato de compilação (compilador +
  flags): mudar as flags muda a chave, a saída "nova" não existe e é
  recompilada sozinha, sem apagar temporários à mão.
- Quando é preciso recompilar (o fonte foi editado), quem o tem carregado
  descarrega **antes** de compilar de novo (`Script::recargar` →
  `ScriptRuntime::descargar` → `FreeLibrary`): assim o arquivo fica livre para
  o linker.

Checklist de mitigação:

- [ ] Não invocar o linker sobre um artefato que **este processo** tenha
      carregado: verificar pela atualidade do arquivo antes de compilar.
- [ ] Se for preciso reescrevê-lo, descarregar **primeiro** todas as instâncias
      que o carregam e só depois compilar e carregar de novo.
- [ ] Olhar as duas frentes: quem pede a compilação e quem tem o arquivo aberto
      neste processo.
- [ ] Teste: dois componentes sobre o mesmo fonte, o segundo com a estrutura de
      carga vazia, e verificar que carrega **sem** reescrever o artefato.

### 9.5 Registro de instâncias

| # | Localização | Operação | Ferramenta/SO | Correção aplicada | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `BackendCpp::compilarYCargar()` (`src/Behaviour/Backends/BackendCpp.cpp`) | Compilar o script ao entrar em Play com dois objetos sobre o mesmo `.cpp` | MinGW `ld` sobre Windows (`LoadLibrary`) | R11: `artefactoVigente()` (existe e não é mais velho que o fonte) decide a recompilação; mesmo critério no `BackendJava` para a `.class` | `fix(scripts): no recompilar un artefacto que ya esta al dia` |

---

## 10. Sexto conceito: **Um contexto Core Profile rejeita todo desenho sem VAO ligado**

### 10.1 Descrição do problema

Num perfil **core** do OpenGL, o *Vertex Array Object* 0 não é um objeto
utilizável: a API o eliminou para forçar o pipeline moderno. Qualquer chamada de
desenho (`glDrawArrays`, `glDrawElements`, instanciada ou não) **sem nenhum VAO
ligado** é rejeitada com `GL_INVALID_OPERATION` e **não desenha nada**. Como o
erro não interrompe nem imprime nada por padrão (o Mesa não registra
`glGetError`), o sintoma parece "a passada não faz nada" e não um erro de
compilação ou de shader.

O caso típico que cai nisso é a passada **sem atributos**: um shader que monta
seus vértices com `gl_VertexID` (triângulo em tela cheia, pós-processamento,
estêncil) e por isso não tem VBO. É fácil acreditar que "não há geometria,
então não é preciso VAO": com esse raciocínio a passada funciona num contexto
de compatibilidade e não no core que o motor pede.

### 10.2 Sintomas

- Uma passada inteira (fundo, céu, pós-processamento) **nunca aparece**,
  enquanto o resto da cena é desenhado direito.
- A área afetada mostra a **cor de limpeza** do framebuffer (ou o que tiver
  sobrado de uma passada anterior), não preto nem lixo.
- Sem mensagens: nem erro de compilação de shader, nem exceção, nem linha de
  log. O shader linka, os uniforms são encontrados e enviados com sucesso.
- Os valores que a passada deveria usar chegam corretamente (podem ser
  rastreados pelo log até o `setUniform`): o problema não está nos dados.
- Reproduzível em drivers que impõem core estrito (Mesa com
  `GLFW_OPENGL_CORE_PROFILE`, macOS, GPUs modernas); num contexto de
  compatibilidade o mesmo código pode funcionar e esconder o bug.

### 10.3 Causa raiz

```cpp
// Pasada sin atributos (fallaba): el shader usa gl_VertexID, asi que "no
// necesita VAO"... en un contexto de compatibilidad.
backend.useProgram(skyProgram_);
backend.setUniformVec3(locTop, colorSup);
glDrawArrays(GL_TRIANGLES, 0, 3);   // <-- sin VAO ligado: GL_INVALID_OPERATION
```

O motor desliga o VAO ao terminar cada desenho (`glBindVertexArray(0)`) e o
backend do ImGui restaura o VAO anterior ao fechar seu frame, que é 0. Por isso
o estado ao entrar na passada era "nenhum VAO": em core, desenho descartado.

Verificação direta (`glGetError` depois do draw): `0x0502` =
`GL_INVALID_OPERATION` e os pixels ficam na cor de clear; ligando um VAO vazio,
o mesmo draw retorna `GL_NO_ERROR` e pinta o degradê esperado.

### 10.4 Solução canônica (Padrão R12 — quem desenha possui seu VAO)

**Toda passada sem atributos precisa de um VAO ligado, mesmo que vazio**, e esse
VAO deve pertencer a quem executa o desenho, não ao chamador:

```cpp
void OpenGL3Backend::drawFullscreenTriangle() {
    if (vaoPantallaCompleta_ == 0) GLFuncs::pfnGenVertexArrays(1, &vaoPantallaCompleta_);
    GLFuncs::pfnBindVertexArray(vaoPantallaCompleta_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    GLFuncs::pfnBindVertexArray(0);
}
```

Pontos-chave:

- O VAO vazio é criado **uma única vez** e reutilizado; não é preciso enviar
  geometria nem atributos.
- O desenho passa pelo **backend** (`IRenderBackend`), não por um
  `glDrawArrays` solto na camada de cena: assim o estado gráfico fica na única
  camada que o possui e qualquer passada futura reutiliza o mesmo caminho.
- Fora do backend, a regra geral é: **se há `glDraw*`, antes há um
  `glBindVertexArray`** (as malhas e os lotes de linhas já faziam isso).

Checklist de mitigação:

- [ ] Revisar todo `glDrawArrays`/`glDrawElements` do motor e confirmar que tem
      um VAO ligado (próprio, do backend ou do objeto que desenha).
- [ ] Numa passada nova sem atributos, usar a passada em tela cheia do backend
      em vez de chamar `glDrawArrays` diretamente.
- [ ] Ao depurar "uma passada não pinta nada": `glGetError` imediatamente depois
      do draw (`0x0502` = VAO ausente) e ler pixels do framebuffer para
      distinguir "não desenha" de "desenha com outra cor".
- [ ] Não confiar em "não há geometria, não é preciso VAO": em core o VAO é
      sempre obrigatório.
- [ ] Teste: sonda que roda a mesma passada com e sem VAO ligado e compara
      pixels (a sonda fica fora do repositório; a correção é fechada com a
      validação no app).

### 10.5 Registro de instâncias

| # | Localização | Operação | Ferramenta/SO | Correção aplicada | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `SceneRenderer::dibujarCielo()` (`src/Rendering/SceneRenderer.cpp`) | Céu em degradê (triângulo em tela cheia com `gl_VertexID`) sem VAO ligado em contexto core | OpenGL core (`GLFW_OPENGL_CORE_PROFILE`, Mesa 4.6) | R12: `IRenderBackend::drawFullscreenTriangle()` possui um VAO vazio e o liga por dentro | `fix(rendering): ligar VAO en el pase a pantalla completa del cielo` |

---


## 11. Sétimo conceito: **Uma migração de compatibilidade leva as pastas do motor**

Diferente de §6: aqui a escrita **funciona**. O dano é causado, alguns segundos
depois, por código do próprio motor que reorganiza a pasta de dados.

### 11.1 Descrição do problema

A raiz de dados (`FunshiEngine-DATA/`) abriga duas coisas ao mesmo tempo: os
projetos do usuário e as pastas do motor (`Proyects`, `Configuraciones`,
`Exportaciones`, `logs`). Para migrar os projetos de uma estrutura antiga,
`migrarProyectosAntiguos()` percorre **tudo** o que há na raiz e move para
`Proyects/` cada pasta cujo nome seja válido como projeto:

```cpp
for (const auto& entry : std::filesystem::directory_iterator(base, ec)) {
    if (!entry.is_directory(ec)) continue;
    const std::string nombre = entry.path().filename().string();
    if (ProjectPaths::esNombreValido(nombre) && !existeDir(proyectsDir + "/" + nombre)) {
        std::filesystem::rename(entry.path(), proyectsDir + "/" + nombre, ec);
    }
}
```

`esNombreValido()` é a **única** barreira: uma pasta do motor cujo nome não
esteja na lista de reservados se comporta como um projeto legado.

### 11.2 Sintomas

- A pasta é criada e o arquivo é escrito nela **corretamente**.
- Na mesma inicialização, a pasta desaparece do seu lugar e aparece aninhada
  dentro de `Proyects/`, com seu conteúdo dentro.
- O motor anuncia um caminho que já não é o real: o log diz
  `Log en: <raiz>/logs/…` e o arquivo está em `<raiz>/Proyects/logs/…`.
- Na inicialização seguinte é criada uma pasta nova e vazia, então o sintoma se
  renova sozinho e parece intermitente.
- Não há nenhum erro: `rename()` dentro do mesmo volume funciona.

### 11.3 Causa raiz

A lista de nomes reservados e a migração foram escritas em momentos diferentes,
e a lista não foi revista ao acrescentar uma pasta nova à raiz. O defeito não
está na migração (que faz o que deve para o que conhece), mas no fato de que
**o conhecimento de "isto é meu" não tem uma fonte única**: vive numa lista de
strings que se esquece de atualizar.

### 11.4 Solução canônica (Padrão R13 — declarar a reserva ao criar a pasta)

**Toda pasta que o motor cria dentro da raiz de dados é declarada reservada na
mesma mudança que a cria.** Se o nome está reservado, a migração a ignora e o
usuário também não pode escolhê-lo como nome de projeto, que é justamente o que
tem de acontecer.

```cpp
// La lista es la frontera entre "carpeta del motor" y "proyecto del usuario".
// Si añades una carpeta aquí abajo, añádela también a esReservado().
static const char* reservados[] = {
    "Proyects", "Configuraciones", "Exportaciones",
    "Binarios", "Memory", "Interfaces", "Sonidos",
    "Configuracion.json", "imgui.ini", "logs"
};
```

Regra operacional: **a prova de que uma pasta do motor não é movida é que seu
nome não é válido como projeto.** Não é preciso uma lista paralela no lugar
onde a pasta é criada.

Checklist antes de fechar uma mudança que crie uma pasta na raiz de dados:

- [ ] O nome está em `esReservado()` (ou cumpre o padrão `src*`).
- [ ] Há um teste que fixa `!esNombreValido(<nome>)` para esse nome.
- [ ] A inicialização completa do motor deixa a pasta onde foi criada: isso é
      verificado no disco **depois** da inicialização, não logo depois de
      criá-la.
- [ ] Se a pasta pode conviver com projetos, o nome na tela e a documentação a
      citam na árvore da raiz.

### 11.5 Registro de instâncias

| # | Localização | Operação | Ferramenta/SO | Correção aplicada | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `ProjectPaths::esReservado()` | Criar `logs/` na raiz de dados ao escrever o log de inicialização | `std::filesystem` / qualquer SO | Padrão R13: `logs` passa a ser nome reservado, assim `migrarProyectosAntiguos()` não a move para `Proyects/` e nenhum projeto pode usar esse nome | `fix(ventana): escribir el log de arranque en una carpeta escribible` |

---

## 12. Oitavo conceito: **Um valor embutido no build vale na sua máquina e em nenhuma outra**

Diferente de §6: aqui o caminho é correto no computador que compilou e não
existe no do usuário. Não há permissões nem latência no meio; o valor viaja com
o binário e aponta para um lugar que só existe na máquina de origem.

### 12.1 Descrição do problema

O CMake embute no binário valores da sua própria máquina: o caminho do
compilador (`FUNSHI_CXX_COMPILER = ${CMAKE_CXX_COMPILER}`), a pasta de
cabeçalhos (`FUNSHI_SRC_DIR`), a flag de runtime do CRT. O build de
desenvolvimento tem todos à mão, então no editor isso nunca é notado.

Ao publicar, o `.exe`/`setup.exe` distribuído leva dentro caminhos como

    C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\…\cl.exe

que não existem no computador do usuário. O motor invocava esse caminho tal
como estava.

### 12.2 Sintomas

- O script C++ não compila no pacote instalado. O erro é "arquivo não
  encontrado" com um caminho do Visual Studio que o usuário nunca escreveu: não
  diz nada sobre o porquê nem sobre o que fazer.
- Com o Visual Studio instalado e correto no computador, a falha persiste: o
  caminho embutido não existe, então seu `vcvars64.bat` também não era
  derivado, e o compilador ainda teria precisado desse ambiente.
- Com MinGW/g++ instalado, também não: o caminho embutido (do MSVC) tem
  prioridade sobre o que o PATH sabe resolver.
- No build de desenvolvimento tudo funciona, porque ali os caminhos existem.

### 12.3 Causa raiz

O valor embutido era consumido sem verificar nada. Dava-se por certo que a
máquina que executa o binário é a que o compilou, e nenhuma das três peças tinha
um plano B: o caminho era invocado sem perguntar se existe, a pasta de
cabeçalhos também, e o ambiente do vcvars era derivado subindo a partir de um
caminho alheio (que por isso nunca aparecia).

### 12.4 Solução canônica (Padrão R14 — Resolver em tempo de execução, com o valor embutido como último recurso)

**Um valor embutido é uma pista, não uma verdade.** Ao consumi-lo:

1. **Override do ambiente primeiro**, e ele sempre prevalece: é um pedido
   explícito.
2. **Verificar que o valor embutido existe** antes de usá-lo. Se não existir,
   não é invocado: passa-se ao próximo passo.
3. **Procurar a ferramenta na máquina**, como já se faz com o JDK
   (`ResolucionJdk`) e com os cabeçalhos (`RutaCabecerasScript`).
4. **Degradar para um nome sem caminho** (`cl`, `g++`, `javac`): o PATH o
   resolve, que é a única coisa que se pode afirmar sem conhecer a máquina. Com o
   ambiente do vcvars no PATH, só `cl` funciona e ainda evita prender o motor a
   uma versão instalada.
5. **Avisar quando um override do ambiente não existe**, em vez de falhar em
   silêncio mais adiante com uma mensagem que não aponta para a causa.

E para que a decisão seja verificável onde não há Windows, deixá-la em
**funções puras com os dados por parâmetro** (`elegirCompilador`,
`vcvars64EnRaices`, `RutaCabecerasScript::resolver`, `ResolucionJdk`), que o
teste exercita com caminhos falsos. "Não existe" é simulado com um caminho
**sob um arquivo regular**: falha igual no Linux e no Windows e não depende de
permissões.

### 12.5 Checklist

- [ ] O valor que o CMake embute existe na máquina do usuário? Se não, há um
      plano B e ele está escrito?
- [ ] Há um override por ambiente, e ele prevalece sobre o embutido?
- [ ] A degradação final é um nome que o PATH resolve?
- [ ] A decisão está isolada numa função testável, com o caso "não existe"
      simulado sem depender do SO nem de permissões?
- [ ] O erro que o usuário vê diz qual caminho foi usado e por quê?
- [ ] Há algum lugar onde o caminho embutido aparece **sem** verificação?
      `grep FUNSHI_ CMakeLists.txt` para listá-los.
- [ ] Se o embutido é o caminho de um **arquivo** e o resolvedor espera uma
      **pasta**, ele é reconhecido pelo que é? Passá-lo onde se esperam raízes o
      descarta em silêncio, também na máquina onde foi compilado.
- [ ] Que **tipo** de coisa a variável do CMake embute (arquivo ou pasta) e quem
      a consome sabe disso?

### 12.6 Registro de instâncias

| # | Localização | Operação | Ferramenta/SO | Correção aplicada | Commit |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `BackendCpp::compilador()` | Compilar um script C++ no pacote instalado | CMake `CMAKE_CXX_COMPILER` / Visual Studio | Padrão R14: `FUNSHI_CXX` manda; o embutido só se existir; senão, `cl` do PATH com o toolset da máquina, ou `g++`; aviso se o override não existir | `fix(scripts): resolver el compilador en la maquina y no solo en el build` |
| 2 | `vcvars64Ruta()` | Derivar o ambiente do MSVC do script | Visual Studio | Padrão R14: `vcvars64EnRaices` procura `vcvars64.bat` dois níveis abaixo das raízes do VS (cobre as Build Tools), com as raízes por parâmetro | Idem |
| 3 | `RutaCabecerasScript::resolver` | Encontrar `include` no pacote instalado | `include` relativo embutido | Instância anterior do mesmo padrão (valor embutido como pista, resolvido em tempo de execução) | `fix(scripts): resolver las cabeceras del script en la maquina del usuario` |
| 4 | `ResolucionJdk::conBibliotecaHorneada` | Encontrar a JVM quando nenhuma raiz do sistema tem `libjvm` | `JAVA_JVM_LIBRARY` embutido | O valor embutido é o caminho do **arquivo**, não uma raiz: na lista de raízes era sempre descartado. É resolvido à parte, e só se o arquivo existir nesta máquina | `fix(scripts): usar la biblioteca horneada cuando existe en la maquina` |

---

## 13. Nono conceito: **O motor web multiprocesso relança o seu binário**

### 13.1 Padrão

O CEF é multiprocesso por design: o processo principal lança o **mesmo
executável** (ou `cef_subprocess.exe` no Windows, se existir) com
`--type=renderer|gpu-process|utility|zygote` para cada papel. O ponto de entrada
deve executar `CefExecuteProcess` **como primeira coisa no `main`** e encerrar o
processo se esse papel não for o do motor: só o processo principal continua com
janela, log, GL e inicialização do CEF (`CefInitialize`).

### 13.2 Sintomas

- O processo "principal" abre mais de uma janela, ou uma só com o log
  duplicado: o subprocesso executou a inicialização completa do motor.
- `ps` mostra processos `--type=...` que vivem mais que a janela ou morrem com
  erro ao fechar (desligamento executado duas vezes ou no processo errado).
- Sem `CefInitialize` com `external_message_pump`, os callbacks do CEF não são
  bombeados e as vistas ficam sem pintar mesmo que `CefInitialize` tenha
  retornado verdadeiro.

### 13.3 Causa

O contrato do CEF exige que a bifurcação de papel aconteça **antes** de
qualquer inicialização do motor (ver a documentação do CEF:
`CefExecuteProcess` "should be called first in main"). Retorna o código de
saída do papel se o processo for subprocesso, ou -1 se deve continuar. Colocar a
chamada depois de abrir janela/log/GL faz o papel de subprocesso iniciar todo o
motor ao mesmo tempo que o processo principal.

### 13.4 Correção canônica

```cpp
// Al comienzo de main, antes de registrar señales/log/ventana/GL:
const int codigo = WebUIRuntime::ejecutarSubproceso(argc, argv);
if (codigo >= 0) return codigo;   // rol de subproceso: no se arranca el motor
// -1: proceso principal, sigue el arranque normal.
```

`WebUIRuntime::ejecutarSubproceso` delega ao backend ativo
(`IWebUIBackend::ejecutarSubproceso`; o nulo retorna -1). A inicialização vem
**depois** de criar o contexto GL (`WebUIRuntime::inicializar`), o bombeamento
uma vez por frame (`WebUIRuntime::bombear`, `CefDoMessageLoopWork` com
`external_message_pump`) e o desligamento (`WebUIRuntime::apagar` →
`CefShutdown`) depois de descarregar todas as vistas e antes de destruir
ImGui/GL. Os mesmos quatro pontos vão em `main.cpp` (editor) e
`main_juego.cpp` (jogo exportado), sob `FUNSHI_CEF`.

### 13.5 Checklist de mitigação

- [ ] `ejecutarSubproceso` é a **primeira** chamada do ponto de entrada, sem
      log nem janela antes.
- [ ] O processo que não é subprocesso recebe -1 e a inicialização segue igual
      (sem CEF compilado, o backend nulo retorna -1 sempre).
- [ ] `inicializar` é chamado uma vez, com o contexto GL criado; se falhar, o
      runtime recorre ao backend nulo e o motor continua (nunca aborta).
- [ ] `bombear` a cada frame na thread principal; `apagar` depois de
      descarregar as vistas e antes de destruir ImGui/GL.
- [ ] O jogo exportado repete os mesmos quatro pontos: com CEF compilado, seu
      binário **também** é o subprocesso.
- [ ] O runtime do CEF (`.so`/`.dll` + `resources.pak` + `icudtl.dat` +
      `locales/`) fica ao lado do executável; se faltar, `inicializar` retorna
      false e a GUI mostra o motivo na vista, sem quebrar a inicialização.

### 13.6 Registro de instâncias

| # | Localização | Operação | Ferramenta | Correção aplicada | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `main.cpp::EjecutarMotor`, `main_juego.cpp::EjecutarJuego` | Inicialização do editor e do jogo exportado com backend CEF | CEF 154 multiprocesso | Os quatro pontos de §13.4 sob `FUNSHI_CEF`, com fallback para o backend nulo | `feat(webui): backend CEF off-screen, recarga en caliente y preview de interfaz` |

Evidência da sonda anterior (`FunshiEngineGL/sondas/cef_probe/`, local): com
`CefExecuteProcess` no início do `main`, os papéis `--type=gpu-process`,
`--type=renderer`, `--type=utility` e `--type=zygote` foram relançados sobre o
mesmo binário e o app principal continuou; `OnPaint` pintou o DOM com CSS/JS
externos e o bitmap foi enviado à textura byte a byte.

---

## 14. Décimo conceito: **Um arquivo gerado em tempo de configuração vale numa configuração e em nenhuma outra**

### 14.1 Padrão

Um gerador **multi-config** (Visual Studio, Ninja Multi-Config) compila cada
configuração na sua própria pasta (`build/Debug/`, `build/Release/`) e avalia o
conteúdo gerado **uma vez por configuração**. O que depende da configuração —o
caminho de um binário, o de uma biblioteca— não pode ser escrito num único
arquivo compartilhado: cada avaliação produziria um conteúdo diferente no mesmo
destino.

O CMake diz assim: `file(GENERATE)` aborta com

```
CMake Error in CMakeLists.txt:
  Evaluation file to be written multiple times with different content.
```

quando o conteúdo varia entre configurações e a saída é a mesma.

### 14.2 Sintomas

- A **configuração** falha com `Evaluation file to be written multiple times
  with different content`, e o erro nomeia o arquivo gerado (por exemplo
  `generated/RutasPluginsMods.h`). A falha é na fase de geração: nada é
  compilado.
- O mesmo código **funciona** com Ninja ou Makefiles (uma só configuração) e
  **falha** com o Visual Studio. Uma CI verde não diz nada sobre o build do
  Visual Studio, que é o que gera o instalador do Windows.
- Com `Ninja Multi-Config` a falha se reproduz em qualquer sistema operacional:
  não é um problema do Windows.

### 14.3 Causa

`file(GENERATE)` é avaliado uma vez por configuração. Se o conteúdo usa algo que
muda com a configuração —`$<TARGET_FILE:tgt>`, que aponta para
`build/<CONFIG>/tgt`— e o arquivo de saída é o mesmo para todas, cada
configuração quer escrever um conteúdo diferente no mesmo lugar.

### 14.4 Correção canônica (Padrão R18 — gerar por configuração o que depende da configuração)

1. O **arquivo** gerado leva a configuração no caminho, de modo que o CMake
   escreva um por configuração e pare de reclamar:

   ```cmake
   file(GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/$<CONFIG>/RutasPluginsMods.h
       CONTENT "... $<TARGET_FILE:mods-test-plugin-a> ...")
   ```

2. O **include** do consumidor aponta para a pasta da sua configuração:

   ```cmake
   target_include_directories(mods-tests PRIVATE
       ${CMAKE_CURRENT_BINARY_DIR}/generated/$<CONFIG>)
   ```

   Com um gerador de uma só configuração, `$<CONFIG>` é o tipo de build
   (`Release`), então o include continua resolvendo como antes.

Alternativas quando o consumidor pode receber o caminho por outros meios:
`target_compile_definitions` com `$<TARGET_FILE:...>` (o valor também é
avaliado por configuração) ou localizar o artefato em tempo de execução a partir
do caminho do próprio executável.

### 14.5 Checklist de mitigação

- [ ] Nenhum `file(GENERATE)` escreve num caminho compartilhado se seu conteúdo
      depende da configuração.
- [ ] Todo include de um arquivo gerado por configuração aponta para a pasta
      `$<CONFIG>` correspondente.
- [ ] A CI compila e testa **com um gerador multi-config** (Visual Studio no
      Windows), não só com Ninja: é o gerador que o job que publica o
      instalador usa.
- [ ] A falha pode ser reproduzida sem o Visual Studio: `Ninja Multi-Config`
      reproduz a mesma semântica em qualquer sistema.

### 14.6 Registro de instâncias

| # | Localização | Operação | Ferramenta | Correção aplicada | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/CMakeLists.txt` (`file(GENERATE)` de `RutasPluginsMods.h`) | Gerar o caminho das bibliotecas de teste do sistema de mods | CMake `file(GENERATE)` com gerador multi-config | O cabeçalho é gerado em `generated/$<CONFIG>/` e o include do teste aponta para essa pasta (Padrão R18) | `fix(cmake): generar por configuracion las rutas de los plugins de prueba` |

---

## 15. Décimo primeiro conceito: **Um tipo declarado com um class-key diferente do da sua definição produz dois símbolos diferentes**

### 15.1 Padrão

No MSVC, o *class-key* (`class` ou `struct`) com que um tipo é declarado faz
parte do nome do símbolo que o compilador gera: `struct Mesh` é manglado como
`PEBUMesh` e `class Mesh` como `PEBVMesh`, mesmo que o tipo seja o mesmo e os
membros idênticos.

Quando um cabeçalho **antecipa** o tipo com um key e outro cabeçalho o
**define** com o outro, cada unidade de compilação vê uma declaração diferente e
gera um símbolo diferente para a mesma função. A definição e a referência já não
coincidem e a linkagem falha.

GCC e Clang não distinguem o class-key: o nome do símbolo é o mesmo nas duas
unidades e a linkagem funciona. Por isso a falha é exclusiva do Visual Studio, e
uma CI verde no Linux não diz nada sobre o build do Windows.

### 15.2 Sintomas

- A **linkagem** falha com `LNK2019`, com o símbolo nas formas manglada e
  desmanglada, e a diferença aparece no key:

  ```
  funshi_engine.lib(SceneRenderer.obj) : error LNK2019: unresolved external symbol
    "public: bool __cdecl MeshRenderer::intentarRenderMesh(class GameObject *,
     struct Mesh const *, ...)"
    (?intentarRenderMesh@MeshRenderer@@QEAA_NPEAVGameObject@@PEBUMesh@@...@Z)
  ```

  A definição real do mesmo método é manglada como `PEBVMesh`: o mesmo método,
  dois nomes.
- Tudo **compila**: não há erro de compilação, o desencontro só aparece ao
  linkar.
- O build com **GCC ou Clang** linka sem problema, com o mesmo código.
- Com MSVC, o aviso que o antecipa é o **C4099** ("nome de tipo visto antes
  usando 'class' agora visto usando 'struct'"), e ele aparece no **nível de
  aviso 4**: com o nível padrão não aparece.

### 15.3 Causa

Uma declaração antecipada escrita com um class-key diferente do da definição. O
C++ padrão exige redeclarar um tipo com o mesmo class-key; GCC e Clang o aceitam
como extensão sem avisar, o MSVC o diagnostica (C4099), mas só com `/W4`, e
mesmo assim o símbolo já saiu com o key errado.

O efeito depende de **qual unidade vê qual declaração**: a unidade onde a
declaração antecipada é lida primeiro gera o símbolo com o key da antecipada, e
a que vê primeiro a definição real o gera com o key da definição. Daí o mesmo
método aparecer com dois nomes.

### 15.4 Correção canônica (Padrão R19 — declarar cada tipo com o mesmo class-key na definição e na declaração antecipada)

1. A **declaração antecipada** usa o mesmo class-key que a definição:

   ```cpp
   // Assets/Mallas/Mesh.h
   struct Mesh { ... };

   // Rendering/Mallas/MeshRenderer.h
   struct Mesh;   // igual que en la definición, no "class Mesh;"
   ```

2. **O compilador avisa e o aviso é erro**, para que o desencontro não possa
   passar:

   ```cmake
   if(MSVC)
     # C4099: el tipo se vio antes como "class" y ahora como "struct".
     check_cxx_compiler_flag("/we4099" FUNSHI_AVISO_CLASS_KEY)
     if(FUNSHI_AVISO_CLASS_KEY)
       add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/we4099>)
     endif()
   else()
     # Mismo desajuste, visto por GCC y Clang.
     check_cxx_compiler_flag("-Werror=mismatched-tags" FUNSHI_AVISO_CLASS_KEY)
     if(FUNSHI_AVISO_CLASS_KEY)
       add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Werror=mismatched-tags>)
     endif()
   endif()
   ```

   Com o aviso como erro, a inconsistência aparece **ao compilar** e não como um
   LNK2019 ao publicar o instalador.

3. Quando a falha aparece num símbolo concreto, compara-se o nome desmanglado da
   referência com o da definição: se só diferirem no class-key (`struct` versus
   `class`), o desencontro está numa declaração antecipada.

### 15.5 Checklist de mitigação

- [ ] Toda declaração antecipada (`class X;` / `struct X;`) usa o mesmo
      class-key que a definição do tipo.
- [ ] O build do Windows com MSVC faz parte da CI, ou o aviso C4099 está ativo
      como erro: uma falha de linkagem que só aparece com o Visual Studio não é
      detectada por uma CI que só compila com Ninja.
- [ ] A CI compila o **motor completo** (não só as suítes headless) em pelo
      menos um compilador que linke: um `LNK2019` só aparece ao linkar.
- [ ] Ao comparar dois nomes de símbolo, olha-se o **class-key**: dois nomes que
      diferem só em `struct`/`class` são o mesmo tipo com duas declarações
      diferentes.

### 15.6 Registro de instâncias

| # | Localização | Operação | Ferramenta | Correção aplicada | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Rendering/MeshRenderer.h` (`Mesh`, `Image`) e `FunshiEngineGL/src/Rendering/DibujoModelo.h` (`Mesh`) | Desenho de malhas com o pipeline moderno | MSVC (Visual Studio) ao linkar `funshi_engine` | As declarações antecipadas usam `struct`, igual à definição, e o C4099 passa a ser erro de compilação (Padrão R19) | `fix(render): declarar Mesh e Image con el mismo class-key que su definicion` |
| 2 | `FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.h` (`btDefaultMotionState`) | Corpo físico do Bullet | Aviso do compilador ao ativar `-Werror=mismatched-tags` (GCC) e `/we4099` (MSVC) | A declaração antecipada usa `struct`, que é o class-key com que o Bullet define o tipo (Padrão R19) | `fix(fisicas): declarar btDefaultMotionState con el class-key de bullet` |

---

## 16. Décimo segundo conceito: **O nome de um tipo persistido depende do compilador**

### 16.1 Padrão

`typeid(x).name()` não devolve o nome do tipo: devolve uma **string opaca
específica do compilador**. No MSVC é o nome legível com o prefixo de class-key
(`"class Transform"`, `"struct Color"`); no GCC e no Clang é o *mangling*
(`"9Transform"`, `"N6Objetos10Componentes6ColorE"`), que só pode ser lido se
for desmanglado com `__cxa_demangle`.

Quando esse nome é **persistido** (num prefab, numa cena, num catálogo), o
artefato fica preso ao compilador que o escreveu. E quando é **comparado** com um
literal (`"Transform"`), o resultado depende da plataforma: no Linux coincide, no
Windows não.

O nome legível de um tipo, qualquer que seja o compilador, é o último
componente do seu nome *fully-qualified*: `Objetos::Componentes::Transform` →
`Transform`.

### 16.2 Sintomas

- No Windows, um prefab carregado **não mantém a posição** do seu `Transform`: o
  `Transform` do objeto não é o que foi carregado, é criado **outro** e a posição
  salva fica no original (0, 0, 0).
- Com a mesma cena, os testes **passam no Linux e falham no Windows**.
- Um componente cujo nome contém um `E` ou começa por `E` desaparece ao ser
  salvo: o corte manual do *mangling* do GCC ("até o `E` final") o trunca
  (`"SpriteRenderer"` → `"SpriteRender"`) ou o deixa vazio (`"EsfereCollider"` →
  `""`), e com o nome vazio perde-se **todo** o prefab.
- Um artefato escrito numa plataforma não pode ser lido na outra.

### 16.3 Causa

O código tomava `typeid(...).name()` como se fosse um nome de tipo legível e
estável, e o comparava com literais ou com um nome **analisado à mão** a partir
do *mangling*. Três falhas encadeadas:

1. **Prefixo de class-key**: o MSVC escreve `"class Transform"`; a comparação com
   `"Transform"` falha e o caso especial do `Transform` nunca é alcançado.
2. **Namespace**: o nome *fully-qualified* não é a chave com que um componente é
   registrado no catálogo.
3. **Análise manual do *mangling***: cortar pela letra `E` (o terminador do
   *mangling* do GCC) trunca os nomes que a contêm.

### 16.4 Correção canônica (Padrão R20 — um único helper produz o nome persistido)

Um helper `nombreSimpleTipo()` em `Herramientas/TypeUtils` centraliza a
normalização:

1. desmangling (no GCC e no Clang) ou tal como está (no MSVC);
2. tira o prefixo de class-key (`class `, `struct `, `union `, `enum `), também
   quando o nome vem de um arquivo escrito por outra plataforma;
3. fica com o último componente do namespace (`rfind("::")`).

Esse helper é usado **tanto ao escrever quanto ao ler** e **tanto ao comparar
quanto ao mostrar**. Nunca se persiste um `typeid().name()` cru, e nunca se
compara com um literal sem passar pelo helper.

Detalhe que faz o helper falhar sem avisar: `find_last_of("::")` procura um
**caractere**, não uma substring → para o separador de namespace é preciso usar
`rfind("::")`.

### 16.5 Checklist de mitigação

- [ ] Nenhum `typeid(...).name()` é persistido nem comparado sem passar por
      `nombreSimpleTipo()`.
- [ ] O helper é o **único** ponto onde o nome é decidido: escrever e ler usam a
      mesma função.
- [ ] O catálogo reconhece um componente pelo nome simples; se aceitar outras
      formas, é por normalização, não por comparação literal.
- [ ] A CI executa as suítes headless no **Windows** além do Linux: esse tipo de
      falha não aparece numa CI só de Linux.
- [ ] Há um teste que verifica que o nome escrito pode ser lido na outra
      plataforma.

### 16.6 Registro de instâncias

| # | Localização | Operação | Ferramenta | Correção aplicada | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Objetos/Prefab.cpp` (escritor e leitor de prefabs) | Salvar e carregar um prefab com componentes | MSVC (Visual Studio) ao executar `prefab-tests` | O nome do componente é normalizado com `nombreSimpleTipo()` ao escrever e ao ler (Padrão R20) | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 2 | `FunshiEngineGL/src/Objetos/Componentes/CatalogoComponentes.cpp` | Procurar um componente pelo nome | MSVC (Visual Studio) | A busca normaliza o nome recebido antes de comparar (Padrão R20) | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 3 | `FunshiEngineGL/src/Objetos/GameObject.cpp` (`serializeEntityComponents`, `getComponentByName`) | Serializar uma cena e procurar um componente pelo nome | MSVC (Visual Studio) | Os dois caminhos usam o nome simples do tipo (Padrão R20) | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 4 | `FunshiEngineGL/src/Objetos/ClonadorObjetos.cpp` | Clonar um objeto com seus componentes | MSVC (Visual Studio) | O clonador identifica os componentes pelo nome simples (Padrão R20) | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 5 | `FunshiEngineGL/src/Comandos/AgregarComponenteComando.cpp` | Nomear o componente adicionado a partir do catálogo | MSVC (Visual Studio) | O nome do componente é obtido com o helper (Padrão R20) | `fix(prefabs): persistir el nombre de tipo con un helper portable` |

---

## 17. Décimo terceiro conceito: **Uma biblioteca de terceiros compilada sem RTTI invalida o `dynamic_cast`**

### 17.1 Padrão

Uma biblioteca compilada **sem informação de tipos** (`/GR-` no MSVC,
`-fno-rtti` no GCC e no Clang) emite suas tabelas de métodos virtuais **sem
ponteiro para typeinfo**. O `dynamic_cast` do runtime lê esse ponteiro da
tabela: se for nulo, o processo aborta com um *access violation* dentro da
rotina que implementa o cast (`__RTDynamicCast`, em VCRUNTIME140.dll).

O pacote do Bullet que o vcpkg instala é compilado assim de propósito: a feature
`rtti` está **invertida** e, sem ela, o port passa
`-DUSE_MSVC_DISABLE_RTTI=ON`. No Linux, o pacote do sistema e o do vcpkg usam
RTTI, de modo que o mesmo código funciona lá e a falha só aparece no Windows.

### 17.2 Sintomas

- Um teste que passa no Linux aborta no Windows com `0xC0000409` (fast-fail),
  provocado por um *access violation* `0xC0000005` anterior dentro de
  VCRUNTIME140.dll.
- O runtime imprime "Access violation - no RTTI data!".
- O crash ocorre **exatamente** no primeiro `dynamic_cast` sobre um objeto da
  biblioteca: a verificação anterior passa e a seguinte nem chega a ser
  executada.
- O mesmo `dynamic_cast` no motor (não no teste) derruba a aplicação real no
  Windows.

### 17.3 Causa

O motor identificava as formas de colisão do Bullet com `dynamic_cast`
(`btCompoundShape`, `btBoxShape`, `btConvexHullShape`). Com o Bullet compilado
sem RTTI, esse cast lê um typeinfo nulo.

### 17.4 Correção canônica (Padrão R21 — identificar pelo tipo próprio da biblioteca, não por RTTI)

O Bullet traz para isso o **shape type**: um inteiro que cada classe define no
construtor e que `getShapeType()` devolve (`BOX_SHAPE_PROXYTYPE`,
`COMPOUND_SHAPE_PROXYTYPE`, `CONVEX_HULL_SHAPE_PROXYTYPE`; o enumerado tem esses
nomes sem prefixo desde o Bullet 3.09, e as versões anteriores usavam macros
`BT_SHAPE_*`).

O helper `TiposShapeBullet` (em `Objetos/Componentes/Colliders`) reconhece cada
classe pelo seu tipo proxy e devolve `nullptr` quando não coincide, de modo que o
`static_cast` seguinte é seguro. Não resta nenhum `dynamic_cast` sobre um tipo do
Bullet.

Se mesmo assim for preciso o RTTI do Bullet, o vcpkg o expõe com a feature
invertida `bullet3[rtti]`.

### 17.5 Checklist de mitigação

- [ ] Nenhum `dynamic_cast` (nem `typeid`) sobre um tipo de uma biblioteca de
      terceiros que possa vir compilada sem RTTI.
- [ ] A identificação do tipo usa a API própria da biblioteca.
- [ ] A CI compila e **linka** o motor com MSVC e roda as suítes: essa falha não
      aparece numa CI só de Linux.
- [ ] Há um teste que verifica que a identificação reconhece cada classe e
      rejeita as demais.

### 17.6 Registro de instâncias

| # | Localização | Operação | Ferramenta | Correção aplicada | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Objetos/Componentes/Colliders/MallaCollider.cpp` | Desenhar o hull de um collider de malha | MSVC (Visual Studio) | O hull é identificado com `TiposShapeBullet::comoCascoConvexo()` (Padrão R21) | `fix(fisicas): identificar las shapes de Bullet sin RTTI` |
| 2 | `tests/TilemapTests.cpp` | Verificar a shape composta do collider de tilemap | MSVC (Visual Studio) | As shapes são identificadas com `TiposShapeBullet` (Padrão R21) | `fix(fisicas): identificar las shapes de Bullet sin RTTI` |

---

## 18. Décimo quarto conceito: **Um comprimento lido do binário usado como tamanho de reserva**

### 18.1 Padrão

O motor serializa cada bloco de dados precedido do seu comprimento: o caminho de
um script, o nome de um clip, a quantidade de valores de um campo refletido.
Esse comprimento é **controlado pelo arquivo**: se o arquivo estiver corrompido
ou desalinhado, o valor pode ser enorme.

Usá-lo como está como tamanho de reserva faz `std::string::resize` lançar
`std::length_error` (acima do máximo de `size_t`) ou `bad_alloc` esgotar a
memória (abaixo). As duas exceções terminam em `std::terminate`: o motor
**aborta** em vez de rejeitar o arquivo.

### 18.2 Sintomas

- O motor morre ao carregar uma cena, um projeto ou um script: `terminate called
  after throwing an instance of 'std::length_error'`, sem rastro útil.
- Só ocorre com arquivos danificados; com arquivos válidos nunca aparece.
- A falha parece aleatória: depende de qual byte do arquivo ficou desalinhado.

### 18.3 Causa

O comprimento era lido do arquivo e passado diretamente ao `resize` ou ao
construtor do `std::vector`, sem limite nem comparação com o conteúdo que
restava no stream.

### 18.4 Correção canônica (Padrão R22 — limitar o comprimento e compará-lo com o conteúdo restante)

Todo comprimento ou quantidade lido do disco é validado com **dois** filtros:

1. **Um limite por tipo de dado** (caminho, nome, texto, quantidade de
   elementos), num único lugar compartilhado:
   `Herramientas/LimitesSerializacion.h`.
2. **O conteúdo restante**: o comprimento não pode anunciar mais bytes do que
   restam no arquivo.

Um dado inválido **interrompe a leitura do objeto com um erro claro** (o stream
fica marcado como falho e o chamador desiste) e o processo continua vivo.

O helper `leerLongitud` centraliza a operação:

```cpp
LimitesSerializacion::leerLongitud(archivo, longitud,
                                    LimitesSerializacion::kRuta, 1, 0);
```

O último parâmetro é o mínimo admissível: `1` para um texto (não pode ser vazio)
e `0` para uma quantidade (uma coleção pode estar vazia).

### 18.5 Checklist de mitigação

- [ ] Todo comprimento ou quantidade lido do disco passa por `leerLongitud`.
- [ ] O limite depende do **tipo** do dado; não é um número único.
- [ ] Um dado inválido interrompe a leitura com um erro; nunca aborta.
- [ ] Há um teste headless que escreve um arquivo com comprimentos absurdos e
      verifica que a leitura é interrompida e o processo continua vivo.

### 18.6 Registro de instâncias

| # | Localização | Operação | Ferramenta | Correção aplicada | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Objetos/Componentes/Script.cpp` | Ler o caminho do fonte e o nome da classe de um script serializado | GCC/Clang e MSVC | Os três comprimentos são lidos com `leerLongitud` (Padrão R22) | `fix(serializacion): acotar las longitudes leidas del binario` |
| 2 | `FunshiEngineGL/src/Objetos/Componentes/AudioSource.cpp` | Ler o nome do clip de uma fonte de áudio | GCC/Clang e MSVC | O comprimento é lido com `leerLongitud` (Padrão R22) | `fix(serializacion): acotar las longitudes leidas del binario` |
| 3 | `FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp` | Ler a árvore de valores de um comportamento (nomes, quantidades, grupos) | GCC/Clang e MSVC | Comprimentos limitados, quantidade de elementos limitada e limite de aninhamento (Padrão R22) | `fix(serializacion): acotar las longitudes leidas del binario` |

---

## 19. Décimo quinto conceito: **A etiqueta de um valor salvo deixa de corresponder ao seu campo**

### 19.1 Padrão

Um valor serializado guarda **o seu tipo** junto do dado. Se o tipo do campo
muda no código (um texto que passa a ser um inteiro, uma lista que passa a ser
um grupo), o arquivo mantém a etiqueta antiga: o valor salvo e a etiqueta que o
código espera já não coincidem.

O `std::variant` que envolve o dado só admite **uma** alternativa ativa. Lê-lo
com o tipo que o código espera lança `std::bad_variant_access`.

### 19.2 Sintomas

- O motor aborta **dentro do render da interface** (o `std::get` é executado ao
  desenhar o painel do inspetor): `terminate called after throwing an instance
  of 'std::bad_variant_access'`.
- A falha aparece ao abrir uma cena salva antes de uma mudança de tipo num
  script, não ao salvar.
- O processo morre em vez de descartar o dado que já não é válido.

### 19.3 Causa

Ao emparelhar os valores salvos com os campos do script, o motor mantinha o valor
como estava, incluindo a etiqueta. O emparelhamento é por nome (de propósito,
para sobreviver a reordenações), mas não verificava se o tipo do valor salvo era
o que o campo declara.

### 19.4 Correção canônica (Padrão R23 — quando o tipo salvo não é o do campo, usa-se o valor padrão)

Ao emparelhar, se a etiqueta do valor salvo **não** coincide com a do campo
atual, o valor salvo é descartado e usa-se o valor padrão do campo: um dado que
já não pode ser reinterpretado não é arrastado.

A regra geral: **a etiqueta manda sobre o dado**. O valor salvo só é mantido
enquanto o seu tipo continua válido.

Como segunda barreira, o Inspetor não deve ler o `variant` com um `std::get` às
cegas: o acesso é feito sobre o tipo que a etiqueta declara.

### 19.5 Checklist de mitigação

- [ ] O emparelhamento por nome também verifica o tipo.
- [ ] Um valor cujo tipo já não é válido é substituído pelo valor padrão do
      campo.
- [ ] Nenhum `std::get` sobre um `variant` cuja alternativa ativa não tenha sido
      verificada antes.
- [ ] Há um teste headless que emparelha um valor salvo com um tipo diferente do
      do campo e verifica que o acesso não lança.

### 19.6 Registro de instâncias

| # | Localização | Operação | Ferramenta | Correção aplicada | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp` | Emparelhar a árvore de valores da cena com os campos do script | GCC/Clang e MSVC | Se a etiqueta não coincidir, usa-se o valor padrão do campo (Padrão R23) | `fix(reflexion): el valor guardado con otro tipo no se arrastra` |

---

## 20. Décimo sexto conceito: **Um `continue` pula o avanço do iterador e o laço não termina**

### 20.1 Padrão

Num laço que percorre uma lista encadeada, o avanço para o próximo elemento
costuma ser escrito **no fim do corpo**. Um `continue` dentro do corpo pula esse
avanço: o laço volta à condição com o **mesmo** elemento e nunca progride.

### 20.2 Sintomas

- A aplicação trava (não termina) numa operação concreta.
- O laço repete o mesmo trabalho: vê-se o mesmo recurso ser criado e destruído
  sem parar.
- O travamento depende do estado (se a condição que dispara o `continue` se
  cumpre), por isso nem sempre aparece.

### 20.3 Causa

O avanço do iterador estava no fim do corpo do `while`, e uma guarda interna
usava `continue` para pulá-lo.

### 20.4 Correção canônica (Padrão R24 — o avanço vai na cláusula de incremento)

O avanço do iterador é escrito na **cláusula de incremento** do `for`. Assim,
nenhuma instrução do corpo pode pulá-lo: o `continue` passa para a volta
seguinte, que avança o iterador por construção.

```cpp
for (auto* pos = lista->first(); pos && pos->getElement();
     pos = (pos != lista->last()) ? lista->next(pos) : nullptr) {
    ...
}
```

Além disso, a guarda que significa "não há backend" é avaliada **antes** de criar
ou vincular recursos: sair do laço no meio de uma operação deixa o estado gráfico
pela metade.

### 20.5 Checklist de mitigação

- [ ] Os laços sobre listas do motor avançam na cláusula de incremento.
- [ ] Nenhum `continue` num laço com avanço manual no fim do corpo.
- [ ] As guardas que abandonam o laço são avaliadas antes de mexer em recursos.
- [ ] Quando a falha depende do estado, há um teste headless ou uma sonda que a
      reproduz de forma determinística.

### 20.6 Registro de instâncias

| # | Localização | Operação | Ferramenta | Correção aplicada | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Rendering/SceneRenderer.cpp` | Desenhar as pré-visualizações de câmera no editor | GCC/Clang e MSVC | O avanço vai na cláusula de incremento do `for` e a guarda é avaliada antes de criar o alvo de render (Padrão R24) | `fix(render): el avance del iterador no puede quedar detras de un continue` |

---

## 21. Décimo sétimo conceito: **Uma verificação de disponibilidade mais fraca que a inicialização que a sustenta**

### 21.1 Padrão

Um subsistema carrega funções por ponteiro (OpenGL, Vulkan, um driver) e expõe
duas coisas: o resultado da carga (quais funções foram resolvidas) e uma consulta
de disponibilidade. Se a consulta verifica **menos** que a carga, existe um
estado em que a carga falhou e a consulta diz que está tudo bem.

### 21.2 Sintomas

- Uma falha que só aparece em máquinas com um driver concreto: o motor segue o
  caminho de desenho e chama um ponteiro de função **nulo**.
- O sintoma não aponta para o subsistema: o crash ocorre dentro da chamada nula,
  longe da causa.

### 21.3 Causa

A carga verificava os trinta ponteiros que o motor usa, mas a consulta de
disponibilidade olhava **um só**.

### 21.4 Correção canônica (Padrão R25 — a consulta de disponibilidade é o resultado da carga)

A carga guarda o seu resultado numa variável e a consulta o devolve tal como
está. As duas respostas não podem discordar.

```cpp
inline bool inicializado = false;

inline bool init() {
    // ... carga de las funciones ...
    inicializado = pfnA && pfnB && /* todas las que se usan */;
    return inicializado;
}

inline bool available() { return inicializado; }
```

### 21.5 Checklist de mitigação

- [ ] A consulta de disponibilidade devolve o resultado da carga, não uma
      verificação parcial própria.
- [ ] Toda função carregada por ponteiro é consultada antes de ser usada.
- [ ] Um estado "não disponível" é verificado **antes** de criar ou vincular
      recursos.

### 21.6 Registro de instâncias

| # | Localização | Operação | Ferramenta | Correção aplicada | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Rendering/Backend/GLFuncs.h` | Decidir se o backend de OpenGL pode desenhar | GCC/Clang e MSVC | `available()` devolve o resultado de `init()`, que exige as trinta funções (Padrão R25) | `fix(render): la disponibilidad del backend comprueba todas las funciones` |

---

## 22. Décimo oitavo conceito: **Um framebuffer que não é limpo descarta o que se desenha**

### 22.1 Padrão

Um renderizador desenha sobre o framebuffer da janela e confia no seu conteúdo
inicial: não limpa a cor nem a profundidade e espera que o driver deixe o buffer
de profundidade em 1.0 (o valor que faz o teste de profundidade deixar passar
tudo o que se desenha).

Nem todos os drivers garantem isso. Quando o valor inicial não é 1.0, o teste de
profundidade (`LESS`) rejeita **todos** os fragmentos: não se vê o céu nem a
geometria, e a janela fica preta.

### 22.2 Sintomas

- A janela do jogo exportado abre completamente preta; a mesma cena, no editor,
  aparece bem.
- O log não diz nada: não há erro nem exceção, só pixels pretos.
- A falha depende da máquina: num driver o buffer começa em 1.0 e a cena
  aparece; noutro, não.

### 22.3 Causa

O laço do jogo exportado não limpava o framebuffer. O editor limpava
(`clearScreen` no início do frame), então o mesmo motor, com dois pontos de
entrada, tinha um que limpava o frame e outro que não.

### 22.4 Correção canônica (Padrão R26 — o frame começa limpo)

Cada frame começa limpando cor e profundidade, com a cor que vem do perfil de
aparência. A limpeza vive num helper compartilhado (`FondoEscena::limpiar`) para
que o editor e o jogo exportado comecem o frame da mesma forma:

```cpp
inline void limpiar(Rendering::Backend::IRenderBackend& backend,
                    const Apariencia& apariencia) {
    float fondo[3];
    color(apariencia, fondo);
    backend.setClearColor(fondo);
    backend.clearScreen(nullptr);
}
```

### 22.5 Checklist de mitigação

- [ ] Cada frame começa com uma limpeza de cor **e** de profundidade.
- [ ] A cor da limpeza vem do perfil de aparência (uma única fonte), não de um
      valor solto repetido em dois pontos de entrada.
- [ ] Editor e jogo exportado usam o mesmo helper de limpeza.

### 22.6 Registro de instâncias

| # | Localização | Operação | Ferramenta | Correção aplicada | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Runtime/main_juego.cpp` | Limpar o framebuffer no início do frame do jogo exportado | Captura de tela + leitura de pixels (`glReadPixels`) | O frame limpa cor e profundidade com `FondoEscena::limpiar` antes de `scene->gameScene()` (Padrão R26) | `fix(export): el juego exportado limpia el frame antes de dibujar` |

---

## 23. Décimo nono conceito: **O que só outra ferramenta compila, ninguém compila**

### 23.1 Padrão

Uma unidade de tradução que o build do motor deixa de fora (porque é o ponto de
entrada de outra ferramenta, que gera o seu próprio projeto) não é compilada em
lugar nenhum: nem na suíte, nem na CI, nem no build de trabalho. Os seus erros só
aparecem quando o usuário exporta, com o toolchain da plataforma para a qual
exporta.

Se, além disso, o projeto gerado herda os flags do build do motor (por exemplo os
sanitizers, que o toolchain de exportação não traz), a falha passa de "não
compila" para "não linka".

### 23.2 Sintomas

- A suíte verde e a CI verde, e o jogo exportado não compila.
- Os erros são do bloco da plataforma que exporta (`#ifdef _WIN32`), então nem
  sequer aparecem no Linux.
- A linkagem falha com `cannot find -lasan`: o projeto gerado ativou os
  sanitizers que o motor ativa por padrão.

### 23.3 Causa

`src/Runtime/main_juego.cpp` ficava fora da biblioteca do motor
(`list(REMOVE_ITEM SOURCES ...)`) e só o projeto que o exportador gera o
compilava. Ninguém compilava essa unidade na CI, então os seus erros se
acumulavam em silêncio; e o projeto gerado herdava `ENABLE_ASAN=ON`, que o
toolchain MinGW não suporta.

### 23.4 Correção canônica (Padrão R27 — o que só outra ferramenta compila, compile também no motor)

- O motor compila a unidade num target próprio (sem linkar), em cada build:
  `runtime-compile-check` compila `src/Runtime/main_juego.cpp` com os mesmos
  cabeçalhos e definições que o binário do jogo.
- A ferramenta que gera o projeto declara os flags de que precisa: o projeto
  exportado força `ENABLE_ASAN=OFF`, porque os sanitizers são do build de
  trabalho do motor, não da exportação.

```cmake
if(NOT BUILD_RUNTIME)
    add_library(runtime-compile-check OBJECT ${SRC_DIR}/Runtime/main_juego.cpp)
    target_link_libraries(runtime-compile-check PRIVATE funshi_engine glfw)
endif()
```

### 23.5 Checklist de mitigação

- [ ] Toda unidade que um target externo compila tem um target no build do motor
      que a compila (compilar é o que detecta os erros; linkar só acrescenta os
      de símbolos).
- [ ] O projeto gerado declara os seus flags (sanitizers, tipo de build) em vez
      de herdar os do build de trabalho por descuido.
- [ ] Esse target entra na CI das duas plataformas: o erro da plataforma que
      exporta só aparece lá.

### 23.6 Registro de instâncias

| # | Localização | Operação | Ferramenta | Correção aplicada | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Runtime/main_juego.cpp` | Compilar o ponto de entrada do jogo exportado no Windows | GCC (MinGW) | O runtime é compilado no target `runtime-compile-check` do motor, que a CI constrói no Linux e no Windows (Padrão R27) | `ci: el runtime del juego exportado se compila en el build del motor` |
| 2 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` | Linkar o binário do jogo exportado com o toolchain MinGW | CMake + GCC (MinGW) | O projeto gerado força `ENABLE_ASAN=OFF`: a linkagem pedia `libasan`, que o toolchain não traz (Padrão R27) | `fix(export): el juego exportado enlaza con el toolchain de la plataforma` |

---

## 24. Vigésimo conceito: **O resultado de uma operação só é desenhado enquanto a operação roda**

### 24.1 Padrão

Um painel da interface inicia uma operação longa (compilar, exportar,
empacotar) e, enquanto ela dura, desenha o seu progresso e o seu log. Ao
terminar, a operação escreve o resultado (sucesso ou erro) num campo e **desliga
a flag de "em andamento"**. O painel desenha o que essa flag decide: com a flag
desligada volta a desenhar o formulário, e a mensagem —o único rastro do que
aconteceu— fica num campo que ninguém mais lê.

O resultado é que uma falha parece exatamente um clique que não fez nada. E se a
operação nem chegou a começar (porque faltava um dado), o usuário não tem como
saber: o log também não diz, porque a operação nunca se anunciou.

### 24.2 Sintomas

- Ao clicar no botão, a interface "não faz nada": o formulário continua ali, sem
  progresso e sem erro.
- O log do motor não mostra nenhum rastro da operação (nunca começou) ou mostra
  que começou mas não diz como terminou.
- A mesma falha sempre se reproduz pelo mesmo caminho (por exemplo, só quando o
  editor foi iniciado com um parâmetro concreto).

### 24.3 Causa

Duas coisas juntas:

1. O painel decide o que desenhar com a flag "em andamento" em vez de com o
   estado da operação: o resultado final não tem fase própria e se perde assim
   que a operação acaba.
2. O dado de que a operação precisa (o projeto do qual exportar) só chegava pelo
   caminho interativo (escolher o projeto no menu). Nos outros caminhos —por
   exemplo, iniciar o editor com o projeto já indicado— o painel o recebia
   vazio, então a operação era rejeitada antes de começar, e o motivo se perdia
   com ela.

### 24.4 Correção canônica (Padrão R28 — o resultado é conservado e mostrado)

O estado da operação vive numa classe de domínio, sem interface, com fases
explícitas; o painel desenha o que a fase diz:

```cpp
enum class Fase { Configuracion, Exportando, Resultado };
enum class Resultado { Pendiente, Exito, Error };
```

- `finalizar(exito, mensaje)` deixa a fase em `Resultado` e **conserva** a
  mensagem: o painel tem uma vista para esse estado e desenha o motivo (em verde
  ou em vermelho) até que o usuário a feche.
- As pré-condições são verificadas **antes** de começar, e a sua falha deixa o
  motivo no estado (não num `return` que leva o texto embora).
- O dado de que a operação precisa é propagado por todos os caminhos que podem
  abri-la: o gerenciador de projetos o reflete na barra de menu também quando o
  projeto é resolvido na inicialização, não só quando o usuário o escolhe à mão.
- A operação se anuncia no log (stdout) ao começar: assim, "começou?" é
  respondido pelo log e não pela impressão que a interface dá.

### 24.5 Checklist de mitigação

- [ ] O estado da operação tem uma fase de "terminada" que sobrevive ao fim, com
      o resultado (sucesso/erro) e o motivo.
- [ ] A mensagem é desenhada em **todas** as fases em que existe, não só enquanto
      a operação roda.
- [ ] As pré-condições são verificadas antes de começar, e o seu motivo fica no
      estado, à vista.
- [ ] Os dados de que a operação precisa chegam por todos os caminhos que podem
      abri-la (inicialização com parâmetros, troca de projeto etc.).
- [ ] A operação deixa rastro no log ao começar e ao terminar.

### 24.6 Registro de instâncias

| # | Localização | Operação | Ferramenta | Correção aplicada | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/GUI/Export/ExportDialog.cpp` e `FunshiEngineGL/src/Proyectos/GestorDeProyectos.cpp` | Exportar o jogo standalone a partir do diálogo de exportação | Log da sessão do editor (sem rastro `[Exporter]`) + sonda local que replica o fluxo do diálogo | O estado passa a `EstadoExportacion` com fase de resultado e o motivo sempre visível; o gerenciador reflete o projeto na barra de menu também ao iniciar com `--proyecto` (Padrão R28) | `fix(exportacion): el proyecto llega al dialogo y el resultado no se pierde` |
| 2 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` e `FunshiEngineGL/src/FileManager/Proceso.cpp` | Exportar o jogo standalone: a saída da compilação se perdia (só aparecia no terminal do editor) | Compilação observada no terminal durante a exportação (o usuário não podia revisá-la depois) | A exportação deixa o seu rastro num arquivo próprio (`logs/Exportacion_*.log`) e a mensagem final informa o caminho; as etapas da compilação são acrescentadas ao fim do mesmo arquivo em vez de se sobrescreverem (Padrão R28) | `feat(exportacion): la traza de la exportación queda en un archivo` |

---

## 25. Vigésimo primeiro conceito: **As dependências de uma biblioteca são dependências de quem a usa**

### 25.1 Padrão

Um binário que leva consigo as suas bibliotecas tem de levar não só as que ele
importa, mas **todas as que são importadas pelas que ele importa**. O fecho é
transitivo: se A importa B e B importa C, o pacote precisa de A, B e C.

Copiar só o primeiro nível (a tabela de importações do executável) deixa o
pacote incompleto: o jogo inicia e falha ao pedir a segunda dependência.

### 25.2 Sintomas

- O jogo exportado inicia e o sistema pede uma biblioteca que não está na pasta
  (tipicamente `zlib1.dll` ou `libminizip-1.dll`, pedidas pela biblioteca de
  modelos).
- As bibliotecas que o executável importa diretamente **estão** na pasta: o erro
  não vem da cópia, vem do que faltava.
- A falha se reproduz em qualquer máquina; não depende do ambiente.

### 25.3 Causa

O copiador de dependências copiava o que o executável importava, sem olhar o que
essas DLL importam. No Windows, as bibliotecas de terceiros (assimp) são
linkadas contra bibliotecas do sistema (zlib, minizip): o linker deixa essas
dependências na DLL que as usa, não no executável, então elas não aparecem na
sua tabela de importações.

### 25.4 Correção canônica (Padrão R29 — o fecho de dependências é transitivo)

- O executável é lido como o que é: um PE com a sua tabela de importações, de
  onde saem os nomes exatos (com a versão) das DLL que ele pede.
- O fecho é calculado **recursivamente**: para cada DLL copiada, as suas
  importações são lidas e copiadas também, com um conjunto de visitadas para não
  repetir nem entrar em ciclo.
- As DLL que o sistema traz não são copiadas (o sistema operacional as tem), e
  as que não são encontradas ficam avisadas no log: o jogo as pedirá ao iniciar.

### 25.5 Checklist de mitigação

- [ ] As dependências são lidas do binário (não de uma lista escrita à mão que
      fica velha a cada versão das bibliotecas).
- [ ] O fecho é transitivo: as importações de cada DLL copiada também são
      percorridas.
- [ ] Há um conjunto de visitadas (evita ciclos e trabalho repetido).
- [ ] As DLL do sistema não são copiadas, nem as que esconderiam a versão do
      sistema (por exemplo, uma `opengl32.dll` de software no lugar da do
      driver).
- [ ] O que não é encontrado fica avisado no log.

### 25.6 Registro de instâncias

| # | Localização | Operação | Ferramenta | Correção aplicada | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` | Empacotar o jogo exportado com as DLL de que precisa | Execução do `.exe` exportado (pede `zlib1.dll` e `libminizip-1.dll`) + `objdump -p` do executável e das DLL copiadas | `ImportacionesPE` (lê a tabela de importações) + fecho transitivo de dependências (Padrão R29) | `fix(export): el juego exportado lleva sus dependencias` |

---

## 26. Vigésimo segundo conceito: **Duas operações que compilam precisam do seu próprio diretório de trabalho**

### 26.1 Padrão

Quando uma operação compila, ela escreve num diretório de trabalho. Se esse
diretório tem um nome fixo (por exemplo, `<salida>_build`), duas operações que se
sobrepõem compartilham o mesmo lugar: a segunda esvazia o diretório enquanto a
primeira compila, e a primeira falha com erros de compilação que não têm nada a
ver com o código que está compilando.

O sintoma característico: `fatal error: opening dependency file ... No such file
or directory` em arquivos que existem, e erros em arquivos que a mudança em
curso **não** tocou.

### 26.2 Sintomas

- Uma exportação falha no meio da compilação, com erros de "dependency file" em
  arquivos que existem e que ninguém tocou.
- A exportação funciona se se espera a outra terminar, e falha se as duas são
  lançadas ao mesmo tempo.
- Os erros apontam para arquivos sem relação com a mudança: a falha parece vir do
  código que se compila, e não vem.

### 26.3 Causa

O diretório de compilação era derivado do nome da saída com um sufixo fixo, e a
exportação o esvaziava (`remove_all`) ao começar. Com duas exportações
simultâneas (a do editor e uma sonda, por exemplo), a segunda apaga o diretório
da primeira enquanto ela compila.

### 26.4 Correção canônica (Padrão R30 — cada operação que compila, com o seu diretório)

- O diretório de compilação é **próprio de cada operação** e é criado de forma
  **atômica** (`create_directory`, que falha se já existir), então dois processos
  que exportam ao mesmo tempo não obtêm o mesmo nome.
- Ele vive na **pasta temporária do sistema**: é descartável, e ali não se
  acumulam os restos das exportações que falharam.
- A exportação o apaga ao terminar bem; se falhar, o diretório fica na pasta
  temporária (que o sistema limpa sozinho).

### 26.5 Checklist de mitigação

- [ ] Nenhuma operação que compila usa um diretório de trabalho com nome fixo.
- [ ] O diretório é reservado de forma atômica (criar o diretório é o que decide
      quem o usa).
- [ ] O diretório é descartável (temporário) e não deixa restos na pasta do
      usuário.
- [ ] Quando um diretório de trabalho é apagado, verifica-se antes que nenhuma
      outra operação o esteja usando.

### 26.6 Registro de instâncias

| # | Localização | Operação | Ferramenta | Correção aplicada | Commit |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` | Exportar o jogo standalone (duas exportações ao mesmo tempo) | Log da exportação (`logs/Exportacion_*.log`): erros `opening dependency file ... No such file or directory` em vários arquivos | `GameExporter::directorioBuildTemporal()`: diretório próprio, reservado de forma atômica, na pasta temporária do sistema (Padrão R30) | `fix(exportacion): cada exportacion compila en su propio directorio` |

---

## 27. Vigésimo terceiro conceito: **A área de transferência de arquivos do sistema não é texto**

### 27.1 Padrão

A área de transferência do sistema operacional guarda **arquivos**, não texto, e
cada plataforma os guarda num formato diferente:

- **Windows**: um `CF_HDROP`, ou seja, um bloco `DROPFILES` com um cabeçalho (o
  deslocamento da lista e duas flags) e a lista de caminhos em ANSI ou em UTF-16
  terminada por duplo null. É um **formato binário com estrutura própria**, não
  uma string.
- **Linux**: um `text/uri-list`, ou seja, texto com uma URI `file://` por linha
  (com caracteres escapados por porcentagem no nome).

A leitura do "texto da área de transferência" que a maioria das bibliotecas de
janelas oferece não chega à área de transferência de arquivos: no Windows
devolve vazio ou nulo quando o que foi copiado são arquivos, e no Linux devolve
a URI, não o caminho.

### 27.2 Sintomas

- Colar com `Ctrl+V` não faz nada, embora os arquivos estejam copiados no
  explorador do sistema.
- A área de transferência devolve texto que não são caminhos
  (`file:///home/...`) e a cópia falha com "arquivo não encontrado".
- No Windows, um caminho com acentos ou com caracteres fora do plano básico chega
  corrompido: a área de transferência os entrega em UTF-16 e o motor trabalha em
  UTF-8.

### 27.3 Causa

Supunha-se que a área de transferência de arquivos era texto puro, igual à de um
editor. Não é: cada sistema operacional publica um formato próprio, e o que o
shell do Windows publica é binário.

### 27.4 Correção canônica (Padrão R31 — um leitor por plataforma por trás de um contrato)

- O domínio **não fala com a API do sistema**: pede os caminhos a um contrato
  (`IServicioPortapapeles`) cuja implementação é da plataforma.
- Cada implementação **traduz o formato do sistema para uma lista de
  caminhos**: o bloco `DROPFILES` no Windows, o `text/uri-list` (e, como
  alternativa, a lista de caminhos simples) no Linux.
- A tradução fica em **funções puras** (entra um bloco de bytes ou uma string e
  sai uma lista de caminhos), de modo que são testadas em headless e nas duas
  plataformas sem precisar de uma área de transferência real.
- Os caminhos em UTF-16 são **convertidos para UTF-8** ao serem lidos: o motor
  trabalha em UTF-8, e as comparações de caminhos byte a byte falhariam se cada
  um fosse medido na sua própria codificação.

### 27.5 Checklist de mitigação

- [ ] Ninguém chama "o texto da área de transferência" esperando arquivos.
- [ ] O formato de cada plataforma está numa função pura e testada, não espalhado
      pelo código que a usa.
- [ ] A conversão de codificação acontece ao **ler**, não ao comparar.
- [ ] O caso "não há área de transferência" (servidor sem desktop) se degrada
      para um aviso, não para uma falha.

### 27.6 Registro de instâncias

| # | Localização | Operação | Ferramenta/SO | Correção aplicada | Commit |
|---|-----------|-----------|---------------|--------------|--------|
| 1 | `FunshiEngineGL/src/FileManager/PortapapelesSistema.cpp` | Colar com `Ctrl+V` os arquivos do sistema | Windows (`CF_HDROP`) / Linux (`text/uri-list`) | Contrato `IServicioPortapapeles` + leitor por plataforma + parsers puros em `PortapapelesParsers.h` (Padrão R31) | `feat(explorador): arrastrar y pegar archivos del sistema` |

---

## 28. Vigésimo quarto conceito: **O drop do sistema chega fora do frame da GUI**

### 28.1 Padrão

A biblioteca de janelas entrega o drop de arquivos no seu **laço de eventos**, não
no frame de desenho. Nesse instante a vista ainda não sabe que pasta está
mostrando, porque a pasta visível é um dado do frame (o usuário a escolheu ao
navegar).

### 28.2 Sintomas

- Os arquivos soltos caem numa pasta fixa, ou na pasta que havia quando a janela
  foi aberta, e não na que o usuário tinha à frente.
- A vista é modificada a partir do callback do sistema e o percurso da pasta é
  invalidado no meio (itens fantasma, ponteiros pendentes).
- O destino é decidido no ponto do drop e o usuário não pode corrigi-lo.

### 28.3 Causa

Tratou-se o callback do drop como se fosse um frame da GUI: nele se consultava o
estado da vista e se escrevia nela. Mas no callback esse estado é do frame
anterior (ou de nenhum).

### 28.4 Correção canônica (Padrão R32 — o sistema enfileira, a vista drena)

- O serviço do sistema **enfileira** os caminhos e não mexe na vista.
- A vista **drena a fila no seu frame**, e é então que conhece a pasta visível:
  o destino é calculado ali, com o dado fresco.
- A fila é a fronteira entre a thread de eventos do sistema e o frame da GUI,
  por isso é protegida (o sistema pode entregar o drop a partir da sua própria
  thread).

### 28.5 Checklist de mitigação

- [ ] O callback do sistema não lê nem escreve o estado da vista.
- [ ] O destino de uma operação é calculado no frame, não no callback.
- [ ] A fila entre o sistema e a GUI é protegida se as threads forem diferentes.
- [ ] O sistema que entrega os eventos (janela) e o que os consome (vista) são
      peças distintas, com um contrato entre elas.

### 28.6 Registro de instâncias

| # | Localização | Operação | Ferramenta/SO | Correção aplicada | Commit |
|---|-----------|-----------|---------------|--------------|--------|
| 1 | `FunshiEngineGL/src/FileManager/ReceptorDropGlfw.cpp` + `ContentFolderInterface::contentGUI()` | Soltar arquivos do explorador do sistema sobre a janela do editor | GLFW (drop de janela) | Contrato `IServicioDrop`: o serviço enfileira e a vista drena no seu frame, onde conhece a pasta visível (Padrão R32) | `feat(explorador): arrastrar y pegar archivos del sistema` |

---

## 29. Histórico de mudanças

| Data | Autor | Mudança |
|-------|-------|--------|
| 2026-09-27 | Gianfranco Ivan Enrique | Criação do documento; registro de instâncias #1–3; definição do modelo e da checklist para agentes. |
| 2026-10-04 | Gianfranco Ivan Enrique | Instância #4: a biblioteca embutida da JVM era passada onde se esperavam raízes de JDK e sempre descartada. Checklist ampliada com o tipo do dado embutido. |
| 2026-09-27 | Gianfranco Ivan Enrique | Adicionado o segundo conceito (Padrão R8, escrita rejeitada no diretório de instalação) com o seu registro de instâncias, a partir do crash ao atribuir um script no binário instalado. |
| 2026-09-27 | Gianfranco Ivan Enrique | Adicionado o terceiro conceito (Padrão R9, offsets enganosos de `tellg`/`seekg` em streams de texto com CRLF) com a sua instância #1, a partir do bug dos objetos fantasma "Scene" (H-17). |
| 2026-09-27 | Gianfranco Ivan Enrique | Adicionado o quarto conceito (Padrão R10, `CREATE_UNICODE_ENVIRONMENT` obrigatório com blocos UTF-16 em `CreateProcessW`) com a sua instância #1, a partir do erro 87 ao passar o ambiente do vcvars/variável extra (H-3 nível 2). |
| 2026-09-28 | Gianfranco Ivan Enrique | Adicionado o quinto conceito (Padrão R11, uma imagem carregada bloqueia o seu arquivo no Windows) com a sua instância #1, a partir do `Permission denied` do `ld` com dois objetos sobre o mesmo script (H-20). |
| 2026-09-28 | Gianfranco Ivan Enrique | Adicionada a instância #4 ao primeiro conceito: drop entre painéis (ShowFolder → BrowseFile e ShowFolder → ShowFolder, pasta diferente) com invalidação explícita do cache do grid na origem e no destino. |
| 2026-09-29 | Gianfranco Ivan Enrique | Adicionado o sexto conceito (Padrão R12, um contexto Core Profile rejeita todo desenho sem VAO vinculado) com a sua instância #1, a partir do céu em degradê que não era desenhado num contexto 4.6 core. |
| 2026-10-04 | Gianfranco Ivan Enrique | Adicionado o oitavo conceito (Padrão R14, um valor embutido no build vale na sua máquina e em nenhuma outra) com as suas instâncias #1–#2, a partir dos scripts C++ que não compilavam no pacote instalado; registrada a instância #5 do segundo conceito (instalação por usuário, sem UAC). |
| 2026-10-03 | Gianfranco Ivan Enrique | Adicionado o sétimo conceito (Padrão R13, uma migração de compatibilidade leva embora as pastas do motor) com a sua instância #1, e registrada a instância #4 do segundo conceito (Padrão R8, escrita rejeitada no diretório de instalação) a partir do log de inicialização que não era escrito com o motor instalado em `Program Files`. |
| 2026-10-11 | Gianfranco Ivan Enrique | Adicionado o Padrão R15 (o separador nativo manda ao comparar caminhos) à tabela de padrões: `std::filesystem` monta `\logs` no Windows e os testes comparavam com literais com `/`, o que deixava 6 verificações vermelhas só no windows-latest. |
| 2026-10-11 | Gianfranco Ivan Enrique | Adicionado o Padrão R16 (a resolução do `mtime` depende do toolchain, não do FS): a leitura do CRT do MinGW vem de `stat` (1 segundo) e o seu setter não se aplica a diretórios, de modo que o fallback de polling do `FileSystemWatcher` não observa mudanças abaixo de um segundo ali. O construtor do watcher agora semeia o mtime real da raiz em vez do epoch (evita um reescaneamento inútil na inicialização) e o intervalo passou a ser injetável para que o contrato possa ser testado. |
| 2026-10-16 | Gianfranco Ivan Enrique | Adicionado o nono conceito (Padrão R17, o motor web multiprocesso relança o seu binário): `CefExecuteProcess` no início do `main` no editor e no jogo exportado, com inicialização depois do GL, bombeamento por frame e desligamento antes de destruir ImGui/GL. |
| 2026-10-20 | Gianfranco Ivan Enrique | Adicionado o décimo conceito (Padrão R18, um arquivo gerado em tempo de configuração vale numa configuração e em nenhuma outra) com a sua instância #1, a partir da falha de configuração do build do Windows com o Visual Studio: o cabeçalho com os caminhos dos plugins de teste era gerado num arquivo compartilhado e o CMake abortava ao escrevê-lo uma vez por configuração. |
| 2026-10-20 | Gianfranco Ivan Enrique | Adicionado o décimo primeiro conceito (Padrão R19, um tipo declarado com um class-key diferente do da sua definição produz dois símbolos diferentes) com as suas instâncias #1–#2, a partir do LNK2019 ao linkar o motor com o Visual Studio: `Mesh` e `Image` eram antecipados como `class` e são definidos como `struct`, e o MSVC distingue os dois nomes de símbolo. |
| 2026-10-20 | Gianfranco Ivan Enrique | Adicionado o décimo segundo conceito (Padrão R20, o nome de um tipo persistido depende do compilador) com as suas instâncias #1–#5, a partir da falha de `prefab-tests` no Windows: o MSVC escreve `"class Transform"` em `typeid().name()` e o corte manual do mangling do GCC truncava os nomes com `E`. |
| 2026-10-20 | Gianfranco Ivan Enrique | Adicionado o décimo terceiro conceito (Padrão R21, uma biblioteca de terceiros compilada sem RTTI invalida o `dynamic_cast`) com as suas instâncias #1–#2, a partir do aborto de `tilemap-tests` no Windows: o pacote do Bullet do vcpkg é compilado com `USE_MSVC_DISABLE_RTTI=ON` e o `dynamic_cast` sobre uma shape lia um typeinfo nulo. |
| 2026-10-20 | Gianfranco Ivan Enrique | Adicionado o décimo quarto conceito (Padrão R22, um comprimento lido do binário usado como tamanho de reserva) com as suas instâncias #1–#3: os comprimentos do caminho do script, do nome do clip e da árvore de valores passaram a ser limitados e comparados com o conteúdo restante; sem limite, um arquivo corrompido abortava o motor com `std::length_error`. |
| 2026-10-20 | Gianfranco Ivan Enrique | Adicionado o décimo quinto conceito (Padrão R23, a etiqueta de um valor salvo deixa de corresponder ao seu campo) com a sua instância #1: um script que muda o tipo de um campo deixava o `std::variant` do inspetor com a alternativa antiga e o render do ImGui abortava com `std::bad_variant_access`. |
| 2026-10-20 | Gianfranco Ivan Enrique | Adicionado o décimo sexto conceito (Padrão R24, um `continue` pula o avanço do iterador e o laço não termina) com a sua instância #1: a passada de pré-visualizações do editor girava sobre o mesmo elemento se o backend não estivesse disponível. |
| 2026-10-20 | Gianfranco Ivan Enrique | Adicionado o décimo sétimo conceito (Padrão R25, uma verificação de disponibilidade mais fraca que a inicialização que a sustenta) com a sua instância #1: `available()` do backend de OpenGL verificava só uma das trinta funções que a carga exige. |
| 2026-10-21 | Gianfranco Ivan Enrique | Adicionado o décimo oitavo conceito (Padrão R26, o frame começa limpo) com a sua instância #1: o jogo exportado não limpava o framebuffer, o buffer de profundidade não começava em 1.0 no driver da máquina e a janela ficava preta. |
| 2026-10-21 | Gianfranco Ivan Enrique | Adicionado o décimo nono conceito (Padrão R27, o que só outra ferramenta compila, ninguém compila) com as suas instâncias #1–#2: o ponto de entrada do jogo exportado ficava fora de todo build (só o exportador o compilava) e o projeto gerado herdava os sanitizers do motor, que o toolchain de exportação não traz. |
| 2026-10-21 | Gianfranco Ivan Enrique | Adicionado o vigésimo conceito (Padrão R28, o resultado de uma operação é conservado e mostrado) com a sua instância #1: o diálogo de exportação desenhava o motivo só enquanto a exportação rodava, e com o editor iniciado com `--proyecto` o diálogo recebia o projeto vazio: a exportação era rejeitada e a falha se perdia. |
| 2026-10-21 | Gianfranco Ivan Enrique | Adicionado o vigésimo primeiro conceito (Padrão R29, as dependências de uma biblioteca são dependências de quem a usa) com a sua instância #1: o jogo exportado levava só as DLL que ele mesmo importava, e as que essas importam (zlib e minizip, da biblioteca de modelos) ficavam de fora: ao iniciar, o sistema as pedia. |
| 2026-10-21 | Gianfranco Ivan Enrique | Adicionado o vigésimo segundo conceito (Padrão R30, duas operações que compilam precisam do seu próprio diretório de trabalho) com a sua instância #1: a exportação compilava em `<salida>_build`, um nome fixo que era esvaziado ao começar; duas exportações simultâneas se atropelavam e a primeira falhava com erros de "dependency file" sem relação com o código. |
| 2026-10-21 | Gianfranco Ivan Enrique | Adicionada a segunda instância do Padrão R28 (o resultado de uma operação é conservado e mostrado): a saída da compilação da exportação só aparecia no terminal do editor, então não podia ser revisada; agora fica num arquivo de rastro próprio, cujo caminho a mensagem final anuncia. |
| 2026-10-21 | Gianfranco Ivan Enrique | Adicionados o vigésimo terceiro e o vigésimo quarto conceitos (Padrão R31, a área de transferência de arquivos do sistema não é texto; Padrão R32, o drop do sistema chega fora do frame da GUI) com uma instância #1 cada: a área de transferência de arquivos é publicada como um bloco `CF_HDROP` no Windows e como um `text/uri-list` no Linux, e o drop é entregue pela biblioteca de janelas no seu laço de eventos, quando a vista ainda não sabe que pasta está mostrando. |
| 2026-10-21 | Gianfranco Ivan Enrique | Adicionadas as instâncias #5–#6 do Padrão R7 (invalidação explícita de cache): o menu "Copy Exist File" copiava o arquivo sem invalidar o cache do grid, e a importação a partir do sistema também não o fazia. |

---

*Este documento é vivo: cada novo bug desta classe deve ser registrado na tabela do seu conceito (§2 para o primeiro, §6.5 para o segundo, §7.5 para o terceiro, §8.5 para o quarto, §9.5 para o quinto, §10.5 para o sexto, §11.5 para o sétimo, §12.6 para o oitavo, §13.6 para o nono, §14.6 para o décimo, §15.6 para o décimo primeiro, §16.6 para o décimo segundo, §17.6 para o décimo terceiro, §18.6 para o décimo quarto, §19.6 para o décimo quinto, §20.6 para o décimo sexto, §21.6 para o décimo sétimo, §22.6 para o décimo oitavo, §23.6 para o décimo nono, §24.6 para o vigésimo, §25.6 para o vigésimo primeiro, §26.6 para o vigésimo segundo, §27.6 para o vigésimo terceiro e §28.6 para o vigésimo quarto); se revelar um padrão novo, deve ser acrescentado a §4.*

## CEF: "Invalid file descriptor to ICU data received" em InitializeICU

- **Sintoma**: ao iniciar o motor com `FUNSHI_CEF=ON`, `CefInitialize` aborta em
  `base::i18n::InitializeICU()` com `Invalid file descriptor to ICU data received`
  (SIGTRAP). Build e testes passam; só a inicialização real falha.
- **Evidência**: o backtrace do `gdb` mostra a falha em `CefInitialize` →
  `content::ContentMainRunnerImpl::Initialize` → `base::i18n::InitializeICU`.
  `icudtl.dat` está ao lado do binário e é válido (magic `90 00 da 27`).
- **Causa provável**: diferença entre a sonda funcional (`sondas/cef_probe/`) e
  o motor na inicialização do CEF (argv[0]/cwd, arquivos auxiliares como
  `v8_context_snapshot.bin`, `chrome_*.pak`, ou a configuração de `CefSettings`).
  A sonda inicia; o motor não, apesar de ter os mesmos recursos.
- **Causa real (resolvida em 2026-10-17)**: o CEF procura `icudtl.dat` (e o resto
  dos recursos) **no diretório de `libcef.so`**, não ao lado do executável. No
  build, `libcef.so` fica em `build-cef/cef/.../Release/`, enquanto os
  recursos eram copiados para `build-cef/` (ao lado do binário). Por isso
  `InitializeICU` recebia um fd inválido.
- **Correção**: copiar `icudtl.dat` (e `v8_context_snapshot.bin`, `resources.pak`,
  `chrome_*.pak`, `locales/`) para o diretório de `libcef.so`. Depois disso o
  motor iniciou com `[webui] Backend activo: cef`.
- **Estado**: resolvido para o build de desenvolvimento; o POST_BUILD do CMake deve
  copiar os recursos ao lado de `libcef.so` (não só ao lado do executável) para que
  a exportação e a CI funcionem. O aviso de `resources.pak` (não encontrado no
  cwd) é menor e se resolve copiando também esse arquivo.
- **Checklist**: verificar que todos os arquivos da sonda estejam copiados
  (`v8_context_snapshot.bin`, `chrome_100/200_percent.pak`, `resources.pak`,
  `icudtl.dat`, `locales/`, `libcef.so`), que `CefExecuteProcess` seja chamado
  primeiro no `main` e que `argv[0]` aponte para o binário real.
