#include "SimSkyActor.h"
#include "SimValleyActor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"

namespace
{
	constexpr float SunStrength = 8.0f;
	constexpr float MoonStrength = 0.5f;
	constexpr float HazeDensity = 0.004f;

	// How far the camera's eye adapts, in EV100. Without a limit night would look as bright as day.
	constexpr float DarkestExposure = 0.0f;
	constexpr float BrightestExposure = 3.0f;

	// How bright the camera aims to make the picture, in steps of light. The engine's own 1 suits the
	// night, but in full day it washes pale things out to white.
	constexpr float NightAim = 1.0f;
	constexpr float DayAim = 0.3f;
}

ASimSkyActor::ASimSkyActor()
{
	PrimaryActorTick.bCanEverTick = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetAtmosphereSunLight(true);
	Sun->SetForwardShadingPriority(1);

	Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moon"));
	Moon->SetupAttachment(RootComponent);
	Moon->SetMobility(EComponentMobility::Movable);
	Moon->SetAtmosphereSunLight(true); // It lights the night sky as well.
	Moon->SetAtmosphereSunLightIndex(1);
	Moon->SetForwardShadingPriority(0);
	Moon->SetLightColor(FLinearColor(0.55f, 0.7f, 1.0f));

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(RootComponent);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(RootComponent);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;

	Haze = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Haze"));
	Haze->SetupAttachment(RootComponent);
	Haze->FogDensity = HazeDensity;

	Exposure = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Exposure"));
	Exposure->SetupAttachment(RootComponent);
	Exposure->bUnbound = true;
	Exposure->Settings.bOverride_AutoExposureMinBrightness = true;
	Exposure->Settings.AutoExposureMinBrightness = DarkestExposure;
	Exposure->Settings.bOverride_AutoExposureMaxBrightness = true;
	Exposure->Settings.AutoExposureMaxBrightness = BrightestExposure;
	Exposure->Settings.bOverride_AutoExposureBias = true;
	Exposure->Settings.AutoExposureBias = NightAim;
}

void ASimSkyActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FWorld* World = Valley ? Valley->GetSimWorld() : nullptr;
	if (!World)
	{
		return;
	}

	const double DayLength = World->GetRules().DayLengthSeconds;
	const double DayPart = DayLength > 0.0 ? FMath::Fmod(World->GetSeconds(), DayLength) / DayLength : 0.25;
	ShowHour(DayPart, World->GetDaylight());
}

void ASimSkyActor::ShowHour(double DayPart, double Daylight)
{
	const double Angle = DayPart * 2.0 * UE_DOUBLE_PI;

	// Rises in the east (+X), leans to the south (+Y) at noon, sets in the west.
	const FVector ToSun(FMath::Cos(Angle), 0.5 * FMath::Sin(Angle), 0.866 * FMath::Sin(Angle));

	Sun->SetWorldRotation((-ToSun).Rotation());
	Sun->SetIntensity(SunStrength * static_cast<float>(Daylight));

	// On the other side from the sun, and already well up at dusk, or the valley would go black in between.
	const FVector ToMoon(-FMath::Cos(Angle), -0.5, 0.6 - 0.5 * FMath::Sin(Angle));
	Moon->SetWorldRotation((-ToMoon).Rotation());
	Moon->SetIntensity(MoonStrength * static_cast<float>(1.0 - Daylight));

	Exposure->Settings.AutoExposureBias = FMath::Lerp(NightAim, DayAim, static_cast<float>(Daylight));
}
