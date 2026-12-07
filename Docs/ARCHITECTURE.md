# معماری فنی — دیوستان

## ۱. نمای کلی

```text
┌─────────────────────────────── Unreal Engine 5.8.4 ───────────────────────────────┐
│                                                                                 │
│  ADivestanGameMode ──► ADivestanWorldBuilder (ساخت رویه‌ای روستا)               │
│         │                    │                                                  │
│         │                    ├─ خانه‌ها، زمین، مشعل‌ها، مه، نور                  │
│         │                    ├─ درها، آیتم‌ها، یادداشت‌ها، آتشدان‌ها             │
│         │                    ├─ ADivestanPuzzleController (معمای سه آتشدان)      │
│         │                    └─ ADivestanCreatureBase + ADivestanAIController    │
│         ▼                                                                       │
│  ADivestanPlayerController ──► HUD / Pause / Inventory / Note / Death / Menu     │
│         │                                                                       │
│         ▼                                                                       │
│  ADivestanCharacter                                                             │
│   ├─ UDivestanHealthComponent                                                   │
│   ├─ UDivestanStaminaComponent                                                  │
│   ├─ UDivestanInventoryComponent ──► UDivestanItemDatabase (GameInstance)       │
│   ├─ UDivestanInteractionComponent ──► IDivestanInteractable                    │
│   ├─ UDivestanNoiseComponent ──► UAISense_Hearing                               │
│   └─ UDivestanFlashlightComponent                                               │
│                                                                                 │
│  UDivestanSaveSubsystem (GameInstance) ──► UDivestanSaveGame / Settings        │
└─────────────────────────────────────────────────────────────────────────────────┘
```

اصل طراحی: **منطق در C++، محتوا و رویدادهای سطح در Blueprint**. هیچ منطق تکراری در Blueprint انباشته نمی‌شود. Blueprintهای تولیدشده (`BP_DivestanGameMode`، `BP_DivestanCharacter`، `BP_Creature_Al` و …) فقط پوستهٔ توسعه‌پذیر هستند.

---

## ۲. دلایل انتخاب‌ها

| تصمیم | دلیل |
|---|---|
| UE 5.8.4 | پایدار، پشتیبانی DX11/SM5، سازگار با MX330 و ابزار فعلی |
| بدون Lumen / Nanite / VSM | GPU هدف ۲GB و کلاس ورودی است؛ روشن‌کردن این‌ها باعث افت شدید می‌شود |
| ساخت رویه‌ای محیط | پروژه بدون نیاز به فایل‌های دودویی `.umap`/`.uasset` قابل ساخت و بازتولید است؛ خط لولهٔ محتوا نقشه را می‌سازد و C++ روستا را می‌چیند |
| Enhanced Input در کد | حذف وابستگی به asset ورودی؛ پروژه با یک clone و build کار می‌کند |
| ذخیره بر اساس Flag/Counter | با محیط کاملاً رویه‌ای سازگار است؛ نیازی به سریال‌کردن لیست اکتورها نیست |
| UMG در C++ | کنترل کامل RTL/فارسی و حذف asset‌های UI؛ فونت در زمان اجرا از FontFace ایمپورت‌شده خوانده می‌شود |

---

## ۳. کلاس‌ها و مسئولیت‌ها

### بازیکن
| کلاس | مسئولیت |
|---|---|
| `ADivestanCharacter` | دوربین سوم‌شخص، ورودی، وضعیت دویدن/خم‌شدن/گام آرام، پرتاب سنگ، مرگ |
| `UDivestanHealthComponent` | سلامت، آسیب، بازیابی تأخیری، رویداد مرگ |
| `UDivestanStaminaComponent` | استقامت، مصرف در دویدن، بازیابی، آستانهٔ خستگی |
| `UDivestanInventoryComponent` | ظرفیت ۱۰ خانه، افزودن/حذف/مصرف، رویداد تغییر |
| `UDivestanInteractionComponent` | ری‌کست دوربین، کشف هدف، متن تعامل |
| `UDivestanNoiseComponent` | تولید نویز بر اساس سرعت/وضعیت/سطح زمین و ارسال به شنوایی AI |
| `UDivestanFlashlightComponent` | نور نقطه‌ای متصل به دوربین، باتری، سوسو، روشن/خاموش |

### هوش مصنوعی
| کلاس | مسئولیت |
|---|---|
| `ADivestanCreatureBase` | مغز حالت‌محور، حس بینایی سفارشی، حافظه، حمله، انیمیشن رویه‌ای، صدا |
| `ADivestanAIController` | `AIPerception` (شنوایی)، ناوبری `MoveTo`، فوکوس |

### تعامل و معما
| کلاس | مسئولیت |
|---|---|
| `IDivestanInteractable` | قرارداد: متن، مجازبودن، تعامل |
| `ADivestanInteractableActor` | پایهٔ مشترک با مش و صدا |
| `ADivestanDoor` | در لولایی، قفل کلیدی، ذخیرهٔ وضعیت بازبودن |
| `ADivestanPickup` | آیتم جهان، ذخیرهٔ برداشته‌شدن، نور راهنما |
| `ADivestanNote` | یادداشت خواندنی + هدف جدید |
| `ADivestanBrazier` | آتشدان، شعله، نور و ثبت ترتیب |
| `ADivestanPuzzleController` | اعتبارسنجی ترتیب، بازکردن دروازه، ذخیرهٔ پیشرفت |
| `ADivestanSafeZone` | ذخیرهٔ خودکار، درمان، پیام |
| `ADivestanObjectiveTrigger` | تریگر روایت/هدف یک‌باره |

### ذخیره و جریان بازی
| کلاس | مسئولیت |
|---|---|
| `UDivestanSaveSubsystem` | اسلات چک‌پوینت، تنظیمات، Flag/Counter، زمان بازی، بارگذاری بین‌سطحی |
| `UDivestanSaveGame` | ساختار نسخه‌دار (نسخه ۳): ترنسفورم، سلامت، باتری، کیف، پرچم‌ها |
| `ADivestanGameMode` | شروع، اعمال تنظیمات، اعمال ذخیره، هدف‌ها، چک‌پوینت |
| `ADivestanPlayerController` | جریان منو/بازی/مرگ، ورودی UI، Esc، زیرنویس |

### رابط کاربری
| کلاس | نقش |
|---|---|
| `UDivestanHUDWidget` | نوار سلامت/استقامت، باتری، هدف، تعامل، زیرنویس، قرمزی آسیب |
| `UDivestanMainMenuWidget` | شروع تازه، ادامه، تنظیمات، خروج |
| `UDivestanPauseWidget` | ادامه، ذخیره، تنظیمات، بازگشت به ذخیره، خروج |
| `UDivestanInventoryWidget` | فهرست آیتم‌ها، ظرفیت، مصرف دارو/باتری |
| `UDivestanNoteWidget` | نمایش یادداشت با اسکرول |
| `UDivestanDeathWidget` | مرگ، تلاش مجدد، بازگشت، خروج |
| `UDivestanSettingsWidget` | کیفیت، وضوح، سختی، حساسیت، صدا، زیرنویس، VSync، محدودیت فریم |

---

## ۴. ماشین حالت هیولا

```text
                 صدا (شنیدن)
   Idle ──► Patrol ──────────────► Investigate ──► Search ──► Return ──► Patrol
     ▲        │                        ▲              │
     │        │ دیدن (Detection=1)     │              │ زمان جست‌وجو تمام
     │        ▼                        │              ▼
     └──── Chase ◄─────────────────────┘           Return
              │  ▲
              │  │ از دست دادن دید (< LoseSightTime) → Search
              ▼  │
            Attack (windup + cooldown)
```

- **Detection** بین ۰ و ۱ ساخته می‌شود؛ خم‌شدن ×۰٫۶۲، چراغ‌قوه ×۱٫۲۲، فاصله/زاویه/خط دید تعیین‌کننده‌اند.
- هیولا تا وقتی «نبیند» مکان بازیکن را نمی‌داند؛ فقط آخرین محل دیده/شنیده را به خاطر می‌سپارد.
- صداهای بلند (سنگ پرتابی ~۲٫۱) در حالت تعقیب هم می‌توانند مسیر را منحرف کنند.
- حمله تلگراف دارد (۰٫۵۵ ثانیه + صدا) و فقط در زاویهٔ جلو و برد مشخص آسیب می‌زند.
- در نبود NavMesh، حرکت مستقیم جایگزین می‌شود تا نمونه اولیه هرگز قفل نشود.

---

## ۵. مدل ذخیره

```text
Saved/SaveGames/
├── Divestan_Checkpoint.sav     چک‌پوینت خودکار/دستی (نسخه ۳)
└── Divestan_Settings.sav        تنظیمات کاربر
```

کلیدهای پرچم نمونه:

| کلید | معنا |
|---|---|
| `Picked_<ActorName>` | آیتم برداشته شده |
| `Door_<ActorName>_Open` | در باز است |
| `DoorUnlocked_<ActorName>` | قفل باز شده |
| `Brazier_<i>_Lit` | آتشدان روشن |
| `Brazier_Step` | شمارندهٔ ترتیب درست |
| `Puzzle_Solved` | معما حل شده |
| `Read_<ActorName>` | یادداشت خوانده شده |
| `EnteredVillage` | تریگر ورود |
| `ReachedCrypt` | پایان نمونه |

بازیابی: هنگام اسپاون هر اکتور، `BeginPlay` پرچم خود را می‌خواند. بازیکن در `GameMode::ApplyLoadedStateDeferred` پس از ۰٫۷ ثانیه بازیابی می‌شود. نسخهٔ قدیمی فایل ذخیره با `Version` شناسایی و مهاجرت می‌شود.

---

## ۶. ورودی

- `UInputMappingContext` و همهٔ `UInputAction`ها در سازندهٔ `ADivestanCharacter` ساخته می‌شوند (`CreateDefaultSubobject`).
- نقشهٔ کلیدها در `BeginPlay`/`PawnClientRestart` ساخته و به `UEnhancedInputLocalPlayerSubsystem` اضافه می‌شود.
- `Esc` در `ADivestanPlayerController::SetupInputComponent` با `BindKey` ثبت شده تا در حالت UI هم کار کند.
- هنگام بازبودن منو، بازی pause می‌شود و حالت ورودی `GameAndUI` با نشانگر ماوس فعال است.

---

## ۷. کارایی (بدون ادعای اندازه‌گیری)

بودجهٔ هدف برای MX330:

| عامل | تصمیم |
|---|---|
| Screen Percentage | ۵۸٪ (Low) تا ۱۰۰٪ (Epic+) |
| سایه | حداکثر ۱۰۲۴–۲۰۴۸، حداکثر ۲ آبشار در Low/Medium |
| نورها | مشعل‌ها و آتشدان‌ها بدون سایه؛ فقط ماه و چراغ‌قوه سایه‌دار |
| مه | Exponential Height Fog ساده، Volumetric خاموش تا High |
| ذرات | بدون Niagara در نسخهٔ اول (مه و نور جایگزین) |
| LOD/Streaming | Pool 512–1024MB، Streaming فعال |
| AI | Tick سبک، `MoveTo` با throttle، بدون Behavior Tree سنگین |

اندازه‌گیری واقعی باید با `stat unit`، `stat fps` و `stat scenerendering` روی همین دستگاه و پس از نصب موتور انجام شود. هیچ عدد FPS در این سند ادعا نمی‌شود.

---

## ۸. نقاط توسعه

- افزودن هیولا: ارث‌بری از `ADivestanCreatureBase` و تغییر پارامترها (سرعت، دید، صدا، رنگ، مقیاس) یا ساخت BP از آن.
- افزودن مرحله: ساخت `ADivestanWorldBuilder` دوم یا افزودن متد `BuildForest/BuildCrypt` و بارگذاری بر اساس نام سطح.
- Behavior Tree: در صورت نیاز، جایگزینی مغز C++ با BT/Blackboard؛ پارامترهای حس در کد آماده‌اند.
- MetaSounds: جایگزینی `USoundBase`های فعلی با MetaSound Source و اتصال به `UDivestanAssets`.
- مدل‌های واقعی: جایگزینی `UStaticMeshComponent`های placeholder با `USkeletalMeshComponent` و Animation Blueprint.

---

## ۹. قواعد کدنویسی

- نام‌گذاری UE: `ADivestan*`، `UDivestan*`، `FDivestan*`، `EDivestan*`.
- منطق حساس به زمان داخل Tick با throttle (تعامل ۰٫۰۶ ثانیه، نویز ۰٫۴۲ ثانیه).
- همهٔ متن‌های قابل مشاهده فارسی و در `NSLOCTEXT`/`FText`؛ هیچ رشتهٔ نمایشی خام در HUD نیست.
- دارایی‌های خارجی فقط با مجوز سازگار؛ فونت OFL.


## ۱۰. اجرا، DPI و بسته‌بندی

- **DPI:** ماژول در `StartupModule` آگاهی `PER_MONITOR_AWARE_V2` را تنظیم می‌کند و UMG با منحنی ثابت ۱٫۰ کار می‌کند تا چیدمان ۱۹۲۰×۱۰۸۰ با پنجره هم‌اندازه باشد. پیش‌فرض اجرا تمام‌صفحهٔ بدون‌حاشیه است.
- **HUD:** به‌جای موقعیت‌های absolute از نواحی Stretch-anchored استفاده می‌شود (سلامت پایین-راست، هدف بالا-راست، زیرنویس پایین-وسط) تا در هر رزولوشنی درست بماند.
- **بسته‌بندی:** `RunUAT BuildCookRun`، Win64 Development، `.pak` فشرده (IoStore به‌دلیل پر بودن Zen روی `C:` خاموش شد). خروجی `Dist/Windows` حدود ۱GB است.
- **گزینه‌های تست:** `-SkipMainMenu`، `-DivestanStats`، `-DivestanPreset=0..4`، `-fullscreen`.
- **اندازه‌گیری:** میزان FPS در `Docs/GRAPHICS.md` بخش ۷ ثبت شده است (بستهٔ متوسط: ۴۵٫۳ → ۶۰٫۰).
