[English](../../README.md) | [Français](README.fr.md) | [简体中文](README.zh-CN.md) | [한국어](README.ko.md) | [日本語](README.ja.md) | [العربية](README.ar.md) | [Español](README.es.md) | [Português (Brasil)](README.pt-BR.md)

> 公式版は[英語の README](../../README.md) です。この日本語版は機械翻訳を利用して作成しました。修正のご提案を歓迎します。

# logwinnow

[![Build and test](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml/badge.svg)](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml)

2 つのログファイルの違いを調べます。logwinnow はタイムスタンプや ID など、毎回変わる値を無視します。報告するのは、メッセージの追加と消失、出現頻度の変化、新しい値だけです。

## 実行例

この 2 つのログでは、タイムスタンプ、リクエスト ID、処理時間が異なります。通常の diff では全 306 行が差分になりますが、logwinnow の結果は 3 件です。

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

- **new**：比較対象のログでは、データベースへの接続が 1 回拒否されました。
- **missing**：基準ログに 5 件あったキャッシュ更新メッセージが、比較対象のログにはありません。
- **value**：1 件の決済で新しいステータス `declined` が記録されました。

`--fail-on` で `new` と `value` を指定したため、終了コードは **1** です。

## 利用場面

- デプロイ後に新しいエラーが発生していないか確認する。
- CI の実行ログを比較して、抜けているステップを探す。
- テストの実行ログを比較して、出現頻度が上がった警告を探す。
- 顧客のログを基準ログと比較して、メッセージの違いを調べる。

## 機能

- テキストログと JSON ログを比較できます。1 つのファイルに両方の形式が混在していても処理できます。
- 終了コードを使って CI ジョブを停止できます。
- テキスト形式または JSON 形式でレポートを出力できます。
- Windows、Linux、macOS でオフラインで動作します。実行時に追加のライブラリは不要です。

## インストール

[GitHub のリリースページ](https://github.com/sekacorn/logwinnow/releases)から Windows x64 用の ZIP ファイルと対応する .sha256 ファイルをダウンロードします。両方を新しいフォルダーに保存し、そのフォルダーで PowerShell を開きます。次のコマンドで SHA-256 ハッシュ値を検証してから展開します。

```powershell
$zip = Get-Item .\logwinnow-*-windows-x64.zip
$expected = (Get-Content -LiteralPath "$($zip.FullName).sha256" -Raw -ErrorAction Stop).Split(' ')[0]
$actual = (Get-FileHash -LiteralPath $zip.FullName -Algorithm SHA256 -ErrorAction Stop).Hash
if ($actual -ne $expected) { throw "SHA-256 mismatch. Do not use this ZIP." }
Expand-Archive -LiteralPath $zip.FullName -DestinationPath .\logwinnow
.\logwinnow\logwinnow.exe --version
```

ZIP ファイルにはプログラムとドキュメントが含まれています。Visual C++ 再頒布可能パッケージは不要です。プログラムは署名されていないため、Windows SmartScreen が警告を表示する場合があります。

ソースからビルドする場合は、[ビルドとテストの手順](../../README.md#build-and-test)を参照してください。
Windows で Unicode のファイル名を使うには、Windows 10 バージョン 1903 以降が必要です。

### Linux x64

Linux x64 版の実行に追加のソフトウェアは不要です。新しいディレクトリにアーカイブをダウンロードし、チェックサムを確認してから展開します。

```sh
base=https://github.com/sekacorn/logwinnow/releases/download/v0.3.1
file=logwinnow-0.3.1-linux-x64.tar.gz
curl -fLO "$base/$file" &&
curl -fLO "$base/$file.sha256" &&
sha256sum -c "$file.sha256" &&
tar -xzf "$file" &&
./logwinnow --version
```

## 使い方

```text
logwinnow diff <baseline> <candidate> [options]
```

最初のファイルを基準、次のファイルを比較対象とします。コマンドが終了するまで、どちらのファイルも変更しないでください。

| オプション | 機能 | 既定値 |
| --- | --- | --- |
| `--format text\|json` | レポートの形式を選択します。 | `text` |
| `--threshold <ratio>` | 頻度の増減を検出する最小倍率を指定します。1 より大きい数を指定してください。 | `2` |
| `--min-count <n>` | 頻度の変化を検出するには、少なくとも一方のファイルでこの回数以上の一致が必要です。新しい値の検出では、この数に基準ログの該当位置にあるトークンの種類数を掛けた値が、基準ログで必要な最小一致回数です。 | `5` |
| `--similarity <score>` | 類似度の下限を 0 以上 1 以下で指定します。 | `0.7` |
| `--fail-on <list>` | 終了コード 1 を返すカテゴリを `new`、`missing`、`changed`、`value` から選びます。複数指定する場合はコンマで区切ります。 | 指定なし |
| `--verbose` | ファイル数とテンプレート数を標準エラー出力に書き込みます。 | 無効 |
| `--help` | ヘルプを表示して終了します。 | 無効 |
| `--version` | バージョンを表示して終了します。単独で使用してください。 | 無効 |

| 終了コード | 意味 |
| --- | --- |
| 0 | ヘルプまたはバージョンを表示したか、指定したカテゴリに該当する結果がありませんでした。 |
| 1 | 指定したカテゴリに該当する結果がありました。 |
| 2 | コマンドが無効だったか、ファイルまたは出力の検証に失敗しました。 |

ファイルの要件と警告については[コマンドリファレンス](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#usage)を、詳しい規則については[仕様書](https://github.com/sekacorn/logwinnow/blob/main/SPEC.md)を参照してください。

## GitHub Actions の 2 つのジョブを比較する

この例ではリポジトリのディレクトリで Bash を使います。GitHub CLI（`gh`）で、2 回の実行から同じジョブの ID をそれぞれ調べます。ビルドマトリックスを使う場合は、OS、コンパイラ、ビルドオプションが同じジョブを選びます。古い方の実行を基準にします。

```bash
gh run view 123456789
gh run view 987654321
```

上の実行 ID と下のジョブ ID を実際の ID に置き換えます。タブ区切りの先頭 2 列はジョブ名とステップ名です。`cut -f3-` でこの 2 列を除き、各行の残りを保存します。

```bash
gh run view --job 111111111 --log | cut -f3- > old.log
gh run view --job 222222222 --log | cut -f3- > new.log
logwinnow diff old.log new.log
```

開始されなかったジョブがあると、ログが不完全な場合があります。比較前に両方のファイルを確認してください。Windows PowerShell 5.1 の `>` は UTF-16 で出力します。logwinnow は UTF-16 を読み込めません。Bash を使うか、ログを UTF-8 で保存してください。

## JSON ログ

```json
{"level":"INFO","message":"payment received","result":"ok","http":{"status":200}}
{"level":"INFO","message":"payment received","result":"declined","http":{"status":500}}
```

1 行に 1 つの JSON オブジェクトを記述します。基準ファイルには 1 行目を 8 回、比較対象のファイルには 2 行目を 1 回記述します。レポートには新しい値として `http.status=500` と `result=declined` が表示されます。詳細は [JSON フィールドの規則](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#json-log-lines)を参照してください。

## 制限事項

- レポートに機密情報が含まれる場合があります。共有する前に内容を確認してください。
- テキストログでは、HTTP ステータスコードの 200 と 500 はどちらも `<NUM>` に置き換わります。
- `123456B` のような値は 16 進数の ID として扱われる場合があります。
- 出現頻度の低いメッセージでは、新しい値を検出できない場合があります。
- JSON の任意フィールドの有無によって、別々のテンプレートが作成される場合があります。
- 行の順序によってテンプレートが変わる場合があります。
- 空白を含まないテキストは 1 つのトークンとして扱われるため、似たメッセージでも結果が多くなる場合があります。

[制限事項の一覧](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#limitations-and-possible-improvements)を参照してください。

## ビルドとテスト

ビルドとテストの手順は、[英語の README](../../README.md#build-and-test) を参照してください。

## ライセンス

Copyright 2026 Sekacorn. [Apache License 2.0](../../LICENSE) と [NOTICE](../../NOTICE) を参照してください。
本プログラムには MIT ライセンスの nlohmann/json が含まれています。[THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) を参照してください。
