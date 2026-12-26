[English](../../README.md) | [Français](README.fr.md) | [简体中文](README.zh-CN.md) | [한국어](README.ko.md) | [日本語](README.ja.md) | [العربية](README.ar.md) | [Español](README.es.md) | [Português (Brasil)](README.pt-BR.md)

> [英文版 README](../../README.md) 是官方版本。本译文借助机器翻译完成，欢迎指正。

# logwinnow

[![Build and test](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml/badge.svg)](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml)

快速找出两个日志文件之间的差异。logwinnow 会忽略时间戳、ID 和其他每次都会变化的值，只报告新增消息、消失的消息、出现频率的变化和新值。

## 示例

这两份日志的时间戳、请求 ID 和耗时都不同。常规 diff 会标出全部 306 行，logwinnow 只报告三项差异。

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

- **new**：第二份日志中有一次数据库连接被拒绝。
- **missing**：第一份日志中有五条缓存刷新消息，第二份中一条也没有。
- **value**：有一笔支付出现了新状态 `declined`。

由于 `--fail-on` 选中了 `new` 和 `value`，退出码为 **1**。

## 适用场景

- 检查部署后是否出现新错误。
- 比较两次 CI 运行，找出缺失的步骤。
- 比较两次测试运行，找出出现频率上升的警告。
- 将客户日志与基准日志进行比较，找出不同的消息。

## 功能

- 比较文本日志和 JSON 日志，同一文件也可以混用两种格式。
- 通过退出码让 CI 作业停止运行。
- 生成文本或 JSON 格式的报告。
- 在 Windows、Linux 或 macOS 上离线运行，无需额外的运行时依赖。

## 安装

从 [GitHub 发布页](https://github.com/sekacorn/logwinnow/releases) 下载 Windows x64 版 ZIP 压缩包和对应的 .sha256 文件。将两个文件放入新文件夹，在该文件夹中打开 PowerShell。运行以下命令，先验证 SHA-256 校验值，再解压文件。

```powershell
$zip = Get-Item .\logwinnow-*-windows-x64.zip
$expected = (Get-Content -LiteralPath "$($zip.FullName).sha256" -Raw -ErrorAction Stop).Split(' ')[0]
$actual = (Get-FileHash -LiteralPath $zip.FullName -Algorithm SHA256 -ErrorAction Stop).Hash
if ($actual -ne $expected) { throw "SHA-256 mismatch. Do not use this ZIP." }
Expand-Archive -LiteralPath $zip.FullName -DestinationPath .\logwinnow
.\logwinnow\logwinnow.exe --version
```

压缩包中包含程序和文档。无需安装 Visual C++ 可再发行程序包。程序未经签名，Windows SmartScreen 可能会显示警告。

如需从源码构建，请参阅[构建和测试说明](../../README.md#build-and-test)。
在 Windows 上使用 Unicode 文件名需要 Windows 10 1903 或更高版本。

### Linux x64

Linux x64 版无需其他软件即可运行。请在新目录中下载压缩包，先验证校验和，再解压。

```sh
base=https://github.com/sekacorn/logwinnow/releases/download/v0.3.1
file=logwinnow-0.3.1-linux-x64.tar.gz
curl -fLO "$base/$file" &&
curl -fLO "$base/$file.sha256" &&
sha256sum -c "$file.sha256" &&
tar -xzf "$file" &&
./logwinnow --version
```

## 用法

```text
logwinnow diff <baseline> <candidate> [options]
```

第一个文件是基准文件，第二个是待比较文件。命令执行期间，请勿修改这两个文件。

| 选项 | 作用 | 默认值 |
| --- | --- | --- |
| `--format text\|json` | 选择报告格式。 | `text` |
| `--threshold <ratio>` | 设置频率上升或下降的最小倍数。该值必须大于 1。 | `2` |
| `--min-count <n>` | 检测频率变化时，至少有一个文件的匹配次数须达到此值。检测新值时，所需的最少基准匹配次数为此值乘以基准日志中该位置不同词元的数量。 | `5` |
| `--similarity <score>` | 设置最低相似度，取值范围为 0 到 1，含两端。 | `0.7` |
| `--fail-on <list>` | 从 `new`、`missing`、`changed` 和 `value` 中选择会触发退出码 1 的类别。用逗号分隔类别名。 | 无 |
| `--verbose` | 将文件数和模板数写入标准错误流。 | 关闭 |
| `--help` | 显示帮助并退出。 | 关闭 |
| `--version` | 显示版本并退出。只能单独使用此选项。 | 关闭 |

| 退出码 | 含义 |
| --- | --- |
| 0 | 已显示帮助或版本，或没有结果属于所选类别。 |
| 1 | 至少有一项结果属于所选类别。 |
| 2 | 命令无效，或文件检查或输出检查失败。 |

有关文件要求和警告，请参阅[命令参考](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#usage)。详细规则见[规格说明](https://github.com/sekacorn/logwinnow/blob/main/SPEC.md)。

## 比较两个 GitHub Actions 作业

本例在仓库目录中使用 Bash。使用 GitHub CLI（`gh`）查找同一作业在两次运行中的作业 ID。如果使用构建矩阵，请选择相同的操作系统、编译器和构建选项。将较早的一次运行作为基准。

```bash
gh run view 123456789
gh run view 987654321
```

将上面的运行 ID 和下面的作业 ID 替换为实际 ID。以制表符分隔的前两列分别是作业名和步骤名。使用 `cut -f3-` 去掉这两列，保留每行的其余内容。

```bash
gh run view --job 111111111 --log | cut -f3- > old.log
gh run view --job 222222222 --log | cut -f3- > new.log
logwinnow diff old.log new.log
```

如果某个作业未启动，运行日志可能不完整。比较前请检查两个文件。在 Windows PowerShell 5.1 中，`>` 会以 UTF-16 编码写入文件。logwinnow 不支持 UTF-16。请使用 Bash 执行这些命令，或将日志保存为 UTF-8。

## JSON 日志

```json
{"level":"INFO","message":"payment received","result":"ok","http":{"status":200}}
{"level":"INFO","message":"payment received","result":"declined","http":{"status":500}}
```

每行写一个 JSON 对象。在基准文件中将第一行重复八次，在待比较文件中只写一次第二行。报告会列出两个新值：`http.status=500` 和 `result=declined`。详见 [JSON 字段规则](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#json-log-lines)。

## 局限性

- 报告可能包含机密数据。分享前请检查每份报告。
- 在文本日志中，HTTP 状态码 200 和 500 都会被替换为 `<NUM>`。
- `123456B` 这样的值可能被识别为十六进制 ID。
- 如果消息很少出现，程序可能会漏报新值。
- 可选的 JSON 字段可能导致程序生成不同的模板。
- 行顺序会影响模板的生成。
- 不含空格的文本会被视为一个词元，因此相似的消息也可能产生更多结果。

查看[所有局限性](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#limitations-and-possible-improvements)。

## 构建和测试

有关构建和测试的步骤，请参阅[英文版 README 中的说明](../../README.md#build-and-test)。

## 许可证

版权所有 © 2026 Sekacorn。请参阅 [Apache License 2.0](../../LICENSE) 和 [NOTICE](../../NOTICE)。
本程序包含按 MIT 许可证分发的 nlohmann/json。请参阅 [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md)。
