# Sigma AutoRun Killer

Finds `autorun.inf` files on the drives and folders you pick, shows the program each one would launch, and
moves what you confirm into a quarantine folder on the same drive with a full undo record.

A free utility from [Sigma 4PC](https://sigma-4pc.com).

- Official page: https://sigma-4pc.com/3321/sigma-autorun-killer
- Facebook: https://www.facebook.com/sigma4pc

![Sigma AutoRun Killer, Arabic interface](docs/screenshot-main.png)

## What it does

Windows reads `autorun.inf` from the root of a USB drive to decide what to launch when the drive is plugged
in. Malware uses the same file to start itself. This tool scans the drives or the folder you choose, lists
every `autorun.inf` it finds, shows what that file would run (`open`, `shellexecute`, `icon`, `action`),
points at the exact program on the drive, and gives each finding a risk level with the reason behind it.

It executes nothing, edits no file contents, and never deletes a file permanently: quarantine moves the file
into a `Sigma AutoRun Quarantine` folder on the same drive, with one record file per item, and Undo moves it
back to its original path. There is no network code at all.

- **Multi-drive selection:** a checkbox next to every drive or partition, "Select all" and "Clear all", and
  one scan across every ticked drive. Results are grouped under a heading per drive.
- **Folder scope:** "Select folder" adds a single folder as a row in the same list and scans it in the same
  run, for a folder on the system drive.
- **Review before acting:** the details panel shows the file path, the linked program, the raw `open` /
  `shellexecute` / `icon` / `action` values, and the risk with its reason. A file being present is not proof
  of malware, and the tool never calls it one.
- **Quarantine with a separate program question:** after the `autorun.inf` is moved, a second, separate
  question asks whether the linked program should be moved too. Declining moves only the `.inf`.
- **Quarantine all:** reviews every listed file one by one, each with its own confirmation.
- **Undo quarantine:** moves the quarantined files back to their original paths from the record files. A file
  that already exists at the original path is never overwritten.
- **Name reservation:** creates an `autorun.inf` folder at the drive root with a marker file, so a new
  `autorun.inf` file cannot be created with the same name. Undo reservation moves that folder into the
  quarantine area. It is a speed bump, not guaranteed immunity.
- **Two languages:** Arabic and English with one toggle in the header, every string from a single string
  table. The first run opens in English; after that the saved choice is restored.
- **Full right-to-left:** in Arabic the whole interface mirrors, with bidi isolation so paths are never
  reordered.
- **Full log:** every operation is timestamped, and "Save log" writes the results and the log to a UTF-8
  text file.
- **No installation:** one portable x86 executable that runs on 32-bit and 64-bit Windows 7 and newer.

![English interface](docs/screenshot-en.png)

## Safety rules the tool follows

- Drive C: is never listed and never scanned as a whole. A folder on it can be scanned when chosen explicitly.
- Nothing is executed, and no file content is ever edited.
- Nothing is deleted permanently: quarantine and reservation-undo are moves, and an existing file is never
  overwritten.
- No internet access, no background service, no driver.

## Requirements

- Windows 7 or newer, 32-bit or 64-bit (one single x86 build runs on both).
- No installation, no runtime libraries: one portable exe.

## Usage

1. Plug in the drive and run `Sigma-AutoRun-Killer-4.2.1.exe`.
2. Tick one or more drives (or press "Select all"), and press "Refresh" if you plugged a drive in after
   start. For a single folder, press "Select folder".
3. Press **Scan**. Every `autorun.inf` appears grouped per drive with its risk level.
4. Click a row to read the file: path, linked program, the raw values, and why the risk is what it is.
5. Select the row and press **Quarantine selected**, or press **Quarantine all** to review each file.
6. Answer the separate question about the linked program if it appears.
7. **Undo quarantine** moves the quarantined files back to their original paths.
8. **Reserve name** blocks a new `autorun.inf` from being created on the ticked drives; pressing it again
   removes the reservation.
9. The language button in the header switches between Arabic and English.

## Building from source

Windows: build with mingw-w64 (i686) and run `build.sh` from a shell that has it in `PATH`. The script
compiles `src/main.c`, compiles `src/app.rc` (icon, manifest, version info) and packs
`build/Sigma-AutoRun-Killer-<version>.exe` plus a zip with the executable, the README and the license.

Linux: the same script works with a mingw-w64 cross compiler or with `zig cc` (`ZIG=/path/to/zig`).

```
src/main.c          the whole program (Win32/C, one file)
src/app.rc          icon, manifest and VERSIONINFO
assets/sigma.ico    application icon and window icon
assets/logo160.dat  the header badge (GDI bitmap of the same logo)
docs/UI-SPEC.md     the interface specification (Arabic and English), one rule per section
docs/*.png          screenshots used in this README
tools/make_logo.py  turns the logo image into the icon and the GDI bitmap
```

---

## بالعربية

أداة مجانية تفحص ملفات `autorun.inf` على الفلاشات والأقراص، وتعرض البرنامج الذي يشغّله كل ملف، وتحجر ما
توافق عليه في مجلد `Sigma AutoRun Quarantine` على القرص نفسه، مع سجل رجوع لكل ملف.

- تعرض الأقراص المتصلة فقط، والقرص C: محمي دائمًا (يمكن فحص مجلد عليه عند اختياره صراحة).
- لا تشغّل أي ملف، ولا تعدّل محتوى أي ملف، ولا تحذف أي ملف نهائيًا: النقل إلى الحجر والرجوع منه نقل،
  والملف الموجود في المسار الأصلي لا يُستبدل أبدًا.
- سؤال منفصل وواضح قبل نقل البرنامج المرتبط بملف autorun.inf.
- حجز اسم autorun.inf ينشئ مجلدًا بالاسم في جذر القرص لمنع إنشاء ملف جديد بالاسم نفسه، وليس حماية مضمونة.
- لغتان: عربي وإنجليزي بزر تبديل في الهيدر، وواجهة عربية كاملة من اليمين إلى اليسار مع عزل المسارات.
- نسخة واحدة تعمل على ويندوز 7 و8 و10 و11 (32 و64 بت)، بدون تثبيت وبدون أي اتصال بالإنترنت.

الترخيص: استخدام حر، والتعديل أو إعادة توزيع نسخة معدّلة يحتاج إذنًا كتابيًا مسبقًا من سيجما 4 بي سي.
