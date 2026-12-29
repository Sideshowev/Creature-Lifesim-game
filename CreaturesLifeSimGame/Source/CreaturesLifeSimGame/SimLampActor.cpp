#include "SimLampActor.h"
#include "SimValleyActor.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr double PostHeight = 1.8;       // metres
	constexpr double PostWidth = 0.08;
	constexpr double BallWidth = 0.3;
	constexpr double FromTheEdge = 0.5;
	constexpr float FullCandelas = 160.0f;   // For a lamp of strength 1.
	constexpr float ReachUnits = 1000.0f;
	constexpr float FullGlow = 40.0f;
	constexpr float UnlitGlow = 0.15f;       // The ball of a lamp that is out.
	const FLinearColor LampColour(1.0f, 0.72f, 0.42f);
}

ASimLampActor::ASimLampActor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glow(TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
	PostMesh = CylinderMesh.Object;
	BallMesh = SphereMesh.Object;
	GlowMaterial = Glow.Object;
}

void ASimLampActor::AddLamp()
{
	UStaticMeshComponent* Post = NewObject<UStaticMeshComponent>(this);
	Post->SetMobility(EComponentMobility::Movable);
	Post->SetupAttachment(RootComponent);
	Post->SetStaticMesh(PostMesh);
	Post->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Post->SetCastShadow(false); // The light is right above it.
	Post->SetWorldScale3D(FVector(PostWidth, PostWidth, PostHeight));
	Post->RegisterComponent();
	Posts.Add(Post);

	UStaticMeshComponent* Ball = NewObject<UStaticMeshComponent>(this);
	Ball->SetMobility(EComponentMobility::Movable);
	Ball->SetupAttachment(RootComponent);
	Ball->SetStaticMesh(BallMesh);
	Ball->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Ball->SetCastShadow(false);
	Ball->SetWorldScale3D(FVector(BallWidth));
	Ball->RegisterComponent();
	Balls.Add(Ball);
	Ball->SetMaterial(0, GlowMaterial);
	Glows.Add(Ball->CreateDynamicMaterialInstance(0));

	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(RootComponent);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(0.0f);
	Light->SetLightColor(LampColour);
	Light->SetAttenuationRadius(ReachUnits);
	Light->SetSourceRadius(static_cast<float>(BallWidth * 50.0));
	Light->RegisterComponent();
	Lights.Add(Light);
}

void ASimLampActor::ShowLamp(int Index, FVec2 Place, double Floor, double Strength)
{
	Posts[Index]->SetVisibility(true);
	Balls[Index]->SetVisibility(true);
	Lights[Index]->SetVisibility(true);

	const float Share = static_cast<float>(Strength);
	Posts[Index]->SetWorldLocation(ASimValleyActor::ToUnreal(Place, Floor + PostHeight / 2.0));
	Balls[Index]->SetWorldLocation(ASimValleyActor::ToUnreal(Place, Floor + PostHeight + BallWidth / 2.0));
	Lights[Index]->SetWorldLocation(ASimValleyActor::ToUnreal(Place, Floor + PostHeight + BallWidth / 2.0));
	Glows[Index]->SetVectorParameterValue(TEXT("Color"), LampColour * (UnlitGlow + FullGlow * Share));
	Lights[Index]->SetIntensity(FullCandelas * Share);
}

void ASimLampActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FWorld* World = Valley ? Valley->GetSimWorld() : nullptr;
	if (!World)
	{
		return;
	}

	int Shown = 0;
	for (int Area = 0; Area < World->GetAreaCount(); ++Area)
	{
		const FAreaSetup& Setup = World->GetArea(Area).Setup;
		if (Setup.Lamp <= 0.0)
		{
			continue;
		}

		const double Sky = World->GetDaylight() * FMath::Clamp(Setup.Openness, 0.0, 1.0);
		// As in the simulation, a lamp counts only where it outshines the sky.
		const double Strength = FMath::Max(0.0, FMath::Clamp(Setup.Lamp, 0.0, 1.0) - Sky);
		const FVec2 Out{ Setup.HalfSize.X - FromTheEdge, Setup.HalfSize.Y - FromTheEdge };
		for (const double Side : { -1.0, 1.0 })
		{
			if (Shown == Lights.Num())
			{
				AddLamp();
			}
			// North-west, then south-east.
			ShowLamp(Shown, FVec2{ Setup.Centre.X + Side * Out.X, Setup.Centre.Y - Side * Out.Y }, Setup.FloorHeight, Strength);
			++Shown;
		}
	}

	for (int Index = Shown; Index < Lights.Num(); ++Index)
	{
		Posts[Index]->SetVisibility(false);
		Balls[Index]->SetVisibility(false);
		Lights[Index]->SetVisibility(false);
	}
}
