# راهنمای تنظیمات گرافیکی — دیوستان

## ۱. پنج سطح

| سطح | Screen % | سایه | AA | مه حجمی | نورپردازی پویا | هدف |
|---|---|---|---|---|---|---|
| کم | ۵۸٪ | ۵۱۲ / ۱ آبشار | FXAA | خاموش | ساده | MX330 / iGPU |
| متوسط (پیش‌فرض) | ۷۲٪ | ۱۰۲۴ / ۲ آبشار | TAA | خاموش | ساده | MX330 روان |
| زیاد | ۸۵٪ | ۱۵۳۶ / ۲ آبشار | TAA | خاموش | ساده | GTX 1650 |
| حماسی | ۱۰۰٪ | ۲۰۴۸ / ۳ آبشار | TAA | روشن | ساده | RTX 3050+ |
| سینمایی | ۱۰۰٪ | ۴۰۹۶ / ۴ آبشار | TAA | روشن | آماده برای Lumen دستی | RTX 3060+ |

**Lumen، Nanite، Virtual Shadow Maps و Ray Tracing در همهٔ سطوح خاموش‌اند.** برای فعال‌کردن دستی آن‌ها (فقط روی GPU قوی) به `Config/DefaultEngine.ini` و `DivestanSettings.cpp` مراجعه کنید؛ این کار روی MX330 توصیه نمی‌شود.

## ۲. محل تغییر

- داخل بازی: توقف → تنظیمات، یا منوی اصلی → تنظیمات. تغییرات فوری در `Saved/SaveGames/Divestan_Settings.sav` ذخیره می‌شوند.
- پیش‌فرض‌ها: `Config/DefaultEngine.ini` بخش `[/Script/Engine.RendererSettings]`.
- اعمال برنامه‌ای: `UDivestanSettingsLibrary::ApplyGraphicsPreset` در `Source/Divestan/Game/DivestanSettings.cpp`.

## ۳. تنظیمات موجود

| تنظیم | مقادیر | توضیح |
|---|---|---|
| کیفیت گرافیک | کم/متوسط/زیاد/حماسی/سینمایی | بستهٔ کامل cvarها |
| وضوح تصویر | ۱۲۸۰×۷۲۰ تا ۲۵۶۰×۱۴۴۰ | اعمال فوری |
| درجه سختی | داستان/معمولی/کابوس | روی سرعت، آسیب، دید و شنوایی هیولا |
| حساسیت ماوس | ۲۰٪ تا ۲۰۰٪ | بدون شتاب ماوس |
| بلندی صدا | ۰ تا ۱۰۰٪ | ذخیره می‌شود |
| زیرنویس | روشن/خاموش | Persian subtitle |
| معکوس محور عمودی | روشن/خاموش | — |
| VSync | روشن/خاموش | — |
| محدودیت فریم | ۳۰/۴۵/۶۰/۹۰/۱۲۰/نامحدود | `t.MaxFPS` |

## ۴. توصیه برای این دستگاه (MX330)

1. وضوح ۱۲۸۰×۷۲۰ و کیفیت «کم» یا «متوسط».
2. اگر افت فریم در تعقیب هیولا دیدید: «کم» + VSync خاموش + محدودیت ۳۰.
3. درایو `C:` تقریباً پر است؛ DDC و `Saved` را روی `M:` نگه دارید.
4. نصب موتور روی `M:` با ۱۵۰GB فضای آزاد.

## ۵. تنظیم DDC روی درایو دیگر

در `Config/DefaultEngine.ini` می‌توانید گراف DDC را بازنویسی کنید (پیشرفته):

```ini
[DerivedDataBackendGraph]
Root=(Type=KeyLength,Length=120,Inner=AsyncPut)
AsyncPut=(Type=AsyncPut,Inner=Hierarchy)
Hierarchy=(Type=Hierarchical,Inner=Boot,Inner=Pak,Inner=EnginePak,Inner=Local)
Local=(Type=FileSystem,ReadOnly=false,Clean=false,Flush=false,PurgeTransient=true,DeleteUnused=true,UnusedFileAge=34,MaxFileChecksPerSec=1,Path="%GAMEDIR%DerivedDataCache")
```

یا ساده‌تر، هنگام اجرا: `-DDC=CreatePak` / `-DDC=NoShared` و پاک‌کردن دستی `DerivedDataCache` روی `M:`.

## ۶. اندازه‌گیری درست

```
stat unit
stat fps
stat scenerendering
stat gpu
```

سه نقطهٔ تست: (۱) ابتدای جاده، (۲) میان روستا کنار مشعل‌ها، (۳) لحظهٔ تعقیب. هر نقطه ۳۰ ثانیه، در پنج پریست، با VSync خاموش و بدون محدودیت فریم. تنها اعداد همین اندازه‌گیری در گزارش تست ثبت می‌شوند؛ هیچ عدد تخمینی پذیرفته نیست.
