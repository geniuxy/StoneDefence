#include "Utils/GeInputHelper.h"

#include "Engine/Engine.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Slate/SceneViewport.h"

namespace
{
	/** 把系统光标挪到视口正中，UIOnly 时鼠标常常停在屏幕边缘或视口外 */
	void ResetMouseToViewportCenter()
	{
		if (!GEngine || !GEngine->GameViewport)
		{
			return;
		}

		FSceneViewport* SceneViewport = GEngine->GameViewport->GetGameViewport();
		if (!SceneViewport)
		{
			return;
		}

		const FGeometry ViewportGeometry = SceneViewport->GetCachedGeometry();
		const FVector2D CenterScreen = ViewportGeometry.LocalToAbsolute(ViewportGeometry.GetLocalSize() * 0.5f);
		FSlateApplication::Get().SetCursorPos(CenterScreen);
	}
}

void GeInput::SetMode(const UObject* WorldContextObject, ESdInputMode InMode, bool bResetMousePos)
{
	APlayerController* PlayerController = nullptr;
	if (GEngine && WorldContextObject)
	{
		if (UWorld* World = GEngine->
			GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
		{
			PlayerController = World->GetFirstPlayerController();
		}
	}

	SetModeOnController(PlayerController, InMode, bResetMousePos);
}

void GeInput::SetModeOnController(APlayerController* PlayerController, ESdInputMode InMode, bool bResetMousePos)
{
	if (!PlayerController || !PlayerController->IsLocalController())
	{
		return;
	}

	switch (InMode)
	{
	case ESdInputMode::GameOnly:
		{
			PlayerController->SetInputMode(FInputModeGameOnly());
			PlayerController->bShowMouseCursor = false;
			break;
		}
	case ESdInputMode::UIOnly:
		{
			FInputModeUIOnly InputMode;
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
			PlayerController->SetInputMode(InputMode);
			PlayerController->bShowMouseCursor = true;

			if (bResetMousePos)
			{
				ResetMouseToViewportCenter();
			}
			break;
		}
	case ESdInputMode::GameAndUI:
		{
			// 塔防要的组合：光标常驻，点 HUD 有反应，但键盘/滚轮没被 UI 吃掉；
			// DoNotLock + 不隐藏光标，鼠标贴边平移才不会在按住时把光标藏起来
			FInputModeGameAndUI InputMode;
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
			InputMode.SetHideCursorDuringCapture(false);
			PlayerController->SetInputMode(InputMode);
			PlayerController->bShowMouseCursor = true;
			break;
		}
	}
}
