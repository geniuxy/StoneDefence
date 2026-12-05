#include "Path/TDPathSpline.h"

#include "Components/SplineComponent.h"

ATDPathSpline::ATDPathSpline()
{
	Spline = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	SetRootComponent(Spline);
}
