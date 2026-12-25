/* Sigma AutoRun Killer 1.0.0 - Sigma 4PC
   https://sigma-4pc.com
   Finds autorun.inf files on the drives and folders you pick, shows the program
   each one would launch, and moves what you confirm into a quarantine folder on
   the same drive with a full undo record. Nothing is ever executed, nothing is
   permanently deleted, and there is no network code. The Windows system volume
   (C:) is never scanned as a whole.
   Arabic / English interface, switchable at run time. */

#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef WINVER
#define WINVER 0x0601
#endif
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#define APP_NAME    L"Sigma AutoRun Killer"
#define APP_VERSION L"4.2.0"
#define URL_SITE    L"https://sigma-4pc.com"
#define URL_FB      L"https://www.facebook.com/sigma4pc"
#define REG_KEY     L"Software\\Sigma4PC\\AutoRunKiller"
#define REG_VALUE   L"Language"

/* quarantine layout: <drive root>\Sigma AutoRun Quarantine\run-<date>-<time>\ */
#define QDIR_NAME   L"Sigma AutoRun Quarantine"
#define QMARK_NAME  L"sigma-autorun-reservation.txt"
#define QREC_SUFFIX L".sigma-autorun-record"
#define QSAMP_SUFFIX L".sample.quarantine"

/* ---- palette (Sigma identity: deep navy + gold, light background) ---- */
#define C_NAVY    RGB(11, 31, 58)
#define C_NAVY2   RGB(22, 54, 98)
#define C_GOLD    RGB(212, 175, 55)
#define C_GOLD_D  RGB(176, 141, 32)
#define C_GOLD_L  RGB(243, 214, 116)
#define C_BG      RGB(244, 246, 250)
#define C_CARD    RGB(255, 255, 255)
#define C_LINE    RGB(212, 220, 232)
#define C_TEXT    RGB(26, 38, 56)
#define C_MUTED   RGB(106, 120, 141)
#define C_GREEN   RGB(20, 135, 88)
#define C_ORANGE  RGB(178, 116, 20)
#define C_RED     RGB(180, 52, 52)
#define C_WHITE   RGB(255, 255, 255)

enum {
  ID_LV_DRIVES = 100, ID_LV_RESULTS, ID_LB_LOG,
  ID_BTN_REFRESH, ID_BTN_SCAN, ID_BTN_RESTORE, ID_BTN_UNDO, ID_BTN_SAVE, ID_BTN_LANG,
  ID_BTN_FOLDER, ID_BTN_CLEAR, ID_BTN_DEL, ID_BTN_SELALL, ID_BTN_SELNONE, ID_BTN_IMM,
  ID_LINK_SITE, ID_LINK_FB, ID_LINK_ABOUT,
  ID_ABOUT_CLOSE
};

#define WM_APP_DONE (WM_APP + 2)
#define MAX_ROOTS 12

enum { LANG_AR = 0, LANG_EN = 1 };
enum { RISK_LOW = 0, RISK_MED = 1, RISK_HIGH = 2 };
enum { ST_PENDING = 0, ST_QUARANTINED = 1, ST_FAILED = 2 };

/* ---- string table: every user-visible text lives here ---- */
enum {
  S_SUBTITLE = 0, S_VERSION_FMT,
  S_SEC_DRIVES, S_SEC_RESULTS_FMT, S_SEC_LOG, S_SEC_DETAILS,
  S_BTN_REFRESH, S_BTN_SCAN, S_BTN_STOP, S_BTN_RESTORE, S_BTN_UNDO, S_BTN_SAVE,
  S_LINK_SITE, S_LINK_FB, S_LINK_ABOUT, S_LANG_SWITCH,
  S_BTN_FOLDER, S_BTN_CLEAR, S_SCOPE_FMT, S_SCOPE_DRIVE, S_FOLDER_TITLE,
  S_BTN_DEL, S_BTN_IMM, S_BTN_UNIMM,
  S_COL_DRIVE, S_COL_TYPE, S_COL_FREE, S_COL_CAP, S_COL_HASH, S_COL_PATH,
  S_COL_STATUS, S_COL_RISK,
  S_DT_REMOVABLE, S_DT_FIXED, S_DT_OTHER,
  S_K_LOW, S_K_MED, S_K_HIGH,
  S_ST_PENDING, S_ST_RESTORED, S_ST_FAILED, S_ST_UNDONE,
  S_HINT_IDLE, S_STATUS_FMT, S_SAFETY,
  S_MSG_NODRIVE, S_MSG_NODRIVES,
  S_SAVE_TITLE, S_SAVE_FILTER, S_SAVE_FAIL,
  S_ABOUT_TITLE, S_ABOUT_DESC, S_ABOUT_BULLETS, S_ABOUT_CLOSE, S_ABOUT_COPY,
  S_LOG_DATE_FMT, S_LOG_SEP, S_TIP_LANG,
  S_BTN_SELALL, S_BTN_SELNONE, S_SCOPE_ROW_FMT, S_SRC_HDR_FMT, S_SCOPE_NONE,
  S_SCOPE_MIX_FMT, S_HINT_NOSEL, S_MSG_NOSEL,
  S_U_RES_ONE, S_U_RES_TWO, S_U_RES_FEW, S_U_RES_MANY,
  S_U_DRV_ONE, S_U_DRV_TWO, S_U_DRV_FEW, S_U_DRV_MANY,
  S_DET_HINT, S_DET_FILE_FMT, S_DET_PROG_FMT, S_DET_NONE, S_DET_RISK_FMT,
  S_DET_SRC_LABEL,
  S_R_EXE, S_R_MISSING, S_R_HIDDEN, S_R_NAME, S_R_NONE, S_R_SHELL, S_R_SCRIPT,
  S_CQ_FMT, S_CQ_ALL_FMT, S_CU_FMT, S_CI_FMT, S_CUI_FMT,
  S_CP_TITLE, S_CP_TEXT,
  S_MSG_NOQ, S_MSG_NOITEM, S_MSG_NORES,
  S_NOTE_QUAR, S_NOTE_IMM, S_NOTE_NOEXEC,
  S_COUNT
};

static const WCHAR *const g_str[][2] = {
  { L"يفحص ملفات autorun.inf ويعرض البرنامج المرتبط ويحجر ما توافق عليه مع سجل رجوع كامل",
    L"Finds autorun.inf files, shows the linked program and quarantines what you confirm with a full undo record" },
  { L"الإصدار %ls", L"Version %ls" },
  { L"الأقراص المتصلة", L"Connected drives" },
  { L"النتائج — %d", L"Results — %d" },
  { L"السجل", L"Log" },
  { L"تفاصيل الملف المحدد", L"Selected file details" },
  { L"تحديث", L"Refresh" },
  { L"فحص", L"Scan" },
  { L"إيقاف", L"Stop" },
  { L"حجر المحدد", L"Quarantine selected" },
  { L"رجوع من الحجر", L"Undo quarantine" },
  { L"حفظ السجل", L"Save log" },
  { L"الموقع الرسمي", L"Official website" },
  { L"صفحة الفيسبوك", L"Facebook page" },
  { L"حول", L"About" },
  { L"English", L"عربي" },
  { L"تحديد مجلد", L"Select folder" },
  { L"مسح النطاق", L"Clear scope" },
  { L"نطاق الفحص: %ls", L"Scan scope: %ls" },
  { L"نطاق الفحص: القرص كامل (%ls)", L"Scan scope: whole drive (%ls)" },
  { L"اختر مجلدًا لفحصه", L"Select a folder to scan" },
  { L"حجر الكل", L"Quarantine all" },
  { L"حجز الاسم", L"Reserve name" },
  { L"إلغاء الحجز", L"Undo reservation" },
  { L"القرص", L"Drive" },
  { L"النوع", L"Type" },
  { L"المتاح", L"Free" },
  { L"السعة", L"Capacity" },
  { L"#", L"#" },
  { L"المسار", L"Path" },
  { L"الحالة", L"Status" },
  { L"الخطورة", L"Risk" },
  { L"فلاشة / قابلة للإزالة", L"Removable / USB" },
  { L"قرص ثابت", L"Fixed disk" },
  { L"قرص", L"Disk" },
  { L"منخفضة", L"Low" },
  { L"متوسطة", L"Medium" },
  { L"عالية", L"High" },
  { L"بانتظار المراجعة", L"Pending review" },
  { L"تم الحجر", L"Quarantined" },
  { L"فشل", L"Failed" },
  { L"تم الرجوع", L"Restored" },
  { L"علّم قرصًا واحدًا أو أكثر من القائمة (أو مجلدًا) ثم اضغط «فحص».",
    L"Tick one or more drives in the list (or a folder), then press Scan." },
  { L"تم فحص %ld عنصر · ملفات autorun.inf: %d · محجور: %ld · فشل: %ld",
    L"Scanned %ld items · autorun.inf files: %d · quarantined: %ld · failed: %ld" },
  { L"لا يتم تشغيل أي ملف  ·  لا حذف نهائي لأي ملف  ·  القرص C: محمي دائمًا  ·  بدون أي اتصال بالإنترنت",
    L"Nothing is ever executed  ·  nothing is permanently deleted  ·  Drive C: is always protected  ·  No internet access" },
  { L"اختر قرصًا من القائمة أولًا.\nوصّل الفلاشة أو القرص ثم اضغط تحديث (Refresh).",
    L"Pick a drive from the list first.\nPlug in the USB stick or disk, then press Refresh." },
  { L"لم يتم العثور على أقراص متصلة.\nوصّل الفلاشة أو القرص ثم اضغط تحديث (Refresh).",
    L"No connected drives found.\nPlug in the USB stick or disk, then press Refresh." },
  { L"حفظ السجل", L"Save log" },
  { L"ملف نصي (*.txt)\0*.txt\0كل الملفات\0*.*\0", L"Text file (*.txt)\0*.txt\0All files\0*.*\0" },
  { L"تعذر حفظ الملف. تحقق من المسار والصلاحيات.",
    L"Could not save the file. Check the path and permissions." },
  { L"حول البرنامج", L"About" },
  { L"أداة مجانية تفحص ملفات autorun.inf على الفلاشات والأقراص، وتوضح البرنامج الذي يشغّله كل ملف، وتحجر ما توافق عليه مع إمكانية الرجوع.",
    L"A free tool that inspects autorun.inf files on USB drives and disks, shows the program each one launches, and quarantines what you confirm, with a full undo." },
  { L"• تعمل على ويندوز 7 و8 و10 و11 (32 و64 بت)\n"
    L"• تعرض الأقراص المتصلة فقط، والقرص C: محمي دائمًا\n"
    L"• لا تشغّل أي ملف ولا تحذف أي ملف نهائيًا: النقل إلى مجلد حجر مع سجل رجوع\n"
    L"• سؤال منفصل قبل نقل البرنامج المرتبط بأي ملف autorun.inf\n"
    L"• حجز اسم autorun.inf لمنع إنشاء ملف جديد بالاسم نفسه\n"
    L"• بدون أي اتصال بالإنترنت",
    L"• Runs on Windows 7, 8, 10 and 11 (32 and 64-bit)\n"
    L"• Lists connected drives only; drive C: is always protected\n"
    L"• Executes nothing and never deletes a file: it moves to quarantine with an undo record\n"
    L"• A separate question before the program linked to an autorun.inf is moved\n"
    L"• Reserves the autorun.inf name so a new file cannot be created\n"
    L"• No internet access at all" },
  { L"إغلاق", L"Close" },
  { L"© 2026 Sigma 4PC  —  sigma-4pc.com", L"© 2026 Sigma 4PC  —  sigma-4pc.com" },
  { L"التاريخ: %04d-%02d-%02d %02d:%02d", L"Date: %04d-%02d-%02d %02d:%02d" },
  { L"--- Log ---", L"--- Log ---" },
  { L"تبديل اللغة", L"Switch language" },
  { L"تحديد الكل", L"Select all" },
  { L"إلغاء الكل", L"Clear all" },
  { L"مجلد: %ls", L"Folder: %ls" },
  { L"%ls — %ls", L"%ls — %ls" },
  { L"لم يتم تحديد قرص", L"No drive selected" },
  { L"نطاق الفحص: %ls + %ls", L"Scan scope: %ls + %ls" },
  { L"علّم قرصًا واحدًا أو أكثر من القائمة (أو مجلدًا) ثم اضغط «فحص».",
    L"Tick one or more drives in the list (or a folder), then press Scan." },
  { L"علّم قرصًا واحدًا على الأقل من القائمة قبل الفحص.",
    L"Tick at least one drive in the list before scanning." },
  { L"نتيجة واحدة", L"1 result" },
  { L"نتيجتان", L"2 results" },
  { L"%d نتائج", L"%d results" },
  { L"%d نتيجة", L"%d results" },
  { L"قرص واحد", L"1 drive" },
  { L"قرصان", L"2 drives" },
  { L"%d أقراص", L"%d drives" },
  { L"%d قرص", L"%d drives" },
  { L"اضغط على سطر في النتائج لعرض محتوى autorun.inf والبرنامج المرتبط.",
    L"Click a row in the results to see the autorun.inf content and the linked program." },
  { L"الملف: %ls", L"File: %ls" },
  { L"البرنامج المرتبط: %ls", L"Linked program: %ls" },
  { L"(لا يوجد برنامج مرتبط)", L"(no linked program)" },
  { L"الخطورة: %ls — %ls", L"Risk: %ls — %ls" },
  { L"مصدر الفحص: %ls", L"Scan source: %ls" },
  { L"الهدف ملف تنفيذي قابل للتشغيل", L"the target is an executable file" },
  { L"الهدف غير موجود على القرص", L"the target does not exist on the drive" },
  { L"الهدف متخفي بسمات hidden/system", L"the target is hidden with hidden/system attributes" },
  { L"اسم الهدف مشبوه", L"the target name looks suspicious" },
  { L"لا يوجد هدف في الملف", L"the file has no target" },
  { L"يستخدم shellexecute بدل open", L"it uses shellexecute instead of open" },
  { L"الهدف سكربت (bat/cmd/vbs/js/ps1)", L"the target is a script (bat/cmd/vbs/js/ps1)" },
  { L"سيتم نقل %d ملف autorun.inf إلى مجلد الحجر، مع سجل رجوع لكل ملف.\nلا يتم تشغيل أي ملف، ولا حذف أي شيء نهائيًا.\n\nمتابعة؟",
    L"%d autorun.inf files will be moved to the quarantine folder, with an undo record for each one.\nNothing is executed and nothing is permanently deleted.\n\nContinue?" },
  { L"سيتم مراجعة %d ملف autorun.inf واحدًا بعد الآخر، وتأكيد كل ملف على حدة.\nأي ملف ترفضه يبقى كما هو.\n\nمتابعة؟",
    L"%d autorun.inf files will be reviewed one by one, and each one confirmed separately.\nAnything you decline stays untouched.\n\nContinue?" },
  { L"سيتم إرجاع الملفات المحجورة إلى مساراتها الأصلية.\nالملفات الموجودة في المسار الأصلي لا تُستبدل أبدًا.\n\nمتابعة؟",
    L"Quarantined files will be moved back to their original paths.\nA file that already exists at the original path is never overwritten.\n\nContinue?" },
  { L"سيتم إنشاء مجلد باسم autorun.inf في جذر القرص %ls مع ملف تعريفي، لمنع إنشاء ملف autorun.inf جديد بالاسم نفسه.\nهذا لا يوقف عدوى تعمل بالفعل، ولا يُنشئ أو يستبدل أي ملف موجود.\n\nمتابعة؟",
    L"A folder named autorun.inf with a marker file will be created at the root of drive %ls, so a new autorun.inf file cannot be created with the same name.\nThis does not stop an infection that is already running, and it never creates or replaces an existing file.\n\nContinue?" },
  { L"سيتم إلغاء حجز اسم autorun.inf من الأقراص المحددة، بإزالة مجلد الحجز الذي أنشأه البرنامج فقط (الذي يحتوي على ملف التعريف وحده).\nأي محتوى آخر لا يُلمس.\n\nمتابعة؟",
    L"The autorun.inf name reservation will be removed from the selected drives, by deleting only the reservation folder this program created (the one that holds nothing but its marker file).\nAny other content is never touched.\n\nContinue?" },
  { L"سؤال منفصل: نقل البرنامج المرتبط؟", L"Separate question: move the linked program?" },
  { L"ملف autorun.inf هذا يشغّل برنامجًا موجودًا على القرص:\n%ls\n\nهل تريد نقل هذا البرنامج إلى الحجر أيضًا؟\n"
    L"البرنامج لم يُصنَّف كفيروس، وقد يكون برنامجًا شرعيًا. اختيار «لا» ينقل ملف autorun.inf فقط، ولا يشغّل أي شيء.\n\nمتابعة؟",
    L"This autorun.inf launches a program that exists on the drive:\n%ls\n\nDo you also want to move that program to quarantine?\n"
    L"The program has not been classified as malware and may be legitimate software. Choosing No moves only the autorun.inf and executes nothing.\n\nContinue?" },
  { L"لا توجد ملفات محجورة في الأقراص المحددة.",
    L"No quarantined files were found on the selected drives." },
  { L"لا توجد ملفات autorun.inf محددة. افحص أولًا ثم حدد ما تريد حجره.",
    L"No autorun.inf rows are selected. Scan first, then select what you want to quarantine." },
  { L"لم يتم العثور على ملف autorun.inf في النطاق المحدد. هذا ليس شهادة نظافة: قد توجد برامج ضارة أخرى.",
    L"No autorun.inf file was found in the selected scope. This is not a clean bill of health: other malware may still exist." },
  { L"الحجر ينقل الملف إلى مجلد «Sigma AutoRun Quarantine» على القرص نفسه، مع ملف سجل لكل ملف. الرجوع يستخدم هذا السجل.",
    L"Quarantine moves the file into a \"Sigma AutoRun Quarantine\" folder on the same drive, with one record file per item. Undo uses that record." },
  { L"حجز الاسم ينشئ مجلد autorun.inf في جذر القرص. يمنع إنشاء ملف عادي بالاسم نفسه، وليس حماية مضمونة من برنامج لديه صلاحيات كافية.",
    L"Name reservation creates an autorun.inf folder at the drive root. It blocks ordinary file creation with that name; it is not guaranteed protection against a program with enough access." },
  { L"لا يتم تشغيل أي ملف من هذه الأداة، ولا يتم تعديل محتوى أي ملف: نقل فقط مع سجل رجوع.",
    L"This tool never executes a file and never edits file contents: it only moves files, with an undo record." }
};

/* ---- log message templates ---- */
enum {
  L_START_SCAN = 0, L_SCAN_DONE, L_STOPPED, L_STOP_REQ,
  L_Q_START, L_Q_DONE, L_U_START, L_U_DONE,
  L_Q_FAIL, L_U_FAIL, L_READ_FAIL, L_SKIP_LINK, L_FOUND,
  L_DRIVES, L_READY, L_OPEN_URL, L_LANG, L_SAVED, L_SCOPE, L_SCOPE_ALL,
  L_Q_FILE, L_Q_PROG, L_Q_SKIP, L_IMM, L_UNIMM, L_NONE,
  L_COUNT
};

static const WCHAR *const g_logt[][2] = {
  { L"بدء الفحص: %ls", L"Scanning %ls" },
  { L"اكتمل الفحص: %d ملف autorun.inf من %ld عنصر تم فحصه.", L"Scan finished: %d autorun.inf files out of %ld items scanned." },
  { L"تم إيقاف الفحص بناءً على طلبك.", L"Scan stopped on your request." },
  { L"تم إرسال طلب إيقاف...", L"Stop requested..." },
  { L"بدء الحجر: %d ملف", L"Quarantining %d files" },
  { L"اكتمل الحجر: %ld ملف، فشل %ld.", L"Quarantine finished: %ld files, %ld failed." },
  { L"بدء الرجوع من الحجر", L"Restoring from quarantine" },
  { L"اكتمل الرجوع: %d ملف رجع لمساره الأصلي، %d فشل.", L"Restore finished: %d files back at their original path, %d failed." },
  { L"فشل الحجر: %ls (خطأ %lu)", L"Quarantine failed: %ls (error %lu)" },
  { L"فشل الرجوع: %ls (خطأ %lu)", L"Restore failed: %ls (error %lu)" },
  { L"تعذر قراءة المجلد: %ls (خطأ %lu)", L"Could not read folder: %ls (error %lu)" },
  { L"تخطي رابط أو نقطة توصيل: %ls", L"Skipped link or junction: %ls" },
  { L"autorun.inf: %ls · البرنامج: %ls", L"autorun.inf: %ls · program: %ls" },
  { L"تم تحديث قائمة الأقراص: %d قرص متصل", L"Drive list refreshed: %d connected drives" },
  { L"%ls %ls جاهز - %d قرص متصل", L"%ls %ls ready - %d connected drives" },
  { L"فتح الرابط: %ls", L"Opening link: %ls" },
  { L"تم تغيير لغة الواجهة إلى العربية.", L"Interface language changed to English." },
  { L"تم حفظ السجل: %ls", L"Log saved: %ls" },
  { L"نطاق الفحص: %ls", L"Scan scope: %ls" },
  { L"نطاق الفحص: القرص كامل", L"Scan scope: whole drive" },
  { L"حُجر: %ls", L"Quarantined: %ls" },
  { L"حُجر البرنامج المرتبط: %ls", L"Linked program quarantined: %ls" },
  { L"لم يُحجر (رفضت أو غير مؤهل): %ls", L"Not quarantined (declined or not eligible): %ls" },
  { L"حجز اسم autorun.inf: %ls", L"autorun.inf name reserved: %ls" },
  { L"أُلغي حجز اسم autorun.inf: %ls", L"autorun.inf reservation removed: %ls" },
  { L"لا يوجد ما يُنقل: %ls", L"Nothing to move: %ls" }
};

typedef char g_str_count_check[(sizeof(g_str) / sizeof(g_str[0]) == S_COUNT) ? 1 : -1];
typedef char g_log_count_check[(sizeof(g_logt) / sizeof(g_logt[0]) == L_COUNT) ? 1 : -1];

#define S(id) g_str[(id)][g_lang]
#define T(id) g_logt[(id)][g_lang]

typedef struct {
  WCHAR *path;      /* full path of autorun.inf */
  WCHAR *target;    /* resolved launch target (absolute), may be empty */
  WCHAR *openv;     /* open= value */
  WCHAR *shellv;    /* shellexecute= value */
  WCHAR *iconv;     /* icon= value */
  WCHAR *actionv;   /* action= value */
  DWORD  attrs;
  BYTE   kind;      /* unused, kept for shared list code */
  BYTE   state;
  BYTE   risk;
  BYTE   targetExists;
  BYTE   targetHidden;
  BYTE   targetScript;
  BYTE   src;
} Item;

typedef struct {
  WCHAR     root[8];
  WCHAR     label[64];
  WCHAR     fs[32];
  DWORD     type;
  ULONGLONG freeBytes;
  ULONGLONG totalBytes;
  BOOL      ok;
  BOOL      checked;
} Drive;

typedef struct {
  int   id;
  WCHAR s1[300];
  WCHAR s2[300];
  long  n1;
  long  n2;
  long  n3;
  long  n4;
  WCHAR ts[12];
} LogRec;

/* ---- globals ---- */
static HINSTANCE g_hInst;
static HWND g_hwnd, g_lvDrives, g_lvResults, g_lbLog;
static HWND g_btnRefresh, g_btnScan, g_btnRestore, g_btnUndo, g_btnSave, g_btnLang;
static HWND g_btnFolder, g_btnClear, g_btnDel, g_btnImm;
static WCHAR g_scope[MAX_PATH * 2];
static BOOL  g_scopeOn;

static WCHAR g_scanRoots[MAX_ROOTS][MAX_PATH * 2];
static int   g_scanRootCount;
static int   g_curSrc;
static int  *g_rows;      /* display row -> item index, -1 = per-drive header row */
static int  *g_rowSrc;    /* header rows: source index */
static int   g_rowCount, g_rowCap;
static HWND g_btnSelAll, g_btnSelNone;
static HWND g_linkSite, g_linkFb, g_linkAbout;
static HFONT g_fTitle, g_fSub, g_fHead, g_fBody, g_fSmall, g_fBtn, g_fBtnBig, g_fIcon;
static HWND g_tip;
static int  g_dpi = 96;
static int  g_lang = LANG_EN;
static int  g_W = 980, g_H = 720;

static RECT g_rcHeader, g_rcDrivesLbl, g_rcResultsLbl, g_rcLogLbl, g_rcScope;
static RECT g_rcStatus, g_rcProgress, g_rcCounts, g_rcSafety;
static RECT g_rcDetLbl, g_rcDetails;

static Drive g_drives[32];
static int   g_driveCount;
static int   g_selDrive = -1;
static int   g_filling;

static CRITICAL_SECTION g_cs;
static Item    *g_items;
static int      g_itemCount, g_itemCap;
static volatile LONG g_scanned, g_quarantined, g_failedCount, g_stopFlag;
static int g_job;          /* 0 idle, 1 scan, 2 quarantine, 3 undo, 4 reserve */
static int g_progress;
static int g_phase;
static int g_haveScanned;
static int g_undoOk, g_undoFail;
static LogRec g_logq[128];
static int    g_logqN;
static LogRec *g_log;
static int    g_logN, g_logCap;
static HBRUSH g_brBg, g_brCard;
static HWND   g_about;

#define LOGO_W 160
#define LOGO_H 160

static int *g_qList;
static int  g_qListN;

#define ISRTL (g_lang == LANG_AR)
#define TALIGN (ISRTL ? (DT_RIGHT | DT_RTLREADING) : DT_LEFT)

/* ---- forward declarations ---- */
static void UpdateButtons(void);
static void UpdateStatus(void);
static void Layout(HWND h);
static void FillDriveList(void);
static void StartScan(void);
static void OpenUrl(const WCHAR *url);
static void ShowAbout(HWND owner);
static void ApplyLanguage(HWND h);
static void BuildColumns(void);
static void PaintDetails(HDC dc, HWND h);
static void PaintMain(HWND h);
static void OnJobDone(void);
static int  SelectedItem(void);
static BOOL InQList(int idx);
static BOOL PickFolder(WCHAR *out, int cch);
static LRESULT CALLBACK MainProc(HWND h, UINT msg, WPARAM wp, LPARAM lp);
static LRESULT CALLBACK AboutProc(HWND h, UINT msg, WPARAM wp, LPARAM lp);

static int D(int v) { return MulDiv(v, g_dpi, 96); }

static void FillSolid(HDC dc, const RECT *r, COLORREF c)
{
  HBRUSH b = CreateSolidBrush(c);
  FillRect(dc, r, b);
  DeleteObject(b);
}

static void FillGrad(HDC dc, RECT r, COLORREF top, COLORREF bot)
{
  int h = r.bottom - r.top, y;
  if (h <= 0) return;
  for (y = 0; y < h; y += 2) {
    int t = (h > 1) ? (y * 255) / (h - 1) : 0;
    int rr = (int)GetRValue(top) + ((int)GetRValue(bot) - (int)GetRValue(top)) * t / 255;
    int gg = (int)GetGValue(top) + ((int)GetGValue(bot) - (int)GetGValue(top)) * t / 255;
    int bb = (int)GetBValue(top) + ((int)GetBValue(bot) - (int)GetBValue(top)) * t / 255;
    RECT l;
    l.left = r.left; l.right = r.right; l.top = r.top + y; l.bottom = r.top + y + 2;
    FillSolid(dc, &l, RGB(rr, gg, bb));
  }
}

static void StrokeRound(HDC dc, RECT r, int rad, COLORREF border, int bw)
{
  HPEN p = CreatePen(PS_SOLID, bw, border);
  HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
  HGDIOBJ op = SelectObject(dc, p);
  RoundRect(dc, r.left, r.top, r.right, r.bottom, rad, rad);
  SelectObject(dc, ob);
  SelectObject(dc, op);
  DeleteObject(p);
}

static void RoundFill(HDC dc, RECT r, int rad, COLORREF fill, COLORREF border, int bw)
{
  HRGN rg = CreateRoundRectRgn(r.left, r.top, r.right + 1, r.bottom + 1, rad, rad);
  int sv = SaveDC(dc);
  SelectClipRgn(dc, rg);
  FillSolid(dc, &r, fill);
  RestoreDC(dc, sv);
  DeleteObject(rg);
  if (bw > 0) StrokeRound(dc, r, rad, border, bw);
}

static void RoundGrad(HDC dc, RECT r, int rad, COLORREF top, COLORREF bot, COLORREF border, int bw)
{
  HRGN rg = CreateRoundRectRgn(r.left, r.top, r.right + 1, r.bottom + 1, rad, rad);
  int sv = SaveDC(dc);
  SelectClipRgn(dc, rg);
  FillGrad(dc, r, top, bot);
  RestoreDC(dc, sv);
  DeleteObject(rg);
  if (bw > 0) StrokeRound(dc, r, rad, border, bw);
}

static void TextAt(HDC dc, const WCHAR *s, RECT r, HFONT f, COLORREF c, UINT fmt)
{
  HGDIOBJ of = SelectObject(dc, f);
  int om = SetBkMode(dc, TRANSPARENT);
  COLORREF oc = SetTextColor(dc, c);
  DrawTextW(dc, s, -1, &r, fmt);
  SetTextColor(dc, oc);
  SetBkMode(dc, om);
  SelectObject(dc, of);
}

static HFONT MakeFont(int pt, int weight, const WCHAR *face)
{
  return CreateFontW(-MulDiv(pt, g_dpi, 72), 0, 0, 0, weight, 0, 0, 0,
                     DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                     CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}

static void FmtBytes(ULONGLONG v, WCHAR *out, int cch)
{
  static const WCHAR *u[] = { L"B", L"KB", L"MB", L"GB", L"TB" };
  double d = (double)v;
  int i = 0;
  while (d >= 1024.0 && i < 4) { d /= 1024.0; i++; }
  if (i == 0) swprintf(out, cch, L"%.0f %ls", d, u[i]);
  else        swprintf(out, cch, L"%.1f %ls", d, u[i]);
}

static void WrapLtr(const WCHAR *in, WCHAR *out, int cch)
{
  if (ISRTL) swprintf(out, cch, L"\u200E%ls\u200E", in);
  else lstrcpynW(out, in, cch);
}

static void DrawLogo(HDC dc, RECT dst)
{
  HRSRC r = FindResourceW(g_hInst, MAKEINTRESOURCEW(100), RT_RCDATA);
  HGLOBAL hg;
  const void *p;
  BITMAPINFO bi;
  if (!r) return;
  hg = LoadResource(g_hInst, r);
  if (!hg) return;
  p = LockResource(hg);
  if (!p) return;
  ZeroMemory(&bi, sizeof(bi));
  bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bi.bmiHeader.biWidth = LOGO_W;
  bi.bmiHeader.biHeight = -LOGO_H;
  bi.bmiHeader.biPlanes = 1;
  bi.bmiHeader.biBitCount = 32;
  bi.bmiHeader.biCompression = BI_RGB;
  SetStretchBltMode(dc, HALFTONE);
  SetBrushOrgEx(dc, 0, 0, NULL);
  StretchDIBits(dc, dst.left, dst.top, dst.right - dst.left, dst.bottom - dst.top,
                0, 0, LOGO_W, LOGO_H, p, &bi, DIB_RGB_COLORS, SRCCOPY);
}

static RECT Expand(RECT r, int d)
{
  r.left -= d; r.top -= d; r.right += d; r.bottom += d;
  return r;
}

static void RenderLog(const LogRec *r, WCHAR *out, int cch)
{
  const WCHAR *t = g_logt[r->id][g_lang];
  WCHAR s1w[340];
  WrapLtr(r->s1, s1w, 340);
  switch (r->id) {
  case L_START_SCAN:
  case L_SCOPE:
  case L_OPEN_URL:
  case L_SAVED:
  case L_Q_FILE:
  case L_Q_PROG:
  case L_Q_SKIP:
  case L_IMM:
  case L_UNIMM:
  case L_NONE:
  case L_SKIP_LINK:
    swprintf(out, cch, t, s1w);
    break;
  case L_FOUND:
    swprintf(out, cch, t, s1w, r->s2[0] ? r->s2 : L"-");
    break;
  case L_READ_FAIL:
  case L_Q_FAIL:
  case L_U_FAIL:
    swprintf(out, cch, t, s1w, (unsigned long)r->n1);
    break;
  case L_SCAN_DONE:
    swprintf(out, cch, t, (int)r->n1, r->n2);
    break;
  case L_Q_START:
  case L_U_START:
  case L_DRIVES:
    swprintf(out, cch, t, (int)r->n1);
    break;
  case L_Q_DONE:
  case L_U_DONE:
    swprintf(out, cch, t, r->n1, r->n2);
    break;
  case L_READY:
    swprintf(out, cch, t, APP_NAME, APP_VERSION, (int)r->n1);
    break;
  default:
    lstrcpynW(out, t, cch);
    break;
  }
}

static int LogCount(void) { return (int)SendMessageW(g_lbLog, LB_GETCOUNT, 0, 0); }

static void LogShow(const LogRec *r)
{
  WCHAR line[1100], text[1024];
  int i;
  RenderLog(r, text, 1024);
  swprintf(line, 1100, L"[%ls] %ls", r->ts, text);
  if (LogCount() > 4000) SendMessageW(g_lbLog, LB_DELETESTRING, 0, 0);
  i = (int)SendMessageW(g_lbLog, LB_ADDSTRING, 0, (LPARAM)line);
  if (i >= 0) SendMessageW(g_lbLog, LB_SETTOPINDEX, i, 0);
}

static void LogAppend(const LogRec *r)   /* UI thread */
{
  SYSTEMTIME st;
  if (g_logN >= g_logCap) {
    int nc = g_logCap ? g_logCap * 2 : 128;
    LogRec *nl;
    if (nc > 4000) nc = 4000;
    if (g_logN >= nc) return;
    nl = (LogRec *)realloc(g_log, (size_t)nc * sizeof(LogRec));
    if (!nl) return;
    g_log = nl;
    g_logCap = nc;
  }
  g_log[g_logN] = *r;
  if (!r->ts[0]) {
    GetLocalTime(&st);
    swprintf(g_log[g_logN].ts, 12, L"%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
  }
  g_logN++;
  LogShow(&g_log[g_logN - 1]);
}

static void LogAdd(int id, const WCHAR *s1, const WCHAR *s2, long n1, long n2)
{
  LogRec r;
  ZeroMemory(&r, sizeof(r));
  r.id = id;
  r.n1 = n1;
  r.n2 = n2;
  if (s1) lstrcpynW(r.s1, s1, 300);
  if (s2) lstrcpynW(r.s2, s2, 300);
  LogAppend(&r);
}

static void LogAdd4(int id, const WCHAR *s1, long n1, long n2, long n3, long n4)
{
  LogRec r;
  ZeroMemory(&r, sizeof(r));
  r.id = id;
  r.n1 = n1;
  r.n2 = n2;
  r.n3 = n3;
  r.n4 = n4;
  if (s1) lstrcpynW(r.s1, s1, 300);
  LogAppend(&r);
}

static void QLog(int id, const WCHAR *s1, const WCHAR *s2, long n1, long n2)
{
  LogRec r;
  ZeroMemory(&r, sizeof(r));
  r.id = id;
  r.n1 = n1;
  r.n2 = n2;
  if (s1) lstrcpynW(r.s1, s1, 300);
  if (s2) lstrcpynW(r.s2, s2, 300);
  EnterCriticalSection(&g_cs);
  if (g_logqN < 128) g_logq[g_logqN++] = r;
  LeaveCriticalSection(&g_cs);
}

static void DrainLog(void)
{
  LogRec batch[128];
  int n = 0, i;
  EnterCriticalSection(&g_cs);
  while (n < 128 && g_logqN > 0) batch[n++] = g_logq[--g_logqN];
  LeaveCriticalSection(&g_cs);
  for (i = n - 1; i >= 0; i--) LogAppend(&batch[i]);
}

static void ReloadLogView(void)
{
  int i;
  SendMessageW(g_lbLog, LB_RESETCONTENT, 0, 0);
  for (i = 0; i < g_logN; i++) LogShow(&g_log[i]);
}

static Item *PushItem(void)   /* caller holds g_cs */
{
  if (g_itemCount >= g_itemCap) {
    int nc = g_itemCap ? g_itemCap * 2 : 256;
    Item *ni = (Item *)realloc(g_items, (size_t)nc * sizeof(Item));
    if (!ni) return NULL;
    g_items = ni;
    g_itemCap = nc;
  }
  memset(&g_items[g_itemCount], 0, sizeof(Item));
  g_items[g_itemCount].src = (BYTE)g_curSrc;
  return &g_items[g_itemCount];
}

static int SelCount(void)
{
  int i, n = 0;
  for (i = 0; i < g_driveCount; i++) if (g_drives[i].checked) n++;
  if (g_scope[0] && g_scopeOn) n++;
  return n;
}

static BOOL HasSelection(void) { return SelCount() > 0; }

static void CountText(int n, int drives, WCHAR *out, int cch)
{
  if (drives) {
    if (n == 1) lstrcpynW(out, S(S_U_DRV_ONE), cch);
    else if (n == 2) lstrcpynW(out, S(S_U_DRV_TWO), cch);
    else if (n >= 3 && n <= 10) swprintf(out, cch, S(S_U_DRV_FEW), n);
    else swprintf(out, cch, S(S_U_DRV_MANY), n);
  } else {
    if (n == 1) lstrcpynW(out, S(S_U_RES_ONE), cch);
    else if (n == 2) lstrcpynW(out, S(S_U_RES_TWO), cch);
    else if (n >= 3 && n <= 10) swprintf(out, cch, S(S_U_RES_FEW), n);
    else swprintf(out, cch, S(S_U_RES_MANY), n);
  }
}

static void FreeRows(void)
{
  free(g_rows);
  free(g_rowSrc);
  g_rows = NULL;
  g_rowSrc = NULL;
  g_rowCount = 0;
  g_rowCap = 0;
}

static void PushRow(int itemIdx, int src)
{
  if (g_rowCount >= g_rowCap) {
    int nc = g_rowCap ? g_rowCap * 2 : 256;
    int *nr = (int *)realloc(g_rows, (size_t)nc * sizeof(int));
    int *ns;
    if (!nr) return;
    g_rows = nr;
    ns = (int *)realloc(g_rowSrc, (size_t)nc * sizeof(int));
    if (!ns) return;
    g_rowSrc = ns;
    g_rowCap = nc;
  }
  g_rows[g_rowCount] = itemIdx;
  g_rowSrc[g_rowCount] = src;
  g_rowCount++;
}

static void RebuildRows(void)
{
  int i, s;
  EnterCriticalSection(&g_cs);
  FreeRows();
  for (s = 0; s < g_scanRootCount; s++) {
    int cnt = 0;
    for (i = 0; i < g_itemCount; i++) if (g_items[i].src == s) cnt++;
    if (!cnt) continue;
    PushRow(-1, s);
    for (i = 0; i < g_itemCount; i++)
      if (g_items[i].src == s) PushRow(i, s);
  }
  LeaveCriticalSection(&g_cs);
}

static int RowItem(int row)
{
  if (!g_rows) return (row >= 0 && row < g_itemCount) ? row : -1;
  if (row < 0 || row >= g_rowCount) return -1;
  return g_rows[row];
}

static int RowSrc(int row)
{
  if (!g_rows || row < 0 || row >= g_rowCount) return -1;
  return g_rowSrc[row];
}

static const WCHAR *DriveTypeName(DWORD t)
{
  if (t == DRIVE_REMOVABLE) return S(S_DT_REMOVABLE);
  if (t == DRIVE_FIXED) return S(S_DT_FIXED);
  return S(S_DT_OTHER);
}

static int RefreshDrives(void)
{
  WCHAR buf[512];
  DWORD n;
  int i = 0;
  g_driveCount = 0;
  n = GetLogicalDriveStringsW(511, buf);
  if (n > 0 && n < 511) {
    const WCHAR *p = buf;
    while (*p && i < 32) {
      WCHAR root[8];
      DWORD type;
      lstrcpynW(root, p, 4);
      type = GetDriveTypeW(root);
      if (root[0] != L'C' && root[0] != L'c' &&
          (type == DRIVE_REMOVABLE || type == DRIVE_FIXED)) {
        Drive *d = &g_drives[i];
        ULONGLONG freeB = 0, totalB = 0;
        ZeroMemory(d, sizeof(*d));
        lstrcpynW(d->root, root, 8);
        d->type = type;
        GetVolumeInformationW(root, d->label, 64, NULL, NULL, NULL, d->fs, 32);
        d->ok = GetDiskFreeSpaceExW(root, (PULARGE_INTEGER)&freeB,
                                    (PULARGE_INTEGER)&totalB, NULL) ? TRUE : FALSE;
        d->freeBytes = freeB;
        d->totalBytes = totalB;
        i++;
      }
      p += wcslen(p) + 1;
    }
  }
  g_driveCount = i;
  return g_driveCount;
}

/* ---- autorun parsing ---- */
static void TrimW(WCHAR *s)
{
  WCHAR *p = s;
  size_t n;
  while (*p == L' ' || *p == L'\t' || *p == L'"') p++;
  if (p != s) memmove(s, p, (wcslen(p) + 1) * sizeof(WCHAR));
  n = wcslen(s);
  while (n > 0 && (s[n - 1] == L' ' || s[n - 1] == L'\t' || s[n - 1] == L'\r' ||
                   s[n - 1] == L'\n' || s[n - 1] == L'"')) s[--n] = 0;
}

static void IniValue(const WCHAR *file, const WCHAR *key, WCHAR *out, int cch)
{
  out[0] = 0;
  GetPrivateProfileStringW(L"autorun", key, L"", out, cch, file);
  TrimW(out);
}

static BOOL ExtIn(const WCHAR *path, const WCHAR *const *list)
{
  const WCHAR *dot = wcsrchr(path, L'.');
  int i;
  if (!dot) return FALSE;
  for (i = 0; list[i]; i++) if (!_wcsicmp(dot, list[i])) return TRUE;
  return FALSE;
}

static const WCHAR *const kExeExt[] = { L".exe", L".scr", L".com", L".pif", L".msi", NULL };
static const WCHAR *const kScriptExt[] = { L".bat", L".cmd", L".vbs", L".vbe", L".js", L".jse",
                                           L".wsf", L".wsh", L".ps1", L".hta", NULL };

static BOOL NameSuspicious(const WCHAR *path)
{
  static const WCHAR *const bad[] = {
    L"autorun", L"virus", L"svchost", L"update", L"setup", L"install", L"crack",
    L"keygen", L"patch", L"driver", L"flash", L"system", L"service", L"helper",
    L"loader", L"winlogin", L"taskhost", L"usbdisk", L"newfolder", L"recycle", NULL };
  WCHAR low[MAX_PATH * 2];
  const WCHAR *base;
  int i, digits = 0, best = 0;
  lstrcpynW(low, path, MAX_PATH * 2);
  CharLowerW(low);
  base = wcsrchr(low, L'\\');
  base = base ? base + 1 : low;
  for (i = 0; bad[i]; i++) if (wcsstr(base, bad[i])) return TRUE;
  for (i = 0; base[i]; i++) {
    if (base[i] >= L'0' && base[i] <= L'9') { digits++; if (digits > best) best = digits; }
    else digits = 0;
  }
  if (best >= 5) return TRUE;
  return FALSE;
}

/* Resolve open=/shellexecute= to an absolute path, relative to the drive root. */
static void ResolveTarget(const WCHAR *root, const WCHAR *value, WCHAR *out, int cch)
{
  WCHAR tmp[MAX_PATH * 2];
  WCHAR *comma;
  out[0] = 0;
  if (!value[0]) return;
  lstrcpynW(tmp, value, MAX_PATH * 2);
  comma = wcschr(tmp, L',');
  if (comma && (comma[1] == 0 || comma[1] == L' ')) *comma = 0;
  TrimW(tmp);
  if (!tmp[0]) return;
  if (tmp[0] == L'\\' && tmp[1] == L'\\') { lstrcpynW(out, tmp, cch); return; }
  if (tmp[0] == L'\\') {
    WCHAR r2[8];
    lstrcpynW(r2, root, 3);
    swprintf(out, cch, L"%ls%ls", r2, tmp);
    return;
  }
  if (wcslen(tmp) > 1 && tmp[1] == L':') { lstrcpynW(out, tmp, cch); return; }
  if (root[wcslen(root) - 1] == L'\\') swprintf(out, cch, L"%ls%ls", root, tmp);
  else swprintf(out, cch, L"%ls\\%ls", root, tmp);
}

static void AddAutorun(const WCHAR *path, DWORD attrs, int src)
{
  WCHAR root[MAX_PATH * 2];
  WCHAR openv[MAX_PATH * 2], shellv[MAX_PATH * 2], iconv[MAX_PATH * 2], actionv[MAX_PATH * 2];
  WCHAR tgt[MAX_PATH * 2];
  DWORD tat = INVALID_FILE_ATTRIBUTES;
  int exists = 0, hidden = 0, script = 0;
  BYTE risk = RISK_LOW;

  lstrcpynW(root, path, MAX_PATH * 2);
  {
    WCHAR *p = wcsrchr(root, L'\\');
    if (p) *p = 0;
  }
  IniValue(path, L"open", openv, MAX_PATH * 2);
  IniValue(path, L"shellexecute", shellv, MAX_PATH * 2);
  IniValue(path, L"icon", iconv, MAX_PATH * 2);
  IniValue(path, L"action", actionv, MAX_PATH * 2);
  ResolveTarget(root, openv[0] ? openv : shellv, tgt, MAX_PATH * 2);
  if (tgt[0]) {
    tat = GetFileAttributesW(tgt);
    if (tat != INVALID_FILE_ATTRIBUTES) {
      exists = 1;
      if (tat & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) hidden = 1;
      if (ExtIn(tgt, kScriptExt)) script = 1;
    }
  }
  if (!openv[0] && !shellv[0]) risk = RISK_LOW;
  else if (!tgt[0] || !exists) risk = RISK_MED;
  else if (hidden || script || ExtIn(tgt, kExeExt) || NameSuspicious(tgt)) risk = RISK_HIGH;
  else risk = RISK_MED;

  EnterCriticalSection(&g_cs);
  {
    Item *it = PushItem();
    if (it) {
      ZeroMemory(it, sizeof(*it));
      it->path = _wcsdup(path);
      it->target = tgt[0] ? _wcsdup(tgt) : NULL;
      it->openv = _wcsdup(openv);
      it->shellv = _wcsdup(shellv);
      it->iconv = _wcsdup(iconv);
      it->actionv = _wcsdup(actionv);
      it->attrs = attrs;
      it->state = ST_PENDING;
      it->risk = risk;
      it->targetExists = (BYTE)exists;
      it->targetHidden = (BYTE)hidden;
      it->targetScript = (BYTE)script;
      it->src = (BYTE)src;
      if (it->path) g_itemCount++;
    }
  }
  LeaveCriticalSection(&g_cs);
  QLog(L_FOUND, path, tgt[0] ? tgt : L"-", 0, 0);
}

static BOOL IsSystemDir(const WCHAR *n)
{
  return !_wcsicmp(n, L"$RECYCLE.BIN") ||
         !_wcsicmp(n, L"System Volume Information") ||
         !_wcsicmp(n, L"found.000") ||
         !_wcsicmp(n, L"$WinREAgent") ||
         !_wcsicmp(n, QDIR_NAME);
}

static void ScanDir(const WCHAR *dir, int depth)
{
  WCHAR pat[MAX_PATH * 2];
  WIN32_FIND_DATAW fd;
  HANDLE h;
  if (g_stopFlag || depth > 40) return;
  if (wcslen(dir) > MAX_PATH * 2 - 300) return;
  swprintf(pat, MAX_PATH * 2, L"%ls\\*", dir);
  h = FindFirstFileW(pat, &fd);
  if (h == INVALID_HANDLE_VALUE) {
    DWORD e = GetLastError();
    if (e != ERROR_FILE_NOT_FOUND) QLog(L_READ_FAIL, dir, NULL, (long)e, 0);
    return;
  }
  do {
    WCHAR path[MAX_PATH * 2];
    DWORD at;
    BOOL isDir;
    if (g_stopFlag) break;
    if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
    InterlockedIncrement(&g_scanned);
    if (dir[wcslen(dir) - 1] == L'\\')
      swprintf(path, MAX_PATH * 2, L"%ls%ls", dir, fd.cFileName);
    else
      swprintf(path, MAX_PATH * 2, L"%ls\\%ls", dir, fd.cFileName);
    at = fd.dwFileAttributes;
    isDir = (at & FILE_ATTRIBUTE_DIRECTORY) ? TRUE : FALSE;
    if (isDir && IsSystemDir(fd.cFileName)) continue;
    if (isDir && (at & FILE_ATTRIBUTE_REPARSE_POINT)) {
      QLog(L_SKIP_LINK, path, NULL, 0, 0);
      continue;
    }
    if (!isDir && !_wcsicmp(fd.cFileName, L"autorun.inf"))
      AddAutorun(path, at, g_curSrc);
    if (isDir) ScanDir(path, depth + 1);
  } while (FindNextFileW(h, &fd));
  FindClose(h);
}

/* ---- workers ---- */
typedef struct { int n; WCHAR *roots[MAX_ROOTS]; } ScanJob;

static DWORD WINAPI ScanThread(LPVOID p)
{
  ScanJob *j = (ScanJob *)p;
  int i;
  CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
  for (i = 0; i < j->n; i++) {
    if (g_stopFlag) { free(j->roots[i]); continue; }
    g_curSrc = i;
    ScanDir(j->roots[i], 0);
    free(j->roots[i]);
  }
  free(j);
  CoUninitialize();
  PostMessageW(g_hwnd, WM_APP_DONE, 0, 0);
  return 0;
}

/* ---- quarantine ---- */
static BOOL InQList(int idx)
{
  int i;
  if (!g_qList) return TRUE;
  for (i = 0; i < g_qListN; i++) if (g_qList[i] == idx) return TRUE;
  return FALSE;
}

static BOOL EnsureDir(const WCHAR *dir)
{
  DWORD a = GetFileAttributesW(dir);
  if (a != INVALID_FILE_ATTRIBUTES) return (a & FILE_ATTRIBUTE_DIRECTORY) ? TRUE : FALSE;
  return CreateDirectoryW(dir, NULL) ? TRUE : FALSE;
}

static void VolumeRoot(const WCHAR *path, WCHAR *root, int cch)
{
  lstrcpynW(root, path, cch);
  if (wcslen(root) >= 3) {
    root[2] = L'\\';
    root[3] = 0;
  }
}

static void PutUtf8Line(FILE *f, const WCHAR *line)
{
  int need = WideCharToMultiByte(CP_UTF8, 0, line, -1, NULL, 0, NULL, NULL);
  char *u;
  if (need <= 1) return;
  u = (char *)malloc(need);
  if (!u) return;
  WideCharToMultiByte(CP_UTF8, 0, line, -1, u, need, NULL, NULL);
  fwrite(u, 1, strlen(u), f);
  free(u);
}

static void WriteRecord(const WCHAR *rec, const WCHAR *orig, const WCHAR *qfile, const WCHAR *kind)
{
  FILE *f = _wfopen(rec, L"wb");
  WCHAR line[MAX_PATH * 4];
  if (!f) return;
  fwrite("\xEF\xBB\xBF", 1, 3, f);
  swprintf(line, MAX_PATH * 4, L"path=%ls\r\n", orig);
  PutUtf8Line(f, line);
  swprintf(line, MAX_PATH * 4, L"kind=%ls\r\n", kind);
  PutUtf8Line(f, line);
  swprintf(line, MAX_PATH * 4, L"quarantine=%ls\r\n", qfile);
  PutUtf8Line(f, line);
  fclose(f);
}

/* Move one file into the quarantine folder of its own volume. */
static BOOL MoveToQuarantine(const WCHAR *src, const WCHAR *runDir, int slot,
                             const WCHAR *kind, WCHAR *qout, int cch)
{
  WCHAR base[64], dst[MAX_PATH * 2], rec[MAX_PATH * 2];
  swprintf(base, 64, L"%03d", slot);
  if (runDir[wcslen(runDir) - 1] == L'\\')
    swprintf(dst, MAX_PATH * 2, L"%ls%ls%ls", runDir, base, QSAMP_SUFFIX);
  else
    swprintf(dst, MAX_PATH * 2, L"%ls\\%ls%ls", runDir, base, QSAMP_SUFFIX);
  if (GetFileAttributesW(dst) != INVALID_FILE_ATTRIBUTES) return FALSE;
  if (!MoveFileW(src, dst)) return FALSE;
  if (runDir[wcslen(runDir) - 1] == L'\\')
    swprintf(rec, MAX_PATH * 2, L"%ls%ls%ls", runDir, base, QREC_SUFFIX);
  else
    swprintf(rec, MAX_PATH * 2, L"%ls\\%ls%ls", runDir, base, QREC_SUFFIX);
  WriteRecord(rec, src, dst, kind);
  if (qout) lstrcpynW(qout, dst, cch);
  return TRUE;
}

static DWORD WINAPI QuarantineThread(LPVOID p)
{
  int total, i, ok = 0, fail = 0, slot = 1;
  WCHAR runDir[MAX_PATH * 2];
  WCHAR lastRoot[8];
  int haveRoot = 0;
  SYSTEMTIME st;
  (void)p;
  GetLocalTime(&st);
  lastRoot[0] = 0;
  runDir[0] = 0;
  EnterCriticalSection(&g_cs);
  total = g_itemCount;
  LeaveCriticalSection(&g_cs);
  for (i = 0; i < total; i++) {
    Item *it;
    WCHAR *path;
    WCHAR root[8];
    if (g_stopFlag) break;
    EnterCriticalSection(&g_cs);
    it = (i < g_itemCount) ? &g_items[i] : NULL;
    if (!it || it->state != ST_PENDING) { LeaveCriticalSection(&g_cs); continue; }
    if (!InQList(i)) { LeaveCriticalSection(&g_cs); continue; }
    path = _wcsdup(it->path);
    LeaveCriticalSection(&g_cs);
    if (!path) continue;
    VolumeRoot(path, root, 8);
    if (!haveRoot || _wcsicmp(lastRoot, root)) {
      lstrcpynW(lastRoot, root, 8);
      haveRoot = 1;
      slot = 1;
      swprintf(runDir, MAX_PATH * 2, L"%ls%ls\\run-%04d%02d%02d-%02d%02d%02d",
               root, QDIR_NAME, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
      if (!EnsureDir(runDir)) {
        WCHAR qroot[MAX_PATH * 2];
        swprintf(qroot, MAX_PATH * 2, L"%ls%ls", root, QDIR_NAME);
        if (!EnsureDir(qroot) || !EnsureDir(runDir)) runDir[0] = 0;
      }
    }
    if (runDir[0] && MoveToQuarantine(path, runDir, slot, L"autorun", NULL, 0)) {
      slot++;
      EnterCriticalSection(&g_cs);
      it->state = ST_QUARANTINED;
      g_quarantined++;
      LeaveCriticalSection(&g_cs);
      LogAdd(L_Q_FILE, path, NULL, 0, 0);
      ok++;
    } else {
      DWORD e = GetLastError();
      EnterCriticalSection(&g_cs);
      it->state = ST_FAILED;
      g_failedCount++;
      LeaveCriticalSection(&g_cs);
      QLog(L_Q_FAIL, path, NULL, (long)e, 0);
      fail++;
    }
    free(path);
    g_progress = total ? ((i + 1) * 100) / total : 100;
  }
  g_progress = 100;
  g_undoOk = ok;
  g_undoFail = fail;
  PostMessageW(g_hwnd, WM_APP_DONE, 0, 0);
  return 0;
}

/* Move the linked program of one item, after its own confirmation. */
static BOOL QuarantineProgram(const WCHAR *prog)
{
  WCHAR root[8], runDir[MAX_PATH * 2], qroot[MAX_PATH * 2];
  SYSTEMTIME st;
  GetLocalTime(&st);
  VolumeRoot(prog, root, 8);
  swprintf(qroot, MAX_PATH * 2, L"%ls%ls", root, QDIR_NAME);
  swprintf(runDir, MAX_PATH * 2, L"%ls\\prog-%04d%02d%02d-%02d%02d%02d",
           qroot, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
  if (!EnsureDir(qroot) || !EnsureDir(runDir)) return FALSE;
  if (!MoveToQuarantine(prog, runDir, 1, L"program", NULL, 0)) return FALSE;
  LogAdd(L_Q_PROG, prog, NULL, 0, 0);
  return TRUE;
}

/* ---- undo: restore everything found in the quarantine folders ---- */
static BOOL RecordPath(const WCHAR *rec, WCHAR *orig, int cch)
{
  FILE *f = _wfopen(rec, L"rb");
  char line[4096];
  BOOL got = FALSE;
  if (!f) return FALSE;
  orig[0] = 0;
  while (fgets(line, sizeof(line), f)) {
    char *p = line;
    if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB &&
        (unsigned char)p[2] == 0xBF) p += 3;
    if (!strncmp(p, "path=", 5)) {
      int need = MultiByteToWideChar(CP_UTF8, 0, p + 5, -1, NULL, 0);
      if (need > 1) {
        MultiByteToWideChar(CP_UTF8, 0, p + 5, -1, orig, cch);
        TrimW(orig);
        got = TRUE;
      }
      break;
    }
  }
  fclose(f);
  return got;
}

static int CountRecords(const WCHAR *root)
{
  WCHAR qroot[MAX_PATH * 2], pat[MAX_PATH * 2];
  WIN32_FIND_DATAW fd;
  HANDLE h;
  int n = 0;
  swprintf(qroot, MAX_PATH * 2, L"%ls%ls", root, QDIR_NAME);
  swprintf(pat, MAX_PATH * 2, L"%ls\\*", qroot);
  h = FindFirstFileW(pat, &fd);
  if (h == INVALID_HANDLE_VALUE) return 0;
  do {
    WCHAR sub[MAX_PATH * 2], p2[MAX_PATH * 2];
    WIN32_FIND_DATAW f2;
    HANDLE h2;
    if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
    if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
    swprintf(sub, MAX_PATH * 2, L"%ls\\%ls", qroot, fd.cFileName);
    swprintf(p2, MAX_PATH * 2, L"%ls\\*%ls", sub, QREC_SUFFIX);
    h2 = FindFirstFileW(p2, &f2);
    if (h2 == INVALID_HANDLE_VALUE) continue;
    do { n++; } while (FindNextFileW(h2, &f2));
    FindClose(h2);
  } while (FindNextFileW(h, &fd));
  FindClose(h);
  return n;
}

static int RestoreAll(const WCHAR *root)
{
  WCHAR qroot[MAX_PATH * 2], pat[MAX_PATH * 2];
  WIN32_FIND_DATAW fd;
  HANDLE h;
  int done = 0;
  swprintf(qroot, MAX_PATH * 2, L"%ls%ls", root, QDIR_NAME);
  swprintf(pat, MAX_PATH * 2, L"%ls\\*", qroot);
  h = FindFirstFileW(pat, &fd);
  if (h == INVALID_HANDLE_VALUE) return 0;
  do {
    WCHAR sub[MAX_PATH * 2], p2[MAX_PATH * 2];
    WIN32_FIND_DATAW f2;
    HANDLE h2;
    if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
    if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
    swprintf(sub, MAX_PATH * 2, L"%ls\\%ls", qroot, fd.cFileName);
    swprintf(p2, MAX_PATH * 2, L"%ls\\*%ls", sub, QREC_SUFFIX);
    h2 = FindFirstFileW(p2, &f2);
    if (h2 == INVALID_HANDLE_VALUE) continue;
    do {
      WCHAR rec[MAX_PATH * 2], qf[MAX_PATH * 2], orig[MAX_PATH * 2];
      WCHAR *dot;
      if (g_stopFlag) break;
      swprintf(rec, MAX_PATH * 2, L"%ls\\%ls", sub, f2.cFileName);
      if (!RecordPath(rec, orig, MAX_PATH * 2) || !orig[0]) continue;
      lstrcpynW(qf, rec, MAX_PATH * 2);
      if (wcslen(qf) > wcslen(QREC_SUFFIX))
        qf[wcslen(qf) - wcslen(QREC_SUFFIX)] = 0;
      lstrcatW(qf, QSAMP_SUFFIX);
      (void)dot;
      if (GetFileAttributesW(qf) == INVALID_FILE_ATTRIBUTES) continue;
      if (GetFileAttributesW(orig) != INVALID_FILE_ATTRIBUTES) {
        QLog(L_U_FAIL, orig, NULL, (long)ERROR_ALREADY_EXISTS, 0);
        g_undoFail++;
        continue;
      }
      {
        WCHAR dir[MAX_PATH * 2];
        WCHAR *p;
        lstrcpynW(dir, orig, MAX_PATH * 2);
        p = wcsrchr(dir, L'\\');
        if (p) { *p = 0; SHCreateDirectoryExW(NULL, dir, NULL); }
      }
      if (MoveFileW(qf, orig)) {
        WCHAR done_rec[MAX_PATH * 2];
        lstrcpynW(done_rec, rec, MAX_PATH * 2);
        lstrcatW(done_rec, L".restored");
        MoveFileW(rec, done_rec);
        done++;
        g_undoOk++;
        LogAdd(L_Q_PROG, orig, NULL, 0, 0);
      } else {
        QLog(L_U_FAIL, orig, NULL, (long)GetLastError(), 0);
        g_undoFail++;
      }
    } while (FindNextFileW(h2, &f2));
    FindClose(h2);
  } while (FindNextFileW(h, &fd));
  FindClose(h);
  return done;
}

static DWORD WINAPI UndoThread(LPVOID p)
{
  int i;
  (void)p;
  g_undoOk = 0;
  g_undoFail = 0;
  for (i = 0; i < g_scanRootCount; i++) {
    if (g_stopFlag) break;
    RestoreAll(g_scanRoots[i]);
    g_progress = ((i + 1) * 100) / (g_scanRootCount ? g_scanRootCount : 1);
  }
  g_progress = 100;
  PostMessageW(g_hwnd, WM_APP_DONE, 0, 0);
  return 0;
}

/* ---- name reservation (immunization) ---- */
static BOOL IsReserved(const WCHAR *root)
{
  WCHAR p[MAX_PATH * 2], m[MAX_PATH * 2];
  DWORD a;
  swprintf(p, MAX_PATH * 2, L"%lsautorun.inf", root);
  a = GetFileAttributesW(p);
  if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY)) return FALSE;
  swprintf(m, MAX_PATH * 2, L"%lsautorun.inf\\%ls", root, QMARK_NAME);
  return GetFileAttributesW(m) != INVALID_FILE_ATTRIBUTES;
}

static BOOL ReserveName(const WCHAR *root)
{
  WCHAR p[MAX_PATH * 2], m[MAX_PATH * 2];
  FILE *f;
  swprintf(p, MAX_PATH * 2, L"%lsautorun.inf", root);
  if (GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES) return FALSE;
  if (!CreateDirectoryW(p, NULL)) return FALSE;
  SetFileAttributesW(p, FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_SYSTEM);
  swprintf(m, MAX_PATH * 2, L"%ls\\%ls", p, QMARK_NAME);
  f = _wfopen(m, L"wb");
  if (f) {
    fputs("Sigma AutoRun Killer - name reservation\r\n", f);
    fputs("This folder reserves the autorun.inf name. It is not malware immunity.\r\n", f);
    fclose(f);
  }
  return TRUE;
}

static BOOL UnreserveName(const WCHAR *root)
{
  WCHAR p[MAX_PATH * 2], m[MAX_PATH * 2], pat[MAX_PATH * 2];
  WIN32_FIND_DATAW fd;
  HANDLE h;
  int extra = 0;
  if (!IsReserved(root)) return FALSE;
  swprintf(p, MAX_PATH * 2, L"%lsautorun.inf", root);
  swprintf(m, MAX_PATH * 2, L"%ls\\%ls", p, QMARK_NAME);
  swprintf(pat, MAX_PATH * 2, L"%ls\\*", p);
  h = FindFirstFileW(pat, &fd);
  if (h != INVALID_HANDLE_VALUE) {
    do {
      if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
      if (_wcsicmp(fd.cFileName, QMARK_NAME)) extra++;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
  }
  if (extra) return FALSE;
  {
    WCHAR qroot[MAX_PATH * 2], dst[MAX_PATH * 2];
    SYSTEMTIME st;
    GetLocalTime(&st);
    swprintf(qroot, MAX_PATH * 2, L"%ls%ls", root, QDIR_NAME);
    if (!EnsureDir(qroot)) return FALSE;
    swprintf(dst, MAX_PATH * 2, L"%ls\\reservation-%04d%02d%02d-%02d%02d%02d",
             qroot, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    if (GetFileAttributesW(dst) != INVALID_FILE_ATTRIBUTES) return FALSE;
    SetFileAttributesW(p, FILE_ATTRIBUTE_DIRECTORY);
    (void)m;
    return MoveFileW(p, dst) ? TRUE : FALSE;
  }
}

/* ---- sorting / display helpers ---- */
static int RiskRank(BYTE r) { return r == RISK_HIGH ? 0 : (r == RISK_MED ? 1 : 2); }

static int __cdecl ItemCmp(const void *a, const void *b)
{
  const Item *x = (const Item *)a, *y = (const Item *)b;
  int rx, ry;
  if (x->src != y->src) return (int)x->src - (int)y->src;
  rx = RiskRank(x->risk); ry = RiskRank(y->risk);
  if (rx != ry) return rx - ry;
  return _wcsicmp(x->path, y->path);
}

static const WCHAR *RiskText(BYTE r)
{
  if (r == RISK_HIGH) return S(S_K_HIGH);
  if (r == RISK_MED) return S(S_K_MED);
  return S(S_K_LOW);
}

static const WCHAR *RiskReason(const Item *it)
{
  if (!it->openv[0] && !it->shellv[0]) return S(S_R_NONE);
  if (!it->target[0]) return S(S_R_MISSING);
  if (!it->targetExists) return S(S_R_MISSING);
  if (it->targetHidden) return S(S_R_HIDDEN);
  if (it->targetScript) return S(S_R_SCRIPT);
  if (NameSuspicious(it->target)) return S(S_R_NAME);
  if (it->shellv[0]) return S(S_R_SHELL);
  return S(S_R_EXE);
}

static const WCHAR *StateText(BYTE st)
{
  switch (st) {
  case ST_QUARANTINED: return S(S_ST_RESTORED);
  case ST_FAILED:      return S(S_ST_FAILED);
  default:             return S(S_ST_PENDING);
  }
}

static void FreeItems(void)
{
  int i;
  EnterCriticalSection(&g_cs);
  for (i = 0; i < g_itemCount; i++) {
    free(g_items[i].path);
    free(g_items[i].target);
    free(g_items[i].openv);
    free(g_items[i].shellv);
    free(g_items[i].iconv);
    free(g_items[i].actionv);
  }
  free(g_items);
  g_items = NULL;
  g_itemCount = 0;
  g_itemCap = 0;
  LeaveCriticalSection(&g_cs);
}

static void PutUtf8(FILE *f, const WCHAR *s)
{
  int need = WideCharToMultiByte(CP_UTF8, 0, s, -1, NULL, 0, NULL, NULL);
  char *u;
  if (need <= 1) return;
  u = (char *)malloc(need);
  if (!u) return;
  WideCharToMultiByte(CP_UTF8, 0, s, -1, u, need, NULL, NULL);
  fwrite(u, 1, strlen(u), f);
  free(u);
}

static LRESULT CALLBACK BtnSub(HWND h, UINT msg, WPARAM wp, LPARAM lp,
                               UINT_PTR id, DWORD_PTR ref)
{
  switch (msg) {
  case WM_MOUSEMOVE:
    if (!GetPropW(h, L"HOVER")) {
      SetPropW(h, L"HOVER", (HANDLE)1);
      InvalidateRect(h, NULL, TRUE);
    }
    {
      TRACKMOUSEEVENT t;
      t.cbSize = sizeof(t);
      t.dwFlags = TME_LEAVE;
      t.hwndTrack = h;
      t.dwHoverTime = 0;
      TrackMouseEvent(&t);
    }
    break;
  case WM_MOUSELEAVE:
    RemovePropW(h, L"HOVER");
    InvalidateRect(h, NULL, TRUE);
    break;
  case WM_SETCURSOR:
    if (ref == 1) {
      SetCursor(LoadCursorW(NULL, IDC_HAND));
      return TRUE;
    }
    break;
  case WM_NCDESTROY:
    RemoveWindowSubclass(h, BtnSub, id);
    break;
  }
  return DefSubclassProc(h, msg, wp, lp);
}

static HWND MakeButton(HWND parent, int id, const WCHAR *text, HFONT f, int link)
{
  HWND h = CreateWindowExW(0, L"BUTTON", text,
                           WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                           0, 0, 10, 10, parent, (HMENU)(INT_PTR)id, g_hInst, NULL);
  SendMessageW(h, WM_SETFONT, (WPARAM)f, TRUE);
  SetWindowSubclass(h, BtnSub, (UINT_PTR)id, (DWORD_PTR)link);
  return h;
}

static HWND MakeIconButton(HWND parent, int id, int kind)
{
  HWND h = CreateWindowExW(0, L"BUTTON", L"",
                           WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                           0, 0, 10, 10, parent, (HMENU)(INT_PTR)id, g_hInst, NULL);
  SetPropW(h, L"ICON", (HANDLE)(INT_PTR)kind);
  SetPropW(h, L"BG", (HANDLE)(ULONG_PTR)C_NAVY);
  SetWindowSubclass(h, BtnSub, (UINT_PTR)id, 1);
  return h;
}

static void TipSet(HWND tip, HWND h, HWND ctl, const WCHAR *text, BOOL add)
{
  TOOLINFOW ti;
  if (!tip) return;
  ZeroMemory(&ti, sizeof(ti));
  ti.cbSize = sizeof(ti);
  ti.uFlags = add ? (TTF_IDISHWND | TTF_SUBCLASS) : TTF_IDISHWND;
  ti.hwnd = h;
  ti.uId = (UINT_PTR)ctl;
  ti.lpszText = (LPWSTR)text;
  SendMessageW(tip, add ? TTM_ADDTOOLW : TTM_UPDATETIPTEXTW, 0, (LPARAM)&ti);
}

static void AddCol(HWND lv, int idx, const WCHAR *text, int width, int fmt)
{
  LVCOLUMNW c;
  ZeroMemory(&c, sizeof(c));
  c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT | LVCF_SUBITEM;
  c.pszText = (LPWSTR)text;
  c.cx = width;
  c.fmt = fmt;
  c.iSubItem = idx;
  ListView_InsertColumn(lv, idx, &c);
}

static void BuildColumns(void)
{
  int fmt = ISRTL ? LVCFMT_RIGHT : LVCFMT_LEFT;
  int ord[4];
  ListView_DeleteAllItems(g_lvResults);
  while (ListView_DeleteColumn(g_lvDrives, 0)) {}
  while (ListView_DeleteColumn(g_lvResults, 0)) {}
  AddCol(g_lvDrives, 0, S(S_COL_DRIVE), D(200), fmt);
  AddCol(g_lvDrives, 1, S(S_COL_TYPE), D(140), fmt);
  AddCol(g_lvDrives, 2, S(S_COL_FREE), D(100), fmt);
  AddCol(g_lvDrives, 3, S(S_COL_CAP), D(100), fmt);
  AddCol(g_lvResults, 0, S(S_COL_HASH), D(44), fmt);
  AddCol(g_lvResults, 1, S(S_COL_RISK), D(96), fmt);
  AddCol(g_lvResults, 2, S(S_COL_PATH), D(300), LVCFMT_LEFT);
  AddCol(g_lvResults, 3, S(S_COL_STATUS), D(132), fmt);
  if (ISRTL) {
    ord[0] = 3; ord[1] = 2; ord[2] = 1; ord[3] = 0;
  } else {
    ord[0] = 0; ord[1] = 1; ord[2] = 2; ord[3] = 3;
  }
  ListView_SetColumnOrderArray(g_lvDrives, 4, ord);
  ListView_SetColumnOrderArray(g_lvResults, 4, ord);
  Layout(g_hwnd);
  ListView_SetItemCountEx(g_lvResults, g_itemCount, LVSICF_NOSCROLL);
}

static void Layout(HWND h)
{
  RECT rc;
  int W, H, m, headerH, statusH, y, x, ah, avail, lblH, resH, logH, detH, lw;
  int rtl = ISRTL;
  int langW = D(96);
  int iconS = D(30), iconGap = D(7);
  GetClientRect(h, &rc);
  W = rc.right; H = rc.bottom;
  g_W = W; g_H = H;
  m = D(20);
  headerH = D(92);
  statusH = D(76);
  g_rcHeader.left = 0; g_rcHeader.top = 0; g_rcHeader.right = W; g_rcHeader.bottom = headerH;

  if (rtl) {
    int x0 = m;
    MoveWindow(g_linkAbout, x0, D(14), iconS, iconS, TRUE);
    MoveWindow(g_linkFb, x0 + iconS + iconGap, D(14), iconS, iconS, TRUE);
    MoveWindow(g_linkSite, x0 + 2 * (iconS + iconGap), D(14), iconS, iconS, TRUE);
    MoveWindow(g_btnLang, x0 + 3 * (iconS + iconGap), D(14), langW, iconS, TRUE);
  } else {
    int x0 = W - m - (3 * iconS + 3 * iconGap + langW);
    MoveWindow(g_btnLang, x0, D(14), langW, iconS, TRUE);
    MoveWindow(g_linkSite, x0 + langW + iconGap, D(14), iconS, iconS, TRUE);
    MoveWindow(g_linkFb, x0 + langW + iconGap + iconS + iconGap, D(14), iconS, iconS, TRUE);
    MoveWindow(g_linkAbout, x0 + langW + iconGap + 2 * (iconS + iconGap), D(14), iconS, iconS, TRUE);
  }

  y = headerH + D(8);
  {
    int w1 = D(110), w2 = D(150), w3 = D(110), w4 = D(110), gp = D(6);
    int total = w1 + w2 + w3 + w4 + 3 * gp;
    if (rtl) {
      int xx = m;
      MoveWindow(g_btnRefresh, xx, y, w1, D(28), TRUE); xx += w1 + gp;
      MoveWindow(g_btnFolder, xx, y, w2, D(28), TRUE); xx += w2 + gp;
      MoveWindow(g_btnSelAll, xx, y, w3, D(28), TRUE); xx += w3 + gp;
      MoveWindow(g_btnSelNone, xx, y, w4, D(28), TRUE);
      g_rcDrivesLbl.left = m + total + D(10);
      g_rcDrivesLbl.right = W - m;
    } else {
      int xx = W - m;
      MoveWindow(g_btnRefresh, xx - w1, y, w1, D(28), TRUE); xx -= w1 + gp;
      MoveWindow(g_btnFolder, xx - w2, y, w2, D(28), TRUE); xx -= w2 + gp;
      MoveWindow(g_btnSelAll, xx - w3, y, w3, D(28), TRUE); xx -= w3 + gp;
      MoveWindow(g_btnSelNone, xx - w4, y, w4, D(28), TRUE);
      g_rcDrivesLbl.left = m;
      g_rcDrivesLbl.right = W - m - total - D(10);
    }
  }
  g_rcDrivesLbl.top = y;
  g_rcDrivesLbl.bottom = y + D(28);
  y += D(32);
  MoveWindow(g_lvDrives, m, y, W - 2 * m, D(104), TRUE);
  y += D(104) + D(4);
  if (rtl) {
    MoveWindow(g_btnClear, m, y, D(110), D(24), TRUE);
    g_rcScope.left = m + D(120);
    g_rcScope.right = W - m;
  } else {
    MoveWindow(g_btnClear, W - m - D(110), y, D(110), D(24), TRUE);
    g_rcScope.left = m;
    g_rcScope.right = W - m - D(120);
  }
  g_rcScope.top = y;
  g_rcScope.bottom = y + D(24);
  y += D(24) + D(6);

  ah = D(42);
  x = rtl ? W - m : m;
#define PLACE(btn, w) do { \
    if (rtl) { x -= (w); MoveWindow((btn), x, y, (w), ah, TRUE); x -= D(8); } \
    else { MoveWindow((btn), x, y, (w), ah, TRUE); x += (w) + D(8); } \
  } while (0)
  PLACE(g_btnScan, D(120));
  PLACE(g_btnRestore, D(150));
  PLACE(g_btnDel, D(120));
  PLACE(g_btnUndo, D(130));
  PLACE(g_btnImm, D(120));
  PLACE(g_btnSave, D(100));
#undef PLACE
  y += ah + D(10);

  g_rcStatus.left = 0; g_rcStatus.top = H - statusH;
  g_rcStatus.right = W; g_rcStatus.bottom = H;
  avail = g_rcStatus.top - D(6) - y;
  lblH = D(18);
  detH = D(98);
  resH = (avail - 3 * lblH - D(14) - detH) * 62 / 100;
  if (resH < D(90)) resH = D(90);
  logH = avail - 3 * lblH - D(14) - detH - resH;
  if (logH < D(56)) {
    logH = D(56);
    resH = avail - 3 * lblH - D(14) - detH - logH;
    if (resH < D(80)) resH = D(80);
  }
  g_rcResultsLbl.left = m; g_rcResultsLbl.top = y;
  g_rcResultsLbl.right = W - m; g_rcResultsLbl.bottom = y + lblH;
  y += lblH;
  MoveWindow(g_lvResults, m, y, W - 2 * m, resH, TRUE);
  y += resH + D(6);

  g_rcDetLbl.left = m; g_rcDetLbl.top = y;
  g_rcDetLbl.right = W - m; g_rcDetLbl.bottom = y + lblH;
  y += lblH;
  g_rcDetails.left = m; g_rcDetails.top = y;
  g_rcDetails.right = W - m; g_rcDetails.bottom = y + detH;
  y += detH + D(4);

  g_rcLogLbl.left = m; g_rcLogLbl.top = y;
  g_rcLogLbl.right = W - m; g_rcLogLbl.bottom = y + lblH;
  y += lblH;
  MoveWindow(g_lbLog, m, y, W - 2 * m, logH, TRUE);

  g_rcCounts.left = m;
  g_rcCounts.right = W - m;
  g_rcCounts.top = g_rcStatus.top + D(8);
  g_rcCounts.bottom = g_rcCounts.top + D(22);
  g_rcSafety.left = m;
  g_rcSafety.right = W - m;
  g_rcSafety.top = g_rcCounts.top + D(26);
  g_rcSafety.bottom = g_rcSafety.top + D(16);
  g_rcProgress.left = m;
  g_rcProgress.top = H - D(15);
  g_rcProgress.right = W - m;
  g_rcProgress.bottom = H - D(10);

  lw = W - 2 * m - D(2);
  ListView_SetColumnWidth(g_lvDrives, 0, lw * 40 / 100);
  ListView_SetColumnWidth(g_lvDrives, 1, lw * 24 / 100);
  ListView_SetColumnWidth(g_lvDrives, 2, lw * 18 / 100);
  ListView_SetColumnWidth(g_lvDrives, 3, lw * 18 / 100);
  ListView_SetColumnWidth(g_lvResults, 0, D(44));
  ListView_SetColumnWidth(g_lvResults, 1, D(96));
  ListView_SetColumnWidth(g_lvResults, 3, D(132));
  ListView_SetColumnWidth(g_lvResults, 2, lw - D(44) - D(96) - D(132) - D(4));
}

static void BuildCounts(WCHAR *out, int cch)
{
  int total, i, high = 0, med = 0, low = 0, q = 0;
  EnterCriticalSection(&g_cs);
  total = g_itemCount;
  for (i = 0; i < total; i++) {
    if (g_items[i].risk == RISK_HIGH) high++;
    else if (g_items[i].risk == RISK_MED) med++;
    else low++;
    if (g_items[i].state == ST_QUARANTINED) q++;
  }
  LeaveCriticalSection(&g_cs);
  (void)med; (void)low; (void)q; (void)high;
  if (!g_haveScanned && g_job == 0) {
    lstrcpynW(out, HasSelection() ? S(S_HINT_IDLE) : S(S_HINT_NOSEL), cch);
    return;
  }
  swprintf(out, cch, S(S_STATUS_FMT), (long)g_scanned, total,
           (long)g_quarantined, (long)g_failedCount);
}

static void UpdateStatus(void)
{
  InvalidateRect(g_hwnd, &g_rcStatus, FALSE);
  InvalidateRect(g_hwnd, &g_rcResultsLbl, FALSE);
  InvalidateRect(g_hwnd, &g_rcScope, FALSE);
  InvalidateRect(g_hwnd, &g_rcDetails, FALSE);
  InvalidateRect(g_hwnd, &g_rcDetLbl, FALSE);
}

static BOOL AnyPending(void)
{
  int i;
  BOOL p = FALSE;
  EnterCriticalSection(&g_cs);
  for (i = 0; i < g_itemCount; i++)
    if (g_items[i].state == ST_PENDING) { p = TRUE; break; }
  LeaveCriticalSection(&g_cs);
  return p;
}


static int CountCheckedReserved(void)
{
  int k, n = 0;
  for (k = 0; k < g_driveCount; k++)
    if (g_drives[k].checked && IsReserved(g_drives[k].root)) n++;
  return n;
}

static void UpdateButtons(void)
{
  BOOL idle = (g_job == 0);
  int items;
  int row = ListView_GetNextItem(g_lvResults, -1, LVNI_SELECTED);
  int sel = RowItem(row);
  EnterCriticalSection(&g_cs);
  items = g_itemCount;
  LeaveCriticalSection(&g_cs);
  EnableWindow(g_btnRefresh, idle);
  EnableWindow(g_btnFolder, idle);
  EnableWindow(g_btnClear, idle);
  EnableWindow(g_btnSelAll, idle);
  EnableWindow(g_btnSelNone, idle);
  EnableWindow(g_btnScan, g_job ? TRUE : HasSelection());
  EnableWindow(g_btnRestore, idle && sel >= 0 && sel < items);
  EnableWindow(g_btnDel, idle && AnyPending());
  EnableWindow(g_btnUndo, idle && g_scanRootCount > 0);
  EnableWindow(g_btnImm, idle && HasSelection());
  EnableWindow(g_btnSave, idle && items > 0);
  SetWindowTextW(g_btnScan, idle ? S(S_BTN_SCAN) : S(S_BTN_STOP));
  SetWindowTextW(g_btnImm, CountCheckedReserved() > 0 ? S(S_BTN_UNIMM) : S(S_BTN_IMM));
}

static void FillDriveList(void)
{
  int i, rows;
  LVITEMW it;
  g_filling = 1;
  ListView_DeleteAllItems(g_lvDrives);
  for (i = 0; i < g_driveCount; i++) {
    Drive *d = &g_drives[i];
    WCHAR a[160], b[64], c[64];
    if (d->label[0]) swprintf(a, 160, L"\u200E%ls\u200E  —  %ls", d->root, d->label);
    else             swprintf(a, 160, L"\u200E%ls\u200E", d->root);
    FmtBytes(d->freeBytes, b, 64);
    FmtBytes(d->totalBytes, c, 64);
    ZeroMemory(&it, sizeof(it));
    it.mask = LVIF_TEXT;
    it.iItem = i;
    it.pszText = a;
    ListView_InsertItem(g_lvDrives, &it);
    ListView_SetItemText(g_lvDrives, i, 1, (LPWSTR)DriveTypeName(d->type));
    ListView_SetItemText(g_lvDrives, i, 2, b);
    ListView_SetItemText(g_lvDrives, i, 3, c);
    ListView_SetItemState(g_lvDrives, i, INDEXTOSTATEIMAGEMASK(d->checked ? 2 : 1),
                          LVIS_STATEIMAGEMASK);
  }
  rows = g_driveCount;
  if (g_scope[0]) {
    WCHAR a[MAX_PATH * 2 + 40], sw[MAX_PATH * 2 + 8];
    WrapLtr(g_scope, sw, MAX_PATH * 2 + 8);
    swprintf(a, MAX_PATH * 2 + 40, S(S_SCOPE_ROW_FMT), sw);
    ZeroMemory(&it, sizeof(it));
    it.mask = LVIF_TEXT;
    it.iItem = rows;
    it.pszText = a;
    ListView_InsertItem(g_lvDrives, &it);
    ListView_SetItemText(g_lvDrives, rows, 1, L"");
    ListView_SetItemText(g_lvDrives, rows, 2, L"");
    ListView_SetItemText(g_lvDrives, rows, 3, L"");
    ListView_SetItemState(g_lvDrives, rows, INDEXTOSTATEIMAGEMASK(g_scopeOn ? 2 : 1),
                          LVIS_STATEIMAGEMASK);
  }
  g_filling = 0;
  UpdateButtons();
  UpdateStatus();
  InvalidateRect(g_lvDrives, NULL, FALSE);
}

static int SelectedItem(void)
{
  int row = ListView_GetNextItem(g_lvResults, -1, LVNI_SELECTED);
  if (row < 0) return -1;
  return RowItem(row);
}

static void PaintDetails(HDC dc, HWND h)
{
  WCHAR lines[6][700];
  int n = 0, i, it;
  RECT r = g_rcDetails;
  int y;
  (void)h;
  RoundFill(dc, r, D(8), C_CARD, C_LINE, 1);
  it = SelectedItem();
  if (it < 0) {
    RECT t = r;
    t.left += D(12);
    t.right -= D(12);
    TextAt(dc, S(S_DET_HINT), t, g_fSmall, C_MUTED,
           DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | TALIGN);
    return;
  }
  EnterCriticalSection(&g_cs);
  if (it < g_itemCount) {
    Item *p = &g_items[it];
    WCHAR iso[MAX_PATH * 2 + 8], iso2[MAX_PATH * 2 + 8], tmp[700];
    WrapLtr(p->path, iso, MAX_PATH * 2 + 8);
    swprintf(lines[n++], 700, S(S_DET_FILE_FMT), iso);
    if (p->target && p->target[0]) {
      WrapLtr(p->target, iso2, MAX_PATH * 2 + 8);
      swprintf(lines[n++], 700, S(S_DET_PROG_FMT), iso2);
    } else {
      lstrcpynW(lines[n++], S(S_DET_NONE), 700);
    }
    tmp[0] = 0;
    if (p->openv[0]) { lstrcatW(tmp, L"open="); lstrcatW(tmp, p->openv); }
    if (p->shellv[0]) { if (tmp[0]) lstrcatW(tmp, L"   ·   "); lstrcatW(tmp, L"shellexecute="); lstrcatW(tmp, p->shellv); }
    if (p->iconv[0]) { if (tmp[0]) lstrcatW(tmp, L"   ·   "); lstrcatW(tmp, L"icon="); lstrcatW(tmp, p->iconv); }
    if (p->actionv[0]) { if (tmp[0]) lstrcatW(tmp, L"   ·   "); lstrcatW(tmp, L"action="); lstrcatW(tmp, p->actionv); }
    if (tmp[0]) lstrcpynW(lines[n++], tmp, 700);
    swprintf(lines[n++], 700, S(S_DET_RISK_FMT), RiskText(p->risk), RiskReason(p));
    if (p->src < g_scanRootCount) {
      WCHAR iso3[MAX_PATH * 2 + 8];
      WrapLtr(g_scanRoots[p->src], iso3, MAX_PATH * 2 + 8);
      swprintf(lines[n++], 700, S(S_DET_SRC_LABEL), iso3);
    }
  }
  LeaveCriticalSection(&g_cs);
  y = r.top + D(6);
  for (i = 0; i < n; i++) {
    RECT t;
    t.left = r.left + D(12);
    t.right = r.right - D(12);
    t.top = y;
    t.bottom = y + D(16);
    TextAt(dc, lines[i], t, i == 0 ? g_fBody : g_fSmall, i == 0 ? C_NAVY : C_TEXT,
           DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | TALIGN);
    y += D(16);
  }
}

static void SectionLabel(HDC dc, RECT r, const WCHAR *text)
{
  RECT bar, t;
  if (ISRTL) {
    bar.left = r.right - D(3);
    bar.right = r.right;
    t = r;
    t.right -= D(11);
  } else {
    bar.left = r.left;
    bar.right = r.left + D(3);
    t = r;
    t.left += D(11);
  }
  bar.top = r.top + D(4);
  bar.bottom = r.bottom - D(4);
  FillSolid(dc, &bar, C_GOLD);
  TextAt(dc, text, t, g_fHead, C_NAVY, DT_VCENTER | DT_SINGLELINE | TALIGN);
}

static void FillHeaderAt(HDC dc, RECT r, int yOff)
{
  int hh = g_rcHeader.bottom - g_rcHeader.top, y;
  if (hh <= 1) { FillSolid(dc, &r, C_NAVY); return; }
  for (y = r.top; y < r.bottom; y++) {
    int t = ((yOff + y) * 255) / (hh - 1);
    int rr = (int)GetRValue(C_NAVY) + ((int)GetRValue(C_NAVY2) - (int)GetRValue(C_NAVY)) * t / 255;
    int gg = (int)GetGValue(C_NAVY) + ((int)GetGValue(C_NAVY2) - (int)GetGValue(C_NAVY)) * t / 255;
    int bb = (int)GetBValue(C_NAVY) + ((int)GetBValue(C_NAVY2) - (int)GetBValue(C_NAVY)) * t / 255;
    RECT l;
    l.left = r.left; l.right = r.right; l.top = y; l.bottom = y + 1;
    FillSolid(dc, &l, RGB(rr, gg, bb));
  }
}

static void DrawHdrIcon(HDC dc, RECT r, int kind, BOOL hover)
{
  int w = r.right - r.left, h = r.bottom - r.top;
  int s = (w < h ? w : h) - D(9);
  int cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;
  COLORREF fg = hover ? C_GOLD_L : RGB(203, 216, 236);
  int bw = D(2) < 1 ? 1 : D(2);
  RECT g, chip;
  HPEN pen;
  HGDIOBJ op, ob;

  if (hover) {
    chip = r;
    chip.left += D(2); chip.right -= D(2); chip.top += D(2); chip.bottom -= D(2);
    RoundFill(dc, chip, D(7), RGB(26, 60, 106), RGB(50, 94, 156), 1);
  }
  g.left = cx - s / 2;
  g.top = cy - s / 2;
  g.right = g.left + s;
  g.bottom = g.top + s;

  if (kind == 2) {                     /* facebook: filled tile with an f */
    HGDIOBJ of;
    RECT t;
    RoundFill(dc, g, D(5), fg, 0, 0);
    of = SelectObject(dc, g_fIcon);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, hover ? RGB(29, 64, 113) : C_NAVY);
    t = g;
    t.top -= D(1);
    DrawTextW(dc, L"f", -1, &t, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, of);
    return;
  }

  pen = CreatePen(PS_SOLID, bw, fg);
  op = SelectObject(dc, pen);
  ob = SelectObject(dc, GetStockObject(NULL_BRUSH));

  if (kind == 1) {                     /* globe: ring, equator, meridian */
    int e = s * 42 / 100;
    Ellipse(dc, g.left, g.top, g.right, g.bottom);
    MoveToEx(dc, g.left + D(1), cy, NULL);
    LineTo(dc, g.right - D(1), cy);
    Ellipse(dc, cx - e / 2, g.top + D(2), cx + e / 2, g.bottom - D(2));
  } else {                             /* info: ring, dot, stem */
    int dot = s * 8 / 100;
    int sw = s * 17 / 100;
    HBRUSH br = CreateSolidBrush(fg);
    HGDIOBJ obr;
    RECT st;
    if (dot < 1) dot = 1;
    if (sw < 2) sw = 2;
    Ellipse(dc, g.left, g.top, g.right, g.bottom);
    obr = SelectObject(dc, br);
    Ellipse(dc, cx - dot, g.top + s * 24 / 100 - dot,
            cx + dot, g.top + s * 24 / 100 + dot);
    st.left = cx - sw / 2;
    st.right = st.left + sw;
    st.top = g.top + s * 48 / 100;
    st.bottom = g.bottom - s * 20 / 100;
    FillSolid(dc, &st, fg);
    SelectObject(dc, obr);
    DeleteObject(br);
  }
  SelectObject(dc, ob);
  SelectObject(dc, op);
  DeleteObject(pen);
}

static int HeaderOffset(HWND ctl)
{
  RECT wr;
  GetWindowRect(ctl, &wr);
  MapWindowPoints(NULL, GetParent(ctl), (POINT *)&wr, 2);
  return wr.top - g_rcHeader.top;
}

static void DrawOwnerButton(LPDRAWITEMSTRUCT dis)
{
  HDC dc = dis->hDC;
  RECT r = dis->rcItem;
  int id = (int)dis->CtlID;
  BOOL isDis = (dis->itemState & ODS_DISABLED) ? TRUE : FALSE;
  BOOL down = (dis->itemState & ODS_SELECTED) ? TRUE : FALSE;
  BOOL hover = GetPropW(dis->hwndItem, L"HOVER") != NULL;
  BOOL primary = (id == ID_BTN_SCAN);
  BOOL isLink = (id == ID_LINK_SITE || id == ID_LINK_FB || id == ID_LINK_ABOUT);
  COLORREF bg = (COLORREF)(ULONG_PTR)GetPropW(dis->hwndItem, L"BG");
  WCHAR text[160];
  if (!bg) bg = isLink ? C_WHITE : C_BG;
  GetWindowTextW(dis->hwndItem, text, 160);
  FillSolid(dc, &r, bg);

  if (GetPropW(dis->hwndItem, L"HDRTEXT")) {
    RECT chip = r;
    chip.left += D(2); chip.right -= D(2); chip.top += D(2); chip.bottom -= D(2);
    FillHeaderAt(dc, r, HeaderOffset(dis->hwndItem));
    if (hover && !isDis)
      RoundFill(dc, chip, D(7), RGB(26, 60, 106), RGB(50, 94, 156), 1);
    else
      StrokeRound(dc, chip, D(7), RGB(72, 104, 148), 1);
    TextAt(dc, text, chip, g_fBtn, hover ? C_GOLD_L : RGB(203, 216, 236),
           DT_CENTER | DT_VCENTER | DT_SINGLELINE | (ISRTL ? DT_RTLREADING : 0));
    return;
  }

  if (GetPropW(dis->hwndItem, L"ICON")) {
    FillHeaderAt(dc, r, HeaderOffset(dis->hwndItem));
    DrawHdrIcon(dc, r, (int)(INT_PTR)GetPropW(dis->hwndItem, L"ICON"), hover && !isDis);
    return;
  }

  if (isLink) {
    SIZE sz;
    HGDIOBJ of = SelectObject(dc, g_fSmall);
    COLORREF col = isDis ? C_MUTED : (hover ? C_GOLD_D : C_NAVY);
    RECT t = r;
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, col);
    DrawTextW(dc, text, -1, &t, DT_CENTER | DT_VCENTER | DT_SINGLELINE | (ISRTL ? DT_RTLREADING : 0));
    GetTextExtentPoint32W(dc, text, (int)wcslen(text), &sz);
    if (hover && !isDis) {
      HPEN p = CreatePen(PS_SOLID, 1, col);
      HGDIOBJ op = SelectObject(dc, p);
      int cx = (r.left + r.right) / 2;
      int yy = (r.top + r.bottom) / 2 + sz.cy / 2 - D(1);
      MoveToEx(dc, cx - sz.cx / 2, yy, NULL);
      LineTo(dc, cx + sz.cx / 2, yy);
      SelectObject(dc, op);
      DeleteObject(p);
    }
    SelectObject(dc, of);
    return;
  }

  if (primary) {
    COLORREF t1 = C_GOLD_L, t2 = C_GOLD, bd = C_GOLD_D;
    COLORREF tx = C_NAVY;
    if (isDis) { t1 = RGB(232, 232, 232); t2 = RGB(216, 216, 216); bd = RGB(200, 200, 200); tx = C_MUTED; }
    else if (down) { t1 = C_GOLD_D; t2 = RGB(150, 120, 26); }
    else if (hover) { t1 = RGB(250, 228, 150); t2 = C_GOLD_L; }
    RoundGrad(dc, r, D(8), t1, t2, bd, 1);
    TextAt(dc, text, r, g_fBtnBig, tx,
           DT_CENTER | DT_VCENTER | DT_SINGLELINE | (ISRTL ? DT_RTLREADING : 0));
  } else {
    COLORREF fill = C_WHITE, bd = C_LINE, tx = C_NAVY;
    if (isDis) { fill = RGB(248, 249, 251); bd = RGB(228, 232, 238); tx = RGB(160, 170, 184); }
    else if (down) { fill = RGB(236, 241, 248); bd = C_NAVY2; }
    else if (hover) { fill = RGB(252, 246, 228); bd = C_GOLD; }
    RoundFill(dc, r, D(8), fill, bd, 1);
    TextAt(dc, text, r, g_fBtn, tx,
           DT_CENTER | DT_VCENTER | DT_SINGLELINE | (ISRTL ? DT_RTLREADING : 0));
  }
}

static void PaintMain(HWND h)
{
  PAINTSTRUCT ps;
  HDC dc0 = BeginPaint(h, &ps);
  HDC dc = CreateCompatibleDC(dc0);
  HBITMAP bm;
  HGDIOBJ ob;
  RECT rc, badge, t, s, v, gold;
  WCHAR buf[512];
  int bs, rtl = ISRTL;

  GetClientRect(h, &rc);
  bm = CreateCompatibleBitmap(dc0, rc.right > 0 ? rc.right : 1, rc.bottom > 0 ? rc.bottom : 1);
  ob = SelectObject(dc, bm);

  FillSolid(dc, &rc, C_BG);
  FillGrad(dc, g_rcHeader, C_NAVY, C_NAVY2);
  gold.left = 0; gold.right = rc.right;
  gold.top = g_rcHeader.bottom - D(3); gold.bottom = g_rcHeader.bottom;
  FillGrad(dc, gold, C_GOLD_L, C_GOLD_D);

  bs = D(52);
  if (rtl) {
    badge.right = rc.right - D(22);
    badge.left = badge.right - bs;
  } else {
    badge.left = D(22);
    badge.right = badge.left + bs;
  }
  badge.top = D(20);
  badge.bottom = badge.top + bs;
  RoundFill(dc, badge, D(12), C_WHITE, C_GOLD, D(2));
  DrawLogo(dc, Expand(badge, -D(4)));

  if (rtl) { t.left = D(170); t.right = badge.left - D(14); }
  else     { t.left = badge.right + D(14); t.right = rc.right - D(170); }
  t.top = D(12); t.bottom = D(42);
  TextAt(dc, APP_NAME, t, g_fTitle, C_WHITE,
         DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | TALIGN);
  s = t;
  s.top = D(44); s.bottom = D(70);
  TextAt(dc, S(S_SUBTITLE), s, g_fSub, RGB(198, 212, 234),
         DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | TALIGN);

  swprintf(buf, 512, S(S_VERSION_FMT), APP_VERSION);
  if (rtl) { v.left = D(22); v.right = D(340); }
  else     { v.left = rc.right - D(340); v.right = rc.right - D(22); }
  v.top = g_rcHeader.bottom - D(32);
  v.bottom = g_rcHeader.bottom - D(10);
  TextAt(dc, buf, v, g_fSmall, RGB(150, 170, 200),
         DT_VCENTER | DT_SINGLELINE | TALIGN);

  SectionLabel(dc, g_rcDrivesLbl, S(S_SEC_DRIVES));
  {
    int dn = 0, k;
    WCHAR ct[80];
    for (k = 0; k < g_driveCount; k++) if (g_drives[k].checked) dn++;
    if (dn > 0) CountText(dn, 1, ct, 80);
    if (g_scope[0] && g_scopeOn && dn > 0) {
      WCHAR sw[600];
      WrapLtr(g_scope, sw, 600);
      swprintf(buf, 512, S(S_SCOPE_MIX_FMT), ct, sw);
    } else if (g_scope[0] && g_scopeOn) {
      WCHAR sw[600];
      WrapLtr(g_scope, sw, 600);
      swprintf(buf, 512, S(S_SCOPE_FMT), sw);
    } else if (dn > 0) {
      swprintf(buf, 512, S(S_SCOPE_FMT), ct);
    } else {
      lstrcpynW(buf, S(S_SCOPE_NONE), 512);
    }
  }
  TextAt(dc, buf, g_rcScope, g_fSmall, HasSelection() ? C_NAVY : C_MUTED,
         DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | TALIGN);
  swprintf(buf, 512, S(S_SEC_RESULTS_FMT), g_itemCount);
  SectionLabel(dc, g_rcResultsLbl, buf);
  SectionLabel(dc, g_rcDetLbl, S(S_SEC_DETAILS));
  SectionLabel(dc, g_rcLogLbl, S(S_SEC_LOG));

  {
    RECT lr;
    GetWindowRect(g_lvDrives, &lr);
    MapWindowPoints(NULL, h, (POINT *)&lr, 2);
    RoundFill(dc, Expand(lr, D(1)), D(8), C_CARD, C_LINE, 1);
    GetWindowRect(g_lvResults, &lr);
    MapWindowPoints(NULL, h, (POINT *)&lr, 2);
    RoundFill(dc, Expand(lr, D(1)), D(8), C_CARD, C_LINE, 1);
    GetWindowRect(g_lbLog, &lr);
    MapWindowPoints(NULL, h, (POINT *)&lr, 2);
    RoundFill(dc, Expand(lr, D(1)), D(8), C_CARD, C_LINE, 1);
  }
  PaintDetails(dc, h);

  FillSolid(dc, &g_rcStatus, C_WHITE);
  {
    RECT line;
    line.left = 0; line.right = rc.right;
    line.top = g_rcStatus.top; line.bottom = g_rcStatus.top + 1;
    FillSolid(dc, &line, C_LINE);
  }
  BuildCounts(buf, 512);
  TextAt(dc, buf, g_rcCounts, g_fBody, C_NAVY, DT_VCENTER | DT_SINGLELINE | TALIGN);
  TextAt(dc, S(S_SAFETY), g_rcSafety, g_fSmall, C_MUTED,
         DT_VCENTER | DT_SINGLELINE | TALIGN);

  {
    RECT tr = g_rcProgress;
    int w = tr.right - tr.left;
    RoundFill(dc, tr, D(3), RGB(226, 231, 239), 0, 0);
    if (g_job) {
      if (g_progress < 0) {
        int bw = w / 4, span = w + bw, pos = (g_phase * D(6)) % (span > 0 ? span : 1) - bw;
        RECT f = tr;
        if (pos < 0) pos = 0;
        if (pos > w - bw) pos = w - bw;
        if (rtl) { f.right = tr.right - pos; f.left = f.right - bw; }
        else     { f.left = tr.left + pos; f.right = f.left + bw; }
        if (f.left < tr.left) f.left = tr.left;
        if (f.right > tr.right) f.right = tr.right;
        RoundFill(dc, f, D(3), C_GOLD, 0, 0);
      } else {
        int pw = w * g_progress / 100;
        RECT f = tr;
        if (rtl) { f.left = tr.right - pw; f.right = tr.right; }
        else     { f.left = tr.left; f.right = tr.left + pw; }
        if (f.right > f.left) RoundFill(dc, f, D(3), C_GOLD, 0, 0);
      }
    }
  }

  BitBlt(dc0, 0, 0, rc.right, rc.bottom, dc, 0, 0, SRCCOPY);
  SelectObject(dc, ob);
  DeleteObject(bm);
  DeleteDC(dc);
  EndPaint(h, &ps);
}

/* ---- actions ---- */
static void OpenUrl(const WCHAR *url)
{
  LogAdd(L_OPEN_URL, url, NULL, 0, 0);
  ShellExecuteW(g_hwnd, L"open", url, NULL, NULL, SW_SHOWNORMAL);
}

static void CollectRoots(void)
{
  int i, n = 0;
  for (i = 0; i < g_driveCount && n < MAX_ROOTS; i++)
    if (g_drives[i].checked) lstrcpynW(g_scanRoots[n++], g_drives[i].root, MAX_PATH * 2);
  if (g_scope[0] && g_scopeOn && n < MAX_ROOTS) lstrcpynW(g_scanRoots[n++], g_scope, MAX_PATH * 2);
  g_scanRootCount = n;
}

static void StartScan(void)
{
  ScanJob *job;
  HANDLE th;
  int i, n;
  if (!HasSelection()) {
    MessageBoxW(g_hwnd, S(S_MSG_NOSEL), APP_NAME,
                MB_ICONINFORMATION | MB_OK | (ISRTL ? MB_RTLREADING : 0));
    return;
  }
  CollectRoots();
  n = g_scanRootCount;
  if (n == 0) return;

  FreeItems();
  FreeRows();
  free(g_qList); g_qList = NULL; g_qListN = 0;
  g_haveScanned = 0;
  g_scanned = 0;
  g_quarantined = 0;
  g_failedCount = 0;
  g_stopFlag = 0;
  g_undoOk = 0;
  g_undoFail = 0;
  g_progress = -1;
  g_job = 1;
  ListView_SetItemCountEx(g_lvResults, 0, LVSICF_NOSCROLL);
  SetTimer(g_hwnd, 1, 33, NULL);
  UpdateButtons();
  UpdateStatus();

  job = (ScanJob *)calloc(1, sizeof(ScanJob));
  if (!job) { g_job = 0; UpdateButtons(); return; }
  for (i = 0; i < n; i++) {
    job->roots[i] = _wcsdup(g_scanRoots[i]);
    if (!job->roots[i]) break;
    job->n = i + 1;
    LogAdd(L_START_SCAN, g_scanRoots[i], NULL, 0, 0);
  }
  if (job->n == 0) { free(job); g_job = 0; UpdateButtons(); return; }
  th = CreateThread(NULL, 0, ScanThread, job, 0, NULL);
  if (th) CloseHandle(th);
  else {
    for (i = 0; i < job->n; i++) free(job->roots[i]);
    free(job);
    g_job = 0;
    UpdateButtons();
  }
}

static void StartQuarantine(void)
{
  int sel = SelectedItem();
  HANDLE th;
  WCHAR msg[600];
  if (g_job != 0 || sel < 0) return;
  EnterCriticalSection(&g_cs);
  if (sel >= g_itemCount || g_items[sel].state != ST_PENDING) { LeaveCriticalSection(&g_cs); return; }
  LeaveCriticalSection(&g_cs);
  swprintf(msg, 600, S(S_CQ_FMT), 1);
  if (MessageBoxW(g_hwnd, msg, APP_NAME,
                  MB_ICONQUESTION | MB_YESNO | (ISRTL ? MB_RTLREADING : 0)) != IDYES)
    return;
  free(g_qList);
  g_qList = (int *)malloc(sizeof(int));
  if (!g_qList) return;
  g_qList[0] = sel;
  g_qListN = 1;
  g_quarantined = 0;
  g_failedCount = 0;
  g_stopFlag = 0;
  g_progress = 0;
  g_job = 2;
  SetTimer(g_hwnd, 1, 33, NULL);
  UpdateButtons();
  UpdateStatus();
  LogAdd(L_Q_START, NULL, NULL, 1, 0);
  th = CreateThread(NULL, 0, QuarantineThread, NULL, 0, NULL);
  if (th) CloseHandle(th); else g_job = 0;
}

static void StartQuarantineAll(void)
{
  int total, i, n = 0;
  int *list = NULL;
  HANDLE th;
  WCHAR msg[600];
  if (g_job != 0) return;
  EnterCriticalSection(&g_cs);
  total = g_itemCount;
  LeaveCriticalSection(&g_cs);
  if (total <= 0) {
    MessageBoxW(g_hwnd, S(S_MSG_NOITEM), APP_NAME,
                MB_ICONINFORMATION | MB_OK | (ISRTL ? MB_RTLREADING : 0));
    return;
  }
  swprintf(msg, 600, S(S_CQ_ALL_FMT), total);
  if (MessageBoxW(g_hwnd, msg, APP_NAME,
                  MB_ICONQUESTION | MB_YESNO | (ISRTL ? MB_RTLREADING : 0)) != IDYES)
    return;
  list = (int *)calloc((size_t)total, sizeof(int));
  if (!list) return;
  for (i = 0; i < total; i++) {
    WCHAR path[MAX_PATH * 2], iso[MAX_PATH * 2 + 8], q[900];
    BOOL pending;
    EnterCriticalSection(&g_cs);
    pending = (i < g_itemCount && g_items[i].state == ST_PENDING);
    if (pending) lstrcpynW(path, g_items[i].path, MAX_PATH * 2);
    LeaveCriticalSection(&g_cs);
    if (!pending) continue;
    WrapLtr(path, iso, MAX_PATH * 2 + 8);
    swprintf(q, 900, L"%ls\n\n%ls", iso, S(S_NOTE_NOEXEC));
    if (MessageBoxW(g_hwnd, q, APP_NAME,
                    MB_ICONQUESTION | MB_YESNO | (ISRTL ? MB_RTLREADING : 0)) == IDYES)
      list[n++] = i;
    else
      LogAdd(L_Q_SKIP, path, NULL, 0, 0);
  }
  if (n == 0) { free(list); return; }
  free(g_qList);
  g_qList = list;
  g_qListN = n;
  g_quarantined = 0;
  g_failedCount = 0;
  g_stopFlag = 0;
  g_progress = 0;
  g_job = 2;
  SetTimer(g_hwnd, 1, 33, NULL);
  UpdateButtons();
  UpdateStatus();
  LogAdd(L_Q_START, NULL, NULL, n, 0);
  th = CreateThread(NULL, 0, QuarantineThread, NULL, 0, NULL);
  if (th) CloseHandle(th); else g_job = 0;
}

static void StartUndo(void)
{
  HANDLE th;
  int n = 0, i;
  WCHAR msg[600];
  if (g_job != 0) return;
  CollectRoots();
  for (i = 0; i < g_scanRootCount; i++) n += CountRecords(g_scanRoots[i]);
  if (n == 0) {
    MessageBoxW(g_hwnd, S(S_MSG_NOQ), APP_NAME,
                MB_ICONINFORMATION | MB_OK | (ISRTL ? MB_RTLREADING : 0));
    return;
  }
  swprintf(msg, 600, S(S_CU_FMT));
  if (MessageBoxW(g_hwnd, msg, APP_NAME,
                  MB_ICONQUESTION | MB_YESNO | (ISRTL ? MB_RTLREADING : 0)) != IDYES)
    return;
  g_undoOk = 0;
  g_undoFail = 0;
  g_stopFlag = 0;
  g_progress = 0;
  g_job = 3;
  SetTimer(g_hwnd, 1, 33, NULL);
  UpdateButtons();
  UpdateStatus();
  LogAdd(L_U_START, NULL, NULL, n, 0);
  th = CreateThread(NULL, 0, UndoThread, NULL, 0, NULL);
  if (th) CloseHandle(th); else g_job = 0;
}

static void StartReserve(void)
{
  int k, reserved = 0, done = 0, fail = 0;
  WCHAR msg[700], iso[MAX_PATH * 2 + 8];
  if (g_job != 0) return;
  if (!HasSelection()) return;
  reserved = CountCheckedReserved();
  if (reserved > 0) {
    lstrcpynW(msg, S(S_CUI_FMT), 700);
  } else {
    WCHAR root[8] = L"";
    for (k = 0; k < g_driveCount; k++) if (g_drives[k].checked) { lstrcpynW(root, g_drives[k].root, 8); break; }
    WrapLtr(root, iso, MAX_PATH * 2 + 8);
    swprintf(msg, 700, S(S_CI_FMT), iso);
  }
  if (MessageBoxW(g_hwnd, msg, APP_NAME,
                  MB_ICONQUESTION | MB_YESNO | (ISRTL ? MB_RTLREADING : 0)) != IDYES)
    return;
  for (k = 0; k < g_driveCount; k++) {
    if (!g_drives[k].checked) continue;
    if (reserved > 0) {
      if (IsReserved(g_drives[k].root) && UnreserveName(g_drives[k].root)) {
        LogAdd(L_UNIMM, g_drives[k].root, NULL, 0, 0);
        done++;
      } else if (IsReserved(g_drives[k].root)) {
        LogAdd(L_NONE, g_drives[k].root, NULL, 0, 0);
        fail++;
      }
    } else {
      if (IsReserved(g_drives[k].root)) continue;
      if (ReserveName(g_drives[k].root)) {
        LogAdd(L_IMM, g_drives[k].root, NULL, 0, 0);
        done++;
      } else {
        LogAdd(L_NONE, g_drives[k].root, NULL, 0, 0);
        fail++;
      }
    }
  }
  UpdateButtons();
  UpdateStatus();
  InvalidateRect(g_hwnd, NULL, TRUE);
  (void)done; (void)fail;
}

static void OnJobDone(void)
{
  int job = g_job;
  KillTimer(g_hwnd, 1);
  g_job = 0;
  DrainLog();
  if (g_progress < 0) g_progress = 100;
  if (g_itemCount > 0) {
    EnterCriticalSection(&g_cs);
    qsort(g_items, (size_t)g_itemCount, sizeof(Item), ItemCmp);
    LeaveCriticalSection(&g_cs);
  }
  if (job == 1) RebuildRows();
  ListView_SetItemCountEx(g_lvResults, g_rows ? g_rowCount : g_itemCount, LVSICF_NOSCROLL);
  InvalidateRect(g_lvResults, NULL, TRUE);
  g_haveScanned = 1;
  if (job == 1) {
    if (g_stopFlag) LogAdd(L_STOPPED, NULL, NULL, 0, 0);
    else LogAdd(L_SCAN_DONE, NULL, NULL, (long)g_itemCount, (long)g_scanned);
    if (g_itemCount == 0 && !g_stopFlag) {
      MessageBoxW(g_hwnd, S(S_MSG_NORES), APP_NAME,
                  MB_ICONINFORMATION | MB_OK | (ISRTL ? MB_RTLREADING : 0));
    }
  } else if (job == 2) {
    LogAdd(L_Q_DONE, NULL, NULL, (long)g_undoOk, (long)g_undoFail);
    /* separate question per quarantined item that has a linked program */
    if (g_qList) {
      int i;
      for (i = 0; i < g_qListN; i++) {
        int idx = g_qList[i];
        WCHAR prog[MAX_PATH * 2];
        BOOL ask = FALSE;
        EnterCriticalSection(&g_cs);
        if (idx < g_itemCount && g_items[idx].state == ST_QUARANTINED &&
            g_items[idx].target && g_items[idx].target[0] &&
            g_items[idx].targetExists) {
          lstrcpynW(prog, g_items[idx].target, MAX_PATH * 2);
          ask = TRUE;
        }
        LeaveCriticalSection(&g_cs);
        if (ask) {
          WCHAR iso[MAX_PATH * 2 + 8], q[1200];
          WrapLtr(prog, iso, MAX_PATH * 2 + 8);
          swprintf(q, 1200, S(S_CP_TEXT), iso);
          if (MessageBoxW(g_hwnd, q, S(S_CP_TITLE),
                          MB_ICONWARNING | MB_YESNO | (ISRTL ? MB_RTLREADING : 0)) == IDYES) {
            if (!QuarantineProgram(prog))
              QLog(L_Q_FAIL, prog, NULL, (long)GetLastError(), 0);
          }
        }
      }
    }
  } else {
    LogAdd(L_U_DONE, NULL, NULL, (long)g_undoOk, (long)g_undoFail);
  }
  g_stopFlag = 0;
  UpdateButtons();
  UpdateStatus();
  InvalidateRect(g_hwnd, &g_rcDetails, FALSE);
}

static void LoadLanguage(void)
{
  HKEY k;
  WCHAR buf[16];
  DWORD type = REG_SZ, sz = sizeof(buf);
  g_lang = LANG_EN;   /* first run: English */
  if (RegOpenKeyExW(HKEY_CURRENT_USER, REG_KEY, 0, KEY_READ, &k) == ERROR_SUCCESS) {
    if (RegQueryValueExW(k, REG_VALUE, NULL, &type, (LPBYTE)buf, &sz) == ERROR_SUCCESS &&
        type == REG_SZ) {
      if (buf[0] == L'e' || buf[0] == L'E') g_lang = LANG_EN;
      else g_lang = LANG_AR;
    }
    RegCloseKey(k);
  }
}

static void SaveLanguage(void)
{
  HKEY k;
  const WCHAR *val = ISRTL ? L"ar" : L"en";
  if (RegCreateKeyExW(HKEY_CURRENT_USER, REG_KEY, 0, NULL, 0, KEY_WRITE, NULL,
                      &k, NULL) == ERROR_SUCCESS) {
    RegSetValueExW(k, REG_VALUE, 0, REG_SZ, (const BYTE *)val,
                   (DWORD)((wcslen(val) + 1) * sizeof(WCHAR)));
    RegCloseKey(k);
  }
}

static BOOL PickFolder(WCHAR *out, int cch)
{
  IFileDialog *dlg = NULL;
  BOOL ok = FALSE;
  out[0] = 0;
  if (SUCCEEDED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER,
                                 &IID_IFileDialog, (void **)&dlg))) {
    DWORD opts = 0;
    dlg->lpVtbl->GetOptions(dlg, &opts);
    dlg->lpVtbl->SetOptions(dlg, opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    dlg->lpVtbl->SetTitle(dlg, S(S_FOLDER_TITLE));
    if (SUCCEEDED(dlg->lpVtbl->Show(dlg, g_hwnd))) {
      IShellItem *item = NULL;
      if (SUCCEEDED(dlg->lpVtbl->GetResult(dlg, &item))) {
        PWSTR psz = NULL;
        if (SUCCEEDED(item->lpVtbl->GetDisplayName(item, SIGDN_FILESYSPATH, &psz))) {
          lstrcpynW(out, psz, cch);
          CoTaskMemFree(psz);
          ok = TRUE;
        }
        item->lpVtbl->Release(item);
      }
    }
    dlg->lpVtbl->Release(dlg);
  }
  if (!ok) {
    BROWSEINFOW bi;
    LPITEMIDLIST pidl;
    WCHAR disp[MAX_PATH];
    ZeroMemory(&bi, sizeof(bi));
    bi.hwndOwner = g_hwnd;
    bi.pszDisplayName = disp;
    bi.lpszTitle = S(S_FOLDER_TITLE);
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    pidl = SHBrowseForFolderW(&bi);
    if (pidl) {
      if (SHGetPathFromIDListW(pidl, out)) ok = TRUE;
      CoTaskMemFree(pidl);
    }
  }
  return ok;
}

static void SaveLogFile(void)
{
  OPENFILENAMEW ofn;
  WCHAR path[MAX_PATH * 2];
  WCHAR line[MAX_PATH * 4];
  FILE *f;
  int i;
  lstrcpynW(path, L"Sigma-AutoRun-Log.txt", MAX_PATH);
  ZeroMemory(&ofn, sizeof(ofn));
  ofn.lStructSize = sizeof(ofn);
  ofn.hwndOwner = g_hwnd;
  ofn.lpstrFilter = S(S_SAVE_FILTER);
  ofn.lpstrFile = path;
  ofn.nMaxFile = MAX_PATH * 2;
  ofn.lpstrDefExt = L"txt";
  ofn.lpstrTitle = S(S_SAVE_TITLE);
  ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
  if (!GetSaveFileNameW(&ofn)) return;
  f = _wfopen(path, L"wb");
  if (!f) {
    MessageBoxW(g_hwnd, S(S_SAVE_FAIL), APP_NAME,
                MB_ICONWARNING | MB_OK | (ISRTL ? MB_RTLREADING : 0));
    return;
  }
  fwrite("\xEF\xBB\xBF", 1, 3, f);
  {
    SYSTEMTIME st;
    GetLocalTime(&st);
    swprintf(line, MAX_PATH * 4, L"%ls %ls\r\n%ls\r\n", APP_NAME, APP_VERSION, URL_SITE);
    PutUtf8(f, line);
    swprintf(line, MAX_PATH * 4, S(S_LOG_DATE_FMT),
             st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
    PutUtf8(f, line);
    PutUtf8(f, L"\r\n");
    PutUtf8(f, S(S_NOTE_QUAR));
    PutUtf8(f, L"\r\n\r\n");
  }
  EnterCriticalSection(&g_cs);
  for (i = 0; i < g_itemCount; i++) {
    Item *p = &g_items[i];
    swprintf(line, MAX_PATH * 4, L"[%ls] [%ls] %ls", StateText(p->state), RiskText(p->risk), p->path);
    PutUtf8(f, line);
    PutUtf8(f, L"\r\n");
    if (p->target && p->target[0]) {
      swprintf(line, MAX_PATH * 4, L"    program: %ls\r\n", p->target);
      PutUtf8(f, line);
    }
    if (p->openv[0]) { swprintf(line, MAX_PATH * 4, L"    open=%ls\r\n", p->openv); PutUtf8(f, line); }
    if (p->shellv[0]) { swprintf(line, MAX_PATH * 4, L"    shellexecute=%ls\r\n", p->shellv); PutUtf8(f, line); }
    if (p->iconv[0]) { swprintf(line, MAX_PATH * 4, L"    icon=%ls\r\n", p->iconv); PutUtf8(f, line); }
    if (p->actionv[0]) { swprintf(line, MAX_PATH * 4, L"    action=%ls\r\n", p->actionv); PutUtf8(f, line); }
    swprintf(line, MAX_PATH * 4, L"    %ls\r\n", RiskReason(p));
    PutUtf8(f, line);
  }
  LeaveCriticalSection(&g_cs);
  PutUtf8(f, L"\r\n");
  PutUtf8(f, S(S_LOG_SEP));
  PutUtf8(f, L"\r\n");
  for (i = 0; i < g_logN; i++) {
    WCHAR text[1024];
    RenderLog(&g_log[i], text, 1024);
    swprintf(line, MAX_PATH * 4, L"[%ls] %ls\r\n", g_log[i].ts, text);
    PutUtf8(f, line);
  }
  fclose(f);
  LogAdd(L_SAVED, path, NULL, 0, 0);
}

/* ---- ui construction ---- */
static void CreateUi(HWND h)
{
  g_lvDrives = CreateWindowExW(0, WC_LISTVIEWW, L"",
      WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
      0, 0, 10, 10, h, (HMENU)(INT_PTR)ID_LV_DRIVES, g_hInst, NULL);
  ListView_SetExtendedListViewStyle(g_lvDrives,
      LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_CHECKBOXES);
  SendMessageW(g_lvDrives, WM_SETFONT, (WPARAM)g_fBody, TRUE);

  g_lvResults = CreateWindowExW(0, WC_LISTVIEWW, L"",
      WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL |
      LVS_SHOWSELALWAYS | LVS_OWNERDATA,
      0, 0, 10, 10, h, (HMENU)(INT_PTR)ID_LV_RESULTS, g_hInst, NULL);
  ListView_SetExtendedListViewStyle(g_lvResults,
      LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP);
  SendMessageW(g_lvResults, WM_SETFONT, (WPARAM)g_fBody, TRUE);

  g_lbLog = CreateWindowExW(0, L"LISTBOX", L"",
      WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL | LBS_NOINTEGRALHEIGHT |
      LBS_DISABLENOSCROLL | LBS_HASSTRINGS,
      0, 0, 10, 10, h, (HMENU)(INT_PTR)ID_LB_LOG, g_hInst, NULL);
  SendMessageW(g_lbLog, WM_SETFONT, (WPARAM)g_fSmall, TRUE);
  SendMessageW(g_lbLog, LB_SETHORIZONTALEXTENT, (WPARAM)D(1400), 0);

  g_btnRefresh = MakeButton(h, ID_BTN_REFRESH, S(S_BTN_REFRESH), g_fBtn, 0);
  g_btnScan    = MakeButton(h, ID_BTN_SCAN, S(S_BTN_SCAN), g_fBtnBig, 0);
  g_btnRestore = MakeButton(h, ID_BTN_RESTORE, S(S_BTN_RESTORE), g_fBtn, 0);
  g_btnUndo    = MakeButton(h, ID_BTN_UNDO, S(S_BTN_UNDO), g_fBtn, 0);
  g_btnSave    = MakeButton(h, ID_BTN_SAVE, S(S_BTN_SAVE), g_fBtn, 0);
  g_btnLang    = MakeButton(h, ID_BTN_LANG, S(S_LANG_SWITCH), g_fBtn, 1);
  SetPropW(g_btnLang, L"HDRTEXT", (HANDLE)1);
  g_btnFolder  = MakeButton(h, ID_BTN_FOLDER, S(S_BTN_FOLDER), g_fBtn, 0);
  g_btnClear   = MakeButton(h, ID_BTN_CLEAR, S(S_BTN_CLEAR), g_fBtn, 0);
  g_btnDel     = MakeButton(h, ID_BTN_DEL, S(S_BTN_DEL), g_fBtn, 0);
  g_btnImm     = MakeButton(h, ID_BTN_IMM, S(S_BTN_IMM), g_fBtn, 0);
  g_btnSelAll  = MakeButton(h, ID_BTN_SELALL, S(S_BTN_SELALL), g_fBtn, 0);
  g_btnSelNone = MakeButton(h, ID_BTN_SELNONE, S(S_BTN_SELNONE), g_fBtn, 0);
  g_linkAbout  = MakeIconButton(h, ID_LINK_ABOUT, 3);
  g_linkFb     = MakeIconButton(h, ID_LINK_FB, 2);
  g_linkSite   = MakeIconButton(h, ID_LINK_SITE, 1);

  g_tip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL,
                          WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                          CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                          h, NULL, g_hInst, NULL);
  if (g_tip) {
    SendMessageW(g_tip, TTM_SETMAXTIPWIDTH, 0, (LPARAM)D(320));
    TipSet(g_tip, h, g_linkSite, S(S_LINK_SITE), TRUE);
    TipSet(g_tip, h, g_linkFb, S(S_LINK_FB), TRUE);
    TipSet(g_tip, h, g_linkAbout, S(S_LINK_ABOUT), TRUE);
    TipSet(g_tip, h, g_btnLang, S(S_TIP_LANG), TRUE);
  }

  BuildColumns();
  Layout(h);
}

static void ApplyLanguage(HWND h)
{
  int sel = g_selDrive;
  SetWindowTextW(g_btnRefresh, S(S_BTN_REFRESH));
  SetWindowTextW(g_btnRestore, S(S_BTN_RESTORE));
  SetWindowTextW(g_btnUndo, S(S_BTN_UNDO));
  SetWindowTextW(g_btnSave, S(S_BTN_SAVE));
  SetWindowTextW(g_btnLang, S(S_LANG_SWITCH));
  SetWindowTextW(g_btnFolder, S(S_BTN_FOLDER));
  SetWindowTextW(g_btnClear, S(S_BTN_CLEAR));
  SetWindowTextW(g_btnDel, S(S_BTN_DEL));
  SetWindowTextW(g_btnSelAll, S(S_BTN_SELALL));
  SetWindowTextW(g_btnSelNone, S(S_BTN_SELNONE));
  TipSet(g_tip, h, g_linkSite, S(S_LINK_SITE), FALSE);
  TipSet(g_tip, h, g_linkFb, S(S_LINK_FB), FALSE);
  TipSet(g_tip, h, g_linkAbout, S(S_LINK_ABOUT), FALSE);
  TipSet(g_tip, h, g_btnLang, S(S_TIP_LANG), FALSE);
  BuildColumns();
  UpdateButtons();
  FillDriveList();
  if (sel >= 0 && sel < g_driveCount) {
    ListView_SetItemState(g_lvDrives, sel, LVIS_SELECTED | LVIS_FOCUSED,
                          LVIS_SELECTED | LVIS_FOCUSED);
    g_selDrive = sel;
  }
  ListView_SetItemCountEx(g_lvResults, g_rows ? g_rowCount : g_itemCount, LVSICF_NOSCROLL);
  InvalidateRect(g_lvResults, NULL, TRUE);
  ReloadLogView();
  Layout(h);
  RedrawWindow(h, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

/* ---- main window proc ---- */
static LRESULT CALLBACK MainProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
  switch (msg) {
  case WM_CREATE:
    CreateUi(h);
    return 0;

  case WM_SIZE:
    if (wp != SIZE_MINIMIZED) {
      Layout(h);
      RedrawWindow(h, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
    }
    return 0;

  case WM_GETMINMAXINFO: {
    MINMAXINFO *mm = (MINMAXINFO *)lp;
    mm->ptMinTrackSize.x = D(900);
    mm->ptMinTrackSize.y = D(700);
    return 0;
  }

  case WM_ERASEBKGND:
    return 1;

  case WM_PAINT:
    PaintMain(h);
    return 0;

  case WM_DRAWITEM:
    DrawOwnerButton((LPDRAWITEMSTRUCT)lp);
    return TRUE;

  case WM_CTLCOLORLISTBOX: {
    HDC dc = (HDC)wp;
    SetTextColor(dc, C_TEXT);
    SetBkColor(dc, C_WHITE);
    return (LRESULT)g_brCard;
  }

  case WM_TIMER:
    if (wp == 1 && g_job) {
      int n;
      g_phase++;
      DrainLog();
      EnterCriticalSection(&g_cs);
      n = g_itemCount;
      LeaveCriticalSection(&g_cs);
      ListView_SetItemCountEx(g_lvResults, g_rows ? g_rowCount : n, LVSICF_NOSCROLL);
      UpdateStatus();
      InvalidateRect(h, &g_rcProgress, FALSE);
    }
    return 0;

  case WM_APP_DONE:
    OnJobDone();
    return 0;

  case WM_COMMAND:
    switch (LOWORD(wp)) {
    case ID_BTN_REFRESH: {
      int n;
      RefreshDrives();
      FillDriveList();
      n = g_driveCount;
      LogAdd(L_DRIVES, NULL, NULL, n, 0);
      if (n == 0)
        MessageBoxW(h, S(S_MSG_NODRIVES), APP_NAME,
                    MB_ICONINFORMATION | MB_OK | (ISRTL ? MB_RTLREADING : 0));
      UpdateStatus();
      return 0;
    }
    case ID_BTN_SCAN:
      if (g_job) { g_stopFlag = 1; LogAdd(L_STOP_REQ, NULL, NULL, 0, 0); }
      else StartScan();
      return 0;
    case ID_BTN_RESTORE: StartQuarantine(); return 0;
    case ID_BTN_DEL: StartQuarantineAll(); return 0;
    case ID_BTN_UNDO: StartUndo(); return 0;
    case ID_BTN_IMM: StartReserve(); return 0;
    case ID_BTN_SAVE: SaveLogFile(); return 0;
    case ID_BTN_FOLDER: {
      WCHAR picked[MAX_PATH * 2];
      picked[0] = 0;
      if (PickFolder(picked, MAX_PATH * 2)) {
        lstrcpynW(g_scope, picked, MAX_PATH * 2);
        g_scopeOn = TRUE;
        LogAdd(L_SCOPE, g_scope, NULL, 0, 0);
        FillDriveList();
        UpdateStatus();
        InvalidateRect(h, NULL, TRUE);
      }
      return 0;
    }
    case ID_BTN_CLEAR:
      g_scope[0] = 0;
      g_scopeOn = FALSE;
      LogAdd(L_SCOPE_ALL, NULL, NULL, 0, 0);
      FillDriveList();
      UpdateStatus();
      InvalidateRect(h, NULL, TRUE);
      return 0;
    case ID_BTN_SELALL:
    case ID_BTN_SELNONE: {
      int on = (LOWORD(wp) == ID_BTN_SELALL) ? 1 : 0;
      int k;
      for (k = 0; k < g_driveCount; k++) g_drives[k].checked = on ? TRUE : FALSE;
      if (g_scope[0]) g_scopeOn = on ? TRUE : FALSE;
      FillDriveList();
      UpdateStatus();
      return 0;
    }
    case ID_BTN_LANG:
      g_lang = ISRTL ? LANG_EN : LANG_AR;
      SaveLanguage();
      LogAdd(L_LANG, NULL, NULL, 0, 0);
      ApplyLanguage(h);
      return 0;
    case ID_LINK_SITE: OpenUrl(URL_SITE); return 0;
    case ID_LINK_FB: OpenUrl(URL_FB); return 0;
    case ID_LINK_ABOUT: ShowAbout(h); return 0;
    }
    break;

  case WM_NOTIFY: {
    NMHDR *nh = (NMHDR *)lp;
    if (nh->idFrom == ID_LV_RESULTS) {
      if (nh->code == LVN_GETDISPINFO) {
        NMLVDISPINFOW *di = (NMLVDISPINFOW *)lp;
        if (di->item.mask & LVIF_TEXT) {
          static WCHAR buf[700];
          int row = di->item.iItem, sub = di->item.iSubItem;
          int it, src;
          buf[0] = 0;
          EnterCriticalSection(&g_cs);
          it = RowItem(row);
          src = RowSrc(row);
          if (it < 0 && src >= 0 && src < g_scanRootCount) {
            if (sub == 2) {
              WCHAR rw[MAX_PATH * 2 + 8], ct[80], hd[MAX_PATH * 2 + 120];
              int cnt = 0, k;
              for (k = 0; k < g_itemCount; k++) if (g_items[k].src == src) cnt++;
              CountText(cnt, 0, ct, 80);
              WrapLtr(g_scanRoots[src], rw, MAX_PATH * 2 + 8);
              swprintf(hd, MAX_PATH * 2 + 120, S(S_SRC_HDR_FMT), rw, ct);
              lstrcpynW(buf, hd, 700);
            }
          } else if (it >= 0 && it < g_itemCount) {
            Item *p = &g_items[it];
            switch (sub) {
            case 0: swprintf(buf, 700, L"%d", it + 1); break;
            case 1: lstrcpynW(buf, RiskText(p->risk), 700); break;
            case 2: WrapLtr(p->path, buf, 700); break;
            case 3: lstrcpynW(buf, StateText(p->state), 700); break;
            }
          }
          LeaveCriticalSection(&g_cs);
          di->item.pszText = buf;
        }
        return 0;
      }
      if (nh->code == NM_CUSTOMDRAW) {
        NMLVCUSTOMDRAW *cd = (NMLVCUSTOMDRAW *)lp;
        switch (cd->nmcd.dwDrawStage) {
        case CDDS_PREPAINT:
          return CDRF_NOTIFYITEMDRAW;
        case CDDS_ITEMPREPAINT:
          return CDRF_NOTIFYSUBITEMDRAW;
        case CDDS_ITEMPREPAINT | CDDS_SUBITEM: {
          int row = (int)cd->nmcd.dwItemSpec;
          int it = RowItem(row), src = RowSrc(row);
          BYTE st = 0, rk = RISK_LOW;
          cd->clrTextBk = (row & 1) ? RGB(249, 251, 254) : C_WHITE;
          cd->clrText = C_TEXT;
          if (it < 0 && src >= 0) {
            cd->clrTextBk = RGB(228, 236, 248);
            cd->clrText = C_NAVY;
            SelectObject(cd->nmcd.hdc, g_fHead);
            return CDRF_NEWFONT;
          }
          EnterCriticalSection(&g_cs);
          if (it >= 0 && it < g_itemCount) { st = g_items[it].state; rk = g_items[it].risk; }
          LeaveCriticalSection(&g_cs);
          if (cd->iSubItem == 3) {
            cd->clrText = (st == ST_QUARANTINED) ? C_GREEN :
                          (st == ST_FAILED) ? C_RED : C_MUTED;
          } else if (cd->iSubItem == 1) {
            cd->clrText = (rk == RISK_HIGH) ? C_RED : (rk == RISK_MED ? C_ORANGE : C_MUTED);
          }
          return CDRF_NEWFONT;
        }
        }
        return CDRF_DODEFAULT;
      }
      if (nh->code == LVN_ITEMCHANGED) {
        NMLISTVIEW *nv = (NMLISTVIEW *)lp;
        if ((nv->uChanged & LVIF_STATE) &&
            ((nv->uOldState ^ nv->uNewState) & LVIS_SELECTED)) {
          UpdateButtons();
          InvalidateRect(h, &g_rcDetails, FALSE);
          InvalidateRect(h, &g_rcDetLbl, FALSE);
        }
        return 0;
      }
      if (nh->code == NM_DBLCLK) {
        int row = ListView_GetNextItem(g_lvResults, -1, LVNI_SELECTED);
        int i = RowItem(row);
        if (i >= 0 && i < g_itemCount) {
          WCHAR cmd[MAX_PATH * 2 + 32];
          EnterCriticalSection(&g_cs);
          swprintf(cmd, MAX_PATH * 2 + 32, L"/select,\"%ls\"", g_items[i].path);
          LeaveCriticalSection(&g_cs);
          ShellExecuteW(h, L"open", L"explorer.exe", cmd, NULL, SW_SHOWNORMAL);
        }
        return 0;
      }
    }
    if (nh->idFrom == ID_LV_DRIVES && nh->code == LVN_ITEMCHANGED) {
      NMLISTVIEW *nv = (NMLISTVIEW *)lp;
      if (!g_filling && (nv->uChanged & LVIF_STATE) &&
          ((nv->uOldState ^ nv->uNewState) & LVIS_STATEIMAGEMASK)) {
        int on = (((nv->uNewState & LVIS_STATEIMAGEMASK) >> 12) == 2) ? 1 : 0;
        if (nv->iItem >= 0 && nv->iItem < g_driveCount)
          g_drives[nv->iItem].checked = on ? TRUE : FALSE;
        else if (nv->iItem == g_driveCount && g_scope[0])
          g_scopeOn = on ? TRUE : FALSE;
        UpdateButtons();
        UpdateStatus();
        InvalidateRect(g_lvDrives, NULL, FALSE);
      }
      return 0;
    }
    if (nh->idFrom == ID_LV_DRIVES && nh->code == NM_CUSTOMDRAW) {
      NMLVCUSTOMDRAW *cd = (NMLVCUSTOMDRAW *)lp;
      switch (cd->nmcd.dwDrawStage) {
      case CDDS_PREPAINT:
        return CDRF_NOTIFYITEMDRAW;
      case CDDS_ITEMPREPAINT: {
        int i = (int)cd->nmcd.dwItemSpec;
        int on = 0;
        if (i >= 0 && i < g_driveCount) on = g_drives[i].checked;
        else if (i == g_driveCount && g_scope[0]) on = g_scopeOn;
        if (on) {
          cd->clrTextBk = RGB(252, 246, 226);
          cd->clrText = C_NAVY;
          return CDRF_NEWFONT;
        }
        return CDRF_DODEFAULT;
      }
      }
      return CDRF_DODEFAULT;
    }
    break;
  }

  case WM_DESTROY:
    KillTimer(h, 1);
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcW(h, msg, wp, lp);
}

/* ---- about window ---- */
static HWND g_abSite, g_abFb, g_abClose;
static RECT g_abHeader, g_abBody;

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmdline, int nShow)
{
  WNDCLASSEXW wc;
  MSG msg;
  HDC screen;
  RECT wa, r;
  int w, h, x, y;
  INITCOMMONCONTROLSEX icc;
  (void)hPrev;
  (void)cmdline;

  g_hInst = hInst;
  InitializeCriticalSection(&g_cs);
  CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
  g_progress = 0;
  LoadLanguage();

  screen = GetDC(NULL);
  g_dpi = GetDeviceCaps(screen, LOGPIXELSX);
  ReleaseDC(NULL, screen);
  if (g_dpi < 96) g_dpi = 96;

  icc.dwSize = sizeof(icc);
  icc.dwICC = ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES;
  InitCommonControlsEx(&icc);

  g_fTitle  = MakeFont(17, FW_BOLD, L"Segoe UI");
  g_fSub    = MakeFont(10, FW_NORMAL, L"Tahoma");
  g_fHead   = MakeFont(10, FW_BOLD, L"Tahoma");
  g_fBody   = MakeFont(9, FW_NORMAL, L"Tahoma");
  g_fSmall  = MakeFont(8, FW_NORMAL, L"Tahoma");
  g_fBtn    = MakeFont(9, FW_BOLD, L"Tahoma");
  g_fBtnBig = MakeFont(11, FW_BOLD, L"Tahoma");
  g_fIcon   = MakeFont(12, FW_BOLD, L"Segoe UI");
  g_brBg    = CreateSolidBrush(C_BG);
  g_brCard  = CreateSolidBrush(C_WHITE);

  ZeroMemory(&wc, sizeof(wc));
  wc.cbSize = sizeof(wc);
  wc.lpfnWndProc = MainProc;
  wc.hInstance = hInst;
  wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(1));
  wc.hIconSm = LoadIconW(hInst, MAKEINTRESOURCEW(1));
  wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
  wc.lpszClassName = L"SigmaAutoRunWnd";
  if (!RegisterClassExW(&wc)) return 1;

  ZeroMemory(&wc, sizeof(wc));
  wc.cbSize = sizeof(wc);
  wc.lpfnWndProc = AboutProc;
  wc.hInstance = hInst;
  wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
  wc.lpszClassName = L"SigmaAutoRunAboutWnd";
  if (!RegisterClassExW(&wc)) return 1;

  SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
  w = D(1000);
  h = D(780);
  if (w > (wa.right - wa.left) - D(24)) w = (wa.right - wa.left) - D(24);
  if (h > (wa.bottom - wa.top) - D(24)) h = (wa.bottom - wa.top) - D(24);
  r.left = 0; r.top = 0; r.right = w; r.bottom = h;
  AdjustWindowRectEx(&r, WS_OVERLAPPEDWINDOW, FALSE, 0);
  w = r.right - r.left;
  h = r.bottom - r.top;
  x = wa.left + ((wa.right - wa.left) - w) / 2;
  y = wa.top + ((wa.bottom - wa.top) - h) / 2;

  g_hwnd = CreateWindowExW(0, L"SigmaAutoRunWnd",
                           L"Sigma AutoRun Killer - Sigma 4PC",
                           (WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX) | WS_CLIPCHILDREN,
                           x, y, w, h, NULL, NULL, hInst, NULL);
  if (!g_hwnd) return 1;
  ShowWindow(g_hwnd, nShow);
  UpdateWindow(g_hwnd);

  RefreshDrives();
  FillDriveList();
  LogAdd(L_READY, NULL, NULL, g_driveCount, 0);
  UpdateStatus();

  while (GetMessageW(&msg, NULL, 0, 0)) {
    if (!IsDialogMessageW(g_hwnd, &msg)) {
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
    }
  }
  return (int)msg.wParam;
}

static void SetButtonBg(HWND b, COLORREF c)
{
  SetPropW(b, L"BG", (HANDLE)(ULONG_PTR)c);
}

static void AboutLayout(HWND h)
{
  RECT rc;
  int rtl = ISRTL;
  GetClientRect(h, &rc);
  g_abHeader.left = 0; g_abHeader.top = 0;
  g_abHeader.right = rc.right; g_abHeader.bottom = D(88);
  g_abBody.left = D(24); g_abBody.top = g_abHeader.bottom + D(14);
  g_abBody.right = rc.right - D(24); g_abBody.bottom = rc.bottom - D(56);
  if (rtl) {
    MoveWindow(g_abClose, rc.right - D(24) - D(110), rc.bottom - D(44), D(110), D(30), TRUE);
    MoveWindow(g_abSite, D(24), rc.bottom - D(44), D(110), D(30), TRUE);
    MoveWindow(g_abFb, D(24) + D(120), rc.bottom - D(44), D(120), D(30), TRUE);
  } else {
    MoveWindow(g_abClose, D(24), rc.bottom - D(44), D(110), D(30), TRUE);
    MoveWindow(g_abSite, rc.right - D(24) - D(110), rc.bottom - D(44), D(110), D(30), TRUE);
    MoveWindow(g_abFb, rc.right - D(24) - D(110) - D(10) - D(120), rc.bottom - D(44), D(120), D(30), TRUE);
  }
}

static void AboutPaint(HWND h)
{
  PAINTSTRUCT ps;
  HDC dc0 = BeginPaint(h, &ps);
  HDC dc = CreateCompatibleDC(dc0);
  RECT rc, badge, t, s, gold, b;
  HBITMAP bm;
  HGDIOBJ ob;
  WCHAR buf[256];
  int rtl = ISRTL;
  GetClientRect(h, &rc);
  bm = CreateCompatibleBitmap(dc0, rc.right > 0 ? rc.right : 1, rc.bottom > 0 ? rc.bottom : 1);
  ob = SelectObject(dc, bm);
  FillSolid(dc, &rc, C_WHITE);
  FillGrad(dc, g_abHeader, C_NAVY, C_NAVY2);
  gold.left = 0; gold.right = rc.right;
  gold.top = g_abHeader.bottom - D(3); gold.bottom = g_abHeader.bottom;
  FillGrad(dc, gold, C_GOLD_L, C_GOLD_D);

  if (rtl) { badge.right = rc.right - D(20); badge.left = badge.right - D(46); }
  else     { badge.left = D(20); badge.right = badge.left + D(46); }
  badge.top = D(18);
  badge.bottom = badge.top + D(46);
  RoundFill(dc, badge, D(10), C_WHITE, C_GOLD, D(2));
  DrawLogo(dc, Expand(badge, -D(4)));

  if (rtl) { t.left = D(24); t.right = badge.left - D(12); }
  else     { t.left = badge.right + D(12); t.right = rc.right - D(24); }
  t.top = D(14); t.bottom = D(42);
  TextAt(dc, APP_NAME, t, g_fHead, C_WHITE,
         DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | TALIGN);
  s = t;
  s.top = D(44); s.bottom = D(68);
  swprintf(buf, 256, S(S_VERSION_FMT), APP_VERSION);
  TextAt(dc, buf, s, g_fSmall, RGB(196, 210, 234),
         DT_VCENTER | DT_SINGLELINE | TALIGN);

  b = g_abBody;
  b.bottom = b.top + D(44);
  TextAt(dc, S(S_ABOUT_DESC), b, g_fBody, C_TEXT, DT_WORDBREAK | TALIGN);

  b.top = b.bottom + D(10);
  b.bottom = b.top + D(150);
  TextAt(dc, S(S_ABOUT_BULLETS), b, g_fBody, C_TEXT,
         DT_WORDBREAK | DT_EDITCONTROL | TALIGN);

  b.top = rc.bottom - D(96);
  b.bottom = b.top + D(20);
  TextAt(dc, S(S_ABOUT_COPY), b, g_fSmall, C_MUTED, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

  BitBlt(dc0, 0, 0, rc.right, rc.bottom, dc, 0, 0, SRCCOPY);
  SelectObject(dc, ob);
  DeleteObject(bm);
  DeleteDC(dc);
  EndPaint(h, &ps);
}

static LRESULT CALLBACK AboutProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
  switch (msg) {
  case WM_CREATE:
    g_abSite = MakeButton(h, ID_LINK_SITE, S(S_LINK_SITE), g_fSmall, 1);
    g_abFb = MakeButton(h, ID_LINK_FB, S(S_LINK_FB), g_fSmall, 1);
    g_abClose = MakeButton(h, ID_ABOUT_CLOSE, S(S_ABOUT_CLOSE), g_fBtn, 0);
    SetButtonBg(g_abSite, C_WHITE);
    SetButtonBg(g_abFb, C_WHITE);
    SetButtonBg(g_abClose, C_WHITE);
    AboutLayout(h);
    return 0;
  case WM_SIZE:
    AboutLayout(h);
    InvalidateRect(h, NULL, FALSE);
    return 0;
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT:
    AboutPaint(h);
    return 0;
  case WM_DRAWITEM:
    DrawOwnerButton((LPDRAWITEMSTRUCT)lp);
    return TRUE;
  case WM_COMMAND:
    switch (LOWORD(wp)) {
    case ID_LINK_SITE: OpenUrl(URL_SITE); return 0;
    case ID_LINK_FB: OpenUrl(URL_FB); return 0;
    case ID_ABOUT_CLOSE:
    case IDCANCEL: DestroyWindow(h); return 0;
    }
    break;
  case WM_CLOSE:
    DestroyWindow(h);
    return 0;
  case WM_DESTROY:
    g_about = NULL;
    return 0;
  }
  return DefWindowProcW(h, msg, wp, lp);
}

static void ShowAbout(HWND owner)
{
  MSG msg;
  RECT orc, wr;
  int w = D(560), h = D(460);
  if (g_about) { SetForegroundWindow(g_about); return; }
  GetWindowRect(owner, &orc);
  wr.left = orc.left + ((orc.right - orc.left) - w) / 2;
  wr.top = orc.top + ((orc.bottom - orc.top) - h) / 2;
  g_about = CreateWindowExW(WS_EX_DLGMODALFRAME, L"SigmaAboutWnd", S(S_ABOUT_TITLE),
                            WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                            wr.left, wr.top, w, h, owner, NULL, g_hInst, NULL);
  if (!g_about) return;
  EnableWindow(owner, FALSE);
  SetForegroundWindow(g_about);
  while (IsWindow(g_about) && GetMessageW(&msg, NULL, 0, 0)) {
    if (!IsDialogMessageW(g_about, &msg)) {
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
    }
  }
  EnableWindow(owner, TRUE);
  SetActiveWindow(owner);
}
