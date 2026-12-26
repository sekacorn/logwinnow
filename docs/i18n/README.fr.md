[English](../../README.md) | [Français](README.fr.md) | [简体中文](README.zh-CN.md) | [한국어](README.ko.md) | [日本語](README.ja.md) | [العربية](README.ar.md) | [Español](README.es.md) | [Português (Brasil)](README.pt-BR.md)

> La version officielle est le [README en anglais](../../README.md). Cette traduction a été réalisée avec une assistance automatique. Vos corrections sont les bienvenues.

# logwinnow

[![Build and test](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml/badge.svg)](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml)

Repérez les différences entre deux fichiers journaux. logwinnow ignore les horodatages, les identifiants et les autres valeurs qui changent systématiquement. Il signale uniquement les messages nouveaux ou disparus, les changements de fréquence et les nouvelles valeurs.

## Exemple

Les horodatages, les identifiants de requête et les durées diffèrent entre ces deux journaux. Un diff classique signale les 306 lignes. logwinnow donne trois résultats.

```text
$ logwinnow diff before.log after.log --fail-on new,value
Lines: baseline=155 candidate=151
new  <TIME> ERROR database connection refused by <IP>:<NUM>
  severity=ERROR  counts=0 -> 1  shares=0 -> 0.006622516556  direction=-  ratio=-
missing  <TIME> INFO cache refreshed
  severity=INFO  counts=5 -> 0  shares=0.03225806452 -> 0  direction=-  ratio=-
value  <TIME> INFO payment <NUM> finished with status <*>
  severity=INFO  counts=0 -> 1  shares=0 -> 0.006622516556  direction=-  ratio=-
  position=8  baseline_values=[ok]  new_values=[declined: 1]  more_values=false
```

- **new** : La base de données a refusé une connexion dans le second journal.
- **missing** : Le premier journal contient cinq messages de mise à jour du cache. Le second n’en contient aucun.
- **value** : Un paiement a pris le nouveau statut `declined`.

Le code de sortie est **1** car `--fail-on` sélectionne `new` et `value`.

## Quand utiliser logwinnow ?

- Recherchez de nouvelles erreurs après un déploiement.
- Comparez deux exécutions de CI pour repérer les étapes manquantes.
- Comparez deux exécutions de tests pour repérer les avertissements plus fréquents.
- Comparez le journal d’un client à un journal de référence pour relever les messages différents.

## Fonctionnalités

- Comparez des journaux texte et JSON, même si les deux formats coexistent dans un fichier.
- Utilisez les codes de sortie pour arrêter une tâche de CI.
- Obtenez un rapport au format texte ou JSON.
- Travaillez hors ligne sous Windows, Linux ou macOS, sans dépendances à l’exécution.

## Installation

Sur la [page des versions GitHub](https://github.com/sekacorn/logwinnow/releases), téléchargez l’archive ZIP pour Windows x64 et le fichier .sha256 correspondant. Placez les deux fichiers dans un nouveau dossier et ouvrez PowerShell dans ce dossier. Vérifiez la somme SHA-256 avant l’extraction avec les commandes suivantes.

```powershell
$zip = Get-Item .\logwinnow-*-windows-x64.zip
$expected = (Get-Content -LiteralPath "$($zip.FullName).sha256" -Raw -ErrorAction Stop).Split(' ')[0]
$actual = (Get-FileHash -LiteralPath $zip.FullName -Algorithm SHA256 -ErrorAction Stop).Hash
if ($actual -ne $expected) { throw "SHA-256 mismatch. Do not use this ZIP." }
Expand-Archive -LiteralPath $zip.FullName -DestinationPath .\logwinnow
.\logwinnow\logwinnow.exe --version
```

L’archive contient le programme et sa documentation. Le redistribuable Visual C++ n’est pas nécessaire. Le programme n’est pas signé. Windows SmartScreen peut afficher un avertissement.

Pour compiler le programme à partir des sources, consultez les [instructions de compilation et de test](../../README.md#build-and-test).
Sous Windows, les noms de fichiers Unicode nécessitent Windows 10 version 1903 ou ultérieure.

### Linux x64

Le programme pour Linux x64 fonctionne sans logiciel supplémentaire. Dans un nouveau dossier, téléchargez l’archive et vérifiez sa somme de contrôle avant de l’extraire.

```sh
base=https://github.com/sekacorn/logwinnow/releases/download/v0.3.1
file=logwinnow-0.3.1-linux-x64.tar.gz
curl -fLO "$base/$file" &&
curl -fLO "$base/$file.sha256" &&
sha256sum -c "$file.sha256" &&
tar -xzf "$file" &&
./logwinnow --version
```

## Utilisation

```text
logwinnow diff <baseline> <candidate> [options]
```

Le premier fichier sert de référence. Le second est le fichier à comparer. Ne modifiez aucun des deux fichiers pendant l’exécution.

| Option | Fonction | Valeur par défaut |
| --- | --- | --- |
| `--format text\|json` | Choisit le format du rapport. | `text` |
| `--threshold <ratio>` | Fixe le facteur minimal de hausse ou de baisse. Indiquez un nombre supérieur à 1. | `2` |
| `--min-count <n>` | Pour un changement de fréquence, exige ce nombre de correspondances dans au moins un fichier. Pour une nouvelle valeur, multipliez ce seuil par le nombre de jetons distincts à cette position dans le journal de référence. | `5` |
| `--similarity <score>` | Fixe le score minimal de similarité entre 0 et 1 inclus. | `0.7` |
| `--fail-on <list>` | Sélectionne les catégories qui donnent le code de sortie 1 parmi `new`, `missing`, `changed` et `value`. Séparez les noms par des virgules. | Aucune |
| `--verbose` | Écrit le nombre de fichiers et de modèles dans le flux d’erreur standard. | Désactivée |
| `--help` | Affiche l’aide et quitte le programme. | Désactivée |
| `--version` | Affiche la version et quitte le programme. Utilisez cette option seule. | Désactivée |

| Code de sortie | Signification |
| --- | --- |
| 0 | Le programme a affiché l’aide ou la version, ou aucun résultat ne relève des catégories sélectionnées. |
| 1 | Un résultat relève d’une catégorie sélectionnée. |
| 2 | La commande est incorrecte ou la vérification d’un fichier ou de la sortie a échoué. |

Consultez la [référence des commandes](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#usage) pour les exigences relatives aux fichiers et les avertissements. La [spécification](https://github.com/sekacorn/logwinnow/blob/main/SPEC.md) détaille les règles.

## Comparer deux tâches GitHub Actions

Cet exemple utilise Bash à la racine du dépôt. Avec GitHub CLI (`gh`), recherchez les identifiants de la même tâche dans deux exécutions. Pour une matrice de compilation, choisissez le même système, le même compilateur et les mêmes options de compilation. Prenez l’exécution la plus ancienne comme référence.

```bash
gh run view 123456789
gh run view 987654321
```

Remplacez les identifiants d’exécution ci-dessus et les identifiants de tâche ci-dessous par les vôtres. Les deux premières colonnes, séparées par des tabulations, contiennent le nom de la tâche et celui de l’étape. Utilisez `cut -f3-` pour conserver le reste de chaque ligne.

```bash
gh run view --job 111111111 --log | cut -f3- > old.log
gh run view --job 222222222 --log | cut -f3- > new.log
logwinnow diff old.log new.log
```

Si une tâche n’a pas démarré, les journaux peuvent être incomplets. Vérifiez les deux fichiers avant la comparaison. Windows PowerShell 5.1 écrit en UTF-16 avec `>`. logwinnow ne lit pas ce format. Utilisez Bash ou enregistrez les journaux en UTF-8.

## Journaux JSON

```json
{"level":"INFO","message":"payment received","result":"ok","http":{"status":200}}
{"level":"INFO","message":"payment received","result":"declined","http":{"status":500}}
```

Placez un objet JSON par ligne. Répétez la première ligne huit fois dans le fichier de référence. Insérez la seconde une fois dans le fichier à comparer. Le rapport indique deux nouvelles valeurs, `http.status=500` et `result=declined`. Consultez les [règles relatives aux champs JSON](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#json-log-lines).

## Limites

- Les rapports peuvent contenir des données confidentielles. Vérifiez-les avant de les partager.
- Dans les journaux texte, les codes HTTP 200 et 500 deviennent tous deux `<NUM>`.
- Une valeur comme `123456B` peut être interprétée comme un identifiant hexadécimal.
- Les nouvelles valeurs peuvent passer inaperçues dans les messages rares.
- Les champs JSON facultatifs peuvent créer des modèles distincts.
- L’ordre des lignes peut modifier les modèles.

Consultez la [liste complète des limites](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#limitations-and-possible-improvements).

## Compilation et tests

Pour compiler et tester le programme, suivez les [instructions du README en anglais](../../README.md#build-and-test).

## Licence

Copyright 2026 Sekacorn. Consultez la [licence Apache 2.0](../../LICENSE) et le fichier [NOTICE](../../NOTICE).
Le programme intègre nlohmann/json sous licence MIT. Consultez [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md).
