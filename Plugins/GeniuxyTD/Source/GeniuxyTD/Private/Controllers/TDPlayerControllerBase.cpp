// Fill out your copyright notice in the Description page of Project Settings.


#include "Controllers/TDPlayerControllerBase.h"

#include "Framework/Application/SlateApplication.h"
#include "Utils/GeInputHelper.h"

void ATDPlayerControllerBase::BeginPlay()
{
	Super::BeginPlay();

	// 相机靠鼠标贴边平移，塔防必须一直看得见光标；辅助函数内部只认本地控制器
	GeInput::SetModeOnController(this, DefaultInputMode);

	// 点 Play 后 Slate 焦点常留在 Outliner/Details，键盘进不了视口，WASD 就不响应；
	// 这里等价于帮用户点一下视口
	if (IsLocalController() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
}
