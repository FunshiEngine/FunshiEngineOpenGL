# リポジトリのブランチ運用

[Español](FLUJO_DE_RAMAS.md) · [English](FLUJO_DE_RAMAS.en.md) · [Português](FLUJO_DE_RAMAS.pt.md) · [Русский](FLUJO_DE_RAMAS.ru.md) · [Deutsch](FLUJO_DE_RAMAS.de.md) · **日本語**

FunshiEngineOpenGL のブランチの取り決めです。リモートにどのブランチがあり、それぞれ何のための
ものか、作業ブランチをどこから作るか、そして各変更が書かれてから本番に届くまでの道筋を定めます。

> 注：GitHub のブランチの説明は Web インターフェースだけの機能です（そのため API では設定
> できません）。各ブランチの目的についてはこの文書が信頼できる唯一の情報源です。ブランチを
> 追加・変更するときは、同じ情報をここで更新してください。

---

## 1. 恒久ブランチ

運用には **3 つ** の恒久ブランチがあります。削除することはなく、すべて GitHub で保護されて
います。

| ブランチ | 目的 | 適用している保護 |
|---|---|---|
| `master` | **本番**。リポジトリの **既定** のブランチです。`test` からのマージ（承認済みの QA からの昇格）と緊急の hotfix だけを受け付けます。常にビルドでき、テストに通らなければなりません。バージョンタグ（`v*`）はここで作ります。 | PR 必須 + 承認 1 件、push 時に古い承認を破棄、会話の解決必須、force push 禁止、削除禁止。 |
| `test` | **QA／回帰テスト**。変更のまとまりが検証できる状態になったら `develop` からのマージを受け付けます。 | PR 必須 + 承認 1 件、push 時に古い承認を破棄、会話の解決必須、force push 禁止、削除禁止。 |
| `develop` | **DEV**。日々の統合。開発者が pull request でコードを送り、昇格の前にまとまりをテストする場所です。 | PR 必須 + 承認 1 件、push 時に古い承認を破棄、会話の解決必須、force push 禁止、削除禁止。 |

管理者は、本当の緊急事態に対処するために保護を回避できます（`enforce_admins = false`）。
この回避は例外であって通常の道筋ではありません。恒久ブランチへの直接の push はそれとして記録され、
理由を説明する必要があります。

---

## 2. 作業ブランチ

一時的なブランチです。特定のテーマのために作り、**マージ時に削除** します（リポジトリでは
`delete_branch_on_merge` が有効なので、PR を受け入れると GitHub が自動で削除します）。

| ブランチ | 作成元 | 用途 |
|---|---|---|
| `feature/<テーマ>` | `develop` | 複数の開発者で共有するテーマや機能をまとめます。そのテーマの統合ブランチです。 |
| `fix/<テーマ>` | `develop` | `feature/<テーマ>` と同じですが、修正用です。緊急の hotfix では `master` から作ります（セクション 4 を参照）。 |
| `docs/<テーマ>` | `develop` | ドキュメントの変更（ガイド、マニュアル、この運用そのもの）。他のテーマブランチと同じく、マージ時に削除します。 |
| `personal/<ユーザー>/<テーマ>` | 対応する `feature/<テーマ>`、`fix/<テーマ>`、`docs/<テーマ>` | 各開発者がコミットする場所です。個人ブランチから `develop` へ直接 PR を開くことはありません。 |

命名規則：

- `<テーマ>` は `kebab-case`：`feature/dirty-tracking`、`fix/rendering-1282`、
  `docs/flujo-de-ramas`。
- `<ユーザー>` は GitHub での表記どおり常に **小文字**：
  `personal/xggmasterx/dirty-tracking`。
- ブランチ名に大文字、空白、アクセント記号は使いません。

共有テーマの典型的なライフサイクル：

1. 誰かが `develop` からテーマブランチ（`feature/<テーマ>`、`fix/<テーマ>`、
   `docs/<テーマ>`）を作ります。
2. 各開発者はそのテーマブランチから自分の `personal/<ユーザー>/<テーマ>` を作り、そこで
   コミットします。
3. 各個人ブランチはテーマブランチに向けて PR を開きます。
4. テーマが完成したら、テーマブランチが `develop` に向けて PR を開きます。
5. マージすると、作業ブランチ（`docs/<テーマ>` を含む）は削除されます。

---

## 3. 変更の流れ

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

変更ごとの番号付きの手順：

1. `develop` から **テーマブランチを作る**：
   `feature/<テーマ>`、`fix/<テーマ>`、`docs/<テーマ>`。
2. テーマブランチから **個人ブランチを作る**：
   `personal/<ユーザー>/<テーマ>`。
3. 小さなコミットとスペイン語のメッセージで **開発する**。レビューを依頼する前にビルドし、
   テストに通します。
4. **個人ブランチからテーマブランチへの PR。** 開発者ごと・テーマごとに 1 つの PR で、他の
   変更と同じようにレビューと承認を受けます。
5. テーマが統合されビルドできたら、**テーマブランチから `develop` への PR**。コードが日々の
   統合に入るのはここだけです。
6. まとまりが安定し QA の準備ができたら、PR で **`develop` → `test` に昇格** します。
7. QA が昇格を承認したら、PR で **`test` → `master` に昇格** します。そのとき（必要ならそれ
   より前に）`master` にバージョンタグを作ります。

流れは一方向だけです：`develop → test → master`。セクション 4 の hotfix の逆マージを除き、
`master → develop` はありません。作業ブランチが `master` からマージを受けることはありません。

---

## 4. 緊急の hotfix と逆マージ

hotfix は `develop` から始まらない唯一の道筋です。本番が壊れていて、通常のサイクルを待てない
ときだけ使います。

1. **`master` からブランチを作る**：
   `git switch -c fix/<テーマ> origin/master`。
2. **修正して `master` へ直接 PR を開く**（レビュー + 承認 1 件）。
3. **逆マージは必須**：hotfix をマージしたら、次の昇格で修正が失われないよう、逆マージは
   **常に `master` から `develop` へ**、`master → develop` の PR で行います。`develop` にない
   修正を `master` に残したままにはしません。hotfix のブランチは逆マージに **再利用しません**。
   `delete_branch_on_merge` が有効なので `master` への PR をマージすると削除され、GitHub は
   そこから開いた PR も自動で閉じます。マージ後に hotfix のブランチはもう存在しないので、
   `master` を `develop` にマージする代わりに修正をやり直す必要があれば、`develop` から
   `fix/<テーマ>-backmerge` を作ります。
4. インシデントを閉じる前に、`develop` に同じ修正が入ったことを確認します。
   `master → develop` の PR が競合する場合、その PR では解決しません（そのヘッドは保護された
   `master` だからです）。`develop` からブランチ（例：`fix/<テーマ>-backmerge`）を作り、
   そこに `master` をマージし、競合をそこで解決して、そのブランチから `develop` へ PR を
   開きます。`master` も `develop` も書き換えません。
5. hotfix をすぐにリリースする必要があれば、PR のマージ後に `master` にバージョンタグを
   作ります。

---

## 5. 厳守のルール

- **`master`、`test`、`develop` に直接コミットする人はいません。** 常に承認 1 件以上の
  pull request です。唯一の例外は、本当の緊急事態での管理者による回避です。
- **一方向だけ：** `develop → test → master`。セクション 4 の hotfix の逆マージを除き、
  `master → develop` はありません。
- **どのブランチも他のブランチの履歴を書き換えません。** 恒久ブランチでは force push が
  禁止で、共有ブランチで `rebase`/`reset` もしません。
- **バージョンタグ（`v*`）は `master` に作ります**。`test` や `develop` には作りません。
- 作業ブランチ（`feature/*`、`fix/*`、`docs/*`、`personal/*`）はマージ時に削除し、後の
  テーマに再利用しません。

---

## 6. 旧ブランチ（未決定）

以前のモデルには 5 つのブランチがありました。`release` と `staging` は **リモートにまだ存在
します** が、コミット `ad4b545`（2026-10-20）で凍結されており、現在のコードよりかなり遅れて
います（2026-10-28 時点で `develop` は `379fe7a`）。

- **新しい運用には含まれません。** これらへ、またはこれらからの昇格は行いません。
- そこにマージやコミットをしてはいけません。これらのブランチに現れる作業はすべて手順外です。
- **決定待ち** です：削除するか定義し直すか。決まるまでは、凍結された読み取り専用として
  扱います。
- 旧モデルのどのブランチでも以前の状態を戻せるよう、ローカルにバックアップのタグ
  `backup/<ブランチ>-2026-10-28` があります。

---

## 7. 便利なコマンド

すべての例は `origin` が `https://github.com/FunshiEngine/FunshiEngineOpenGL.git` である
ことを前提にしています。

### `develop` からテーマブランチを作る

```bash
git fetch origin
git switch -c feature/mi-tema origin/develop
```

通常の修正（hotfix ではない）なら、接頭辞を変えるだけで同じです：

```bash
git switch -c fix/mi-bug origin/develop
```

### テーマブランチから個人ブランチを作る

```bash
git switch feature/mi-tema          # si aún no estás parado en ella
git switch -c personal/mi-usuario/mi-tema
```

個人ブランチはテーマブランチから作り、`develop` からは **作りません**。

### ブランチを push して PR を開く

```bash
git push -u origin HEAD
```

GitHub は出力に PR を開くためのリンクを表示します。ブランチごとの PR の向き先：

- `personal/<ユーザー>/<テーマ>` → テーマブランチ（`feature/<テーマ>`、`fix/<テーマ>`、
  `docs/<テーマ>`）。
- `feature/<テーマ>`、`fix/<テーマ>`、`docs/<テーマ>` → `develop`。
- `develop` → `test` と `test` → `master` は昇格のときだけ。

### `develop` → `test` に昇格する

通常の道筋は `develop → test` の PR をマージすることです。直接の push は **PR の代わりには
なりません**。QA の承認で次の段階（`test → master`）に進めるのであって、`test` に入れるための
ものではありません。

**管理者の近道**（任意。PR の代わりには決して使いません）：

```bash
git fetch origin
git push origin origin/develop:test
```

この push は、ローカルの作業ツリーに触れずに `test` を `develop` と同じ状態に更新します。

> ⚠️ **ブランチの保護で失敗することがあります。** `test` は pull request を必須にしているので、
> 管理者以外が行う直接の push は拒否されます（`protected branch hook declined`）。推奨は
> `develop → test` の PR を開いてマージすることで、push は承認済みの昇格に対する管理者の近道
> としてだけ使います。

### `test` → `master` に昇格する

```bash
git fetch origin
git push origin origin/test:master
```

条件も警告も同じです：**QA の承認を得た `test → master` の PR が通常の道筋です**。直接の push
は管理者の回避があるときだけ機能し、記録されます。

### Hotfix

```bash
git fetch origin
git switch -c fix/mi-bug origin/master
# ... arreglo, commit y PR a master ...
```

hotfix を `master` にマージしたら、`develop` への逆マージは必須で、常に `master → develop`
の PR で行います：

```bash
git fetch origin
git push origin origin/master:develop
```

> ⚠️ 昇格と同じく `develop` も保護されているので、直接の push は管理者の回避がないと通りません。
> 推奨は `master → develop` の PR を開いてマージすることです。
>
> hotfix のブランチは逆マージに使いません。`delete_branch_on_merge` が有効なので `master` への
> PR をマージすると削除され、GitHub はそこから開いた PR を自動で閉じます。ブランチがもうなく
> 修正をやり直す必要があれば、`develop` から新しいブランチ（例：`fix/mi-bug-backmerge`）を
> 作り、そこから PR を開きます。

### 運用の状態を確認する

```bash
git branch -a
git log --oneline --graph origin/develop origin/test origin/master
```

### マージ済みのローカルブランチを片付ける

```bash
git branch -d mi-rama-mergeada        # -d falla si no está mergeada, a propósito
git fetch --prune                     # borra las referencias remotas que ya no existen
```

`git branch -d` はブランチがすでに統合されている場合だけ削除します。git が拒否したら、`-D` で
強制する前に本当にマージされたかを確認してください。

---

## 8. 最初の同期の状態（2026-10-28）

3 ブランチのモデルに移行したときのリモートの状態の記録：

- `develop` = `379fe7a`。
- `master` = `test` = `c241f1e`（`develop` のマージ）、つまり `develop` と同じ内容。
- `diag/rendering-1282` ブランチは削除しました（PR #77 で `develop` にマージ済み）。
- `feature/interfaz-juego-nativa` ブランチはもうリモートにありません。
- `release` と `staging` は `ad4b545` で凍結されています（セクション 6 を参照）。
- `master` がリポジトリの既定のブランチです。
