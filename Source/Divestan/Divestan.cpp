#include "Divestan.h"
#include "Modules/ModuleManager.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <Windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

class FDivestanGameModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override
	{
		FDefaultGameModuleImpl::StartupModule();
#if PLATFORM_WINDOWS
		// Without this, a Windows display scale (e.g. 125%) virtualizes the game
		// window and the UMG layer is rendered larger than the viewport.
		const BOOL bOk = SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
		UE_LOG(LogDivestan, Log, TEXT("Per-monitor DPI awareness: %s (err=%lu)"), bOk ? TEXT("ok") : TEXT("already set/denied"), GetLastError());
#endif
	}
};

DEFINE_LOG_CATEGORY(LogDivestan);

IMPLEMENT_PRIMARY_GAME_MODULE(FDivestanGameModule, Divestan, "Divestan");
