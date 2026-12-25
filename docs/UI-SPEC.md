# مواصفات واجهة أدوات سيجما — Sigma Tools UI Spec

مرجع دائم لواجهة أدوات سيجما على ويندوز (Shortcut Virus Remover وAutoRun Killer، ثم أي أداة جديدة).
كل بند مكتوب بالعربي والإنجليزي، ومعه ملاحظة تنفيذية قصيرة توضح كيف طُبّق في الكود.

A permanent reference for the UI of Sigma's Windows tools (Shortcut Virus Remover first, then
AutoRun Virus Killer and any later tool). Every rule is written in Arabic and English with a short
implementation note describing how it is done in code.

- **النسخة / Version:** 1.1 — 2026-12-25
- **يُطبّق على / Applies to:** Sigma Shortcut Virus Remover 4.3.1+، Sigma AutoRun Killer 4.2.0+
- **الملفات المرجعية / Reference files:** `src/main.c` (Win32/C)، `src/app.rc`، `src/app.manifest`، `assets/sigma.ico`، `assets/logo160.dat`

---

## 1. واجهة بلغتين مع تبديل فوري / Two languages with instant switching

**عربي:** الواجهة عربية وإنجليزية، وبها زر تبديل واضح في الهيدر (يظهر اللغة الأخرى: «English» في الوضع العربي و«عربي» في الإنجليزي).
كل نص ظاهر للمستخدم يأتي من **جدول نصوص واحد** (مصفوفة `[id][lang]`)، ولا يوجد نص مكتوب مباشرة داخل الكود.
اختيار اللغة يُحفظ في `HKCU\Software\Sigma4PC\<ToolName>` تحت القيمة `Language` = `ar` أو `en`،
وأول تشغيل يفتح **إنجليزي**، وبعد كده يفتح على آخر اختيار محفوظ. التبديل يعيد ترجمة الواجهة والسجل معًا دون إعادة تشغيل.

**English:** The UI is Arabic and English with a clear toggle button that shows the *other* language
("English" while in Arabic, "عربي" while in English). Every user-visible string comes from **one
string table** (`[id][lang]` array); no literals inside the drawing/logic code. The choice is stored in
`HKCU\Software\Sigma4PC\<ToolName>`, value `Language` = `ar`/`en`. The **first run opens in English**
(no stored value); after that the app opens on the last saved choice.
Switching re-renders the whole UI **and the log** without a restart.

*Implementation:* `enum { S_* }` + `g_str[S_COUNT][2]` + `#define S(id) g_str[id][g_lang]`;
`LoadLanguage()` starts from `LANG_EN` and only switches to Arabic when the stored value is `ar`;
`SaveLanguage()`; `ApplyLanguage()` rebuilds texts, columns, layout and the log view.

---

## 2. RTL كامل / Full RTL

**عربي:** في الوضع العربي كل شيء من اليمين لليسار وليس النصوص فقط: شعار الهيدر على اليمين، العنوان والأزرار
تبدأ من اليمين، شريط الحالة والتذييل ينعكسان، شريط التقدّم يمتلئ من اليمين، وأعمدة الجدول بترتيب معكوس
(العمود الأول على اليمين). في الإنجليزي كل ذلك LTR.

**English:** In Arabic the whole window mirrors, not only the text: the header logo sits on the right,
titles and buttons start from the right, the status bar and footer mirror, the progress bar fills from
the right, and table columns are reversed so the first column is on the right. In English everything is LTR.

*Implementation:* no `WS_EX_LAYOUTRTL`; instead `Layout()` and `PaintMain()` use an `ISRTL` flag:
button placement walks from the leading edge, `SectionLabel()` puts the gold bar on the leading edge,
`ListView_SetColumnOrderArray()` gets `{3,2,1,0}` in Arabic and `{0,1,2,3}` in English, and every
`DrawText` call uses `TALIGN` = `DT_RIGHT|DT_RTLREADING` (Arabic) or `DT_LEFT` (English).

### 2.1 عرض المسارات (bidi isolation) / Paths in both directions

**عربي:** المسارات وأسماء الملفات لاتينية، فتُعرض داخل علامتي عزل `U+200E` (LRM) في الوضع العربي حتى لا
يقلبها الاتجاه، وفي الإنجليزي تُعرض كما هي. المسار الكامل يظهر دائمًا في جدول النتائج وفي السجل.

**English:** Paths are Latin, so in Arabic they are wrapped in `U+200E` (LRM) isolation marks so bidi
cannot reorder them; in English they are drawn as-is. The full path always appears in the results table
and in the log.

*Implementation:* `WrapLtr()` is applied to the results path column, the drive column, the scope line,
the restore confirmation and every log line that carries a path.

### 2.2 الأقواس وعلامات الترقيم / Parentheses and punctuation

**عربي:** لا تُخلط لغتان داخل نص واحد، فالأقواس والفواصل تظهر في اتجاهها الصحيح تلقائيًا. أي نص مختلط
(مسار داخل جملة عربية) يُعزل كما في 2.1.

**English:** Two languages are never mixed inside one string, so parentheses and separators always read
correctly. Any mixed content (a path inside an Arabic sentence) is isolated as in 2.1.

---

## 3. كل زر وعنوان بلغة واحدة / Single-language labels

**عربي:** كل زر وعنوان قسم ورأس عمود بلغة واحدة فقط. ممنوع تمامًا «فحص (Scan)» أو «فحص — Scan».
الأزرار في العربي: تحديث، تحديد مجلد، مسح النطاق، فحص، استعادة، تراجع، حفظ السجل، حذف الاختصارات المتبقية، حول.
وفي الإنجليزي: Refresh, Select folder, Clear scope, Scan, Restore, Undo, Save log, Delete leftover shortcuts, About.

**English:** Every button, section title and column header is in one language only. Dual forms such as
"فحص (Scan)" or "فحص — Scan" are forbidden.

*Implementation:* all labels are single strings in the table; `S_BTN_*`, `S_SEC_*`, `S_COL_*`.

---

## 4. هوية سيجما / Sigma identity

**عربي:** كحلي غامق (`#0B1F3A` → `#163662`) + ذهبي (`#D4AF37`) على خلفية فاتحة (`#F4F6FA`)، وبطاقات بيضاء
بحدود رقيقة. اللوجو الرسمي (Sigma 4PC) هو أيقونة الـexe وأيقونة النافذة، ويظهر في الهيدر داخل شارة بيضاء
مستديرة بحدود ذهبية، وفي نافذة «حول». لا يوجد أي شعار مرسوم بالكود.

**English:** Deep navy + gold on a light background with white cards and thin borders. The official
Sigma 4PC logo is the exe icon and the window icon, and appears in the header inside a white rounded
badge with a gold border, and in the About window. No code-drawn logo.

*Implementation:* `assets/sigma.ico` (16–256 px, transparent) in `app.rc`; `assets/logo160.dat`
(160×160 BGRA, white background) as `RCDATA 100`, drawn with `StretchDIBits` + `HALFTONE`.

---

## 5. نطاق الفحص / Scan scope

**عربي:** المصدر إما قرص/قسم من قائمة الأقراص المتصلة، أو مجلد محدد بزر «تحديد مجلد» (مجلد الاختيار
`IFileDialog` مع `FOS_PICKFOLDERS`، وبديل `SHBrowseForFolder`). المسار المختار يظهر في سطر النطاق،
وزر «مسح النطاق» يرجع للقرص الكامل بضغطة واحدة. اختيار قرص آخر يمسح النطاق تلقائيًا.

**English:** The scope is either a drive/partition from the connected-drive list, or a folder chosen with
"Select folder" (`IFileDialog` + `FOS_PICKFOLDERS`, fallback `SHBrowseForFolder`). The chosen path is shown
in the scope line, and "Clear scope" returns to the whole drive in one click. Picking another drive clears
the scope automatically.

*Implementation:* `g_scope[]` (empty = whole drive), `PickFolder()`, `L_SCOPE` / `L_SCOPE_ALL` log lines.

---

## 6. حذف الاختصارات المتبقية / Delete leftover shortcuts

**عربي:** زر منفصل يعمل فقط بعد تنفيذ استعادة (يكون معطّلًا قبلها). يُقيَّم كل ملف `.lnk` داخل النطاق:
يُحذف فقط إذا كان الملف أو المجلد الأصلي بنفس الاسم (بدون `.lnk`) موجودًا **وظاهرًا** بعد الاستعادة.
أي اختصار هدفه غير موجود أو أصله ما زال مخفيًا **لا يُلمس** ويُسجَّل كـ«اتركه» مع السبب.
الحذف إلى **سلة المحذوفات** عبر `SHFileOperation` مع `FOF_ALLOWUNDO` (ليس حذفًا نهائيًا)، بعد رسالة تأكيد
فيها العدد بالضبط، ويُسجَّل: عدد ما نُقل، وعدد ما تُرك وسببه.

**English:** A separate button, disabled until a restore has run. Every `.lnk` inside the scope is
evaluated: it is removed only when the original file or folder with the same name (without `.lnk`) exists
**and is visible** after the restore. A shortcut whose target is missing, or whose original is still
hidden, is **never touched** and is logged as "left alone" with the reason. Removal goes to the
**Recycle Bin** via `SHFileOperation` + `FOF_ALLOWUNDO`, after a confirmation showing the exact count,
and the log records how many were moved and how many were left and why.

*Implementation:* `DeleteLeftoverShortcuts()`, `CollectLeftoverLnk()`, `IsVisibleEntry()`,
`S_CONFIRM_DEL_FMT`, log ids `L_LNK_DEL`, `L_LNK_KEEP_MISSING`, `L_LNK_KEEP_PENDING`, `L_DEL_DONE`.

---

## 7. الأمان / Safety

**عربي:** قرص النظام `C:` مستبعد نهائيًا كقرص (لا يظهر في القائمة ولا يمكن فحصه كاملًا)، لكن يجوز فحص
**مجلد** عليه عند اختياره صراحةً. التعديل الوحيد المسموح هو سمات `hidden/system` (استعادة) أو نقل اختصارات
مؤهلة إلى سلة المحذوفات؛ لا حذف نهائي ولا تعديل لمحتوى الملفات. لا يوجد أي كود شبكي.

**English:** The system volume `C:` is excluded as a drive (never listed, never scanned as a whole), but a
**folder** on it may be scanned when explicitly chosen. The only allowed changes are the
`hidden/system` attributes (restore) and moving eligible shortcuts to the Recycle Bin; no permanent
deletion, no file-content edits, and no network code at all.

*Implementation:* `RefreshDrives()` filters `C:`; `StartScan()` refuses a whole-`C:` root; the import
table contains no `ws2_32`/`wininet`/`urlmon` and no `DeleteFileW`/`RemoveDirectoryW`.

---

## 8. نسخة واحدة x86 / Single x86 build

**عربي:** نسخة واحدة 32-بت تعمل على ويندوز 32 و64 بت، ملف exe واحد محمول بدون تثبيت ولا مكتبات مصاحبة،
والموارد (الأيقونة واللوجو والمانيفست) مدمجة داخله.

**English:** One 32-bit build that runs on 32- and 64-bit Windows, a single portable exe with no
installer and no side libraries, with all resources (icon, logo, manifest) embedded.

*Implementation:* `build.sh` builds `i686-w64-mingw32` only; `-static`; no DLL dependencies beyond the
Windows system DLLs.

---

## 9. توافق ويندوز 7+ / Windows 7+ compatibility

**عربي:** البناء يستخدم msvcrt (وليس UCRT) ليعمل على ويندوز 7 دون تحديثات إضافية، مع مانيفست
comctl32 v6 + DPI aware، و VERSIONINFO كامل (اسم المنتج، الإصدار، الشركة، حقوق النشر).

**English:** The build uses msvcrt (not UCRT) so it runs on Windows 7 without extra updates, plus a
comctl32 v6 + DPI-aware manifest and a complete VERSIONINFO block.

*Implementation:* mingw-w64 i686 toolchain; `src/app.manifest`; `src/app.rc`.

---

## 10. الترخيص / License

**عربي:** الاستخدام مجاني لأي شخص، والتعديل أو إعادة توزيع نسخة معدّلة يحتاج إذنًا كتابيًا مسبقًا من صاحب
المشروع (source-available، بدون مشتقات بدون إذن). النص الكامل في `LICENSE.txt` بالعربي والإنجليزي.

**English:** Free for anyone to use; modifying or redistributing a modified version requires prior written
permission from the project owner (source-available, no derivatives without permission). Full text in
`LICENSE.txt` in both languages.

---

## 11. الروابط داخل البرنامج / In-app links

**عربي:** «الموقع الرسمي» يفتح صفحة البرنامج على سيجما، و«صفحة الفيسبوك» تفتح صفحة سيجما، ويُفتحان في
المتصفح الافتراضي (`ShellExecuteW`). مكانها في نافذة «حول» كنص، وفي الهيدر كأيقونات (البند 12).

**English:** "Official website" opens the tool's page on Sigma; "Facebook page" opens Sigma's page. Both open
in the default browser via `ShellExecuteW`. They appear as text in About and as icons in the header (rule 12).

*Implementation:* `URL_SITE`, `URL_FB`, `OpenUrl()`, buttons `ID_LINK_SITE` / `ID_LINK_FB`.

---

## 12. مجموعة الهيدر: اللغة والأيقونات / Header cluster: language and icons

**عربي:**
- كل ما ليس جزءًا من محتوى النافذة يُوضع في الهيدر: زر اللغة + أيقونة الموقع + أيقونة الفيسبوك + أيقونة «حول».
  لا روابط نصية ولا زر لغة في شريط الحالة؛ شريط الحالة للسطر التعريفي والعدّادات وشريط التقدّم فقط.
- صف واحد على نفس الارتفاع (30 بكسل عند 96 DPI)، بمسافات متساوية (7 بكسل)، في الزاوية المقابلة للوجو:
  شمالًا في العربي ويمينًا في الإنجليزي. الترتيب ينعكس مع الاتجاه (زر اللغة هو الأقرب لحافة النافذة في الوضعين).
- الأيقونات مرسومة بالكود بالكامل (`DrawHdrIcon`) بلا ملفات صور: كرة أرضية للموقع، مربّع بحرف f للفيسبوك،
  دائرة بحرف i لـ«حول». لون فاتح على الكحلي، وذهبي عند المرور.
- زر اللغة زر نصّي صغير بنفس المقاس والحدّ، يعرض اللغة الأخرى دائمًا («English» في العربي و«عربي» في الإنجليزي).
- كل عنصر: مؤشر يد عند المرور، تلميح بلغة الواجهة الحالية («الموقع الرسمي» / «صفحة الفيسبوك» / «حول» /
  «تبديل اللغة»)، وخلفية الزر تُطلى بتدرّج الهيدر نفسه (`FillHeaderAt`) حتى لا يظهر مستطيل مختلف اللون.
- شريط الحالة في الوضعين: عدّاد الحالة في سطر، والسطر التعريفي (السمات فقط / حماية C: / بدون إنترنت) تحته.

**English:**
- Everything that is not window content lives in the header: language button + website icon + Facebook icon +
  About icon. No text links and no language button in the status bar; the status bar carries only the status
  line, the counters and the progress bar.
- One row at the same height (30 px at 96 DPI), even 7 px gaps, in the corner opposite the logo: left in
  Arabic, right in English. The order mirrors with the direction (the language button is nearest the window
  edge in both modes).
- Icons are drawn entirely in code (`DrawHdrIcon`), no image files: globe for the website, a tile with an f for
  Facebook, a ring with an i for About. Light on navy, gold on hover.
- The language button is a small text button with the same size and border, always showing the other language
  ("English" in Arabic, "عربي" in English).
- Every item: hand cursor on hover, a tooltip in the current interface language ("Official website" /
  "Facebook page" / "About" / "Switch language"), and the button background painted with the header gradient
  (`FillHeaderAt`) so no differently coloured rectangle shows.
- Status bar in both modes: the status counters on one line, the safety line (attributes only / C: protected /
  no internet) under it.

*Implementation:* `MakeIconButton()`, `DrawHdrIcon()`, `FillHeaderAt()`, `TipSet()`, `g_tip`,
`Layout()` header block, strings `S_LINK_SITE` / `S_LINK_FB` / `S_LINK_ABOUT` / `S_TIP_LANG`.

---

## 13. السجل / Log

**عربي:** كل عملية تُسجَّل بالتوقيت: بدء الفحص، نتيجته، الاستعادة، التراجع، حذف الاختصارات وما تُرك وسببه،
فتح الروابط، تغيير اللغة. السجل يُعرض كاملًا، ويُعاد ترجمته عند تبديل اللغة، ويُحفظ في ملف UTF-8 (مع BOM)
بأمر «حفظ السجل» مع قائمة النتائج وحالاتها.

**English:** Every operation is logged with a timestamp: scan start/result, restore, undo, shortcut cleanup
and what was left and why, opening links, language switch. The log is shown in full, re-rendered when the
language changes, and saved as a UTF-8 (BOM) file by "Save log" together with the result list and states.

*Implementation:* `LogRec` (id + up to 2 strings + 4 numbers + time) in `g_log[]`; `RenderLog()` renders
per language; `SaveLogFile()` writes the UTF-8 file.

---

## 14. تعدد الأقراص / Multi-drive selection

**عربي:**
- كل قرص أو قسم في القائمة له مربع اختيار (ListView checkboxes أصلية)، والصف المعلّم يُلوَّن بلون خفيف
  (خلفية ذهبية فاتحة) حتى يبان من نظرة.
- أكثر من قرص يُعلَّم في نفس الوقت؛ زرّا «تحديد الكل» و«إلغاء الكل» في نفس صف «تحديث» و«تحديد مجلد».
- بند المجلد المختار يظهر في نفس القائمة بمربع اختيار خاص، ويُفحص مع الأقراص في نفس الجولة.
- الفحص يجمع كل المعلّم في جولة واحدة؛ النتائج تُعرض مجمّعة: صف عنوان لكل مصدر (غامق على شريط فاتح)
  نصّه «<المسار> — <عدد>»، ثم عناصره تحته. العدّاد الكلي (النتائج) في شريط الحالة.
- زر «فحص» معطّل لو مفيش أي قرص معلّم، وسطر النطاق يقول «لم يتم تحديد قرص» والتلميح في شريط الحالة
  يشرح المطلوب.
- الاستعادة والتراجع يعملان على كل النتائج، وحذف الاختصارات المتبقية يمر على كل الجذور التي فُحصت،
  بعملية سلة محذوفات واحدة لكل قرص (السلة لكل قرص على حدة).
- الترتيب ينعكس مع RTL: مجموعة الأزرار وأعمدة الجدول ومربعات الاختيار تتبع اتجاه الواجهة.

**English:**
- Every drive or partition row carries a native ListView checkbox, and a ticked row is tinted (light gold)
  so its state reads at a glance.
- Several drives can be ticked at once; "Select all" and "Clear all" sit in the same row as Refresh and
  Select folder.
- The chosen folder appears as a row in the same list with its own checkbox and is scanned in the same run.
- One scan covers every ticked source; results are grouped with a bold header row per source
  ("<path> — <count>") followed by its items, and the total stays in the status bar.
- Scan is disabled while nothing is ticked; the scope line reads "No drive selected" and the status bar
  hint explains what to do.
- Restore and Undo cover every result; the shortcut cleanup walks every scanned root and issues one Recycle
  Bin operation per volume (the bin is per volume).
- The order mirrors with RTL: the button groups, the table columns and the checkboxes follow the interface
  direction.

*Implementation:* `Drive.checked`, `g_scopeOn`, `g_scanRoots[]`, `SelCount()`, `HasSelection()`,
`RebuildRows()`, `RowItem()`, `RowSrc()`, `CountText()`, `LVS_EX_CHECKBOXES`, `ID_BTN_SELALL` /
`ID_BTN_SELNONE`, strings `S_BTN_SELALL` / `S_BTN_SELNONE` / `S_SRC_HDR_FMT` / `S_SCOPE_ROW_FMT`.

---

## قائمة تحقق سريعة قبل التسليم / Pre-delivery checklist

1. لا نص مكتوب خارج جدول النصوص / No literal strings outside the table.
2. كل زر وعنوان بلغة واحدة / Every label in one language only.
3. تبديل اللغة يعيد رسم كل شيء (واجهة + سجل + أعمدة + تلميحات الهيدر) / Language switch redraws everything,
   header tooltips included.
4. الوضع العربي RTL كامل والمسارات معزولة / Full RTL and isolated paths.
5. القرص `C:` غير قابل للفحص كقرص / `C:` cannot be scanned as a drive.
6. لا دوال حذف نهائي ولا شبكة في الـimports / No permanent-delete or network imports.
7. الأيقونة واللوجو والمانيفست مدمجة / Icon, logo and manifest embedded.
8. اختبار تحت Wine في اللغتين قبل التسليم / Tested under Wine in both languages.
9. `README.md` محدّث بنفس الميزات / README updated with the same features.
10. تعدد الأقراص: مربعات اختيار + «تحديد الكل»/«إلغاء الكل» + نتائج مجمّعة بعنوان لكل قرص / Multi-select:
    checkboxes, Select all/Clear all, results grouped under a heading per drive.
