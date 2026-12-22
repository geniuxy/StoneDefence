#pragma once

/* Common Types */
UENUM(BlueprintType)
enum class EGeTextJustify : uint8
{
	Left UMETA(DisplayName = "Left"),
	Center UMETA(DisplayName = "Center"),
	Right UMETA(DisplayName = "Right")
};

UENUM(BlueprintType)
enum class EGeInputMode : uint8
{
	GameOnly,
	UIOnly,
	GameAndUI
};

enum class EServerCallType : uint8
{
	SC_INPROGRESS,
	SC_PROGRESS_COMPLETE
};

/********/