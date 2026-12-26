# logwinnow 

Compare two log files on Windows, Linux, or macOS.
Use the first file as the baseline. Use the second file as the candidate.
The report shows new messages, missing messages, changes in message frequency, and new values at wildcard positions.

The tool uses C++17 and has no runtime dependencies.
The source includes [nlohmann/json 3.12.0](THIRD_PARTY_NOTICES.md).

## Build and test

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

## Usage

```text
logwinnow diff <baseline> <candidate> [options]
```

Use two regular files. Put quotation marks around paths that contain spaces.
The tool ignores a UTF-8 byte order mark at the start of either file.
If it finds a UTF-16 byte order mark, it exits with code 2.
Convert the file to UTF-8 before you try again.
Keep the files unchanged until the command finishes.
The tool reads each file twice.
The first pass makes a shared set of templates.
The second pass counts the matches for each file.

| Option | Function | Default |
| --- | --- | --- |
| `--format text\|json` | Select the report format. | `text` |
| `--threshold <ratio>` | Set the minimum factor for an increase or a decrease. Use a number greater than 1. | `2` |
| `--min-count <n>` | For a frequency change, require this many matches in at least one file. For a new value, multiply this number by the number of different baseline tokens at the position. | `5` |
| `--similarity <score>` | Set the minimum match score from 0 through 1. | `0.7` |
| `--fail-on <list>` | Select categories for exit code 1 from `new`, `missing`, `changed`, and `value`. Separate the names with commas. | None |
| `--verbose` | Write file and template counts to standard error. | Off |
| `--help` | Show help and exit. | Off |

Use `logwinnow --help` or `logwinnow diff --help`.
You can also put `--help` after both paths in a valid option position.
The tool reads options from left to right. It stops at a valid help option.
An earlier invalid option or value gives exit code 2.
For example, `--format --help` gives exit code 2 because `--format` requires a value.

The report goes to standard output. Warnings and errors go to standard error.
If only one file is empty, the tool gives a warning and continues.
If there are more than 10,000 templates, the tool gives one warning on standard error.
The log can contain structured data or too many unique values.
This warning does not change the report or the exit code.

| Exit code | Meaning |
| --- | --- |
| 0 | The tool showed help, or no result matched a selected category. |
| 1 | A result matched a selected category. |
| 2 | The command was invalid, or a file or output check failed. |

## Examples

### Detect a new error

Run these commands after the Windows build.

```powershell
Set-Content -Encoding ascii build/baseline.log '2026-03-10 14:25:36,123 INFO service ready'
Set-Content -Encoding ascii build/candidate.log '2026-03-10 14:26:36,123 INFO service ready','2026-03-10 14:26:37,123 ERROR database timeout'
.\build\normal\Release\logwinnow.exe diff build/baseline.log build/candidate.log --fail-on new
"Exit code: $LASTEXITCODE"
```

The command gives this result.

```text
Lines: baseline=1 candidate=2
new  <TIME> ERROR database timeout
  severity=ERROR  counts=0 -> 1  shares=0 -> 0.5  direction=-  ratio=-
Exit code: 1
```

The tool replaces each timestamp with `<TIME>`.
The new error occurs once in two candidate lines.
Its candidate share is 0.5.
The baseline count is zero, so the ratio does not apply.
The tool always reports `new` and `missing` templates.

### Detect a new value

Use `--fail-on value` to stop a job when a new value occurs.
For example, the baseline has 100 lines of `INFO payment service returned status ok today`.
The candidate has 99 of these lines and one line with `failed` in place of `ok`.
The tool reports one new value at position 6. The first token has position 1.

```text
Lines: baseline=100 candidate=100
value  INFO payment service returned status <*> today
  severity=INFO  counts=0 -> 1  shares=0 -> 0.01  direction=-  ratio=-
  position=6  baseline_values=[ok]  new_values=[failed: 1]  more_values=false
```

The tool checks each wildcard position in a template that occurs in both files.
Multiply `--min-count` by the number of different baseline tokens at the position.
The result is the minimum number of baseline lines that must match the template.

| Different baseline tokens | Minimum baseline lines at the default of 5 |
| --- | --- |
| 1 | 5 |
| 2 | 10 |
| 3 | 15 |

For example, nine lines with `ok` and one with `pending` meet the minimum of 10 lines.
A higher `--min-count` reduces false alarms but can hide new values in rare messages.
The tool skips positions with more than three different baseline tokens.
It ignores new tokens with ASCII digits or mask labels that the tokenizer inserted.
The JSON field rules below allow digits in status and code values.

Each position with new values gives one result. The same template can also have a frequency change.
The `position` field gives the token number after masking. The `baseline_values` field lists the
different baseline tokens. The `new_values` field lists the first five different new tokens
in order of first occurrence. Each JSON entry has a `value` and a `count`.
If there are more, `more_values` is true. The candidate count includes all lines with a new value
at that position. The candidate share uses all candidate lines. The baseline count and share are zero.

### Compare two GitHub Actions jobs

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

### Save a JSON report

```sh
./build/release/logwinnow diff "before test.log" "after test.log" --format json --fail-on new,missing,changed,value > report.json
```

The JSON object contains `baseline_lines`, `candidate_lines`, and a `results` array.
Each JSON result has a `severity` field. Each text detail line starts with `severity=<value>`.
The tool keeps the normalized severity even if a wildcard replaces the severity token.
If there is no severity, the value is `none`.
The report lists `new`, `missing`, `changed`, and `value` results in that order.
Within each category, the tool sorts by template text and then by severity.
For `value`, it sorts next by position. The last sort key is the template ID.
Each JSON result has four more fields. For categories other than `value`, these fields are `null`.
The text report uses a precision of 10 significant digits for shares and ratios.
For each `changed` template, the ratio is the candidate share divided by the baseline share.
At the default threshold, a ratio of 2 or more indicates an increase.
A ratio of 0.5 or less indicates a decrease.

For example, a message occurs 10 times in 100 baseline lines.
It occurs 50 times in 1,000 candidate lines.
Its share decreases from 0.10 to 0.05.
The tool reports a decrease with a ratio of 0.5.

## JSON log lines

The tool reads one JSON object per line. A file can contain JSON and text lines.
The input format is automatic. Use `--format` to select the report format.

```json
{"level":"INFO","message":"payment received","result":"ok","http":{"status":200}}
{"level":"INFO","message":"payment received","result":"declined","http":{"status":500}}
```

If the first line occurs eight times in the baseline and the second line occurs once
in the candidate, the tool reports two new values. They are `http.status=500` at
position 3 and `result=declined` at position 4.

- The first character after spaces and tabs must be `{`. Empty objects, invalid JSON,
  arrays at the start of a line, and objects with extra text use the text rules.
- The tool joins nested names with dots, as in `http.status`, and sorts the fields by name.
  It expands up to eight nested levels. It uses the last value of a duplicate key.
- The total size of flattened names cannot exceed 65,536 bytes or four times the line
  length in bytes, whichever is smaller. The line length excludes the line ending.
  The tool counts each parent name and counts it again with the dot in each child name
  before filtering.
  If the total exceeds the limit, the tool reads the complete line as text in both passes.
- The tool ignores ASCII letter case for special names. It selects the first string from
  `message`, `msg`, and `event`. It masks this message as text.
- For severity, it tries `level`, `severity`, `lvl`, `levelname`, `loglevel`, and `log.level` in order.
  It accepts the severity words below. Only the JSON integers 10, 20, 30, 40, 50, and 60 give
  TRACE, DEBUG, INFO, WARN, ERROR, and FATAL. Decimal and exponent forms such as `30.0`
  and `3e1` do not set the severity. If none match, it keeps the fields and uses `none`.
- The tool removes the selected message and severity fields. It ignores fields with a last
  name part of `time`, `ts`, `timestamp`, or `@timestamp` after flattening.
  For example, the tool keeps `time.status` in both nested and dotted forms.
- Each remaining field adds one `name=value` token after the message. Strings use the text
  masks. The tool joins the parts with a space and quotes empty strings and strings with
  multiple parts. Numbers become `<NUM>`, arrays become `<LIST>`, and empty or deeper objects
  become `<OBJECT>`. The tool keeps `true`, `false`, and `null`.
- The tool keeps integers and strings in fields with a last name part of `status`,
  `statuscode`, `httpstatus`, `httpstatuscode`, `responsecode`, `exitcode`, or `errorcode`.
  It ignores underscores and hyphens in this check. New values can contain digits in these
  fields. For all fields, the digit and mask checks apply only to the value.

JSON lines and text lines always use separate templates. JSON lines must have the same
remaining field names, first message token, severity, and token count to share a template.
Only message tokens affect similarity and exact matches. Different field values give
wildcards such as `result=<*>`. The usual count limits apply to new values.

## How the tool groups text messages

The tool replaces timestamps, UUIDs, IP addresses, hexadecimal values, and numbers with labels.
It replaces a hexadecimal ID such as `93ed417` with `<HEX>` even without a prefix.
The ID must contain at least seven hexadecimal digits, including a decimal digit and a letter
from A through F in either case. An ASCII letter, digit, or underscore cannot touch either end.
It splits the line at white space.
It compares lines that have the same token count, first masked token, and severity.
It uses the first severity word in the first eight tokens.
It recognizes `TRACE`, `DEBUG`, `INFO`, `NOTICE`, `WARN`, `WARNING`, `ERROR`, `FATAL`, `CRITICAL`,
`SEVERE`, `ERR`, `CRIT`, `ALERT`, `EMERG`, and `PANIC`.
Each word gives a separate severity. For example, `ERR` and `ERROR` cannot share a template.

The tool checks an index for an exact match before it compares similar lines.
The index contains only templates without wildcards.
The tool compares integer token IDs and uses a flag to identify masks.

Equal mask labels do not contribute to the match score.
The score is the fraction of the remaining positions that match.
If no positions remain, the score is 1.
The tool uses `<*>` for different tokens in a shared template.

See [SPEC.md](SPEC.md) for the matching rules and the report fields.

## Limitations and possible improvements

An invalid byte such as `0xFF` and the literal text `\xFF` look the same in a report.
A literal `<*>` also looks the same as a wildcard.
An empty JSON string and a string that contains only two quotation marks look the same.
A JSON null and the string `"null"` look the same. This also applies to other JSON types,
such as the Boolean `true` and the string `"true"`.
Near the field name limit, extra spaces can increase the line length enough to make
the tool read a line as JSON instead of text.

A change to one word can be difficult to detect in a long message.
For example, six of the seven words in these lines match.

```text
INFO payment service returned status ok today
INFO payment service returned status failed today
```

The default limit of 0.7 gives one template. With fewer than five baseline matches,
the default settings do not report the new value.
Use `--similarity 0.9` to get two templates for this pair.
A higher limit can also increase the number of templates for other messages.

| Current limitation | Possible improvement for production |
| --- | --- |
| In text logs, the tool cannot detect a change from HTTP status 200 to 500. Both numbers become `<NUM>`. | Let users keep selected fields unchanged. |
| Line order can change the templates. | Save a reviewed template set for repeated comparisons. |
| Many unique lines in one group can still make the first pass slow. | Add an index for partial matches. |
| The Windows command line can lose Japanese characters in file names. Use an ASCII path if this occurs. | Test the command-line encoding on each target system. |
| Memory use increases with the number of templates and the length of the longest line. | Add a memory limit and store inactive templates on disk. |
| Optional JSON fields can create separate templates. | Let users ignore selected fields. |
| Users cannot configure the JSON field names. | Let users select message, severity, and status fields. |
| Both passes can have the same line count after a file change. | Compare file contents with a checksum for each pass. |
| Each line is a separate event. | Group related stack trace lines before comparison. |

The masks can leave confidential data in the report.
Check the report before you share it.

## License

Copyright 2026 Sekacorn. See the [Apache License 2.0](LICENSE) and [NOTICE](NOTICE).
