# Repository branch workflow

[Español](FLUJO_DE_RAMAS.md) · **English** · [Português](FLUJO_DE_RAMAS.pt.md) · [Русский](FLUJO_DE_RAMAS.ru.md) · [Deutsch](FLUJO_DE_RAMAS.de.md) · [日本語](FLUJO_DE_RAMAS.ja.md)

FunshiEngineOpenGL's branch convention. It defines which branches live on the
remote, what each one is for, where working branches are created and the path
each change follows from when it is written until it reaches production.

> Note: branch descriptions on GitHub are a web-interface-only feature (which
> is why they cannot be configured through the API). This document is the
> source of truth for the purpose of each branch; the same information must be
> kept here when branches are added or changed.

---

## 1. Permanent branches

The workflow has **three** permanent branches. They are never deleted and all
of them are protected on GitHub.

| Branch | Purpose | Protection applied |
|---|---|---|
| `master` | **PRODUCTION**. It is the repository's **default** branch. It only receives merges from `test` (approved QA promotion) and urgent hotfixes. It must always build and pass the tests. Version tags (`v*`) are created here. | Required PR + 1 approval, stale approvals dismissed on push, required conversation resolution, force push forbidden, deletion forbidden. |
| `test` | **QA / regression testing**. It receives merges from `develop` when the set is ready for verification. | Required PR + 1 approval, stale approvals dismissed on push, required conversation resolution, force push forbidden, deletion forbidden. |
| `develop` | **DEV**. Daily integration: it is where developers send their code through pull requests and where the set is tested before being promoted. | Required PR + 1 approval, stale approvals dismissed on push, required conversation resolution, force push forbidden, deletion forbidden. |

Administrators can bypass the protection (`enforce_admins = false`) to handle a
real emergency. That bypass is the exception, not the normal path: a direct
push to a permanent branch is recorded as such and must be justified.

---

## 2. Working branches

They are temporary branches: they are created for a specific topic and **are
deleted on merge** (the repository has `delete_branch_on_merge` enabled, so
GitHub removes them by itself when the PR is accepted).

| Branch | Created from | What for |
|---|---|---|
| `feature/<topic>` | `develop` | Groups a topic or feature shared among several developers. It is the topic's integration branch. |
| `fix/<topic>` | `develop` | Same as `feature/<topic>`, but for fixes. For an urgent hotfix it is created from `master` (see section 4). |
| `docs/<topic>` | `develop` | Documentation changes (guides, manuals, this very workflow). Like the other topic branches, it is deleted on merge. |
| `personal/<user>/<topic>` | The corresponding `feature/<topic>`, `fix/<topic>` or `docs/<topic>` | It is where each developer makes their commits. A PR is never opened from a personal branch directly to `develop`. |

Naming convention:

- `kebab-case` in `<topic>`: `feature/dirty-tracking`, `fix/rendering-1282`,
  `docs/flujo-de-ramas`.
- `<user>` always in **lowercase**, exactly as it appears on GitHub:
  `personal/xggmasterx/dirty-tracking`.
- No uppercase, no spaces and no accents in the branch name.

Typical life cycle of a shared topic:

1. Someone creates the topic branch (`feature/<topic>`, `fix/<topic>` or
   `docs/<topic>`) from `develop`.
2. Each developer creates their `personal/<user>/<topic>` from that topic
   branch and commits there.
3. Each personal branch opens a PR towards the topic branch.
4. When the topic is complete, the topic branch opens a PR towards `develop`.
5. On merge, the working branches (including `docs/<topic>`) are deleted.

---

## 3. Path of a change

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

Numbered steps per change:

1. **Create the topic branch** from `develop`:
   `feature/<topic>`, `fix/<topic>` or `docs/<topic>`.
2. **Create the personal branch** from the topic branch:
   `personal/<user>/<topic>`.
3. **Develop** with small commits and messages in Spanish. Build and pass the
   tests before asking for review.
4. **PR from the personal branch to the topic branch.** One PR per developer
   and per topic; it is reviewed and approved like any other change.
5. **PR from the topic branch to `develop`** when the topic is integrated and
   builds. This is the only point through which code enters daily
   integration.
6. **Promote `develop` → `test`** with a PR when the set is stable and ready
   for QA.
7. **Promote `test` → `master`** with a PR when QA approved the promotion. At
   that moment (or earlier, if appropriate) the version tag is created on
   `master`.

The workflow moves in a single direction: `develop → test → master`; never
`master → develop`, except for the hotfix back-merge in section 4. Working
branches never receive merges from `master`.

---

## 4. Urgent hotfix and back-merge

A hotfix is the only path that does not start in `develop`. It is used only
when production is broken and the normal cycle cannot be waited for.

1. **Create the branch from `master`**:
   `git switch -c fix/<topic> origin/master`.
2. **Fix it and open a PR directly to `master`** (review + 1 approval).
3. **Mandatory back-merge**: the back-merge is **always done from `master`
   into `develop`**, with a `master → develop` PR once the hotfix is merged, so
   the fix is not lost in the next promotion. `master` is never left with a fix
   that `develop` does not have. The hotfix branch is **not** reused for the
   back-merge: with `delete_branch_on_merge` enabled it is deleted when the PR
   to `master` is merged, and GitHub also closes by itself any PR opened from
   it. Since the hotfix branch no longer exists after the merge, if the fix has
   to be redone instead of merging `master` into `develop`,
   `fix/<topic>-backmerge` is created from `develop`.
4. Check that `develop` ends up with the same fix before closing the incident.
   If the `master → develop` PR has conflicts, they are not resolved in that PR
   (its head is `master`, which is protected): a branch is created from
   `develop` (for example `fix/<topic>-backmerge`), `master` is merged into that
   branch, the conflicts are resolved there and that branch's PR is opened
   towards `develop`. `master` and `develop` are never rewritten.
5. If the hotfix needs an immediate release, the version tag is created on
   `master` once the PR is merged.

---

## 5. Hard rules

- **Nobody commits directly to `master`, `test` or `develop`.** Always a pull
  request with at least 1 approval. The only exception is the administrator
  bypass in a real emergency.
- **A single direction:** `develop → test → master`. Never `master → develop`,
  except for the hotfix back-merge in section 4.
- **No branch rewrites another's history.** Force push is forbidden on the
  permanent branches; `rebase`/`reset` is not done on shared branches either.
- **Version tags (`v*`) are created on `master`**, never on `test` or
  `develop`.
- Working branches (`feature/*`, `fix/*`, `docs/*`, `personal/*`) are deleted
  on merge; they are not reused for a later topic.

---

## 6. Legacy branches (decision pending)

The previous model had five branches. The `release` and `staging` branches
**still exist on the remote**, but they were frozen at commit `ad4b545`
(2026-10-20), far behind the current code (on 2026-10-28 `develop` was at
`379fe7a`).

- **They are NOT part of the new workflow.** Nothing is promoted to or from
  them.
- Do not merge or commit there: any work that shows up on those branches is
  out of process.
- They remain **pending a decision**: delete them or redefine them. Until it is
  decided, they are treated as frozen and read-only.
- There are local backup tags `backup/<branch>-2026-10-28` in case the
  previous state of any of the old model's branches needs to be recovered.

---

## 7. Useful commands

All examples assume `origin` is
`https://github.com/FunshiEngine/FunshiEngineOpenGL.git`.

### Create a topic branch from `develop`

```bash
git fetch origin
git switch -c feature/mi-tema origin/develop
```

For a regular fix (not a hotfix), the same with a different prefix:

```bash
git switch -c fix/mi-bug origin/develop
```

### Create the personal branch from the topic branch

```bash
git switch feature/mi-tema          # si aún no estás parado en ella
git switch -c personal/mi-usuario/mi-tema
```

The personal branch is created from the topic branch, **not** from `develop`.

### Push the branch and open the PR

```bash
git push -u origin HEAD
```

GitHub prints the link to open the PR in the output. Where the PR goes
depending on the branch:

- `personal/<user>/<topic>` → the topic branch (`feature/<topic>`,
  `fix/<topic>` or `docs/<topic>`).
- `feature/<topic>`, `fix/<topic>` or `docs/<topic>` → `develop`.
- `develop` → `test` and `test` → `master` only for promotions.

### Promote `develop` → `test`

The normal path is to merge the `develop → test` PR. A direct push **does not
replace the PR**. QA approval enables the next step (`test → master`), not the
entry into `test`.

**Administrator shortcut** (optional, never instead of the PR):

```bash
git fetch origin
git push origin origin/develop:test
```

This push updates `test` so it reflects `develop` without touching the local
working tree.

> ⚠️ **It may fail because of branch protection.** `test` requires a pull
> request, so the direct push is rejected (`protected branch hook declined`)
> unless an administrator does it. The recommended path is to open a
> `develop → test` PR and merge it; use the push only as an administrator
> shortcut for an already approved promotion.

### Promote `test` → `master`

```bash
git fetch origin
git push origin origin/test:master
```

Same requirement and same warning: **a `test → master` PR with QA approval is
the normal path**. The direct push only works with the administrator bypass and
is recorded.

### Hotfix

```bash
git fetch origin
git switch -c fix/mi-bug origin/master
# ... arreglo, commit y PR a master ...
```

Mandatory back-merge to `develop` once the hotfix is merged into `master`,
always with a `master → develop` PR:

```bash
git fetch origin
git push origin origin/master:develop
```

> ⚠️ As with promotions, `develop` is protected: the direct push only goes
> through with the administrator bypass. The recommended way is to open a
> `master → develop` PR and merge it.
>
> The hotfix branch is not used for the back-merge: with
> `delete_branch_on_merge` enabled it is deleted when the PR to `master` is
> merged, and GitHub closes by itself any PR opened from it. If it no longer
> exists and the fix has to be redone, a new branch is created from `develop`
> (for example `fix/mi-bug-backmerge`) and the PR is opened from there.

### See the state of the workflow

```bash
git branch -a
git log --oneline --graph origin/develop origin/test origin/master
```

### Clean up already merged local branches

```bash
git branch -d mi-rama-mergeada        # -d falla si no está mergeada, a propósito
git fetch --prune                     # borra las referencias remotas que ya no existen
```

`git branch -d` only deletes if the branch is already integrated; if git
refuses, check whether it was really merged before forcing it with `-D`.

---

## 8. State of the initial synchronization (2026-10-28)

Record of how the remote ended up when migrating to the three-branch model:

- `develop` = `379fe7a`.
- `master` = `test` = `c241f1e` (merge of `develop`), that is, the same
  content as `develop`.
- The `diag/rendering-1282` branch was deleted (already merged into `develop`
  through PR #77).
- The `feature/interfaz-juego-nativa` branch no longer exists on the remote.
- `release` and `staging` were frozen at `ad4b545` (see section 6).
- `master` is the repository's default branch.
