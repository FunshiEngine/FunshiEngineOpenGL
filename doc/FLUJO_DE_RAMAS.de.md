# Branch-Ablauf des Repositorys

[Español](FLUJO_DE_RAMAS.md) · [English](FLUJO_DE_RAMAS.en.md) · [Português](FLUJO_DE_RAMAS.pt.md) · [Русский](FLUJO_DE_RAMAS.ru.md) · **Deutsch** · [日本語](FLUJO_DE_RAMAS.ja.md)

Branch-Konvention von FunshiEngineOpenGL. Sie legt fest, welche Branches im
Remote leben, wofür jeder gedacht ist, wo Arbeitsbranches angelegt werden und
welchen Weg jede Änderung vom Schreiben bis in die Produktion nimmt.

> Hinweis: Branch-Beschreibungen auf GitHub sind eine reine Funktion der
> Weboberfläche (und lassen sich deshalb nicht über die API einrichten). Dieses
> Dokument ist die maßgebliche Quelle für den Zweck jedes Branches; dieselben
> Informationen müssen hier gepflegt werden, wenn Branches hinzukommen oder sich
> ändern.

---

## 1. Dauerhafte Branches

Der Ablauf hat **drei** dauerhafte Branches. Sie werden nie gelöscht und sind
alle auf GitHub geschützt.

| Branch | Zweck | Angewandter Schutz |
|---|---|---|
| `master` | **PRODUKTION**. Es ist der **Standard**-Branch des Repositorys. Er erhält nur Merges aus `test` (genehmigte QA-Promotion) und dringende Hotfixes. Er muss immer bauen und die Tests bestehen. Versions-Tags (`v*`) werden hier erstellt. | PR erforderlich + 1 Genehmigung, veraltete Genehmigungen beim Push verwerfen, Klärung der Unterhaltung erforderlich, Force Push verboten, Löschen verboten. |
| `test` | **QA / Regressionstests**. Erhält Merges aus `develop`, wenn der Stand zur Prüfung bereit ist. | PR erforderlich + 1 Genehmigung, veraltete Genehmigungen beim Push verwerfen, Klärung der Unterhaltung erforderlich, Force Push verboten, Löschen verboten. |
| `develop` | **DEV**. Tägliche Integration: Hier schicken die Entwickler ihren Code per Pull Request hin, und hier wird der Stand getestet, bevor er weitergegeben wird. | PR erforderlich + 1 Genehmigung, veraltete Genehmigungen beim Push verwerfen, Klärung der Unterhaltung erforderlich, Force Push verboten, Löschen verboten. |

Administratoren können den Schutz umgehen (`enforce_admins = false`), um einen
echten Notfall zu lösen. Diese Umgehung ist die Ausnahme, nicht der normale
Weg: Ein direkter Push auf einen dauerhaften Branch wird als solcher erfasst und
muss begründet werden.

---

## 2. Arbeitsbranches

Es sind temporäre Branches: Sie werden für ein bestimmtes Thema angelegt und
**beim Merge gelöscht** (im Repository ist `delete_branch_on_merge` aktiviert,
daher entfernt GitHub sie selbst, wenn der PR angenommen wird).

| Branch | Erstellt aus | Wofür |
|---|---|---|
| `feature/<thema>` | `develop` | Bündelt ein Thema oder Feature, das sich mehrere Entwickler teilen. Es ist der Integrationsbranch des Themas. |
| `fix/<thema>` | `develop` | Wie `feature/<thema>`, aber für Korrekturen. Für einen dringenden Hotfix wird er aus `master` erstellt (siehe Abschnitt 4). |
| `docs/<thema>` | `develop` | Änderungen an der Dokumentation (Leitfäden, Handbücher, dieser Ablauf selbst). Wie die anderen Themenbranches wird er beim Merge gelöscht. |
| `personal/<benutzer>/<thema>` | Der entsprechende `feature/<thema>`, `fix/<thema>` oder `docs/<thema>` | Hier macht jeder Entwickler seine Commits. Ein PR wird nie direkt von einem persönlichen Branch nach `develop` geöffnet. |

Namenskonvention:

- `kebab-case` in `<thema>`: `feature/dirty-tracking`, `fix/rendering-1282`,
  `docs/flujo-de-ramas`.
- `<benutzer>` immer **kleingeschrieben**, genau wie auf GitHub:
  `personal/xggmasterx/dirty-tracking`.
- Keine Großbuchstaben, keine Leerzeichen und keine Akzente im Branchnamen.

Typischer Lebenszyklus eines gemeinsamen Themas:

1. Jemand erstellt den Themenbranch (`feature/<thema>`, `fix/<thema>` oder
   `docs/<thema>`) aus `develop`.
2. Jeder Entwickler erstellt seinen `personal/<benutzer>/<thema>` aus diesem
   Themenbranch und committet dort.
3. Jeder persönliche Branch öffnet einen PR in den Themenbranch.
4. Ist das Thema fertig, öffnet der Themenbranch einen PR nach `develop`.
5. Beim Merge werden die Arbeitsbranches (einschließlich `docs/<thema>`)
   gelöscht.

---

## 3. Weg einer Änderung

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

Nummerierte Schritte pro Änderung:

1. **Den Themenbranch erstellen** aus `develop`:
   `feature/<thema>`, `fix/<thema>` oder `docs/<thema>`.
2. **Den persönlichen Branch erstellen** aus dem Themenbranch:
   `personal/<benutzer>/<thema>`.
3. **Entwickeln** mit kleinen Commits und Nachrichten auf Spanisch. Bauen und
   die Tests bestehen, bevor ein Review angefragt wird.
4. **PR vom persönlichen Branch in den Themenbranch.** Ein PR pro Entwickler und
   Thema; er wird wie jede andere Änderung geprüft und genehmigt.
5. **PR vom Themenbranch nach `develop`**, wenn das Thema integriert ist und
   baut. Das ist der einzige Punkt, über den Code in die tägliche Integration
   gelangt.
6. **`develop` → `test` befördern** per PR, wenn der Stand stabil und bereit für
   QA ist.
7. **`test` → `master` befördern** per PR, wenn QA die Promotion genehmigt hat.
   In diesem Moment (oder früher, falls passend) wird der Versions-Tag auf
   `master` erstellt.

Der Ablauf geht in eine einzige Richtung: `develop → test → master`; nie
`master → develop`, außer beim Rück-Merge eines Hotfixes aus Abschnitt 4.
Arbeitsbranches erhalten nie Merges aus `master`.

---

## 4. Dringender Hotfix und Rück-Merge

Ein Hotfix ist der einzige Weg, der nicht in `develop` beginnt. Er wird nur
verwendet, wenn die Produktion kaputt ist und der normale Zyklus nicht
abgewartet werden kann.

1. **Den Branch aus `master` erstellen**:
   `git switch -c fix/<thema> origin/master`.
2. **Korrigieren und einen PR direkt nach `master` öffnen** (Review + 1
   Genehmigung).
3. **Pflicht-Rück-Merge**: Der Rück-Merge erfolgt **immer von `master` nach
   `develop`**, mit einem PR `master → develop`, sobald der Hotfix gemergt ist,
   damit die Korrektur bei der nächsten Promotion nicht verloren geht. `master`
   bleibt nie mit einer Korrektur zurück, die `develop` nicht hat. Der
   Hotfix-Branch wird für den Rück-Merge **nicht** wiederverwendet: Mit
   aktiviertem `delete_branch_on_merge` wird er beim Merge des PR nach `master`
   gelöscht, und GitHub schließt außerdem selbst den daraus geöffneten PR. Da
   der Hotfix-Branch nach dem Merge nicht mehr existiert, wird
   `fix/<thema>-backmerge` aus `develop` erstellt, falls die Korrektur neu
   gemacht werden muss, statt `master` in `develop` zu mergen.
4. Prüfen, dass `develop` dieselbe Korrektur enthält, bevor der Vorfall
   geschlossen wird. Hat der PR `master → develop` Konflikte, werden sie nicht in
   diesem PR gelöst (sein Kopf ist `master`, der geschützt ist): Es wird ein
   Branch aus `develop` erstellt (zum Beispiel `fix/<thema>-backmerge`),
   `master` in diesen Branch gemergt, die Konflikte dort gelöst und der PR
   dieses Branches nach `develop` geöffnet. `master` und `develop` werden nie
   umgeschrieben.
5. Braucht der Hotfix eine sofortige Veröffentlichung, wird der Versions-Tag auf
   `master` erstellt, sobald der PR gemergt ist.

---

## 5. Harte Regeln

- **Niemand committet direkt auf `master`, `test` oder `develop`.** Immer ein
  Pull Request mit mindestens 1 Genehmigung. Die einzige Ausnahme ist die
  Administrator-Umgehung in einem echten Notfall.
- **Eine einzige Richtung:** `develop → test → master`. Nie `master → develop`,
  außer beim Rück-Merge eines Hotfixes aus Abschnitt 4.
- **Kein Branch schreibt die Historie eines anderen um.** Force Push ist auf den
  dauerhaften Branches verboten; auch `rebase`/`reset` auf gemeinsamen Branches
  wird nicht gemacht.
- **Versions-Tags (`v*`) werden auf `master` erstellt**, nie auf `test` oder
  `develop`.
- Arbeitsbranches (`feature/*`, `fix/*`, `docs/*`, `personal/*`) werden beim
  Merge gelöscht; sie werden nicht für ein späteres Thema wiederverwendet.

---

## 6. Geerbte Branches (Entscheidung ausstehend)

Das vorherige Modell hatte fünf Branches. Die Branches `release` und `staging`
**existieren weiterhin im Remote**, wurden aber beim Commit `ad4b545`
(20.10.2026) eingefroren, weit hinter dem aktuellen Code (am 28.10.2026 stand
`develop` bei `379fe7a`).

- **Sie gehören NICHT zum neuen Ablauf.** Es wird nichts in sie oder aus ihnen
  befördert.
- Dort darf weder gemergt noch committet werden: Jede Arbeit, die in diesen
  Branches auftaucht, liegt außerhalb des Prozesses.
- Sie **warten auf eine Entscheidung**: löschen oder neu definieren. Bis dahin
  gelten sie als eingefroren und schreibgeschützt.
- Es gibt lokale Sicherungs-Tags `backup/<branch>-2026-10-28`, falls der frühere
  Zustand eines Branches des alten Modells wiederhergestellt werden muss.

---

## 7. Nützliche Befehle

Alle Beispiele gehen davon aus, dass `origin`
`https://github.com/FunshiEngine/FunshiEngineOpenGL.git` ist.

### Einen Themenbranch aus `develop` erstellen

```bash
git fetch origin
git switch -c feature/mi-tema origin/develop
```

Für einen normalen Fix (keinen Hotfix) genauso, nur mit anderem Präfix:

```bash
git switch -c fix/mi-bug origin/develop
```

### Den persönlichen Branch aus dem Themenbranch erstellen

```bash
git switch feature/mi-tema          # si aún no estás parado en ella
git switch -c personal/mi-usuario/mi-tema
```

Der persönliche Branch wird aus dem Themenbranch erstellt, **nicht** aus
`develop`.

### Den Branch hochladen und den PR öffnen

```bash
git push -u origin HEAD
```

GitHub gibt in der Ausgabe den Link zum Öffnen des PR aus. Wohin der PR je nach
Branch geht:

- `personal/<benutzer>/<thema>` → der Themenbranch (`feature/<thema>`,
  `fix/<thema>` oder `docs/<thema>`).
- `feature/<thema>`, `fix/<thema>` oder `docs/<thema>` → `develop`.
- `develop` → `test` und `test` → `master` nur bei Promotionen.

### `develop` → `test` befördern

Der normale Weg ist, den PR `develop → test` zu mergen. Der direkte Push
**ersetzt den PR nicht**. Die QA-Genehmigung gibt den nächsten Schritt frei
(`test → master`), nicht den Eintritt in `test`.

**Administrator-Abkürzung** (optional, nie statt des PR):

```bash
git fetch origin
git push origin origin/develop:test
```

Dieser Push aktualisiert `test`, sodass es `develop` widerspiegelt, ohne den
lokalen Working Tree anzufassen.

> ⚠️ **Kann wegen des Branch-Schutzes fehlschlagen.** `test` verlangt einen
> Pull Request, daher wird der direkte Push abgelehnt
> (`protected branch hook declined`), außer ein Administrator führt ihn aus.
> Empfohlen ist, einen PR `develop → test` zu öffnen und zu mergen; den Push nur
> als Administrator-Abkürzung bei einer bereits genehmigten Promotion
> verwenden.

### `test` → `master` befördern

```bash
git fetch origin
git push origin origin/test:master
```

Dieselbe Voraussetzung und dieselbe Warnung: **Ein PR `test → master` mit
QA-Genehmigung ist der normale Weg**. Der direkte Push funktioniert nur mit
Administrator-Umgehung und wird erfasst.

### Hotfix

```bash
git fetch origin
git switch -c fix/mi-bug origin/master
# ... arreglo, commit y PR a master ...
```

Pflicht-Rück-Merge nach `develop`, sobald der Hotfix in `master` gemergt ist,
immer mit einem PR `master → develop`:

```bash
git fetch origin
git push origin origin/master:develop
```

> ⚠️ Wie bei den Promotionen ist `develop` geschützt: Der direkte Push geht nur
> mit Administrator-Umgehung durch. Empfohlen ist, einen PR `master → develop`
> zu öffnen und zu mergen.
>
> Der Hotfix-Branch wird für den Rück-Merge nicht verwendet: Mit aktiviertem
> `delete_branch_on_merge` wird er beim Merge des PR nach `master` gelöscht, und
> GitHub schließt selbst jeden daraus geöffneten PR. Existiert er nicht mehr und
> muss die Korrektur neu gemacht werden, wird ein neuer Branch aus `develop`
> erstellt (zum Beispiel `fix/mi-bug-backmerge`) und der PR von dort aus
> geöffnet.

### Den Zustand des Ablaufs ansehen

```bash
git branch -a
git log --oneline --graph origin/develop origin/test origin/master
```

### Bereits gemergte lokale Branches aufräumen

```bash
git branch -d mi-rama-mergeada        # -d falla si no está mergeada, a propósito
git fetch --prune                     # borra las referencias remotas que ya no existen
```

`git branch -d` löscht nur, wenn der Branch bereits integriert ist; verweigert
git das, prüfen, ob er wirklich gemergt wurde, bevor mit `-D` erzwungen wird.

---

## 8. Stand der ersten Synchronisierung (2026-10-28)

Aufzeichnung, wie das Remote beim Umstieg auf das Drei-Branch-Modell aussah:

- `develop` = `379fe7a`.
- `master` = `test` = `c241f1e` (Merge von `develop`), also derselbe Inhalt wie
  `develop`.
- Der Branch `diag/rendering-1282` wurde gelöscht (bereits über PR #77 in
  `develop` gemergt).
- Der Branch `feature/interfaz-juego-nativa` existiert im Remote nicht mehr.
- `release` und `staging` wurden bei `ad4b545` eingefroren (siehe Abschnitt 6).
- `master` ist der Standard-Branch des Repositorys.
