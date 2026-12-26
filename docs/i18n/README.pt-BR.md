[English](../../README.md) | [Français](README.fr.md) | [简体中文](README.zh-CN.md) | [한국어](README.ko.md) | [日本語](README.ja.md) | [العربية](README.ar.md) | [Español](README.es.md) | [Português (Brasil)](README.pt-BR.md)

> O [README em inglês](../../README.md) é a versão oficial. Esta tradução foi feita com o auxílio de ferramentas de tradução automática. Correções são bem-vindas.

# logwinnow

[![Build and test](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml/badge.svg)](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml)

Veja o que mudou entre dois arquivos de log. O logwinnow ignora marcas de tempo, IDs e outros valores que mudam a cada execução. Ele mostra apenas mensagens novas ou que deixaram de aparecer, mudanças de frequência e novos valores.

## Exemplo

Os dois logs têm marcas de tempo, IDs de requisição e durações diferentes. Um diff comum marca todas as 306 linhas. O logwinnow mostra três resultados.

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

- **new**: O banco de dados recusou uma conexão no segundo log.
- **missing**: O primeiro log contém cinco mensagens de atualização do cache. O segundo não contém nenhuma.
- **value**: Um pagamento recebeu o novo status `declined`.

O código de saída é **1** porque `--fail-on` seleciona `new` e `value`.

## Quando usar

- Verifique se surgiram novos erros após uma implantação.
- Compare execuções de integração contínua (CI) para descobrir quais etapas faltaram.
- Compare execuções de testes para identificar avisos mais frequentes.
- Compare o log de um cliente com um log de referência para identificar mensagens diferentes.

## Recursos

- Compare logs de texto e JSON, mesmo quando os dois formatos aparecem no mesmo arquivo.
- Use códigos de saída para interromper um job de CI.
- Gere relatórios em texto ou JSON.
- Execute o programa offline no Windows, Linux ou macOS, sem dependências em tempo de execução.

## Instalação

Na [página de versões do GitHub](https://github.com/sekacorn/logwinnow/releases), baixe o ZIP para Windows x64 e o arquivo .sha256 correspondente. Salve os dois arquivos em uma nova pasta e abra o PowerShell nessa pasta. Execute os comandos a seguir para verificar o hash SHA-256 antes de extrair os arquivos.

```powershell
$zip = Get-Item .\logwinnow-*-windows-x64.zip
$expected = (Get-Content -LiteralPath "$($zip.FullName).sha256" -Raw -ErrorAction Stop).Split(' ')[0]
$actual = (Get-FileHash -LiteralPath $zip.FullName -Algorithm SHA256 -ErrorAction Stop).Hash
if ($actual -ne $expected) { throw "SHA-256 mismatch. Do not use this ZIP." }
Expand-Archive -LiteralPath $zip.FullName -DestinationPath .\logwinnow
.\logwinnow\logwinnow.exe --version
```

O ZIP contém o programa e a documentação. Não é necessário instalar o Pacote Redistribuível do Visual C++. O Windows SmartScreen pode exibir um aviso porque o programa não tem assinatura digital.

Para compilar o programa a partir do código-fonte, consulte as [instruções de compilação e testes](../../README.md#build-and-test).
No Windows, nomes de arquivo com caracteres Unicode exigem o Windows 10 versão 1903 ou posterior.

### Linux x64

O pacote para Linux x64 não precisa de outros programas para ser executado. Baixe o arquivo em um novo diretório e verifique a soma de verificação antes de extrair o conteúdo.

```sh
base=https://github.com/sekacorn/logwinnow/releases/download/v0.3.1
file=logwinnow-0.3.1-linux-x64.tar.gz
curl -fLO "$base/$file" &&
curl -fLO "$base/$file.sha256" &&
sha256sum -c "$file.sha256" &&
tar -xzf "$file" &&
./logwinnow --version
```

## Uso

```text
logwinnow diff <baseline> <candidate> [options]
```

Use o primeiro arquivo como referência e compare o segundo com ele. Não altere nenhum dos arquivos até o comando terminar.

| Opção | Função | Padrão |
| --- | --- | --- |
| `--format text\|json` | Seleciona o formato do relatório. | `text` |
| `--threshold <ratio>` | Define o fator mínimo de aumento ou redução. Use um número maior que 1. | `2` |
| `--min-count <n>` | Para detectar uma mudança de frequência, exige esse número de correspondências em pelo menos um arquivo. Para detectar um novo valor, multiplique esse número pela quantidade de tokens distintos na posição analisada no log de referência. O resultado é o mínimo de correspondências exigido nesse log. | `5` |
| `--similarity <score>` | Define a pontuação mínima de similaridade de 0 a 1, inclusive. | `0.7` |
| `--fail-on <list>` | Escolha entre `new`, `missing`, `changed` e `value` as categorias que geram o código de saída 1. Separe os nomes por vírgulas. | Nenhuma |
| `--verbose` | Grava a quantidade de arquivos e de modelos na saída de erro padrão. | Desativada |
| `--help` | Exibe a ajuda e encerra o programa. | Desativada |
| `--version` | Exibe a versão e encerra o programa. Use esta opção sozinha. | Desativada |

| Código de saída | Significado |
| --- | --- |
| 0 | O programa exibiu a ajuda ou a versão, ou nenhum resultado pertence às categorias selecionadas. |
| 1 | Pelo menos um resultado pertence a uma categoria selecionada. |
| 2 | O comando é inválido ou houve falha na verificação de um arquivo ou da saída. |

Consulte a [referência de comandos](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#usage) para ver os requisitos dos arquivos e os avisos. A [especificação](https://github.com/sekacorn/logwinnow/blob/main/SPEC.md) detalha as regras.

## Comparar dois jobs do GitHub Actions

Este exemplo usa o Bash no diretório do repositório. Use a GitHub CLI (`gh`) para localizar os IDs do mesmo job em duas execuções. Se usar uma matriz de compilação, selecione o mesmo sistema operacional, compilador e opções de compilação. Use a execução mais antiga como referência.

```bash
gh run view 123456789
gh run view 987654321
```

Substitua os IDs de execução acima e os IDs de job abaixo pelos seus. As duas primeiras colunas, separadas por tabulações, contêm os nomes do job e da etapa. Use `cut -f3-` para removê-las e manter o restante de cada linha.

```bash
gh run view --job 111111111 --log | cut -f3- > old.log
gh run view --job 222222222 --log | cut -f3- > new.log
logwinnow diff old.log new.log
```

Se algum job não tiver sido iniciado, os logs podem estar incompletos. Verifique os dois arquivos antes da comparação. No Windows PowerShell 5.1, `>` grava a saída em UTF-16. O logwinnow não aceita UTF-16. Execute os comandos no Bash ou salve os logs em UTF-8.

## Logs JSON

```json
{"level":"INFO","message":"payment received","result":"ok","http":{"status":200}}
{"level":"INFO","message":"payment received","result":"declined","http":{"status":500}}
```

Use um objeto JSON por linha. Repita a primeira linha oito vezes no arquivo de referência. Insira a segunda linha uma vez no arquivo a comparar. O relatório mostra dois novos valores, `http.status=500` e `result=declined`. Consulte as [regras dos campos JSON](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#json-log-lines).

## Limitações

- Os relatórios podem conter dados confidenciais. Revise cada relatório antes de compartilhá-lo.
- Nos logs de texto, os códigos de status HTTP 200 e 500 são substituídos por `<NUM>`.
- O programa pode confundir valores como `123456B` com IDs hexadecimais.
- O programa pode deixar de identificar novos valores em mensagens pouco frequentes.
- Campos JSON opcionais podem gerar modelos distintos.
- A ordem das linhas pode alterar os modelos.

Veja [todas as limitações](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#limitations-and-possible-improvements).

## Compilação e testes

Para compilar e testar o programa, siga as [instruções do README em inglês](../../README.md#build-and-test).

## Licença

Copyright 2026 Sekacorn. Consulte a [licença Apache 2.0](../../LICENSE) e o arquivo [NOTICE](../../NOTICE).
O programa inclui nlohmann/json sob a licença MIT. Consulte [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md).
