<div dir="rtl">

[English](../../README.md) | [Français](README.fr.md) | [简体中文](README.zh-CN.md) | [한국어](README.ko.md) | [日本語](README.ja.md) | [العربية](README.ar.md) | [Español](README.es.md) | [Português (Brasil)](README.pt-BR.md)

> [ملف README بالإنجليزية](../../README.md) هو النسخة الرسمية. أُعدّت هذه الترجمة بمساعدة الترجمة الآلية، ونرحّب بتصحيحاتكم.

# logwinnow

[![Build and test](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml/badge.svg)](https://github.com/sekacorn/logwinnow/actions/workflows/ci.yml)

اكتشف ما تغيّر بين ملفَّي سجل. يتجاهل logwinnow الطوابع الزمنية والمعرّفات وغيرها من القيم التي تتغيّر في كل مرة. ويعرض فقط الرسائل الجديدة والرسائل التي اختفت والتغيّرات في معدل التكرار والقيم الجديدة.

## مثال

تختلف الطوابع الزمنية ومعرّفات الطلبات ومدد التنفيذ بين السجلّين. تُظهر المقارنة العادية باستخدام diff اختلافًا في الأسطر الـ 306 كلها، بينما يعرض logwinnow ثلاث نتائج فقط.

</div>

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

<div dir="rtl">

- **new**: رفضت قاعدة البيانات اتصالًا واحدًا في السجل الثاني.
- **missing**: يحتوي السجل الأول على خمس رسائل عن تحديث ذاكرة التخزين المؤقت، ولا يحتوي السجل الثاني على أيٍّ منها.
- **value**: ظهرت الحالة الجديدة `declined` في عملية دفع واحدة.

رمز الخروج هو **1** لأن الخيار `--fail-on` يحدّد الفئتين `new` و`value`.

## متى تستخدم الأداة؟

- تحقّق من ظهور أخطاء جديدة بعد النشر.
- قارن بين تشغيلين للتكامل المستمر (CI) لاكتشاف الخطوات المفقودة.
- قارن بين تشغيلين للاختبارات لمعرفة التحذيرات التي زاد معدل تكرارها.
- قارن سجلّ أحد العملاء بسجلّ مرجعي لتحديد الرسائل المختلفة.

## الميزات

- قارن السجلات النصية وسجلات JSON حتى لو اجتمع التنسيقان في ملف واحد.
- استخدم رموز الخروج لإيقاف مهمة في نظام التكامل المستمر.
- احصل على تقرير نصي أو تقرير بتنسيق JSON.
- شغّل الأداة دون اتصال بالإنترنت على Windows أو Linux أو macOS، دون الحاجة إلى تثبيت مكوّنات إضافية وقت التشغيل.

## التثبيت

نزّل ملف ZIP المخصّص لنظام Windows x64 وملف .sha256 المطابق له من [صفحة الإصدارات على GitHub](https://github.com/sekacorn/logwinnow/releases). ضع الملفين في مجلد جديد وافتح PowerShell فيه. استخدم الأوامر التالية للتحقّق من قيمة SHA-256 قبل فك الضغط.

</div>

```powershell
$zip = Get-Item .\logwinnow-*-windows-x64.zip
$expected = (Get-Content -LiteralPath "$($zip.FullName).sha256" -Raw -ErrorAction Stop).Split(' ')[0]
$actual = (Get-FileHash -LiteralPath $zip.FullName -Algorithm SHA256 -ErrorAction Stop).Hash
if ($actual -ne $expected) { throw "SHA-256 mismatch. Do not use this ZIP." }
Expand-Archive -LiteralPath $zip.FullName -DestinationPath .\logwinnow
.\logwinnow\logwinnow.exe --version
```

<div dir="rtl">

يحتوي ملف ZIP على البرنامج ووثائقه. لا تحتاج إلى حزمة Visual C++ Redistributable. قد يعرض Windows SmartScreen تحذيرًا لأن البرنامج غير موقّع رقميًا.

للبناء من الشفرة المصدرية، راجع [تعليمات البناء والاختبار](../../README.md#build-and-test).
يتطلب استخدام أسماء ملفات Unicode على Windows الإصدار 1903 من Windows 10 أو إصدارًا أحدث.

### Linux x64

لا يتطلب تشغيل حزمة Linux x64 أي برامج إضافية. نزّل الأرشيف في مجلد جديد وتحقّق من المجموع الاختباري قبل فك الضغط.

</div>

```sh
base=https://github.com/sekacorn/logwinnow/releases/download/v0.3.1
file=logwinnow-0.3.1-linux-x64.tar.gz
curl -fLO "$base/$file" &&
curl -fLO "$base/$file.sha256" &&
sha256sum -c "$file.sha256" &&
tar -xzf "$file" &&
./logwinnow --version
```

<div dir="rtl">

## الاستخدام

</div>

```text
logwinnow diff <baseline> <candidate> [options]
```

<div dir="rtl">

استخدم الملف الأول كمرجع والثاني كملف للمقارنة. لا تعدّل أيًّا منهما حتى ينتهي تنفيذ الأمر.

| الخيار | الوظيفة | القيمة الافتراضية |
| --- | --- | --- |
| `--format text\|json` | يحدّد تنسيق التقرير. | `text` |
| `--threshold <ratio>` | يحدّد أدنى معامل للزيادة أو النقصان. استخدم عددًا أكبر من 1. | `2` |
| `--min-count <n>` | لرصد تغيّر معدل التكرار، يجب أن يبلغ عدد التطابقات هذه القيمة في ملف واحد على الأقل. لرصد قيمة جديدة، اضرب هذه القيمة في عدد الوحدات النصية (tokens) المختلفة في الموضع نفسه في السجل المرجعي لتحصل على الحد الأدنى لعدد التطابقات فيه. | `5` |
| `--similarity <score>` | يحدّد الحد الأدنى لدرجة التشابه بين 0 و1، شاملًا الطرفين. | `0.7` |
| `--fail-on <list>` | حدّد الفئات التي تعطي رمز الخروج 1 من بين `new` و`missing` و`changed` و`value`. افصل الأسماء بفواصل إنجليزية. | لا شيء |
| `--verbose` | يكتب عدد الملفات وعدد القوالب في مجرى الأخطاء القياسي. | معطّل |
| `--help` | يعرض المساعدة ثم ينهي البرنامج. | معطّل |
| `--version` | يعرض رقم الإصدار ثم ينهي البرنامج. استخدم هذا الخيار وحده. | معطّل |

| رمز الخروج | المعنى |
| --- | --- |
| 0 | عرض البرنامج المساعدة أو رقم الإصدار، أو لم تنتمِ أي نتيجة إلى الفئات المحدّدة. |
| 1 | تنتمي نتيجة واحدة على الأقل إلى إحدى الفئات المحدّدة. |
| 2 | الأمر غير صالح، أو فشل التحقّق من أحد الملفات أو من المخرجات. |

راجع [مرجع الأوامر](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#usage) لمعرفة متطلبات الملفات والتحذيرات، و[المواصفات](https://github.com/sekacorn/logwinnow/blob/main/SPEC.md) للاطّلاع على القواعد بالتفصيل.

## مقارنة مهمتين في GitHub Actions

يستخدم هذا المثال Bash في مجلد المستودع. استخدم GitHub CLI (`gh`) لمعرفة معرّف المهمة نفسها في كلٍّ من تشغيلين. إذا كنت تستخدم مصفوفة بناء، فاختر نظام التشغيل والمترجم وخيارات البناء نفسها. استخدم التشغيل الأقدم كمرجع.

</div>

```bash
gh run view 123456789
gh run view 987654321
```

<div dir="rtl">

استبدل معرّفات التشغيل في المثال السابق ومعرّفات المهام في المثال التالي بمعرّفاتك. يحتوي العمودان الأولان المفصولان بعلامة جدولة على اسم المهمة واسم الخطوة. استخدم `cut -f3-` لحذفهما والاحتفاظ ببقية كل سطر.

</div>

```bash
gh run view --job 111111111 --log | cut -f3- > old.log
gh run view --job 222222222 --log | cut -f3- > new.log
logwinnow diff old.log new.log
```

<div dir="rtl">

قد تكون السجلات ناقصة إذا لم تبدأ إحدى المهام. افحص الملفين قبل المقارنة. يكتب `>` في Windows PowerShell 5.1 المخرجات بترميز UTF-16، وهو ترميز لا يدعمه logwinnow. استخدم Bash لتنفيذ هذه الأوامر أو احفظ السجلات بترميز UTF-8.

## سجلات JSON

</div>

```json
{"level":"INFO","message":"payment received","result":"ok","http":{"status":200}}
{"level":"INFO","message":"payment received","result":"declined","http":{"status":500}}
```

<div dir="rtl">

اكتب كائن JSON واحدًا في كل سطر. كرّر السطر الأول ثماني مرات في الملف المرجعي واكتب السطر الثاني مرة واحدة في ملف المقارنة. يعرض التقرير قيمتين جديدتين هما `http.status=500` و`result=declined`. راجع [قواعد حقول JSON](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#json-log-lines).

## القيود

- قد تحتوي التقارير على بيانات سرية. راجع كل تقرير قبل مشاركته.
- في السجلات النصية، يتحوّل رمزا حالة HTTP 200 و500 إلى `<NUM>`.
- قد يفسّر البرنامج قيمة مثل `123456B` على أنها معرّف بالنظام الست عشري.
- قد لا يكتشف البرنامج القيم الجديدة في الرسائل النادرة.
- قد تؤدي حقول JSON الاختيارية إلى إنشاء قوالب منفصلة.
- قد تتغيّر القوالب عند تغيير ترتيب الأسطر.

اطّلع على [جميع القيود](https://github.com/sekacorn/logwinnow/blob/main/docs/reference.md#limitations-and-possible-improvements).

## البناء والاختبار

للبناء والاختبار، اتّبع [التعليمات الواردة في ملف README بالإنجليزية](../../README.md#build-and-test).

## الترخيص

حقوق النشر محفوظة لعام 2026 لـ Sekacorn. راجع [ترخيص Apache 2.0](../../LICENSE) وملف [NOTICE](../../NOTICE).
يتضمّن البرنامج مكتبة nlohmann/json بموجب ترخيص MIT. راجع [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md).

</div>
