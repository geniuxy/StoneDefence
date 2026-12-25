#include "Camera/TDCameraPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Grid/TDGridVolume.h"

void ATDCameraPawn::BeginPlay()
{
	Super::BeginPlay();

	// 开局对准网格正中（PlayerStart 摆偏了也不用改关卡）；服务器挪、位置跟着 pawn 复制到客户端
	if (!HasAuthority())
	{
		return;
	}

	for (TActorIterator<ATDGridVolume> It(GetWorld()); It; ++It)
	{
		SetActorLocation(It->GetGridCenter());
		break;
	}
}

ATDCameraPawn::ATDCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	// 弹簧臂直接当根：相机挂在臂末端，转 Actor 就是转观察方向
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SetRootComponent(SpringArm);
	SpringArm->TargetArmLength = 2000.f;
	SpringArm->SetRelativeRotation(FRotator(-65.f, 0.f, 0.f));
	SpringArm->bDoCollisionTest = false;
	SpringArm->bUsePawnControlRotation = false;
	SpringArm->bEnableCameraLag = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;

	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
}

void ATDCameraPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// 直接绑轴键，不依赖 DefaultInput.ini 里的 AxisMappings
	PlayerInputComponent->BindAxisKey(EKeys::MouseWheelAxis, this, &ATDCameraPawn::OnZoom);
}

void ATDCameraPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateShake(DeltaSeconds);

	FVector2D PanInput;
	if (!GetPanInput(PanInput))
	{
		return;
	}

	// 拉远后同样的像素位移要覆盖更大范围，不然缩放后手感会发飘
	const float SpeedScale = FMath::Max(1.f, SpringArm->TargetArmLength / 2000.f);
	const FRotator YawRotation(0.f, GetActorRotation().Yaw, 0.f);
	const FVector Forward = YawRotation.Vector();
	const FVector Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	// 平移用真实时间：2 倍速改的是 WorldSettings 的 TimeDilation，WASD / 鼠标贴边不该跟着变快
	const float RealDeltaSeconds = GetWorld() ? GetWorld()->DeltaRealTimeSeconds : DeltaSeconds;
	AddActorWorldOffset((Forward * PanInput.Y + Right * PanInput.X) * PanSpeed * SpeedScale * RealDeltaSeconds, false);
}

/**********************************************************************/
/*                            Camera Shake                            */
/**********************************************************************/

void ATDCameraPawn::AddShake(float Strength)
{
	if (Strength <= 0.f)
	{
		return;
	}

	// 连续受击时取更强的那个，别叠成一团
	ShakeAmplitude = FMath::Max(ShakeAmplitude, Strength);
	ShakeTimeLeft = ShakeDuration;
}

void ATDCameraPawn::UpdateShake(float DeltaSeconds)
{
	if (ShakeTimeLeft <= 0.f)
	{
		return;
	}

	ShakeTimeLeft = FMath::Max(0.f, ShakeTimeLeft - DeltaSeconds);
	if (ShakeTimeLeft <= 0.f)
	{
		ShakeAmplitude = 0.f;
		Camera->SetRelativeLocation(FVector::ZeroVector);
		return;
	}

	// 线性衰减 + 两个频率错开的正弦，看起来是抖动而不是滑块
	const float Alpha = ShakeTimeLeft / ShakeDuration;
	const float Phase = ShakeTimeLeft * 80.f;
	const FVector Offset(
		0.f,
		FMath::Sin(Phase) * ShakeAmplitude * Alpha,
		FMath::Cos(Phase * 1.3f) * ShakeAmplitude * Alpha * 0.6f);
	Camera->SetRelativeLocation(Offset);
}

void ATDCameraPawn::OnZoom(float Value)
{
	if (FMath::IsNearlyZero(Value))
	{
		return;
	}

	// 滚轮往前 = 拉近 = 臂长变短
	SpringArm->TargetArmLength = FMath::Clamp(SpringArm->TargetArmLength - Value * ZoomSpeed, MinArmLength, MaxArmLength);
}

bool ATDCameraPawn::GetPanInput(FVector2D& OutPan) const
{
	OutPan = FVector2D::ZeroVector;

	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return false;
	}

	if (PC->IsInputKeyDown(EKeys::W)) { OutPan.Y += 1.f; }
	if (PC->IsInputKeyDown(EKeys::S)) { OutPan.Y -= 1.f; }
	if (PC->IsInputKeyDown(EKeys::D)) { OutPan.X += 1.f; }
	if (PC->IsInputKeyDown(EKeys::A)) { OutPan.X -= 1.f; }

	int32 ViewportX = 0;
	int32 ViewportY = 0;
	PC->GetViewportSize(ViewportX, ViewportY);

	float MouseX = 0.f;
	float MouseY = 0.f;
	if (bEdgeScrollEnabled && ViewportX > 0 && ViewportY > 0 && PC->GetMousePosition(MouseX, MouseY))
	{
		const float Margin = static_cast<float>(FMath::Min(ViewportX, ViewportY)) * EdgeScrollRatio;
		if (MouseX <= Margin) { OutPan.X -= 1.f; }
		if (MouseX >= ViewportX - Margin) { OutPan.X += 1.f; }
		// 屏幕 Y 向下为正，世界 Y 向上为正，所以贴顶往上推
		if (MouseY <= Margin) { OutPan.Y += 1.f; }
		if (MouseY >= ViewportY - Margin) { OutPan.Y -= 1.f; }
	}

	if (OutPan.IsNearlyZero())
	{
		return false;
	}

	OutPan.Normalize();
	return true;
}
