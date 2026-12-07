# پچ موتور — Unreal Engine 5.8.4

## چرا؟

نسخهٔ نصب‌شدهٔ موتور (Installed Build) در `M:\UE_5.8` است. ماژول `SwarmInterface` در بیلد ویندوز به **NETFXSDK** (NET Framework 4.6+) نیاز دارد و در نبود آن، UnrealBuildTool با خطای زیر متوقف می‌شود:

```text
Unable to instantiate module 'SwarmInterface': Could not find NetFxSDK install dir;
this will prevent SwarmInterface from installing.
```

نصب NETFXSDK نیازمند دسترسی مدیر و فضای `C:` است (که تقریباً پر بود). این پروژه **تک‌دستگاهی** است و از Swarm توزیع‌شده استفاده نمی‌کند؛ بنابراین پل مدیریت‌شدهٔ Swarm به‌صورت محلی غیرفعال شد.

## تغییرات (فقط دو فایل موتور)

| فایل | تغییر |
|---|---|
| `Engine/Source/Editor/SwarmInterface/SwarmInterface.Build.cs` | در شاخهٔ Win64 به‌جای الزام `NetFxSdkDir`، `bHasSwarm = false` می‌شود؛ مسیرهای include/lib حذف شدند. |
| `Engine/Source/Editor/SwarmInterface/Private/SwarmInterface.cpp` | `#include <metahost.h>` و `#pragma comment(lib, "mscoree.lib")` حذف؛ بدنهٔ `InitSwarmInterfaceManaged` به `return false;` تبدیل شد. |

نسخهٔ اصلی هر دو فایل به‌صورت محلی در `Tools/EnginePatches/UE_5.8.4/` نگه داشته شده است. این دو فایل، سورس دارای حق نشر Epic هستند و **در مخزن عمومی منتشر نشده‌اند** (فقط فایل README پچ در گیت است):

```text
SwarmInterface.Build.cs.orig
SwarmInterface.cpp.orig
```

## نکتهٔ مهم: Rules Assembly از پیش کامپایل‌شده

بیلد نصب‌شده، `Engine/Intermediate/Build/BuildRules/UE5Rules.dll` را «installed» می‌داند و Build.cs جدید را نادیده می‌گیرد. برای اعمال پچ یک‌بار:

```powershell
$ue = "M:\UE_5.8"
$marker = "$ue\Engine\Build\InstalledBuild.txt"
Set-ItemProperty $marker -Name IsReadOnly -Value $false
Rename-Item $marker "InstalledBuild.txt.bak"

& "$ue\Engine\Build\BatchFiles\Build.bat" DivestanEditor Win64 Development `
    -project="M:\Divestan\Divestan.uproject" -ForceRulesCompile -UsePrecompiled -waitmutex

Rename-Item "$ue\Engine\Build\InstalledBuild.txt.bak" "InstalledBuild.txt"
```

پس از این، `UE5Rules.dll` پچ‌شده ساخته می‌شود و بیلدهای بعدی بدون این مراحل کار می‌کنند.

## بازگردانی

```powershell
Copy-Item "M:\Divestan\Tools\EnginePatches\UE_5.8.4\SwarmInterface.Build.cs.orig" `
          "$ue\Engine\Source\Editor\SwarmInterface\SwarmInterface.Build.cs" -Force
Copy-Item "M:\Divestan\Tools\EnginePatches\UE_5.8.4\SwarmInterface.cpp.orig" `
          "$ue\Engine\Source\Editor\SwarmInterface\Private\SwarmInterface.cpp" -Force
```

سپس همان دستور `-ForceRulesCompile` با تغییرنام marker.

## تغییرات سمت پروژه (نه موتور)

- `Source/Divestan/Divestan.cpp`: `SetProcessDpiAwarenessContext(PER_MONITOR_AWARE_V2)` در `StartupModule` تا مقیاس ۱۲۵٪ ویندوز، UI را بزرگ و بریده نکند.
- `Config/DefaultEngine.ini`: منحنی DPI ثابت ۱٫۰ برای UMG (`UIScaleRule`/`UIScaleCurve`) تا چیدمان HUD با رزولوشن یکی باشد.
- `Config/DefaultEngine.ini`: Lumen/Nanite/VSM/RayTracing خاموش برای MX330.
- `Divestan.uproject`: `EngineAssociation` به GUID موتور نصب‌شده (`{57545146-...}`) تنظیم شد.
- `FDivestanSettings::bFullscreen` پیش‌فرض `true` (تمام‌صفحهٔ بدون‌حاشیه) تا از ناهماهنگی پنجره/DPI در ویندوز جلوگیری شود.

## هشدار

- به‌روزرسانی یا نصب مجدد موتور این پچ را بازنویسی می‌کند.
- MSVC نصب‌شده (14.51) از نسخهٔ ترجیحی UBT (14.50) جدیدتر است؛ UBT فقط هشدار می‌دهد و کامپایل موفق بود.
- اگر روزی Swarm توزیع‌شده لازم شد، NETFXSDK را نصب و پچ را بازگردانی کنید.
