[English](../../README.md) | [Français](README.fr.md) | [简体中文](README.zh-CN.md) | [한국어](README.ko.md) | [日本語](README.ja.md) | [العربية](README.ar.md) | [Español](README.es.md) | [Português (Brasil)](README.pt-BR.md)

> La versión oficial es el [README en inglés](../../README.md). Esta traducción se ha realizado con ayuda de herramientas de traducción automática. Se agradecen las correcciones.

# logwinnow

[![Build and test](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml/badge.svg)](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml)

Descubre qué ha cambiado entre dos archivos de registro. logwinnow ignora las marcas de tiempo, los identificadores y otros valores que cambian en cada ejecución. Solo informa de mensajes nuevos o desaparecidos, cambios de frecuencia y valores nuevos.

## Ejemplo

Las marcas de tiempo, los identificadores de solicitud y las duraciones difieren entre los dos registros. Un diff convencional marca las 306 líneas. logwinnow muestra tres resultados.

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

- **new**: La base de datos rechazó una conexión en el segundo registro.
- **missing**: El primer registro contiene cinco mensajes de actualización de la caché. El segundo no contiene ninguno.
- **value**: Un pago tiene el nuevo estado `declined`.

El código de salida es **1** porque `--fail-on` selecciona `new` y `value`.

## Cuándo usarlo

- Busca errores nuevos después de un despliegue.
- Compara ejecuciones de integración continua (CI) para detectar pasos que faltan.
- Compara ejecuciones de pruebas para detectar avisos más frecuentes.
- Compara el registro de un cliente con uno de referencia para identificar mensajes distintos.

## Funciones

- Compara registros de texto y JSON, incluso si ambos formatos aparecen en el mismo archivo.
- Usa códigos de salida para detener un trabajo de CI.
- Genera informes en texto o JSON.
- Ejecuta el programa sin conexión en Windows, Linux o macOS, sin dependencias en tiempo de ejecución.

## Instalación

Descarga el ZIP para Windows x64 y el archivo .sha256 correspondiente de la [página de versiones de GitHub](https://github.com/sekacorn/logwinnow/releases). Guarda ambos archivos en una carpeta nueva y abre PowerShell en ella. Ejecuta estos comandos para verificar la suma SHA-256 antes de extraer los archivos.

```powershell
$zip = Get-Item .\logwinnow-*-windows-x64.zip
$expected = (Get-Content -LiteralPath "$($zip.FullName).sha256" -Raw -ErrorAction Stop).Split(' ')[0]
$actual = (Get-FileHash -LiteralPath $zip.FullName -Algorithm SHA256 -ErrorAction Stop).Hash
if ($actual -ne $expected) { throw "SHA-256 mismatch. Do not use this ZIP." }
Expand-Archive -LiteralPath $zip.FullName -DestinationPath .\logwinnow
.\logwinnow\logwinnow.exe --version
```

El ZIP incluye el programa y su documentación. No necesitas el paquete redistribuible de Visual C++. Windows SmartScreen puede mostrar una advertencia porque el programa no está firmado.

Para compilar a partir del código fuente, consulta las [instrucciones de compilación y pruebas](../../README.md#build-and-test).
En Windows, los nombres de archivo Unicode requieren Windows 10, versión 1903 o posterior.

### Linux x64

El paquete para Linux x64 se ejecuta sin software adicional. Descarga el archivo en un directorio nuevo y verifica la suma de comprobación antes de extraerlo.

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

El primer archivo sirve de referencia. El segundo es el archivo que se compara con él. No modifiques los archivos hasta que termine el comando.

| Opción | Función | Valor predeterminado |
| --- | --- | --- |
| `--format text\|json` | Selecciona el formato del informe. | `text` |
| `--threshold <ratio>` | Fija el factor mínimo de aumento o disminución. Usa un número mayor que 1. | `2` |
| `--min-count <n>` | Para detectar un cambio de frecuencia, exige este número de coincidencias en al menos un archivo. Para detectar un valor nuevo, el mínimo de coincidencias en el registro de referencia es este número multiplicado por la cantidad de tokens distintos en esa posición del registro. | `5` |
| `--similarity <score>` | Fija la similitud mínima entre 0 y 1, ambos incluidos. | `0.7` |
| `--fail-on <list>` | Elige entre `new`, `missing`, `changed` y `value` las categorías que generan el código de salida 1. Separa los nombres con comas. | Ninguna |
| `--verbose` | Escribe la cantidad de archivos y plantillas en la salida de error estándar. | Desactivada |
| `--help` | Muestra la ayuda y termina. | Desactivada |
| `--version` | Muestra la versión y termina. Usa esta opción por sí sola. | Desactivada |

| Código de salida | Significado |
| --- | --- |
| 0 | El programa mostró la ayuda o la versión, o ningún resultado pertenece a las categorías seleccionadas. |
| 1 | Al menos un resultado pertenece a una categoría seleccionada. |
| 2 | El comando no es válido o falló la verificación de un archivo o de la salida. |

Consulta los requisitos de los archivos y las advertencias en la [referencia de comandos](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#usage). La [especificación](https://github.com/sekacorn/logwinnow/blob/main/SPEC.md) detalla las reglas.

## Comparar dos trabajos de GitHub Actions

Este ejemplo usa Bash en el directorio del repositorio. Usa GitHub CLI (`gh`) para localizar los identificadores del mismo trabajo en dos ejecuciones. Si usas una matriz de compilación, elige el mismo sistema operativo, compilador y opciones de compilación. Usa la ejecución más antigua como referencia.

```bash
gh run view 123456789
gh run view 987654321
```

Sustituye los identificadores de ejecución anteriores y los de trabajo que aparecen a continuación por los tuyos. Las dos primeras columnas, separadas por tabuladores, contienen los nombres del trabajo y del paso. Usa `cut -f3-` para eliminarlas y conservar el resto de cada línea.

```bash
gh run view --job 111111111 --log | cut -f3- > old.log
gh run view --job 222222222 --log | cut -f3- > new.log
logwinnow diff old.log new.log
```

Si algún trabajo no se inició, los registros pueden estar incompletos. Revisa los dos archivos antes de compararlos. En Windows PowerShell 5.1, `>` escribe en UTF-16. logwinnow no admite UTF-16. Ejecuta los comandos en Bash o guarda los registros en UTF-8.

## Registros JSON

```json
{"level":"INFO","message":"payment received","result":"ok","http":{"status":200}}
{"level":"INFO","message":"payment received","result":"declined","http":{"status":500}}
```

Usa un objeto JSON por línea. Repite la primera línea ocho veces en el archivo de referencia. Escribe la segunda una sola vez en el archivo que vas a comparar. El informe muestra dos valores nuevos, `http.status=500` y `result=declined`. Consulta las [reglas de los campos JSON](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#json-log-lines).

## Limitaciones

- Los informes pueden contener datos confidenciales. Revísalos antes de compartirlos.
- En los registros de texto, los códigos de estado HTTP 200 y 500 se convierten en `<NUM>`.
- El programa puede confundir valores como `123456B` con identificadores hexadecimales.
- Algunos valores nuevos pueden pasar inadvertidos en mensajes poco frecuentes.
- Los campos JSON opcionales pueden generar plantillas distintas.
- El orden de las líneas puede alterar las plantillas.

Consulta [todas las limitaciones](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#limitations-and-possible-improvements).

## Compilación y pruebas

Para compilar y probar el programa, sigue las [instrucciones del README en inglés](../../README.md#build-and-test).

## Licencia

Copyright 2026 Sekacorn. Consulta la [licencia Apache 2.0](../../LICENSE) y el archivo [NOTICE](../../NOTICE).
El programa incluye nlohmann/json bajo la licencia MIT. Consulta [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md).
