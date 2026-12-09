# مرور کد PVM_Control_Engine — گزارش معماری و ریفکتورینگ

تاریخ: ۲۰۲۶-۱۲-۰۹ · برنچ: `arena/199eef30-pvm-control-engine` · کامیت پایه: `207d103`

این گزارش نتیجهٔ بررسی کامل کد (۴۶ فایل، ~۲۶۰۰ خط، ۲۲ هدر + ۲۲ سورس) است؛ همهٔ کامپایل‌ها و اجراها
در محیط آفلاین، با `g++ 12` و یک `sbell` جعلی (stub) بازتولید شد. هدف: کاهش وابستگی، بهبود
ساختار پوشه‌ها، کلین‌کد و آماده‌سازی برای تغییرات آینده.

---

## ۱) خلاصهٔ مدیریتی

| محور | وضعیت | نمره (از ۵) |
|---|---|---|
| تفکیک لایه‌ها (UI / Command / Client / Infra) | ساختار فعلی درست است، اما مرزهای «داده/ارائه» مخلوط شده‌اند | ۳ |
| ساختار پوشه‌بندی | دو پوشهٔ هم‌پوشان `cli/` و `commands/`؛ سرویس‌های دامنه در `commands/` | ۲.۵ |
| تبعیت از DRY و قابلیت تغییر | ۵ نسخه از یک fetch/parse تکراری؛ جدول دستور، ۴ جای مختلف | ۲.۵ |
| کلین‌کد (نام‌گذاری، header hygiene، فرمت) | `using namespace std` در ۱۹ هدر؛ includeهای نسبی؛ ناسازگاری سبک | ۲ |
| تست‌پذیری | تست فقط از طریق فایل XML؛ هیچ تست واحد/منفی/رجیستری ندارد | ۲ |
| Build و پورتال‌پذیری | فقط Linux/POSIX؛ CMake پیکربندی تست/نصب/platform guard ندارد | ۲.۵ |
| ایمنی اجرای فرایند و ورودی | فراخوانی آرگومانی `sbell`، بدون timeout و بدون sanitize توکن | ۲.۵ |

**جمع‌بندی:** پایهٔ کد تمیز و خوانا است (کامنت‌های خوب، منطق parser مستند، خروجی جدولی مرتب) اما
سه گلوگاه اصلی برای «تغییر راحت در آینده» دارد:

1. **جفت‌شدگی نمایش و داده**: هر دستور خودش fetch+parse می‌کند و فرمتر مختص همان دستور است؛
2. **ثبت چندجای دستورها**: یک دستور جدید ~۶ نقطهٔ ویرایش لازم دارد؛
3. **قرارداد خطا گلوبال و نامعلوم**: خروجی `sbell` به‌صورت رشتهٔ خام همه‌جا رد می‌شود (`return xml`) و
   تشخیص UnAuthorized با `string::find` انجام می‌شود.

پیشنهاد: قبل از افزودن قابلیت‌های جدید (مثل لایهٔ VDI که در PR بسته‌شدهٔ #1 دیده می‌شود)،
**یک ریفکتور ساختاری ~۸ روز کاری** (فازهای ۰ تا ۳ در بخش ۷) انجام شود.

---

## ۲) صفحهٔ سلامت فنی (اندازه‌گیری‌شده)

| سنجه | مقدار امروز |
|---|---|
| خطوط کد | ~۱۸۰۰ خط cpp (بدون تست) + ۶۵۰ خط hpp + ۱۷۶ خط تست |
| هدرها با `using namespace std` | ۱۹ از ۲۲ |
| includeهای نسبی (`"../...")` | ۲۴ از ۷۲ |
| هشدار کامپایلر `-Wall -Wextra` | ۰ (سالم) |
| محل‌های هشدار با `-Wshadow -Wconversion -Wold-style-cast` | ۳۷ محل یکتا (بیشترین‌ها: shadowing، old-style-cast، sign-conversion) |
| بلوک fetch/parse تکراری | ۵ نسخه عیناً یکسان |
| محل‌های ثبت نام یک دستور | ~۶ نقطه (CliApp، SbellCommands::exists/create، ListCommandsCommand، HelpCommand، CMakeLists) |
| بزرگ‌ترین فایل | `VMInfoCommand.cpp` = ۳۲۰ خط؛ متد `formatDetail` = ۱۴۷ خط |
| ساختار CMake | ۳۰ ورودی منبع دستی + دو لیست تقریباً یکی در دو target |
| تست | ۱ executable اسموک، ۱۷۶ خط، وابسته به fixture خارجی | 
| تکرار نام برنامه در پیام‌ها | ۲۵ مورد «sbell-client» به‌صورت hardcode |

نکتهٔ مثبت: با `-fsanitize=address,undefined` روی parser و فرمترها اجرا شد — بدون خطا.

---

## ۳) نقشهٔ معماری فعلی

```
main.cpp
└── cli/CliApp ────────────── dispatch + نمایش خروجی + نمایش خطا
    ├── cli/HelpCommand, ListCommandsCommand, VersionCommand, LoginCommand
    │   └── auth/Login ── utils/Process ── sbell (exec)
    │   └── auth/TokenStore ── ~/.config/sbell-client/token
    └── commands/SbellCommands (factory دستی)
        ├── WhoAmICommand ─┐
        ├── ListVMsCommand ─┤ هر چهار دستور: fetch → isSuccess → parseVms → format
        ├── VMStatusCommand ┘   (کد یکسان، تکرار شده)
        ├── ClusterCommand  ── fetch همان objects + parseConfig
        ├── VMCommand (روتر زیرفرمان) → VMInfoCommand / VMActionCommand / VMStatusCommand
        │   └── ObjectsQuery (fetch + parseVms)
        └── VMActionCommand → VMInfoCommand::resolve + buildParams

utils: Process (fork/exec/pipe) · Xml (parser دستی) · Format (جدول/تبدیل)
```

### وابستگی‌های نامطلوب (Coupling Map)

| مبدأ | وابسته به | مشکل |
|---|---|---|
| `BaseCommand.hpp` | `client/SbellClient.hpp` | همهٔ دستورها مجبورند `SbellClient` بگیرند (تست سخت) |
| `VMActionCommand` | `VMInfoCommand::resolve` | منطق مشترک شناسه داخل یک فرمت‌کنندهٔ نمایش است |
| `ClusterCommand` (نمایش) | `ObjectsQuery` (پرس‌وجوی VM) | یک دستور صفحهٔ کلاستر، به ماژول VM وابسته است |
| `CliApp` | `auth/TokenStore`, `client/SbellClient`, `commands/SbellCommands` | طبقهٔ UI مستقیم به infra و factory وصل است |
| فرمترها (`format`) | داخل کلاس `*Command` | منطق نمایش و منطق اجرای دستور قابل تفکیک و تست مستقل نیست |

> نتیجه: «تغییر راحت» امروز یعنی ویرایش هم‌زمان یک کلاس دستور، factory، جدول راهنما و CMake؛
> و هر تغییر در قالب پاسخ‌های sbell باید در ۵ نقطهٔ کپی‌شده تعقیب شود.

---

## ۴) یافته‌ها به ترتیب اهمیت (P0 → P3)

### P0 — درستی و باگ‌های رفتاری (قابل اصلاح فوری)

| # | محل | یافته | اثر |
|---|---|---|---|
| 1 | `auth/Login.cpp:15` | `username`/`password` بدون escape داخل XML پارامتر قرار می‌گیرند | رمز شامل `<`/`&` → دستور login خراب/شکسته؛ ریسک injection در ورودی |
| 2 | `client/SbellClient.cpp:20` | توکن روی **argv** فرایند فرزند (`sbell ... "$token"`) | توکن در `ps`/`/proc` قابل‌مشاهده است؛ برخلاف کامنت امنیتی TokenStore |
| 3 | `CliApp.cpp:78` | همهٔ خروجی‌ها بدون بررسی، چاپ و exit 0 می‌شوند؛ `<status>error</status>` غیر UnAuthorized → **exit 0** | اسکریپت‌ها خطا را موفقیت می‌بینند (در تست با پاسخ `InternalError` تأیید شد) |
| 4 | `VMActionCommand.hpp:28` + `VMActionCommand.cpp:83` | مستند هدر می‌گوید تأیید با پاسخی «yes/true» است، ولی کد فقط `y`/`yes` را می‌پذیرد و `true` را «نه» حساب می‌کند؛ usage و اعلان‌ها هم «stop» را نمونه می‌آورند. (رفتار فعلی برای start/pause/resume بدون تأیید، مطابق طراحی است، اما مستندنشده) | عدم انطباق docs/کد |
| 5 | `commands/VMInfoCommand.cpp:93` | `allDigits(id)` سپس `stol(id)` بدون بررسی سرریز | ورودی عددی بزرگ → `std::out_of_range` با پیام خام `stol` (تأیید شد) |
| 6 | `commands/ObjectsQuery.cpp:24` | `isSuccess` دقیقاً `<status>success</status>` را می‌خواهد | پاسخ با فاصله/صفت (` <status> success </status>`) به‌عنوان خطا یا UnAuthorized تلقی می‌شود؛ در تست، صفحهٔ خام به کاربر چاپ شد |

> نکته: تمام موارد را می‌توان بدون تغییر رفتار دیگر، در یک PR کوچک «bugfix» جمع کرد.

### P1 — معماری و ساختار (هدف اصلی درخواست)

| # | یافته | جزئیات |
|---|---|---|
| 7 | **دوباره‌کاری fetch/parse** | ۵ بار بلوک یکسان `fetch → isSuccess → return xml` در `ListVMs`, `VMStatus`, `VMInfo`, `VMAction`, `Cluster`. یک `VmDataSource`/`Service` باید این را یک‌بار تأمین کند؛ دستورها فقط View شوند |
| 8 | **دو پوشهٔ هم‌پوشان** | `cli/` و `commands/` هر دو کلاس دستور دارند (`LoginCommand` در cli، `ClusterCommand` در commands). مرز «پوستهٔ CLI» و «دستور دامنه» در نام پوشه‌ها معلوم نیست |
| 9 | **service در پوشهٔ دستور** | `ObjectsQuery` (لایهٔ دسترسی/داده) و روتر `VMCommand` و منطق شناسه (`VMInfoCommand::resolve`) داخل `commands/` هستند؛ باید در `services/` یا `domain/` باشند |
| 10 | **فرمترهای تکراری** | `ListVMsCommand::format` و `VMStatusCommand::format` ~۶۳٪ منطق یکسان دارند (جدول‌سازی دستی، line جداکننده، جمع‌بندی). یک `TableView`/`Column` مشترک لازم است |
| 11 | **ثبت پراکندهٔ دستور** | یک command جدید: `exists()` + `create()` + `ListCommandsCommand` + `HelpCommand` + CMake + (احتمالاً alias). **Command registry + CommandSpec** باید یک منبع حقیقت باشد |
| 12 | **نام دستورات در چند جا hardcode** | `vm`/`vm-status`/`vm-info` در `CliApp`, `CommandAliases`, `SbellCommands`, `Help`, `ListCommands` تکرار می‌شوند |
| 13 | **نام برنامه در متن‌ها** | ۲۵ مورد "sbell-client" در پیام‌ها؛ یک `kProgramName` یا تابع `usage()` مشترک کافی است |
| 14 | **برنامه‌ریزی کلاس‌ها: هر دستور = کلاس** | برای دستورهای ساده (whoami/version) کلاس‌های جدا با فایل‌های ۶ تا ۱۷ خطی؛ boilerplate بیشتر از منطق. با registry و تابع‌های رایگان (`CommandHandler`) می‌شود فایل‌ها را کم کرد |

### P2 — قابلیت‌تغییر/تست/کلین‌کد

| # | یافته | جزئیات |
|---|---|---|
| 15 | **هدر عمومی نشت‌دار** | `using namespace std` در ۱۹ هدر؛ for هر مصرف‌کننده به‌صورت implicit؛ بالاترین اولویت پاکسازی در کلین‌کد |
| 16 | **includeهای نسبی** | `"../utils/Format.hpp"` در ۲۴ جا؛ کلاسیک breakage بعد از جابه‌جایی پوشه. یک include-root (`-I${CMAKE_SOURCE_DIR}/src`) و includeهای مطلق پروژه‌ای لازم است |
| 17 | **پیکربندی build** | `CMakeLists.txt` دو target با لیست ۳۰ فایل دستی و تکرار مسیرها. چیزهای غایب: `enable_testing()` و `add_test()`، `-Werror`، گزینهٔ sanitizer، target نصب، نسخهٔ واحد. یک `CMakePresets.json` برای CI هم لازم است |
| 18 | **شکست کامپایل روی غیر POSIX** | `fork/execvp/getpass/unistd` بدون CMake guard؛ روی macOS/BSD قابل build تضمینی نیست و هیچ شاخه/guard پلتفرمی در CMake نیست |
| 19 | **نمایش خطا و خروجی** | `cout`/`cerr` مستقیم در اعماق دستورها (`VMActionCommand`)، exit codeها ناسازگار (usage در VM → 1، usage در login → 2) و نبود `--quiet/--json` که برای ابزار مدیریتی ارزشمند است |
| 20 | **بزرگ‌ترین توابع** | `VMInfoCommand::formatDetail` ۱۴۷ خط، `ObjectsQuery::parseVms` ۱۲۰ خط، `VMInfoCommand::resolve` ۹۵ خط. هر سه با استخراج زیرتابع به راحتی به <۴۰ خط می‌رسند |
| 21 | **اعتبارسنجی توکن** | `TokenStore::save` طراحی درست (0600 هنگام ساخت + fchmod + directory 0700) دارد اما `load` فقط `file >> token` است (بدون trim/نویز/حداکثر طول)؛ `SbellClient` توکن خالی را فقط پس از ساخت reject می‌کند |
| 22 | **Process::run** | `pipe`→`fork`→`exec` دستی؛ نتیجهٔ `dup2` بررسی نمی‌شود؛ هیچ سقف حجم/زمانی روی خروجی نیست و امکان خاتمهٔ فرایند طولانی (`vm start`) وجود ندارد |

### P3 — کلین‌کد/فرم

| # | یافته | جزئیات |
|---|---|---|
| 23 | ناسازگاری whitespace | ۴ فایل بدون newline انتهایی (`BaseCommand.hpp`, `WhoAmICommand.*`, `ListCommandsCommand.cpp`)؛ ۴ فایل با خط خالی ابتدایی (`Login.cpp`, `SbellClient.cpp`, ...)؛ یک خط trailing space |
| 24 | سبک نام‌گذاری/امضاها | `string SbellClient::execute( const string& module,  const string& command, ...)` — فاصله‌گذاری غیر استاندارد؛ آکولادها گاهی در خط جدا، گاهی همان خط (در فایل‌های نویسندگان مختلف). نیاز به `.clang-format` |
| 25 | کست‌های سبک قدیم | ۲۷ مورد `(int)`, `(double)`, `(ssize_t)` در `Format.hpp`, `ObjectsQuery.cpp`, `VMInfoCommand.cpp`, `ClusterCommand.cpp`, `TokenStore.cpp` |
| 26 | shadowing | ۴۰+ هشدار `-Wshadow` به‌خاطر پارامترهای هم‌نام با member (`client`, `args`, `action`, `id`, `assumeYes`) |
| 27 | نبود مستندات پایه | بدون `README`، `LICENSE`، `CONTRIBUTING` و `CHANGELOG`؛ `VERSION = "1.0.0"` فقط در کد است |
| 28 | تست نبود | فقط `parse-smoke` که خودش هم نیاز به فایل XML دارد و در repo fixture ندارد (اضافه شد: `tests/fixtures/objects-response-sample.xml`) |

---

## ۵) نقاط قوت (نگه‌داری)

- **کامنت‌های فنی ارزشمند و دقیق** در `Xml.hpp`, `ObjectsQuery`, `CommandAliases` — rare و مفید.
- **پارس‌کننده XML سبک بدون وابستگی خارجی**؛ مناسب بودن با پلتفرم محدود PVM؛ مستند نقشهٔ قرارگیری تگ‌ها.
- **مدل `VmRecord` صاف و ساده**؛ فرمترهای pure static (تست‌پذیر).
- **امنیت ذخیرهٔ توکن**: O_CREAT با 0600 + fchmod + 0700 روی directory؛ طراحی درست.
- **جدا بودن `Process` و `Xml`** به‌عنوان infra؛ همین ساختار باید حفظ و گسترش یابد.
- **صفر هشدار** با `-Wall -Wextra` در کل ۴۴ فایل سورس؛ پایهٔ کد از نظر type safety «تمیز به‌اندازهٔ کافی» است.

---

## ۶) ساختار پوشهٔ پیشنهادی (Dependency-oriented)

```
PVM_Control_Engine/
├── CMakeLists.txt              # فقط add_subdirectory + targets, tests, install
├── CMakePresets.json
├── README.md  LICENSE  .clang-format  .clang-tidy
├── src/
│   ├── main.cpp
│   ├── core/                   # بدون وابستگی به فرایند/شبکه — قابل unit-test
│   │   ├── VmRecord.hpp        # مدل داده (یک‌جا)
│   │   ├── ClusterNode.hpp
│   │   ├── IdentifierResolver.{hpp,cpp}   # resolve جدا از command
│   │   ├── VmParser.{hpp,cpp}             # ObjectsQuery::parseVms بدون client
│   │   └── SbellResponses.hpp             # isSuccess / isUnauthorized (خانهٔ دیگر)
│   ├── infra/                   # اثرات جانبی خارجی (پوشش با interface)
│   │   ├── ProcessRunner.{hpp,cpp}        # fork/exec، timeout، سقف خروجی
│   │   ├── Xml.{hpp,cpp}
│   │   ├── Format.{hpp,cpp}               # کست‌های modern, no using in header
│   │   └── FileTokenStore.{hpp,cpp}
│   ├── service/                 # use-case ها، وابسته به core + interfaceها
│   │   ├── SbellApi.{hpp,cpp}            # فقط توکن/exec — بدون parse نمایشی
│   │   ├── VmService.{hpp,cpp}           # listVms / getVm / powerAction
│   │   └── ClusterService.{hpp,cpp}
│   ├── ui/                      # فقط stdin/stdout؛ هیچ XML
│   │   ├── CliApp.{hpp,cpp}
│   │   ├── CommandRegistry.{hpp,cpp}     # منبع یکتای نام‌ها + alias + help
│   │   └── views/                        # VmTableView / VmDetailView / ClusterView
│   └── util/ (optional)
├── tests/
│   ├── unit/                    # parser, resolver, alias, format
│   ├── integration/             # stub sbell exec
│   └── fixtures/*.xml
├── scripts/
└── docs/review/
```

### نقشهٔ مهاجرت نام‌ها (فعلی → پیشنهادی)

| امروز | آینده | دلیل |
|---|---|---|
| `commands/ObjectsQuery` | `core/VmParser` + `service/VmService` | parse بدون client از fetch جدا شود |
| `cli/HelpCommand`, `commands/*Command` | `ui/CommandRegistry` + `ui/commands/*` | ثبت دستور در یک جدول |
| `VMInfoCommand::resolve` | `core/IdentifierResolver::resolve` | منطق مشترک شناسه نباید داخل View باشد |
| `SbellClient` | `service/SbellApi` | نام مبهم (client چه‌کار می‌کند؟ exec) |
| `BaseCommand` | `ui/Command` (interface) | حذف وابستگی هدر به `SbellClient.hpp` |
| `utils/` | `infra/` + `core/` | پوشهٔ utils امروز محل تجمع چیزهایی است که لایهٔ مشخصی ندارند |
| `Format.hpp` | `infra/Format` (بدون `using namespace` در هدر) | هدر تمیز برای همهٔ مصرف‌کننده‌ها |

---

## ۷) برنامهٔ ریفکتورینگ پیشنهادی (فازها)

### فاز ۰ — «پایه» (۱–۲ روز، بدون تغییر رفتار)
1. اضافه‌کردن `.clang-format` (Google/LLVM)، `.editorconfig`، `.clang-tidy` با `WarningsAsErrors` برای `-Wshadow -Wconversion`.
2. اضافه‌کردن `README`، `LICENSE`، `CMakePresets.json`; `enable_testing()`; `-I src`; `add_test()`.
3. رفع whitespace و حذف `using namespace std` از هدرها + includeهای پروژه‌ای مطلق. (PR مکانیکی، diff بزرگ ولی بی‌ریسک)

### فاز ۱ — «بسته‌بندی query در یک port» (۲–۳ روز)
1. تعریف `struct ISbellApi`/`SbellSession` که فقط `execute(module, cmd, params)` می‌دهد.
2. `VmService::fetch()` که یک‌بار fetch+validate+parse را انجام دهد (حذف ۴ کپی).
3. `SbellApi::classify(response)` با enum `Ok | Unauthorized | Error`.
   `CliApp` با یک switch روی enum؛ دیگر `return xml` از داخل commandها ایجاد نشود.
4. تست واحد برای `classify` و `VmService` با API جعلی.

### فاز ۲ — «جدول دستورها» (۲–۳ روز)
1. `CommandSpec { name, aliases, usage, summary, handler, requiresToken }`.
2. `CommandRegistry` منبع یگانه: `help`, `commands`, `dispatch`, `alias` از روی همین جدول — حذف `CommandAliases`, `SbellCommands` و if-chain در `CliApp`.
3. اضافه‌کردن دستور جدید = یک سطر در registry (تا حد امکان).
4. Exit code از خروجی handler: `ExitCode { Ok=0, Usage=1, Failure=2, NotFound=3 }`.

### فاز ۳ — «View از Command جدا» (۲ روز)
1. `TableView` عمومی + ستون‌ها؛ حذف کپی میان `ListVMsCommand` و `VMStatusCommand`.
2. `VmDetailView`, `ClusterView` با تابع‌های <۴۰ خط؛ شکستن `formatDetail` و `parseVms`.
3. تست golden-file (خروجی‌های تست فعلی به‌عنوان snapshot).

### فاز ۴ — «سخت‌سازی زیرساخت» (۲–۳ روز)
1. `ProcessRunner` با مهلت زمانی، خاتمهٔ فرایند (SIGTERM→SIGKILL) و سقف حجم خروجی.
2. منطق `HOME` مستند/قابل override (XDG) + validate.
3. stub `sbell` در `tests/integration` برای تست‌های end-to-end CLI.

**آخرین چیزی که باید تغییر کند** رفتار CLI است: هر فاز باید قبل و بعد همان fixtureها را بدهد
(خروجی یکسان) و فقط «ساختار» تغییر کند. این کار با `parse-smoke` فعلی + دو golden-file قابل سنجش است.

---

## ۸) دستور کار سریع (Quick wins — قابل اعمال همین امروز)

1. افزودن `tests/fixtures/objects-response-sample.xml` (انجام شد در این ریویو).
2. `isSuccess` با trim و parsing محور `Xml::text` (نه `find` دقیق).
3. `stol` → `from_chars` با بررسی range.
4. escape ورودی login؛ توکن از argv → یک pipe/env یا دست‌کم مستندسازی ریسک و استفادهٔ `--token-file`.
5. پاسخ «true» را در تأییدیه بپذیرید یا مستند هدر را با کد هم‌تراز کنید (y/N فعلی)، و تصویر usage را با help یکسان کنید.
6. یکسان‌سازی exit codeها.
7. `grep -rn 'using namespace std' --include=*.hpp` → حذف گام‌به‌گام.

---

## ۹) جمع‌بندی

- کد «بد» نیست؛ **قابل‌فهم و محافظه‌کارانه** نوشته شده و در مسیر یک ابزار CLI کوچک خوب پیش رفته است.
- اما برای «تغییر راحت»، امروز **سه گلوگاه اصلی** وجود دارد: کپی fetch/parse در هر command، ثبت پراکندهٔ دستورها، و نبود تست مستقل از فرایند خارجی.
- پیشنهاد قطعی: فازهای ۰ تا ۳ (≈ ۸ روز کاری) قبل از افزودن لایهٔ VDI (که PR بسته‌شدهٔ #1 پیشنهاد داده بود) یا هر دامنهٔ جدید دیگر انجام شود.
- مسیر حرکت: **Ports & Adapters سبک** (core بدون IO → infra adapter → ui) با registry دستور و viewهای مشترک. بدون فریم‌ورک سنگین، بدون وابستگی خارجی.

> پاسخ کوتاه برای تصمیم‌گیری: «برای شروع، فاز ۰ و ۱؛ بعد از تثبیت، فاز ۲ و ۳؛ تحت هیچ شرایطی دستور جدیدی را قبل از فاز ۲ اضافه نکنید.»
