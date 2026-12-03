# Fluxo de branches do repositório

[Español](FLUJO_DE_RAMAS.md) · [English](FLUJO_DE_RAMAS.en.md) · **Português** · [Русский](FLUJO_DE_RAMAS.ru.md) · [Deutsch](FLUJO_DE_RAMAS.de.md) · [日本語](FLUJO_DE_RAMAS.ja.md)

Convenção de branches do FunshiEngineOpenGL. Define quais branches vivem no
remoto, para que serve cada uma, onde as branches de trabalho são criadas e o
caminho que cada mudança percorre desde que é escrita até chegar à produção.

> Nota: a descrição de branches no GitHub é um recurso só da interface web (e
> por isso não pode ser configurada pela API). Este documento é a fonte de
> verdade do propósito de cada branch; a mesma informação deve ser mantida aqui
> ao adicionar ou mudar branches.

---

## 1. Branches permanentes

O fluxo tem **três** branches permanentes. Nunca são apagadas e todas estão
protegidas no GitHub.

| Branch | Propósito | Proteção aplicada |
|---|---|---|
| `master` | **PRODUÇÃO**. É a branch **padrão** do repositório. Só recebe merges de `test` (promoção de QA aprovada) e hotfixes urgentes. Deve sempre compilar e passar nos testes. As tags de versão (`v*`) são criadas aqui. | PR obrigatório + 1 aprovação, descartar aprovações obsoletas ao fazer push, conversa resolvida obrigatória, force push proibido, exclusão proibida. |
| `test` | **QA / testes de regressão**. Recebe merges de `develop` quando o conjunto está pronto para verificação. | PR obrigatório + 1 aprovação, descartar aprovações obsoletas ao fazer push, conversa resolvida obrigatória, force push proibido, exclusão proibida. |
| `develop` | **DEV**. Integração diária: é onde os desenvolvedores enviam seu código via pull request e onde o conjunto é testado antes de ser promovido. | PR obrigatório + 1 aprovação, descartar aprovações obsoletas ao fazer push, conversa resolvida obrigatória, force push proibido, exclusão proibida. |

Os administradores podem contornar a proteção (`enforce_admins = false`) para
resolver uma emergência real. Esse bypass é a exceção, não o caminho normal: um
push direto numa branch permanente fica registrado como tal e precisa ser
justificado.

---

## 2. Branches de trabalho

São branches temporárias: são criadas para um tema concreto e **apagadas ao
fazer merge** (o repositório tem `delete_branch_on_merge` ativado, então o
GitHub as remove sozinho ao aceitar o PR).

| Branch | Criada a partir de | Para quê |
|---|---|---|
| `feature/<tema>` | `develop` | Agrupa um tema ou feature compartilhado entre vários desenvolvedores. É a branch de integração do tema. |
| `fix/<tema>` | `develop` | Igual a `feature/<tema>`, mas para correções. Para um hotfix urgente é criada a partir de `master` (ver seção 4). |
| `docs/<tema>` | `develop` | Mudanças de documentação (guias, manuais, este próprio fluxo). Como as demais branches de tema, é apagada ao fazer merge. |
| `personal/<usuário>/<tema>` | A `feature/<tema>`, `fix/<tema>` ou `docs/<tema>` correspondente | É onde cada desenvolvedor faz seus commits. Nunca se abre um PR de uma branch pessoal diretamente para `develop`. |

Convenção de nomes:

- `kebab-case` em `<tema>`: `feature/dirty-tracking`, `fix/rendering-1282`,
  `docs/flujo-de-ramas`.
- `<usuário>` sempre em **minúsculas**, exatamente como aparece no GitHub:
  `personal/xggmasterx/dirty-tracking`.
- Sem maiúsculas, sem espaços e sem acentos no nome da branch.

Ciclo de vida típico de um tema compartilhado:

1. Alguém cria a branch do tema (`feature/<tema>`, `fix/<tema>` ou
   `docs/<tema>`) a partir de `develop`.
2. Cada desenvolvedor cria sua `personal/<usuário>/<tema>` a partir dessa branch
   de tema e faz commits ali.
3. Cada branch pessoal abre um PR para a branch do tema.
4. Quando o tema está completo, a branch do tema abre um PR para `develop`.
5. Ao fazer merge, as branches de trabalho (incluindo `docs/<tema>`) são
   apagadas.

---

## 3. Fluxo de uma mudança

```
develop -> feature/<tema> (o fix/<tema>, docs/<tema>) -> personal/<usuario>/<tema>
                                                         |
                                                         v  PR
                                                         feature/<tema> (o fix/<tema>, docs/<tema>)
                                                         |  PR
                                                         v
                                                         develop
                                                         |  PR (candidato estable)
                                                         v
                                                         test  (QA)
                                                         |  PR (aprobado QA)
                                                         v
                                                         master (PRODUCCIÓN)
```

Passos numerados por mudança:

1. **Criar a branch do tema** a partir de `develop`:
   `feature/<tema>`, `fix/<tema>` ou `docs/<tema>`.
2. **Criar a branch pessoal** a partir da branch do tema:
   `personal/<usuário>/<tema>`.
3. **Desenvolver** com commits pequenos e mensagens em espanhol. Compilar e
   passar nos testes antes de pedir revisão.
4. **PR da branch pessoal para a branch do tema.** Um PR por desenvolvedor e
   por tema; é revisado e aprovado como qualquer outra mudança.
5. **PR da branch do tema para `develop`** quando o tema está integrado e
   compila. Este é o único ponto pelo qual o código entra na integração diária.
6. **Promover `develop` → `test`** com um PR quando o conjunto está estável e
   pronto para QA.
7. **Promover `test` → `master`** com um PR quando o QA aprovou a promoção.
   Nesse momento (ou antes, se for o caso) a tag de versão é criada sobre
   `master`.

O fluxo avança numa só direção: `develop → test → master`; nunca
`master → develop`, exceto o back-merge de hotfix da seção 4. As branches de
trabalho nunca recebem merges de `master`.

---

## 4. Hotfix urgente e back-merge

Um hotfix é a única via que não nasce em `develop`. É usado só quando a
produção está quebrada e não dá para esperar o ciclo normal.

1. **Criar a branch a partir de `master`**:
   `git switch -c fix/<tema> origin/master`.
2. **Corrigir e abrir PR diretamente para `master`** (revisão + 1 aprovação).
3. **Back-merge obrigatório**: o back-merge é feito **sempre de `master` para
   `develop`**, com um PR `master → develop` depois de mergeado o hotfix, para
   que a correção não se perca na próxima promoção. Nunca se deixa `master` com
   uma correção que `develop` não tenha. A branch do hotfix **não** é
   reutilizada para o back-merge: com `delete_branch_on_merge` ativado, ela é
   apagada ao fazer merge do PR em `master`, e o GitHub também fecha sozinho o
   PR aberto a partir dela. Como a branch do hotfix já não existe após o merge,
   se for preciso refazer a correção em vez de fazer merge de `master` em
   `develop`, cria-se `fix/<tema>-backmerge` a partir de `develop`.
4. Verificar que `develop` fique com a mesma correção antes de fechar o
   incidente. Se o PR `master → develop` apresentar conflitos, eles não são
   resolvidos nesse PR (sua cabeça é `master`, que está protegida): cria-se uma
   branch a partir de `develop` (por exemplo `fix/<tema>-backmerge`), faz-se o
   merge de `master` nessa branch, resolvem-se os conflitos ali e abre-se o PR
   dessa branch para `develop`. Nunca se reescreve `master` nem `develop`.
5. Se o hotfix precisar de uma publicação imediata, a tag de versão é criada
   sobre `master` depois de mergeado o PR.

---

## 5. Regras rígidas

- **Ninguém faz commit direto em `master`, `test` nem `develop`.** Sempre pull
  request com pelo menos 1 aprovação. A única exceção é o bypass de
  administrador numa emergência real.
- **Uma só direção:** `develop → test → master`. Nunca `master → develop`,
  exceto o back-merge de hotfix da seção 4.
- **Nenhuma branch reescreve o histórico de outra.** O force push é proibido
  nas branches permanentes; também não se faz `rebase`/`reset` em branches
  compartilhadas.
- **As tags de versão (`v*`) são criadas sobre `master`**, nunca sobre `test`
  nem `develop`.
- As branches de trabalho (`feature/*`, `fix/*`, `docs/*`, `personal/*`) são
  apagadas ao fazer merge; não são reutilizadas para um tema posterior.

---

## 6. Branches herdadas (decisão pendente)

O modelo anterior tinha cinco branches. As branches `release` e `staging`
**continuam existindo no remoto**, mas ficaram congeladas no commit `ad4b545`
(20-out-2026), muito atrás do código atual (em 2026-10-28 `develop` estava em
`379fe7a`).

- **NÃO fazem parte do fluxo novo.** Nada é promovido para elas nem a partir
  delas.
- Não se deve fazer merge nem commit ali: qualquer trabalho que apareça nessas
  branches está fora do processo.
- Ficam **pendentes de decisão**: apagá-las ou redefini-las. Até que se decida,
  são tratadas como congeladas e somente leitura.
- Existem tags locais de backup `backup/<branch>-2026-10-28` caso seja
  necessário recuperar o estado anterior de qualquer uma das branches do modelo
  antigo.

---

## 7. Comandos úteis

Todos os exemplos assumem que `origin` é
`https://github.com/FunshiEngine/FunshiEngineOpenGL.git`.

### Criar uma branch de tema a partir de `develop`

```bash
git fetch origin
git switch -c feature/mi-tema origin/develop
```

Para um fix comum (não hotfix), idêntico trocando o prefixo:

```bash
git switch -c fix/mi-bug origin/develop
```

### Criar a branch pessoal a partir da branch do tema

```bash
git switch feature/mi-tema          # si aún no estás parado en ella
git switch -c personal/mi-usuario/mi-tema
```

A branch pessoal é criada a partir da branch do tema, **não** de `develop`.

### Enviar a branch e abrir o PR

```bash
git push -u origin HEAD
```

O GitHub imprime na saída o link para abrir o PR. Para onde vai o PR segundo a
branch:

- `personal/<usuário>/<tema>` → a branch de tema (`feature/<tema>`,
  `fix/<tema>` ou `docs/<tema>`).
- `feature/<tema>`, `fix/<tema>` ou `docs/<tema>` → `develop`.
- `develop` → `test` e `test` → `master` só nas promoções.

### Promover `develop` → `test`

O caminho normal é fazer merge do PR `develop → test`. O push direto **não
substitui o PR**. A aprovação do QA habilita o passo seguinte
(`test → master`), não a entrada em `test`.

**Atalho de administrador** (opcional, nunca no lugar do PR):

```bash
git fetch origin
git push origin origin/develop:test
```

Esse push atualiza `test` para que reflita `develop` sem mexer no working tree
local.

> ⚠️ **Pode falhar pela proteção de branch.** `test` exige pull request, então o
> push direto é rejeitado (`protected branch hook declined`), a menos que um
> administrador o faça. O caminho recomendado é abrir um PR `develop → test` e
> fazer o merge; usar o push só como atalho de administrador numa promoção já
> aprovada.

### Promover `test` → `master`

```bash
git fetch origin
git push origin origin/test:master
```

Mesmo requisito e mesma advertência: **um PR `test → master` com aprovação do
QA é o caminho normal**. O push direto só funciona com bypass de administrador
e fica registrado.

### Hotfix

```bash
git fetch origin
git switch -c fix/mi-bug origin/master
# ... arreglo, commit y PR a master ...
```

Back-merge obrigatório para `develop` depois de mergeado o hotfix em `master`,
sempre com um PR `master → develop`:

```bash
git fetch origin
git push origin origin/master:develop
```

> ⚠️ Assim como nas promoções, `develop` está protegida: o push direto só passa
> com bypass de administrador. O recomendado é abrir um PR `master → develop` e
> fazer o merge.
>
> A branch do hotfix não é usada para o back-merge: com
> `delete_branch_on_merge` ativado, ela é apagada ao fazer merge do PR em
> `master`, e o GitHub fecha sozinho qualquer PR aberto a partir dela. Se ela já
> não existir e for preciso refazer a correção, cria-se uma branch nova a
> partir de `develop` (por exemplo `fix/mi-bug-backmerge`) e abre-se o PR a
> partir dali.

### Ver o estado do fluxo

```bash
git branch -a
git log --oneline --graph origin/develop origin/test origin/master
```

### Limpar branches locais já mergeadas

```bash
git branch -d mi-rama-mergeada        # -d falla si no está mergeada, a propósito
git fetch --prune                     # borra las referencias remotas que ya no existen
```

`git branch -d` só apaga se a branch já estiver integrada; se o git se recusar,
verificar se ela realmente foi mergeada antes de forçar com `-D`.

---

## 8. Estado da sincronização inicial (2026-10-28)

Registro de como o remoto ficou ao migrar para o modelo de três branches:

- `develop` = `379fe7a`.
- `master` = `test` = `c241f1e` (merge de `develop`), ou seja, o mesmo conteúdo
  que `develop`.
- A branch `diag/rendering-1282` foi apagada (já mergeada em `develop` via
  PR #77).
- A branch `feature/interfaz-juego-nativa` já não existe no remoto.
- `release` e `staging` ficaram congeladas em `ad4b545` (ver seção 6).
- `master` é a branch padrão do repositório.
