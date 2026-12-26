# logwinnow

| Item | Value |
| --- | --- |
| Author | Sekacorn |
| Repository | [sekacorn/logwinnow](https://github.com/sekacorn/logwinnow) |
| License | Apache-2.0 |
| Platforms | Windows, Linux, and macOS |
| Language | C++17 |

## Problem

A new software version can change the messages in a log.
The number of lines can also change when the test runs for a different time.
Raw message counts can give an incorrect indication of a change.

The baseline log is the reference file.
The candidate log is the file under test.
The tool groups similar messages into templates.
It compares the share of lines for each template in the two files.

For example, a message occurs 10 times in 100 baseline lines.
It occurs 100 times in 1,000 candidate lines.
The share is 10 percent in each file.
The tool reports no change for this template.

## Target users

- Software developers can compare logs before and after a code change.
- Test engineers can check the results of repeated tests.
- System operators can find new or missing messages after an update.
- Build systems can use the exit code to stop a job for selected changes.

## Features

The tool reads two regular files and makes one set of message templates.
It reports new templates, missing templates, and large changes in message frequency.
It also reports new values at stable wildcard positions.
It can write a text report or a JSON report.

### Command

```text
logwinnow diff <baseline> <candidate> [options]
```

The two arguments are file paths.
Use quotation marks around a path that contains spaces.

| Option | Function | Default |
| --- | --- | --- |
| `--format text\|json` | Select the report format. | `text` |
| `--threshold <ratio>` | Set the minimum factor for a frequency change. Use a finite number greater than 1. | `2` |
| `--min-count <n>` | For `changed`, apply this minimum to either file. For `value`, multiply it by the number of different baseline tokens at the position. Use a positive integer. | `5` |
| `--similarity <score>` | Set the minimum score for a template match. Use a finite number from 0 through 1. | `0.7` |
| `--fail-on <list>` | Select one or more categories. Separate the names with commas. | No categories |
| `--verbose` | Write file and template counts to standard error. | Off |
| `--help` | Show the command and options on standard output. Exit without opening the files. | Off |

Accept `logwinnow --version` only when `--version` is the sole argument.
Print `logwinnow`, a space, the CMake project version, and a newline on standard output.
Exit with code 0. Reject any combination of `--version` and other arguments with code 2.
Include the standalone command in the help text.

Use `logwinnow --help` or `logwinnow diff --help` for help.
You can also put `--help` in an option position after both paths.
Read the arguments from left to right. Stop at a valid help option.
An earlier invalid option or value gives exit code 2.
Do not accept `--help` as a path or as an option value.
The category names are `new`, `missing`, `changed`, and `value`.
The name `changed` includes increases and decreases.

Example command

```powershell
.\logwinnow.exe diff "before test.log" "after test.log" --format json --fail-on new,changed
```

### Input files and lines

The tool reads each file twice.
The first pass builds the templates. The second pass counts the matches.
Keep both files unchanged until the tool finishes.
Before each pass, check that each path refers to a regular file.
Reject directories, pipes, devices, and other nonregular inputs with exit code 2.

Use these rules for both passes.

1. Read all baseline lines in file order.
2. Read all candidate lines in file order.
3. Use a line feed as the line separator. Remove a carriage return immediately before a line feed.
4. Count a final line without a line feed if it contains data.
5. Count each blank line. Do not add a line after the last line feed.

An empty file has zero lines.
Ignore one UTF-8 byte order mark at the start of each file on each pass.
A file that contains only this mark has zero lines.
Keep a mark at any other position.
If either file starts with a UTF-16 byte order mark, stop with exit code 2.
Accept neither byte order for UTF-16. Tell the user to convert the file to UTF-8.
The tool must accept invalid UTF-8 bytes.
It must not cut a line at a fixed length or at a zero byte.

### JSON log lines (version 0.3.0)

Check each line separately on both passes. If the first character after spaces and tabs is
`{`, parse the complete line without parse exceptions. Use JSON rules only for a valid,
nonempty object. Treat all other lines as text, including empty objects, arrays, invalid
UTF-8, raw zero bytes, and extra data after an object. A file can mix both formats.
Never put JSON and text lines in the same template.

Use the last occurrence of a duplicate key. Flatten nested objects with a dot between names.
Start the root at depth zero. Expand through eight nested levels. Use `<OBJECT>` for deeper
objects and empty field objects. Validate all input, including skipped contents.
Limit the total size of flattened names to the smaller of 65,536 bytes and four times
the original line length in bytes. Include spaces and tabs. Exclude the line ending.
Check the length before multiplication to prevent integer overflow.
Count each complete name before filtering, including each intermediate object name used
as a prefix. Count parent names and separating dots again in each descendant name.
Check the remaining byte limit before you build each name. If a name exceeds the
remaining limit, stop flattening. Discard all fields and process the original complete
line as text. Apply the same limit in both passes.

Sort the flattened names in byte order. For a collision between a literal dotted name
and a nested path, use the last field in sorted object traversal.
After flattening, ignore a field only if the last part of its complete name is
`time`, `ts`, `timestamp`, or `@timestamp`. Expand objects with these names as usual.
For example, keep `time.status` in both nested and dotted forms.
Compare special names without regard to ASCII letter case. Keep the spelling of other names.

Select the first string in order of priority from `message`, `msg`, and `event`.
Select the first known severity from `level`, `severity`, `lvl`, `levelname`, `loglevel`, and
`log.level`. Accept the severity words below and only the JSON integers 10, 20, 30, 40, 50, and 60
for TRACE, DEBUG, INFO, WARN, ERROR, and FATAL. Do not accept decimal or exponent forms
such as `30.0` or `3e1`. Use sorted name order for equal priority.
Remove only the selected fields. If no severity matches, use `none` and keep the fields.
If no message matches, use zero message tokens.

Apply the text masks and tokenizer to the message. Append one token per remaining field
in sorted order as `name=value`. For a string, mask and join the parts with one space.
Quote the result if it has zero or more than one part. Use `<NUM>` for numbers, `<LIST>`
for arrays, and the literal words `true`, `false`, and `null`.
For the last name part, ignore ASCII case, underscores, and hyphens when checking for
`status`, `statuscode`, `httpstatus`, `httpstatuscode`, `responsecode`, `exitcode`, or `errorcode`.
Keep integers and strings in these fields without masking. Preserve large integer digits.

For JSON, select the leaf by token count, sorted field names, first message token (or none),
and severity. Use only message tokens in the exact index and similarity calculation.
An empty message matches another empty message in the same leaf. A different field value
always makes a wildcard `name=<*>`. Field wildcards do not remove an exact message index entry.
Use the same stability and count rules for message and field positions. Show field values as
`name=value`. Test only the value for digits and inserted labels. Allow digits in status
and code fields. Ignore generated masks in all fields.

### Masks and tokens

A mask replaces a variable value with a label.
Apply masks before you split a line into tokens.
This sequence keeps a timestamp with an internal space in one token.

| Value | Example | Label |
| --- | --- | --- |
| Timestamp | `2026-03-10T14:25:36.123Z` | `<TIME>` |
| Log4j timestamp | `2026-03-10 14:25:36,123` | `<TIME>` |
| Syslog timestamp | `Mar 10 14:25:36` | `<TIME>` |
| UUID | `550e8400-e29b-41d4-a716-446655440000` | `<UUID>` |
| IP address | `192.0.2.1` or `2001:db8::1` | `<IP>` |
| Hexadecimal ID without a prefix | `93ed417` | `<HEX>` |
| Hexadecimal value with a prefix | `0x1a2b` | `<HEX>` |
| Number | `-42.5` | `<NUM>` |

Scan from left to right.
At each position, try the types in table order.
Use the longest complete match for the first applicable type.
Do not scan a replacement label again.

The first release supports calendar dates with a time in the form `YYYY-MM-DD HH:MM:SS`.
The separator can also be `T`.
The time can include fractional seconds and a zone suffix such as `Z` or `+02:00`.
Use a period or a comma before fractional seconds.
For syslog, accept a three-letter English month, a day, and a time in the form `HH:MM:SS`.
Accept a space before a single-digit day, as in `Mar  7 14:25:36`.
Replace the complete timestamp with one label.

Use the standard UUID form with hyphens.
Accept IPv4 and IPv6 addresses.
Do not match an address next to an ASCII letter, digit, underscore, or colon on either side.
There is one exception. An IPv4 address can have one colon and a decimal port number after it.
Mask the port as a separate number. An IPv6 address must contain at least one digit.
After the IP address check, try a hexadecimal ID without a prefix.
Match a complete sequence of at least seven hexadecimal digits. Require at least one
ASCII decimal digit and one letter from A through F or a through f. Neither adjacent
character can be an ASCII letter, a decimal digit, or an underscore.
For example, `SHA:93ed417)` becomes `SHA:<HEX>)`.
Then check for a hexadecimal value with the prefix `0x` or `0X` and one or more hexadecimal digits.

Keep a plus or minus sign as text if a timestamp, UUID, IP address, or hexadecimal ID
without a prefix starts immediately after it. Mask the value after the sign as usual.
For example, `-93ed417` becomes `-<HEX>` and `SHA=+93ed417` becomes `SHA=+<HEX>`.

Mask signed and unsigned decimal numbers.
A number can start at the start of a line or after a character other than an ASCII letter, digit, or underscore.
Read the full sequence of digits and any decimal fraction.
Do not start a new match inside a sequence of digits.
Keep any unit that follows the number.
For example, `id=42` becomes `id=<NUM>` and `30ms` becomes `<NUM>ms`.
Keep `utf8`, `x86`, and `task_12` unchanged.

After an ASCII letter or underscore, mask only the digits of a sequence of 10 or more
ASCII decimal digits as `<NUM>`. The sequence must end at the end of the line or before
a character other than an ASCII letter, digit, or underscore. Earlier masks take priority.
For example, `junit16037552288676339478\cobol` becomes `junit<NUM>\cobol`.

Split the result at runs of ASCII white space.
Keep punctuation and letter case.
Join template tokens with one space for display.
For example, `login id=42 from 192.0.2.1` becomes `login id=<NUM> from <IP>`.

### Severity

For text lines, examine the first eight tokens after masking. Start with the first token.
For this check only, ignore adjacent punctuation, a leading `level=`, and letter case.
For example, `[ERROR]`, `level=error`, and `level="Error",` all give `ERROR`.
Match a complete word. Do not accept `ERRORS` as `ERROR`.

Use the first match from the line.
The severity words are `TRACE`, `DEBUG`, `INFO`, `NOTICE`, `WARN`, `WARNING`, `ERROR`, `FATAL`, `CRITICAL`,
`SEVERE`, `ERR`, `CRIT`, `ALERT`, `EMERG`, and `PANIC`.
Keep each word as a separate severity. Use `none` if there is no match in the first eight tokens.
Keep the original masked tokens for similarity and display.
Store the normalized severity in each template record.
Keep this value if a wildcard replaces the severity token.

### Template tree

Use one Drain-style tree with a fixed depth for both files.
The root selects a branch by token count.
The next level selects a leaf by the first masked token and the severity together.
Use a separate key for a line with no tokens. Its severity is `none`.
Lines with different severities must never share a template, even at a similarity limit of zero.
Each leaf contains a list of template IDs in creation order.
Each leaf also has an index for exact matches. Only the tokens used in the index must be free of wildcards.
Use integer token IDs for the index and the similarity calculation.
Keep a mask flag with each token ID.

1. Find the leaf for the line.
2. Check the exact index first. An exact match has a score of 1 and ends the search.
   If there is no exact match, examine the templates in creation order.
3. Compare integer IDs at the same position.
   Omit a position from both counts if both tokens are the same mask label, such as `<TIME>`.
   Divide the number of equal, fixed tokens that remain by the number of remaining positions.
   A wildcard counts as a position and gives no match.
   If no positions remain, use a score of 1.
4. Select the highest score that meets the similarity limit.
   If scores are equal, select the oldest template.
5. If no template qualifies, make a template from the line. Add it to the exact index.
6. For a match, replace each different token in the template with the wildcard `<*>`.
   Remove the old index entry before the indexed tokens get their first wildcard.
   Keep all existing wildcards.
7. Continue until you have processed both files.

The first message token is fixed when present.
The tool does not compare lines in different leaves.
The similarity limit applies only within a leaf.
The order of input lines can affect the final templates.

### Counting pass

Keep the matching patterns and the exact index fixed.
Read both files again in the same order.
For each line, check the exact index first. If necessary, search the same leaf for the highest score.
Use the same similarity limit and tie rule.
Each template keeps enough fixed tokens to match the lines that formed it.

Before counting the line, compare each fixed position in the selected report record
with the line. Compare message tokens by their encoded IDs and JSON fields by their
complete field tokens. For each difference, replace the fixed token in the report
record with a wildcard and start a value list for that position.
If the record already has baseline matches, put the previous fixed token first in
the baseline list. Otherwise, start with an empty list.
Add one to the selected template count for that file. Apply the usual value rules
to all wildcard positions, including the new ones. Changes to the report record
must not affect template selection for later lines.

Compare the line totals from the two passes for each file separately.
If a total differs, identify the file on standard error and exit with code 2.
Use the same error procedure if a line has no matching template in the second pass.
Do not write a report until both checks pass.

This second pass gives both files the same matching rules.
For example, a template that appears late in the candidate file can also match earlier baseline lines.
The tool does not need to keep all input lines in memory.

### New values

Use the selected template in the second pass. Do not change template selection.
For each wildcard position, keep the first four different baseline tokens after masking.
Keep them in order of first occurrence. Stop at four because the position is then unstable.
A stable position has one to three different baseline tokens.
The baseline template count must be at least `--min-count` times the number of different
baseline tokens at that position. The default limits are 5, 10, and 15 lines, respectively.
Apply the limit to the total count for the template. Individual token counts can differ.
To prevent integer overflow, divide the baseline template count by the number of different
tokens with integer division. The quotient must be at least `--min-count`.

At each stable position, compare the candidate token with the stored baseline tokens.
Ignore a candidate token if it contains an ASCII digit or any label that the tokenizer
inserted, even inside a token. Literal label text in the input does not count as an inserted label.
For each other token absent from the baseline list, count one line with a new value.
Keep the first five different new values in order of first occurrence.
Count all occurrences of each of these five values. Set `more_values` to true if a sixth
different value occurs. Include all new values in the line count, even after this limit.

Report one `value` result per position with at least one new value.
Only templates present in both files qualify. A template can also have a `changed` result.
For `value`, use zero for the baseline count and the number of lines with a new value
at this position for the candidate count. Divide each count by its file total.
Direction and ratio do not apply.

### Comparison

Use all lines in each file to calculate its total.
Always report new and missing templates, even if they occur only once.
Apply `--min-count` only when both counts are positive.
For a change in frequency, at least one count must meet the limit.
Ignore a template with zero counts in both files.

The share is the template count divided by the total line count for that file.
Use a share of zero for an empty file.
Check the counts before you calculate a ratio.

| Condition | Category | Direction |
| --- | --- | --- |
| Only the candidate count is positive. | `new` | None |
| Only the baseline count is positive. | `missing` | None |
| Both counts are positive. The candidate share divided by the baseline share is at least the threshold. | `changed` | `increase` |
| Both counts are positive. The baseline share divided by the candidate share is at least the threshold. | `changed` | `decrease` |

For a changed template, report the candidate share divided by the baseline share.
If the count limit is met, the default threshold includes ratios of 2 and 0.5.
Do not round shares before the comparison.
Two empty files give an empty result without a warning.
If only one file is empty, write a warning to standard error that identifies the empty file.
Continue with the report. The warning does not change the exit code.
If the shared set contains more than 10,000 templates, write this warning once to standard error.
Keep the report and exit code unchanged.

```text
Warning: the log may be structured or have too many unique values.
```

### Reports and exit codes

Write the report to standard output.
Write diagnostic messages and errors to standard error.
The `--fail-on` option does not change the contents of the report.

List new templates first, missing templates second, changed templates third, and value results last.
Within each category, sort by the bytes of the template text in ascending order.
For equal text, sort by severity in ascending byte order. For `value`, sort next by position in ascending order.
Use the template ID in ascending order as the final key.

Both formats show the two line totals.
Each result gives the category, template text, severity, two counts, two shares, direction, and ratio.
Start each text detail line with `severity=<value>`. Use `none` if the line has no severity.
Use a precision of 10 significant digits for text shares and ratios. Omit unnecessary trailing zeros.
Use a dash in text and `null` in JSON for a direction or ratio that does not apply.
Use fractions from 0 to 1 for shares.

The JSON object contains `baseline_lines`, `candidate_lines`, and a `results` array.
Each result contains `category`, `template`, `severity`, `baseline_count`, `candidate_count`,
`baseline_share`, `candidate_share`, `direction`, and `ratio`.
Add four fields to each result. Use `null` for all four in other categories.
For `value`, use the token number (starting at 1) for `position`, an array of strings for
`baseline_values`, an array of objects with `value` and `count` for `new_values`,
and a Boolean for `more_values`. In text, add one line with the position, baseline values,
new values with counts, and the overflow flag. Apply the template escape rules to all values.
An empty result has an empty array.
Treat log content as untrusted. In template text and all values, write each of the
following Unicode characters as `\uXXXX` with four uppercase hexadecimal digits in both formats.

- U+0080 through U+009F
- U+061C, U+200E, and U+200F
- U+2028 through U+202E
- U+2066 through U+2069

Use a single backslash for each Unicode escape in JSON so that a parser restores the character.
For ASCII control characters (0 through 31 and 127), keep `\xHH` in text and `\u00HH` in JSON.
Show each invalid byte as `\xHH` in display text. Escape its backslash in JSON.
Keep all other valid UTF-8 unchanged. Escape quotes and backslashes in JSON strings.
Write each consecutive run of printable ASCII that needs no escape in one operation.
Create the template text once per reported template. Share its immutable storage across all
results for that template. Keep the text valid for the lifetime of the results.

| Exit code | Condition |
| --- | --- |
| 0 | Help or the version was requested, or no reported result matches a selected category. |
| 1 | At least one reported result matches a category in `--fail-on`. |
| 2 | The command is invalid, a file check failed, the passes disagree, or an input or output operation failed. |

An error takes priority over a category match.
Reject unknown options, missing values, invalid numbers, and unknown category names.

## Architecture and ownership

| Module | Responsibility |
| --- | --- |
| Command-line interface | Check arguments. Control the processing sequence. Return the exit code. |
| Line reader | Check file types. Read one line at a time. Count the lines in each pass. |
| Tokenizer and masker | Find variable values. Make masked tokens. Identify the severity. |
| Template miner | Maintain the shared tree, template records, and counts. |
| Comparator | Calculate shares. Apply limits. Classify and sort results. |
| Reporters | Write the same ordered results in text or JSON. |

Use `std::filesystem::is_regular_file` to check the input paths.
The line reader owns a standard C++ file stream (`std::ifstream`) and a `std::string` line buffer.
Open each file in binary mode for each pass.
Use `std::getline` to read one line at a time.
Distinguish the end of the file from a read error.
Use RAII to close the stream on success or failure.

Finish all use of each `std::string_view` before you change, reuse, or release its line buffer.
Tree keys and stored template tokens own their strings.
The miner must remain valid after the reader closes each file.

### Key data structures

| Structure | Contents |
| --- | --- |
| Options | File paths, report format, limits, selected categories, and verbose setting. |
| Token | An owned string or a wildcard marker. A literal `<*>` is a string. |
| Token dictionary | Owned token strings with integer IDs and mask flags. The IDs for unknown tokens and wildcards are different. |
| Template record | A vector of tokens, the normalized severity, and two unsigned 64-bit counts, and the values for each wildcard. A separate vector stores the token IDs for the same template ID. |
| Template store | A vector of records. The index of a record is its stable ID. |
| Tree | A map from token count to a map of leaf keys to leaves. Each key includes the format, first message token, severity, and any JSON field names. |
| Leaf | A list of template IDs in creation order and an index from fixed token ID sequences to template IDs. |
| Totals | One unsigned 64-bit line count for each file in each pass. |
| Result | A template ID, category, template text, severity, counts, shares, optional direction, optional ratio, and optional value details. |

Keep the template store until both comparison and reporting are complete.
Use IDs to access records after the vector grows.
Do not store pointers to vector elements in the tree.

## Non-goals

- The tool does not compare individual lines by position or time.
- It does not combine a stack trace or other multiline message into one event.
- It does not read live streams, compressed files, or remote files.
- It does not save templates between runs.
- It does not perform a statistical significance test.
- The masks do not guarantee the removal of confidential data.

## Limitations

- An invalid byte such as `0xFF` and the literal text `\xFF` look the same in a report.
  A literal `<*>` looks the same as a wildcard.

- A value such as `123456B` can look like a hexadecimal ID and become `<HEX>`.
- In text logs, number masks can hide changes in values. For example, HTTP status codes `200` and `500` both become `<NUM>`.
- Line order can affect which templates the first pass creates.
- A change to one word in a long message can match an existing template.
  The lines `INFO payment service returned status ok today` and `INFO payment service returned status failed today` match at 0.7.
  With five baseline occurrences of the first line, the default settings report `failed` at position 6.
  A limit of 0.9 separates the lines. A higher limit can increase the number of templates.
- Many different messages in one leaf can still cause a quadratic number of comparisons on the first pass.
- Memory use increases with the number of templates. The reader also needs space for the longest line.
- An empty JSON string and a string that contains only two quotation marks look the same.
- JSON values of different types can look the same. For example, `null` and `"null"` give the same token.
- Extra spaces can change the choice between text and JSON near the field name limit.
- Optional JSON fields can create separate templates.
- Users cannot configure the special JSON field names.
- A line count check cannot detect all changes to a file. A change can leave the line count the same.

## Build and verification

Use CMake with C++17 and `CMAKE_CXX_EXTENSIONS` set to `OFF`.
Set `CMAKE_CXX_STANDARD_REQUIRED` to `ON`.
Use standard C++17 facilities and the approved nlohmann/json 3.12.0 header. Do not use platform-specific code.
For MSVC builds only, use CMake to embed an application manifest in `logwinnow`.
Set `activeCodePage` to `UTF-8` to support Unicode file names.
This feature requires Windows 10 version 1903 or later.
Do not require third-party runtime libraries.
Use RAII for resources. Do not use raw `new` or `delete`, C-style arrays, or macros for program logic.

### Builds and continuous integration

Use CMake and MSVC on native Windows for development. Do not use WSL.
Run CTest on Windows in a normal build and in a separate build with MSVC AddressSanitizer.
Apply the warning options to the tool and the tests.

Use `actions/checkout@v5` in each GitHub Actions job.
Build the project and run the full CTest suite in each job.

| System | Compiler | Warning and conformance options | Sanitizer options |
| --- | --- | --- | --- |
| Windows | MSVC | `/W4 /WX /permissive-` | None |
| Windows | MSVC | `/W4 /WX /permissive-` | `/fsanitize=address` |
| Linux | GCC | `-Wall -Wextra -Wpedantic -Werror` | None |
| Linux | Clang | `-Wall -Wextra -Wpedantic -Werror` | `-fsanitize=address,undefined` |
| macOS | Apple Clang | `-Wall -Wextra -Wpedantic -Werror` | None |

The Linux sanitizer job must use both AddressSanitizer and UndefinedBehaviorSanitizer (UBSan).

Use the unmodified nlohmann/json header as a system header in one implementation file.
Keep the tag license with the header. Preserve both files byte for byte in Git.
Record the source and license in THIRD_PARTY_NOTICES.md.

### Matching tests

Use the default similarity limit of 0.7 for each independent pair.
Put the first line in the baseline file and the second line in the candidate file.
The table shows the lines after masking. Use actual timestamps in the test logs.
Check the number of templates in the shared tree before report filters apply.

| Baseline | Candidate | Templates | Reason |
| --- | --- | --- | --- |
| `<TIME> INFO db connected` | `<TIME> ERROR db timeout` | 2 | The severities differ. |
| `<TIME> INFO service started` | `<TIME> INFO service stopped` | 2 | Only 2 of 3 positions match. |
| `<TIME> INFO connection to db lost` | `<TIME> ERROR connection to db lost` | 2 | The severities differ even though 4 of 5 positions match. |
| `<TIME> INFO User alice logged in` | `<TIME> INFO User bob logged in` | 1 | 4 of 5 positions match. The name becomes `<*>`. |

### Test cases

Create all test logs in the test code. Write the exact input bytes in binary mode.
Include directory names and file names with spaces.
Each TestFiles object must create a new directory and remove only the directory it created.
Use a shared helper in all C++ test programs to catch exceptions at the entry point.
Let local objects release their resources. Write the failure message to standard error
and return a nonzero exit code.
Test the ends of each Unicode range and the adjacent characters in templates and values.
Check that a JSON parser restores the original characters.
Test file changes at the module level. Modify the file after the first pass returns.
Do not add a command-line test hook. Do not use timing or delays.

| Test input or action | Required result |
| --- | --- |
| Two empty files | Zero totals, no results, and no warning. |
| Empty baseline only | A warning on standard error identifies the baseline. All candidate templates are new. |
| Empty candidate only | A warning on standard error identifies the candidate. All baseline templates are missing. |
| One empty file with and without a matching failure category | Exit code 1 with a match and 0 without a match. |
| Missing file | A diagnostic on standard error and exit code 2. |
| A directory as either input | The tool rejects the input with exit code 2. |
| Paths with spaces | Both passes read the correct files. |
| Japanese, Chinese, Korean, Arabic, and accented French file names on all platforms | The comparison gives the same report as for ASCII file names. |
| A UTF-8 byte order mark in either file | The initial mark has no effect on the report. A later mark stays in the line. |
| A UTF-16 byte order mark in either file, in each byte order | Exit code 2 and a request to convert the file to UTF-8. |
| An exact template gains wildcards and a better match appears | Both passes select the better match for the original line. |
| The payment messages above | One template at 0.7 and two templates at 0.9. |
| 10,000 templates, then 10,001 templates | No warning at 10,000. One warning at 10,001. |
| Add or remove a line between passes in either file | A diagnostic identifies the file. No report appears. The exit code is 2. |
| CRLF and LF files with the same messages | No differences. |
| Last line without a line feed | The tool counts the line once. |
| Blank lines and a final line feed | The totals include only the actual lines. |
| Invalid UTF-8 and zero bytes | The tool reads the complete line and writes valid JSON. |
| A line of at least 1 MiB | The tool keeps the complete line. |
| Identical files | No differences. |
| Files of very different sizes with equal shares | No differences. |
| Zero baseline count in a nonempty file | The category is `new`. The JSON ratio is `null`. |
| Each mask type and a line with several types | The expected labels replace the complete values. |
| Short and full Git IDs, a trace ID, and an ID next to punctuation | Mask each ID as `<HEX>`. |
| Hexadecimal letters only, decimal digits only, a short ID, or a sequence next to a word character | Do not apply the hexadecimal ID mask. |
| `Foo::bar`, `std::dead`, and `abc::def` | All three strings stay unchanged. |
| `2001:db8::1`, `::1`, and `192.0.2.1:8080` | The results are `<IP>`, `<IP>`, and `<IP>:<NUM>`. |
| Timestamps with period and comma fractions, and syslog dates with one or two day digits | Each complete timestamp becomes one `<TIME>` token. |
| `30ms utf8 x86 task_12 id=42` | The result is `<NUM>ms utf8 x86 task_12 id=<NUM>`. |
| Each severity word, mixed case, punctuation, and `level=` | The first applicable word gives the uppercase severity. |
| A severity at token 8, then a separate test with the first severity at token 9 | Token 8 sets the severity. Token 9 gives `none`. |
| Different severities at similarity 0, including `WARN` and `WARNING` | Each severity has a separate leaf. |
| Equal mask labels at every position | The similarity score is 1. |
| `<TIME> INFO <IP>` and `<TIME> INFO <NUM>` | The score is 0.5. Only the time position is omitted. |
| Similar lines in separate files | One shared template has both counts and the expected wildcards. |
| Scores and ratios at the limits | The tool includes equality for each limit. |
| Equal file totals and counts of 1 and 4 for the same template | The default count limit excludes this change. |
| Equal file totals and counts of 1 and 5, in either order | The default count limit permits the change in both directions. |
| A new or missing template with one occurrence and `--min-count 100` | The report includes the template. A matching failure category gives exit code 1. |
| Repeated runs on the same inputs | Each format gives identical output on each run. |
| Matching and nonmatching failure categories | The report stays the same. The exit codes are 1 and 0. |
| Invalid options | A diagnostic on standard error and exit code 2. |
| `--help` after `--fail-on`, `--threshold`, `--format`, or `--unknown` | Exit code 2 for each command. |
| A sign before an ID, timestamp, UUID, or IP address | Keep the sign and mask the complete value. Keep signed decimal and date behavior unchanged. |
| `--version` alone and with other arguments | Check the CMake version, output, diagnostics, and exit codes. |
| A valid help option after both paths | Show help without opening either file. Exit with code 0. |
| Baseline levels `INFO` and `[INFO]`, candidate levels `ERROR` and `[ERROR]` | The new template shows `ERROR`. The missing template shows `INFO` even if the template texts are equal. |
| Equal template text in one category | Sort by severity, then by template ID. |
| Counts of 250,000 and 250,001 in two files of 500,000 lines with threshold 1.000001 | The text report shows a ratio of 1.000004. |
| New, missing, and changed results in one report | Compare the complete text and JSON outputs with their expected reports. |

Test 100 baseline payment lines with `ok` and 99 candidate lines with `ok` plus one with `failed`.
Check both complete reports and exit codes for `--fail-on value` and `--fail-on new`.
Test three and four baseline values and five and six new values.
For one, two, and three different baseline tokens, test counts just below and at each minimum.
Test a large `--min-count` that would cause overflow in a 64-bit multiplication.
Check names with many different values, pod names with digits, masks, fixed positions, and identical files.
Compare the first three categories with the previous release on generated logs.
Ignore only the four added JSON fields in these categories. Time both versions on two 200,000-line files.

Test flattened names at four times the line length and one byte above that limit.
Keep Kubernetes labels, nested HTTP headers, and eight levels of one-letter names as JSON.
Test JSON names at 65,536 and 65,537 bytes. Include a long parent with many children and
long names at all eight nested levels. Compare nested and dotted time fields when status
changes from 200 to 500. Check severities `30`, `30.0`, `3e1`, and `30.000000000000000001`.

Test mixed formats, field order, random trace IDs, all special names and precedence, new errors,
changed results and HTTP status, and complete reports in both formats. Include 100,000 nested
levels, duplicate keys, arrays, empty objects, invalid JSON and UTF-8, large numbers, trailing data,
and controls and bidirectional characters in names and values. Compare text reports byte for byte
with the previous version. Measure time and peak memory on two 200,000-line JSON logs.

Run the executable on sample logs.
Record the actual output and exit code for each example.

### Performance check

Generate 16,000 lines. Put a timestamp, `INFO`, and three random eight-letter words on each line.
Compare the file with itself. Measure the elapsed time for the Release executable.
The target is less than 3 seconds.
Compare reports and exit codes before and after a change to the search method.
Include generated files with many wildcard templates.

## README requirements

Write `README.md` in ASD-STE100 Simplified Technical English. Do not use em dashes.
Give the PowerShell build and test steps for native Windows first.
Then give the Linux and macOS steps.
Include command usage, examples, the limitations above, and possible improvements for production use.
Show how to compare the same GitHub Actions job from two runs in Bash with `gh` and `cut`.
Explain incomplete logs and Windows PowerShell 5.1 output encoding.
Add a License section with a link to `LICENSE`.

## Release workflow

Run `Release` in `.github/workflows/release.yml` on pushes of tags that match `v*` and on manual dispatch.
For a tag push, both build jobs must check that the tag equals `v` followed by the CMake project version.
Stop if a check or test fails.

### Windows x64

Build x64 Release on windows-2022 with the static MSVC runtime (`MultiThreaded`).
Run all tests on that build.
Check `dumpbin /dependents` on the executable. Stop on a tool error or a dependency on
a VCRUNTIME, MSVCP, or api-ms-win-crt DLL.

Create `logwinnow-<version>-windows-x64.zip` with `logwinnow.exe`, `README.md`, `LICENSE`,
`NOTICE`, and `THIRD_PARTY_NOTICES.md` at the root. Write a separate `.zip.sha256` file.
Document ZIP installation, PowerShell checksum verification, and the SmartScreen warning
for an unsigned program.

### Linux x64

On ubuntu-24.04, use `docker run` with the official `alpine:3.23` image.
Build in Release mode with GCC and musl. Set `-static` in the workflow only.
Run all tests in the container with `ctest --no-tests=error`. Strip the executable.
Use `readelf` to verify the x86-64 architecture and the absence of an interpreter
and dynamic `NEEDED` entries.

Create `logwinnow-<version>-linux-x64.tar.gz` with `logwinnow`, `README.md`, `LICENSE`,
`NOTICE`, and `THIRD_PARTY_NOTICES.md` at the root. Use mode 0755 for the executable.
Set the owner and group of each entry to numeric ID 0 without names.
Write a separate `.tar.gz.sha256` file and verify it with `sha256sum -c`.
Extract the archive. In `debian:11`, `almalinux:8`, and `alpine:3.23`, check the extracted
program's version and require exit code 1 for a new message with `--fail-on new`.
Include the musl MIT notice for the Linux package. Document installation in all eight READMEs.

### Artifacts and draft release

Upload each package and its checksum as a workflow artifact. Stop there for manual runs.
For a tag push, wait for both build jobs to pass. Use the runner's GitHub CLI
to create one draft release with all four files.
Use only GitHub actions. Give only the draft release job write access to contents.
All other jobs have read access to contents.

## Distribution

Include the unmodified [Apache License 2.0 text](https://www.apache.org/licenses/LICENSE-2.0.txt) in `LICENSE`.
Put the following two lines in `NOTICE`.

```text
logwinnow
Copyright 2026 Sekacorn
```

Start each source, header, test, and CMake file with these two comments.
Use the comment syntax of the file.

```text
SPDX-FileCopyrightText: 2026 Sekacorn
SPDX-License-Identifier: Apache-2.0
```
