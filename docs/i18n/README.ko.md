[English](../../README.md) | [Français](README.fr.md) | [简体中文](README.zh-CN.md) | [한국어](README.ko.md) | [日本語](README.ja.md) | [العربية](README.ar.md) | [Español](README.es.md) | [Português (Brasil)](README.pt-BR.md)

> 공식 문서는 [영어 README](../../README.md)입니다. 이 한국어 문서는 기계 번역의 도움을 받아 작성했습니다. 번역 수정 제안을 환영합니다.

# logwinnow

[![Build and test](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml/badge.svg)](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml)

두 로그 파일에서 무엇이 달라졌는지 확인하세요. logwinnow는 타임스탬프, ID처럼 매번 바뀌는 값을 무시합니다. 새로 나타나거나 사라진 메시지, 발생 빈도의 변화, 새로운 값만 보고합니다.

## 예시

두 로그의 타임스탬프, 요청 ID, 처리 시간이 서로 다릅니다. 일반적인 diff는 306줄 모두를 차이로 표시하지만 logwinnow는 세 건만 보고합니다.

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

- **new**: 두 번째 로그에서 데이터베이스 연결이 한 번 거부되었습니다.
- **missing**: 첫 번째 로그에는 캐시 갱신 메시지가 다섯 건 있었지만 두 번째 로그에는 없습니다.
- **value**: 결제 한 건에 새 상태 `declined`가 기록되었습니다.

`--fail-on`에서 `new`와 `value`를 선택했으므로 종료 코드는 **1**입니다.

## 활용 사례

- 배포 후 새로운 오류가 발생했는지 확인합니다.
- 두 CI 실행 로그를 비교해 누락된 단계를 찾습니다.
- 테스트 실행 로그를 비교해 발생 빈도가 높아진 경고를 찾습니다.
- 고객의 로그를 기준 로그와 비교해 어떤 메시지가 다른지 확인합니다.

## 기능

- 텍스트 로그와 JSON 로그를 비교합니다. 한 파일에 두 형식이 섞여 있어도 됩니다.
- 종료 코드를 사용해 CI 작업을 중단할 수 있습니다.
- 텍스트 또는 JSON 형식으로 보고서를 출력합니다.
- Windows, Linux, macOS에서 오프라인으로 실행됩니다. 실행 시 별도의 종속성이 필요하지 않습니다.

## 설치

[GitHub 릴리스 페이지](https://github.com/sekacorn/logwinnow/releases)에서 Windows x64용 ZIP 파일과 해당 .sha256 파일을 다운로드합니다. 두 파일을 새 폴더에 저장하고 그 폴더에서 PowerShell을 엽니다. 다음 명령으로 SHA-256 해시를 검증한 후 압축을 풉니다.

```powershell
$zip = Get-Item .\logwinnow-*-windows-x64.zip
$expected = (Get-Content -LiteralPath "$($zip.FullName).sha256" -Raw -ErrorAction Stop).Split(' ')[0]
$actual = (Get-FileHash -LiteralPath $zip.FullName -Algorithm SHA256 -ErrorAction Stop).Hash
if ($actual -ne $expected) { throw "SHA-256 mismatch. Do not use this ZIP." }
Expand-Archive -LiteralPath $zip.FullName -DestinationPath .\logwinnow
.\logwinnow\logwinnow.exe --version
```

ZIP 파일에는 프로그램과 문서가 들어 있습니다. Visual C++ 재배포 가능 패키지는 필요하지 않습니다. 프로그램에 디지털 서명이 없어 Windows SmartScreen이 경고를 표시할 수 있습니다.

소스에서 빌드하려면 [빌드 및 테스트 방법](../../README.md#build-and-test)을 참고하세요.
Windows에서 유니코드 파일 이름을 사용하려면 Windows 10 버전 1903 이상이 필요합니다.

### Linux x64

Linux x64 패키지는 별도 소프트웨어 없이 실행됩니다. 새 디렉터리에서 압축 파일을 다운로드하고 체크섬을 확인한 후 압축을 푸세요.

```sh
base=https://github.com/sekacorn/logwinnow/releases/download/v0.3.1
file=logwinnow-0.3.1-linux-x64.tar.gz
curl -fLO "$base/$file" &&
curl -fLO "$base/$file.sha256" &&
sha256sum -c "$file.sha256" &&
tar -xzf "$file" &&
./logwinnow --version
```

## 사용법

```text
logwinnow diff <baseline> <candidate> [options]
```

첫 번째 파일은 기준 파일이고 두 번째 파일은 비교 대상 파일입니다. 명령 실행이 끝날 때까지 두 파일을 변경하지 마세요.

| 옵션 | 기능 | 기본값 |
| --- | --- | --- |
| `--format text\|json` | 보고서 형식을 선택합니다. | `text` |
| `--threshold <ratio>` | 빈도의 증가 또는 감소를 감지할 최소 배수를 지정합니다. 1보다 큰 수를 사용하세요. | `2` |
| `--min-count <n>` | 빈도 변화를 감지하려면 한 파일 이상에서 일치 횟수가 이 값 이상이어야 합니다. 새 값을 감지할 때는 이 값에 기준 로그의 해당 위치에 있는 토큰의 종류 수를 곱해 기준 로그의 최소 일치 횟수를 구합니다. | `5` |
| `--similarity <score>` | 최소 유사도 점수를 0 이상 1 이하로 설정합니다. | `0.7` |
| `--fail-on <list>` | 종료 코드 1을 반환할 범주를 `new`, `missing`, `changed`, `value` 중에서 선택합니다. 여러 범주는 쉼표로 구분하세요. | 없음 |
| `--verbose` | 파일 수와 템플릿 수를 표준 오류로 출력합니다. | 꺼짐 |
| `--help` | 도움말을 표시하고 종료합니다. | 꺼짐 |
| `--version` | 버전을 표시하고 종료합니다. 이 옵션은 단독으로 사용하세요. | 꺼짐 |

| 종료 코드 | 의미 |
| --- | --- |
| 0 | 도움말이나 버전을 표시했거나 선택한 범주에 해당하는 결과가 없습니다. |
| 1 | 선택한 범주에 해당하는 결과가 있습니다. |
| 2 | 명령이 잘못되었거나 파일 또는 출력 검사에 실패했습니다. |

파일 요구 사항과 경고는 [명령어 참고 문서](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#usage)를, 자세한 규칙은 [명세서](https://github.com/sekacorn/logwinnow/blob/main/SPEC.md)를 참고하세요.

## GitHub Actions 작업 두 개 비교하기

이 예시에서는 저장소 디렉터리에서 Bash를 사용합니다. GitHub CLI(`gh`)로 두 실행에서 같은 작업의 ID를 각각 찾으세요. 빌드 매트릭스를 사용하는 경우 운영 체제, 컴파일러, 빌드 옵션이 같은 작업을 선택하세요. 이전 실행을 기준으로 사용합니다.

```bash
gh run view 123456789
gh run view 987654321
```

위의 실행 ID와 아래의 작업 ID를 실제 ID로 바꾸세요. 탭으로 구분된 첫 두 열은 각각 작업 이름과 단계 이름입니다. `cut -f3-`로 두 열을 제거하고 각 줄의 나머지 내용을 저장합니다.

```bash
gh run view --job 111111111 --log | cut -f3- > old.log
gh run view --job 222222222 --log | cut -f3- > new.log
logwinnow diff old.log new.log
```

시작하지 못한 작업이 있으면 일부 로그가 누락될 수 있습니다. 비교하기 전에 두 파일을 확인하세요. Windows PowerShell 5.1에서 `>`는 UTF-16으로 출력합니다. logwinnow는 UTF-16을 지원하지 않습니다. Bash에서 명령을 실행하거나 로그를 UTF-8로 저장하세요.

## JSON 로그

```json
{"level":"INFO","message":"payment received","result":"ok","http":{"status":200}}
{"level":"INFO","message":"payment received","result":"declined","http":{"status":500}}
```

한 줄에 JSON 객체 하나를 작성합니다. 기준 파일에는 첫 번째 줄을 여덟 번, 비교 대상 파일에는 두 번째 줄을 한 번 넣습니다. 보고서에 `http.status=500`과 `result=declined`가 새 값으로 표시됩니다. [JSON 필드 규칙](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#json-log-lines)을 참고하세요.

## 제한 사항

- 보고서에 기밀 정보가 포함될 수 있습니다. 공유하기 전에 내용을 확인하세요.
- 텍스트 로그에서는 HTTP 상태 코드 200과 500이 모두 `<NUM>`으로 바뀝니다.
- `123456B` 같은 값은 16진수 ID로 인식될 수 있습니다.
- 드물게 나타나는 메시지에서는 새 값을 놓칠 수 있습니다.
- 선택적 JSON 필드의 유무에 따라 별도의 템플릿이 생성될 수 있습니다.
- 줄 순서에 따라 템플릿이 달라질 수 있습니다.

[전체 제한 사항](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#limitations-and-possible-improvements)을 확인하세요.

## 빌드 및 테스트

빌드 및 테스트 방법은 [영어 README의 해당 절](../../README.md#build-and-test)을 참고하세요.

## 라이선스

Copyright 2026 Sekacorn. [Apache License 2.0](../../LICENSE)과 [NOTICE](../../NOTICE)를 참고하세요.
이 프로그램에는 MIT 라이선스로 배포되는 nlohmann/json이 포함되어 있습니다. [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md)를 참고하세요.
