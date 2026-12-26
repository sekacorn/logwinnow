# logwinnow

[![Build and test](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml/badge.svg)](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml)

[English](README.md) | [Français](https://github.com/sekacorn/logwinnow/blob/main/docs/i18n/README.fr.md) | [简体中文](https://github.com/sekacorn/logwinnow/blob/main/docs/i18n/README.zh-CN.md) | [한국어](https://github.com/sekacorn/logwinnow/blob/main/docs/i18n/README.ko.md) | [日本語](https://github.com/sekacorn/logwinnow/blob/main/docs/i18n/README.ja.md) | [العربية](https://github.com/sekacorn/logwinnow/blob/main/docs/i18n/README.ar.md) | [Español](https://github.com/sekacorn/logwinnow/blob/main/docs/i18n/README.es.md) | [Português (Brasil)](https://github.com/sekacorn/logwinnow/blob/main/docs/i18n/README.pt-BR.md)

Find what changed between two log files. logwinnow ignores timestamps, IDs, and other values that always change. It reports only new messages, missing messages, frequency changes, and new values.

## Example

These two logs have different timestamps, request IDs, and durations. A
normal diff marks all 306 lines. logwinnow gives three results.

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

- **New**: The database refused one connection in the second log.
- **Missing**: The first log has five cache refresh messages and the second has none.
- **Value**: One payment has the new status `declined`.

The exit code is **1** because `--fail-on` selects `new` and `value`.

## When to use it

- Check a deployment for new errors.
- Compare CI runs to find missing steps.
- Compare test runs to find more frequent warnings.
- Examine a customer log for messages that differ from a reference log.

## Features

- Compare text and JSON logs, even in the same file.
- Use exit codes to stop a CI job.
- Get a text or JSON report.
- Run offline on Windows, Linux, or macOS with no runtime dependencies.

## Install

Download the Windows x64 ZIP and its matching .sha256 file from the
[GitHub releases page](https://github.com/sekacorn/logwinnow/releases).
Put both files in a new folder. Open PowerShell in that folder.
Run these commands to verify the SHA-256 value before you extract the files.

```powershell
$zip = Get-Item .\logwinnow-*-windows-x64.zip
$expected = (Get-Content -LiteralPath "$($zip.FullName).sha256" -Raw -ErrorAction Stop).Split(' ')[0]
$actual = (Get-FileHash -LiteralPath $zip.FullName -Algorithm SHA256 -ErrorAction Stop).Hash
if ($actual -ne $expected) { throw "SHA-256 mismatch. Do not use this ZIP." }
Expand-Archive -LiteralPath $zip.FullName -DestinationPath .\logwinnow
.\logwinnow\logwinnow.exe --version
```

The ZIP includes the program and its documentation. It needs no Visual C++ Redistributable.
The program is not signed. Windows SmartScreen can show a warning.

To build from source, see [Build and test](#build-and-test).
On Windows, Unicode file names require Windows 10 version 1903 or later.

### Linux x64

The Linux x64 package needs no other software to run. In a new directory, download the archive and verify its checksum before extraction.

```sh
base=https://github.com/sekacorn/logwinnow/releases/download/v0.3.1
file=logwinnow-0.3.1-linux-x64.tar.gz
curl -fLO "$base/$file" &&
curl -fLO "$base/$file.sha256" &&
sha256sum -c "$file.sha256" &&
tar -xzf "$file" &&
./logwinnow --version
```

## Usage

```text
logwinnow diff <baseline> <candidate> [options]
```

Use the first file as the baseline and the second as the candidate.
Keep both files unchanged until the command finishes.

| Option | Function | Default |
| --- | --- | --- |
| `--format text\|json` | Select the report format. | `text` |
| `--threshold <ratio>` | Set the minimum factor for an increase or a decrease. Use a number greater than 1. | `2` |
| `--min-count <n>` | For a frequency change, require this many matches in at least one file. For a new value, multiply this number by the number of different baseline tokens at the position. | `5` |
| `--similarity <score>` | Set the minimum match score from 0 through 1. | `0.7` |
| `--fail-on <list>` | Select categories for exit code 1 from `new`, `missing`, `changed`, and `value`. Separate the names with commas. | None |
| `--verbose` | Write file and template counts to standard error. | Off |
| `--help` | Show help and exit. | Off |
| `--version` | Show the version and exit. Use this option alone. | Off |

| Exit code | Meaning |
| --- | --- |
| 0 | The tool showed help or the version, or no result matched a selected category. |
| 1 | A result matched a selected category. |
| 2 | The command was invalid, or a file or output check failed. |

See the [command reference](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#usage) for file requirements and warnings.
See the [specification](https://github.com/sekacorn/logwinnow/blob/main/SPEC.md) for exact rules.

## Compare two GitHub Actions jobs

This example uses Bash in the repository directory. Use the GitHub CLI (`gh`) to find
the job IDs for the same job in two runs. For a build matrix, select the same operating
system, compiler, and build options. Use the older run as the baseline.

```bash
gh run view 123456789
gh run view 987654321
```

Replace the example run IDs above and job IDs below with your IDs.
The first two tab-separated columns contain the job name and step name.
Use `cut -f3-` to remove them and keep the rest of each line.

```bash
gh run view --job 111111111 --log | cut -f3- > old.log
gh run view --job 222222222 --log | cut -f3- > new.log
logwinnow diff old.log new.log
```

A run with a job that did not start can have incomplete logs. Check both files before comparison.
In Windows PowerShell 5.1, `>` writes UTF-16 output. The tool does not accept UTF-16.
Use Bash for these commands or save the logs as UTF-8.

## JSON logs

```json
{"level":"INFO","message":"payment received","result":"ok","http":{"status":200}}
{"level":"INFO","message":"payment received","result":"declined","http":{"status":500}}
```

Use one JSON object per line. Repeat the first line eight times in the baseline.
Use the second line once in the candidate.
The report shows two new values, `http.status=500` and `result=declined`.
See the [JSON field rules](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#json-log-lines).

## Limitations

- Reports can contain confidential data. Check each report before you share it.
- In text logs, HTTP status codes 200 and 500 both become `<NUM>`.
- A value such as `123456B` can look like a hexadecimal ID.
- The tool can miss new values in rare messages.
- Optional JSON fields can cause separate templates.
- Line order can change the templates.

See [all limitations](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#limitations-and-possible-improvements).

## Build and test

CI tests Windows x64, Linux x64, and macOS on Intel. CI does not test Apple silicon.

### Windows with PowerShell

Install Visual Studio 2022 with the **Desktop development with C++** workload.
Install CMake 3.21 or later.
Open PowerShell in the project directory.
Run these commands on native Windows.

```powershell
cmake -S . -B build/normal -G "Visual Studio 17 2022" -A x64
cmake --build build/normal --config Release
if ($LASTEXITCODE -eq 0) { ctest --test-dir build/normal -C Release --output-on-failure }
```

The executable is `build\normal\Release\logwinnow.exe`.

For the memory tests, install the C++ AddressSanitizer component in Visual Studio.
Use a separate build directory. The first three commands add the runtime directory to the current session.

```powershell
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
$runtime = Get-ChildItem "$vs\VC\Tools\MSVC\*\bin\Hostx64\x64\clang_rt.asan_dynamic-x86_64.dll" | Sort-Object FullName -Descending | Select-Object -First 1
$env:Path = "$($runtime.DirectoryName);$env:Path"
cmake -S . -B build/asan -G "Visual Studio 17 2022" -A x64 -DLOGWINNOW_SANITIZE=ON
cmake --build build/asan --config Release
if ($LASTEXITCODE -eq 0) { ctest --test-dir build/asan -C Release --output-on-failure }
```

### Linux and macOS

Install CMake 3.21 or later and a C++17 compiler.
Use GCC or Clang on Linux. Use Apple Clang on macOS.

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel
ctest --test-dir build/release --output-on-failure
```

Use `./build/release/logwinnow` to run the tool.

For the Linux memory and undefined behavior tests, use Clang.

```sh
CXX=clang++ cmake -S . -B build/sanitize -DCMAKE_BUILD_TYPE=RelWithDebInfo -DLOGWINNOW_SANITIZE=ON
cmake --build build/sanitize --parallel
UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/sanitize --output-on-failure
```

## License

Copyright 2026 Sekacorn. See the [Apache License 2.0](LICENSE) and [NOTICE](NOTICE). The program includes nlohmann/json under the MIT License. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
