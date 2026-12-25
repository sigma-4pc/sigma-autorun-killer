Sigma AutoRun Killer 4.2.1

The first standalone release of Sigma AutoRun Killer with the new Sigma interface. It finds autorun.inf
files on USB drives and disks, shows the program each one would launch, and quarantines what you confirm
with a full undo record. Nothing is executed, nothing is permanently deleted, and there is no network code.

Fixed in 4.2.1
- The About button in the header did nothing: the About window was created with an old window-class
  name, so Windows refused to create it and the click failed silently. The class name now comes from
  one constant used by both the registration and the creation.
- The website icon now opens the tool page https://sigma-4pc.com/3321/sigma-autorun-killer in the
  default browser. The program still makes no network connection of its own.

What it does
- Scans the drives or the folder you pick and lists every autorun.inf it finds, grouped per drive.
- Shows the content that matters: open, shellexecute, icon and action, plus the exact program the file would
  launch on that drive.
- A risk level with its reason: the target is an executable, a script, hidden with system/hidden attributes,
  has a suspicious name, is missing, or the file has no target at all. A file being present is not proof of
  malware and the tool never claims it is.
- Quarantine moves the autorun.inf into a "Sigma AutoRun Quarantine" folder on the same drive, with one
  record file per item. A separate, explicit question then asks whether the linked program should be moved
  too; declining moves only the .inf.
- Quarantine all reviews every listed file one by one, each with its own confirmation.
- Undo quarantine moves the files back to their original paths from the records. A file that already exists
  at the original path is never overwritten.
- Reserve name creates an autorun.inf folder at the drive root with a marker file, so a new autorun.inf file
  cannot be created with that name; undoing it moves that folder into the quarantine area.
- Two languages, Arabic and English, one toggle in the header; the first run opens in English and the choice
  is remembered. Full right-to-left layout in Arabic with bidi isolation for paths.
- Official Sigma 4PC logo as the application icon, the header badge and the About window.

Safety
- Drive C: is never listed and never scanned as a whole; a folder on it can be scanned when chosen explicitly.
- Nothing is executed and no file contents are edited.
- Nothing is deleted permanently: quarantine and reservation-undo are moves, and an existing file is never
  overwritten.
- No internet access at all.

Requirements
- Windows 7 or newer, 32-bit or 64-bit: one single x86 executable, no installation and no runtime libraries.

Download
- Sigma-AutoRun-Killer-4.2.1.zip (executable, README, license)

Links
- Official page: https://sigma-4pc.com
- Facebook: https://www.facebook.com/sigma4pc

The executable is not code-signed, so SmartScreen may warn on first run: choose "More info", then
"Run anyway".

---

سيجما أوتوران كيلر 4.2.1

أول إصدار مستقل من سيجما أوتوران كيلر بالواجهة الجديدة. الأداة بتفحص الأقراص أو المجلد اللي تختاره، وتعرض
كل ملف autorun.inf، وتبيّن البرنامج اللي بيشغّله، وتحجر اللي توافق عليه مع سجل رجوع كامل. لا تشغّل أي ملف،
ولا تحذف أي ملف نهائيًا، وبدون أي اتصال بالإنترنت.

إصلاحات 4.2.1
- زر «حول» في الهيدر ما كان بيفتحش: نافذة حول كانت بتُنشأ باسم كلاس قديم، فويندوز كان بيرفض إنشائها
  والضغطة كانت بتمر بدون أي رسالة. الاسم بقى من ثابت واحد بيستخدمه التسجيل والإنشاء مع بعض.
- أيقونة الموقع بقت تفتح صفحة الأداة https://sigma-4pc.com/3321/sigma-autorun-killer في المتصفح
  الافتراضي. البرنامج نفسه لسه بدون أي اتصال شبكة.

الجديد في هذا الإصدار
- واجهة سيجما الجديدة: هيدر واحد فيه اللغة والأيقونات، وألوان الهوية (كحلي وذهبي)، واللوجو الرسمي أيقونة.
- لغتان: عربي وإنجليزي بزر تبديل في الهيدر، وأول تشغيل إنجليزي، والاختيار بيتحفظ. واجهة عربية كاملة من
  اليمين إلى اليسار مع عزل المسارات.
- كشف autorun.inf على كل الأقراص المحددة أو مجلد واحد، والنتائج مجمعة بعنوان لكل قرص.
- عرض محتوى الملف: open وshellexecute وicon وaction، وتحديد البرنامج المرتبط بمساره الكامل.
- تقييم خطورة (عالية/متوسطة/منخفضة) مع السبب، مع تنبيه صريح إن وجود الملف مش دليل فيروس.
- حجر مع سجل رجوع: نقل الملف لمجلد «Sigma AutoRun Quarantine» على القرص نفسه، وسؤال منفصل قبل نقل البرنامج
  المرتبط، والرجوع بيرجّع الملفات لمساراتها الأصلية بدون استبدال أي ملف موجود.
- «حجر الكل» بمراجعة كل ملف على حدة، و«حجز اسم autorun» لمنع إنشاء ملف جديد بالاسم نفسه، وإلغاء الحجز.
- القرص C: محمي دائمًا، وبدون أي حذف نهائي، وبدون شبكة.
- نسخة واحدة x86 تعمل على ويندوز 7 و8 و10 و11 (32 و64 بت)، بدون تثبيت.

التحميل: Sigma-AutoRun-Killer-4.2.1.zip (الملف التنفيذي + README + الترخيص).

ملاحظة: الملف غير موقّع رقميًا، فقد يظهر تحذير SmartScreen في أول تشغيل: اختر «More info» ثم «Run anyway».
