# گزارش بررسی کد — PVM Control Engine

تاریخ بررسی: 2026-12-10 · شاخه: `arena/ca580be0-pvm-control-engine` · حجم: ~5,050 خط C++17 در 60 فایل

> به‌روزرسانی: فازهای ۰، ۱ و ۲ برنامه پایین اجرا شده‌اند (تاریخچه در commit های همین شاخه).

---

## خلاصه مدیریتی

| وضعیت | مورد |
|---|---|
| ⛔ بحرانی | پروژه **اصلاً کامپایل نمی‌شود** — ۸ فایل شامل کانفلیکت مرج حل‌نشده و commit‌شده |
| 🟡 مهم | قاطی شدن لایه‌ها در `commands/`، `using namespace std` در ۳۱ هدر، include های نسبی `../` |
| 🟡 مهم | پروکتول خطای «رشته جادویی» UnAuthorized در ۱۹ فایل پراکنده |
| 🟢 خوب | تفکیک ماژولار، الگوی Command، مستندسازی عالی، بدون وابستگی خارجی، توجه به امنیت |

جمع‌بندی: کیفیت کد از میانگین بالاتر است، اما پروژه هم‌اکنون در وضعیت خراب (broken build) است و سه بدهی ساختاری اصلی دارد که مانع «تغییر راحت و آپدیت‌پذیری» می‌شوند.

---

## ۱. بحرانی — بیلد خراب است (کانفلیکت حل‌نشده)

علامت‌های `<<<<<<< HEAD` / `=======` / `>>>>>>> arena/bc9d2222-pvm-control-engine` در این ۸ فایل باقی مانده‌اند:

- `CMakeLists.txt`
- `cli/HelpCommand.cpp`
- `cli/ListCommandsCommand.cpp`
- `commands/SbellCommands.cpp`
- `commands/VMCommand.hpp` / `commands/VMCommand.cpp`
- `commands/VMActionCommand.hpp` / `commands/VMActionCommand.cpp`

تأیید با کامپایلر:

```
commands/VMCommand.hpp:15:1: error: version control conflict marker in file
```

**ریشه:** کامیت `c6e55a0` («Merge branch 'feature/vdi-template-pvm-control-engine'») کانفلیکت‌ها را بدون حل commit کرده است. دو معماری در تضادند:

- **سمت HEAD:** منطق قدیمی inline در `VMActionCommand` (توابع `confirm` / `buildParams` / `isDestructive` داخل خود کلاس، resolve از طریق `VMInfoCommand::resolve`).
- **سمت ورودی (`arena/bc9d2222`):** معماری جدیدتر با موتور مشترک `PowerActionRunner`، `PowerArgs`، `ActionTarget` (resolve سراسری UUID بین خانواده‌ها)، `IdentifierResolver` و `VdiQuery`.

**نکته تصمیم‌گیری:** فایل‌های کمکی سمت ورودی روی دیسک وجود دارند و `VDICommand.cpp` و بقیه کد VDI به آن‌ها `#include` می‌دهند؛ اما در سمت HEAD از `CMakeLists.txt` حذف شده‌اند. بنابراین **رفع کانفلیکت باید معماری جدید (سمت ورودی) را مبنا بگیرد** و موارد مفید HEAD (مثل خطوط راهنمای usage) را به‌صورت اجتماع (union) اضافه کند. در نهایت `VMActionCommand` باید مثل `VDIActionCommand` به `PowerActionRunner` واگذار کند تا تکرار حذف شود.

---

## ۲. نقاط قوت فعلی (حفظ شوند)

1. **تقسیم ماژولار:** `auth/` · `cli/` · `client/` · `commands/` · `utils/` · `tests/`
2. **الگوی Command + فابریک:** `BaseCommand` → `SbellCommands::create` — افزودن کامند جدید ساده و در کامنت‌ها مستند است.
3. **فایل‌های کوچک با مسئولیت واحد:** اغلب ۵۰–۲۰۰ خط.
4. **هم‌سازی منطق مشترک در مسیر درست:** `IdentifierResolver`، `PowerActionRunner`، `PowerArgs` — الگوی fetch → resolve → format در حال استاندارد شدن است.
5. **بدون وابستگی خارجی:** تصمیم مستندشده (پارسر XML مینیمال بر اساس find).
6. **کامنت‌های «چرا» محور** نه «چه چیزی» — کیفیت مستندسازی بالاست.
7. **حساسیت امنیتی:** توکن با مجوز 0600 (حتی هنگام ساخت)، فیلدهای پسورد دسکتاپ عمداً parse نمی‌شوند.

---

## ۳. مشکلات ساختاری و کد (به ترتیب اولویت)

### الف) ساختار پوشه‌ها و وابستگی‌ها

| # | مشکل | پیشنهاد |
|---|---|---|
| 1 | همه کلاس‌ها در **namespace سراسری** (بدون namespace پروژه) — ریسک برخورد نام با هر افزودنی | معرفی `namespace pvm` |
| 2 | `using namespace std;` در **۳۱ هدر** — به هر ترنسیشن‌یونیتی که include کند نشت می‌کند (ضدالگوی کلاسیک) | حذف کامل از هدرها |
| 3 | **۳۷ include نسبی `../`** — با هر جابه‌جایی فایل می‌شکنند | ریشه include در CMake و مسیرهای ثابت مثل `<pvm/utils/Xml.hpp>` |
| 4 | پوشه `commands/` دو لایه را قاطی کرده: هندلرهای CLI (`VMCommand`, `VDICommand`…) **و** سرویس‌های دامنه (`ObjectsQuery`, `VdiQuery`, `IdentifierResolver`, `ActionTarget`, `PowerArgs`, `PowerActionRunner`) — این‌ها «کامند» نیستند | تفکیک به `commands/` · `services/` · `models/` |
| 5 | مدل‌ها داخل هدر query ها: `VmRecord` در `ObjectsQuery.hpp`، `DesktopRecord` در `VdiQuery.hpp` | انتقال به `models/` — فرمت‌دهنده‌ها دیگر به query وابسته نمی‌شوند |
| 6 | `Format.hpp` دو مسئولیت دارد: قالب‌بندی جدول **و** تبدیل‌های عددی lenient (پارس) | تفکیک به دو هدر کوچک |

### ب) کد تمیز و کاهش کپلینگ

| # | مشکل | پیشنهاد |
|---|---|---|
| 7 | **پروتکل خطای رشته‌ای:** کامندها پاسخ خام XML را «دست‌نخورده رد می‌کنند» و `CliApp` با `find("<what>UnAuthorized</what>")` واکنش نشان می‌دهد — پراکنده در ۱۹ فایل | نوع نتیجه (`Result`) یا استثنای تایپ‌شده (`SessionExpired`) با **یک نقطه تصمیم** |
| 8 | ساخت XML با concat رشته‌ای **بدون escape**: `Login::authenticate` یوزرنیم/پسورد را مستقیم در XML می‌چسباند — پسورد حاوی `<` یا `&` XML را می‌شکند (باگ بالقوه) | `Xml::escape` و استفاده در نقاط ورودی کاربر |
| 9 | ثابت‌های پراکنده: نام باینری `sbell`، نام ماژول‌ها (`user`, `vm`)، انواع object (`pvm_vmm_virtual_machine` و…) در چند فایل | یک هدر `constants` (single source of truth) |
| 10 | تکرار الگوی fetch → failure passthrough → resolve → format در خانواده‌های VM / VDI / VDITemplate؛ نسخه HEAD که `VMActionCommand` هنوز confirm/buildParams موازی دارد | یکپارچه‌سازی روی `PowerActionRunner` (همان موتوری که VDI استفاده می‌کند) |
| 11 | I/O تعاملی (پرسش `[y/N]`) داخل کلاس کامند — تست‌پذیری را سخت می‌کند | تزریق رابط تأیید (port) یا حداقل جداسازی تابع خالص |
| 12 | ناهماهنگی نام‌گذاری: `VdiQuery` در برابر `VDICommand` / `VMStatusCommand` | یک قرارداد واحد برای سرواژه‌ها (مثلاً همیشه `Vdi` یا همیشه `VDI`) |

### ج) بیلد و تست

| # | مشکل | پیشنهاد |
|---|---|---|
| 13 | لیست منابع در CMake بین دو تارگت (`sbell-client` و `parse-smoke`) **کپی دستی** شده و باید همگام بماند — همین drift باعث گم شدن فایل‌ها در کانفلیکت شد | کتابخانه مشترک `pvm_core` + اگزکیوبل‌های نازک |
| 14 | بدون هشدار کامپایلر (`-Wall -Wextra`) و بدون CTest | فعال‌سازی هشدارها + `enable_testing()` |
| 15 | تست‌ها فقط یک smoke test دستی (`parse-smoke`) با فایل XML خارجی؛ توابع کاملاً خالص (`IdentifierResolver`, `PowerArgsParser`, `Format::`, `Xml::`) بدون تست مانده‌اند | unit test سبک (assert-based یا فریم‌ورک کوچک) ثبت‌شده در CTest |

---

## ۴. برنامه پیشنهادی ریفکتورینگ (فازبندی)

**قرارداد همه فازها:** رفتار بیرونی CLI تغییر نمی‌کند (سازگاری حفظ می‌شود)؛ هر فاز مستقل قابل merge است.

### فاز ۰ — احیای بیلد (فوری، کوچک)
1. حل ۸ کانفلیکت با مبنای معماری جدید (اتحاد منطقی: سمت ورودی + خطوط راهنمای HEAD).
2. یکپارچه‌سازی `VMActionCommand` با `PowerActionRunner` (حذف نسخه موازی).
3. `CMakeLists.txt` با فهرست کامل و بدون علامت کانفلیکت.
4. کامپایل تمیز با `-Wall -Wextra` و رفع هشدارها.

### فاز ۱ — ساختار پوشه‌ها و وابستگی
- چیدمان پیشنهادی:

```
PVM_Control_Engine/
├── CMakeLists.txt
├── include/pvm/           # هدرهای عمومی
│   ├── core/              # models (VmRecord, DesktopRecord, Identifiable) + Xml, Format
│   ├── sbell/             # SbellClient, Process, queries (ObjectsQuery, VdiQuery), constants
│   ├── auth/              # Login, TokenStore
│   └── cli/               # CliApp, BaseCommand, command ها, CommandAliases
├── src/                   # پیاده‌سازی‌ها به همان ساختار
│   └── main.cpp
└── tests/
```

- حذف include های `../` → مسیرهای `<pvm/...>`.
- `namespace pvm` برای همه انواع.
- حذف `using namespace std;` از تمام هدرها.
- تفکیک `models/` از `services/` و `commands/`.
- کتابخانه `pvm_core` در CMake، لینک‌شده توسط هر دو اگزکیوبل.

### فاز ۲ — کاهش کپلینگ و کد تمیز
- تایپ کردن خطاها: `SessionExpired` / `CommandResult` به‌جای sniff کردن رشته خام در چند لایه.
- `Xml::escape` و استفاده در `Login` (و هر نقطه ورودی کاربر).
- هدر `constants` برای نام باینری/ماژول‌ها/انواع object.
- تفکیک `Format` (قالب‌بندی) از تبدیل‌های عددی.
- یکپارچه‌سازی کامل خانواده‌های VM/VDI/VDITemplate روی موتور مشترک.

### فاز ۳ — تست و CI
- unit test برای هسته خالص (`IdentifierResolver`, `PowerArgsParser`, `Format`, `Xml`) در CTest.
- `parse-smoke` به‌عنوان تست یکپارچگی در CTest.
- (اختیاری) workflow گیت‌هاب‌اکشنز برای build + test.

**تخمین:** فاز ۰ کوچک و فوری؛ فازهای ۱–۲ متوسط و مکانیکی؛ فاز ۳ سبک.

---

## ۵. نتیجه‌گیری

- معماری پایه **سالم و قابل‌دفاع** است: مرزبندی ماژول‌ها، الگوی Command، مستندسازی و امنیت در سطح خوبی‌اند.
- مانع اصلی «تغییر راحت» هم‌اکنون **بیلد خراب** است؛ بعد از آن سه بدهی: namespace سراسری + `using` در هدرها، include های نسبی و قاطی شدن لایه‌ها در `commands/`، و پروتکل خطای رشته‌ای پراکنده.
- اجرای فازهای ۰ تا ۲ بدون تغییر رفتار CLI، وابستگی‌ها را به‌شکل ملموس کم و پروژه را برای توسعه بعدی (کامندهای جدید، تغییر API سرور sbell) آماده می‌کند.
