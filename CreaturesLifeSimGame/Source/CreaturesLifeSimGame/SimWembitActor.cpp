#include "SimWembitActor.h"
#include "SimClock.h"
#include "SimOpenValley.h"
#include "SimValleyActor.h"
#include "SimWembitAnim.h"
#include "SimEggActor.h"
#include "SimGrowthActor.h"
#include "Animation/AnimSequence.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GroomAsset.h"
#include "GroomBindingAsset.h"
#include "GroomComponent.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogSimWembit, Log, All);

namespace
{
	constexpr double ModelMetres = 0.42;      // How tall the model was made.
	constexpr double MetresAtSizeOne = 0.70;  // How tall a wembit with a size of 1 is, as the plain shape was.
	constexpr double ModelYaw = -90.0;        // The model looks along Y, and the game along X.
	constexpr double MovesFrom = 0.05;        // Metres per second.
	constexpr double ShortStep = 0.030;       // Half a step in metres, creeping and flat out, at the model's own size.
	constexpr double FarStep = 0.046;
	constexpr double ScamperFrom = 0.25;      // Metres per second at the model's own size.
	constexpr double ScamperAt = 0.9;
	constexpr double TurnFastest = 420.0;     // Degrees per second.
	constexpr double TurnGetsGoing = 16.0;    // The share of that it gains in a second.
	constexpr double TurnsFirstFrom = 50.0;   // Degrees. It does not walk off before it has turned this near.
	constexpr double BehindMost = 14.0;       // Centimetres.
	constexpr double CatchesUp = 30.0;        // Centimetres per second.
	constexpr double HeadFirstFrom = 25.0;    // Degrees. For a turn as big as this the head goes first.
	constexpr double FeetApart = 0.05;        // Metres from its middle, for turning on the spot.
	constexpr double FurthestLook = 65.0;     // Degrees to either side.
	constexpr double ThrowSeconds = 0.45;     // In the air, after a Snaggle ran into it.
	constexpr double DazedSeconds = 1.3;      // Until it stands as before.
	constexpr double ThrowHeight = 0.28;      // Metres.
	constexpr double LieDownSeconds = 1.6;    // It sits first, and then rolls over.
	constexpr double GetUpSeconds = 0.9;      // The world lets it walk after this and the stretch.
	constexpr double JumpUpSeconds = 0.35;    // When it is afraid.
	constexpr double StretchSeconds = 1.7;
	constexpr double LooksRoundSeconds = 3.0; // At the one that touched it.
	constexpr double TurnsRoundFrom = 70.0;   // Degrees. Nearer ahead than this it only turns its head.
	constexpr double TurnsRoundShort = 18.0;  // The head does the rest.
	constexpr double CourtLasts = 2.5;        // They stay close for a while after they have mated.
	constexpr double CourtApart = 0.76;       // Metres between two that court, at a size of 1.
	constexpr double SettleSit = 0.6;
	constexpr double RestSit = 0.9;
	constexpr double SitsAfterLeast = 2.5;    // Seconds of standing about.
	constexpr double SitsAfterMost = 7.0;
	constexpr double IdleWaitLeast = 0.8;     // From one small thing it does to the next.
	constexpr double IdleWaitMost = 3.5;
	constexpr double MoodWaitLeast = 3.0;     // The same for one that is hungry or bored: it shows that in between.
	constexpr double MoodWaitMost = 7.0;
	constexpr double MoodAfter = 0.5;         // Seconds of standing before its body shows the mood. Not at every short stop.
	constexpr double LaidRests = 0.9;         // Then she gets up,
	constexpr double StepOffMetres = 0.45;    // steps off it, at a size of 1,
	constexpr double LaidTurns = 1.9;         // and turns round to look at it.
	constexpr double LaidLooks = 6.5;
	constexpr double DropSeconds = 2.4;       // It sinks down more slowly when it dies.
	constexpr double DeadCurl = 0.3;
	constexpr double DeadSit = 0.45;
	constexpr double LeavesSeconds = 6.0;     // Before a body is gone from the world it sinks into the ground.
	constexpr double LeavesMetres = 0.45;
	constexpr double HoldGives = 0.86;        // Two that hold each other are so near, as a share of both their bellies.
	constexpr double ChestAhead = 4.2;        // The chest bone, from the middle of the feet, in the model's own centimetres.
	constexpr double HopLasts = 0.42;
	constexpr double HopMetres = 0.13;
	constexpr double FondWithin = 1.4;        // Metres.
	constexpr double MeetsWithin = 2.2;       // Metres. Two that come this close greet each other,
	constexpr double PartsFrom = 5.0;         // once they were this far apart,
	constexpr double MeetsAgainAfter = 180.0; // and not again for this many seconds of the world.
	constexpr double GreetLasts = 1.7;
	constexpr double YawnLasts = 2.6;         // Seconds.
	constexpr double YawnSpreads = 0.55;      // Chance for each one that sees it. A caught yawn has half of that.
	constexpr double YawnSeenFrom = 450.0;    // Centimeters.
	constexpr double YawnRests = 30.0;        // Seconds after its own in which it catches none.
	constexpr double BedFrom = 0.35;          // Metres. One that falls asleep as far as this from a bed's edge gets right into it,
	constexpr double BedLiesAt = 0.2;         // the middle of its body this far from the middle of the bed,
	constexpr double BedRoom = 0.38;          // unless another sleeps as near as this to that place.
	constexpr double LiesAside = 0.16;        // Metres at a scale of 1. Asleep, the middle of its body is so far to the right of its feet.
	constexpr double RoomAwake = 0.17;        // Metres round its middle that no other thing should be in, at a size of 1.
	constexpr double RoomAsleep = 0.26;
	constexpr double RoomFruit = 0.10;        // The same round a fruit,
	constexpr double RoomToy = 0.16;          // and round a ball.
	constexpr double AsideMost = 0.45;
	constexpr double AsideOffWalls = 0.25;    // Metres from the edge of its area. A wall, a doorway or a drop may be there.
	constexpr double AsideSpeed = 8.0;
	constexpr double AsideAhead = 0.11;       // Metres. One that walks begins this much before it gets there.
	constexpr double BedReach = 0.2;          // Metres from the edge of a bed where it steps up, at a size of 1.
	constexpr double WatchLasts = 5.0;        // A Snaggle at play is worth a look, for this many seconds,
	constexpr double WatchYoung = 9.0;        // and longer for the young.
	constexpr double WatchRests = 14.0;
	constexpr double WoosWithin = 4.0;        // Metres.
	constexpr double WooLasts = 5.0;
	constexpr double WooRests = 20.0;

	// One that stands turns to the other. One that walks has to have it ahead of it or beside it.
	bool CanTurnTo(const FWorldCreature& One, const FWorldCreature& Other)
	{
		const double Way = FMath::Atan2(Other.Position.Y - One.Position.Y, Other.Position.X - One.Position.X);
		return !One.bWalkedLastStep || FMath::Abs(FMath::FindDeltaAngleRadians(One.Facing, Way)) < 1.75;
	}

	// Not when it sleeps, runs for its life, plays, or has its mouth or hands at something.
	bool CanGreet(const FWorldCreature& One)
	{
		const EAction Action = One.Creature.GetAction();
		return !One.Creature.IsSleeping() && !One.Creature.IsDead() && One.PlaysWithId == SimWorld::NoCreature
			&& One.Creature.GetChemistry().GetDrive(EDrive::Fear) < 0.4 && Action != EAction::Run && Action != EAction::Hit
			&& (One.ActWaitSteps == 0 || Action != EAction::Eat);
	}
	constexpr double RaisedFrom = 0.3;        // Metres. Below a floor this high a body would show.
	constexpr double MournsSeconds = 10.0;    // For this long after a death it is sad to be near the dead,
	constexpr double MournsKinSeconds = 120.0; // and its own family for this long.
	constexpr double HatchSitsSeconds = 2.0;  // A hatchling sits in its shell at first,
	constexpr double HatchGetUpSeconds = 2.6; // and takes its time to stand up.
	constexpr double HatchLying = 0.35;       // It sits, and is not on its side.
	constexpr double HatchPopSeconds = 0.5;
	constexpr double HatchShellSeconds = 9.0; // The shell is taken away then.
	constexpr double HatchSnug = 0.80;        // How small it makes itself in there.
	constexpr double HatchLift = 0.055;       // Metres that the bottom of the shell holds it up.
	constexpr double SleepBreathSeconds = 4.2;
	constexpr double GrowsPerSecond = 0.012;  // Of a standard adult's height. From hatchling to child in under half a minute.
	constexpr double ChangesPerSecond = 0.04; // Of a stage's own shape.
	constexpr double ChildYouth = 0.5;
	constexpr double BabyHead = 0.24;         // How much larger a hatchling's head is against its body.
	constexpr double BabyEars = -0.12;
	constexpr double BabyTail = -0.25;
	constexpr double BabyWidth = 0.05;
	constexpr double BuildWidth = 0.4;        // Between the slimmest build and the stockiest.
	constexpr double GreyRichness = 0.6;      // How much of its color an old coat loses.
	constexpr double GreyLightness = 0.6;     // How far it goes towards silver, from lighter or darker.
	constexpr double SilverLightness = 0.72;
	constexpr double DarkLift = 0.7;          // Share of the way, as the eye sees it.
	constexpr double DarkestCoat = 0.12;      // Brightness, for a material.
	constexpr double DarkestMark = 0.24;
	constexpr double DarkCoatBelow = 0.68;    // Lightness. A coat darker than this has dapples that are lighter than it is, not darker,
	constexpr double DarkCoatFully = 0.55;    // and from here on by all of this:
	constexpr double DarkCoatMark = 0.2;
	constexpr double OldLids = 0.22;          // Share: its eyes are never quite open.
	constexpr double HoldsFromSize = 0.65;    // Food is too big for the paws of a baby. It eats from the ground.
	constexpr double BendsDown = 0.3;         // Seconds until its hands are on a thing on the ground,
	constexpr double LiftsFrom = 0.34;        // when it begins to lift it,
	constexpr double LiftsUntil = 0.85;       // and when it has it in its arms.
	constexpr double LowersUntil = 0.5;       // Seconds until a thing that it puts down is on the ground,
	constexpr double LetsGoAt = 0.56;
	constexpr double StandsUpAt = 0.95;       // and until it stands upright again.
	constexpr double FetchWithin = 110.0;     // Centimetres. What was farther off did not come from the ground before it.
	constexpr double StepsUpAt = 130.0;       // Centimetres per second, for one of the model's own size that steps up to a thing.
	constexpr double StepsUpLongest = 1.1;    // Seconds. Then it lets it be.
	constexpr double StepSeconds = 0.17;      // For a small step on the spot.
	constexpr double StepsFrom = 1.1;         // It takes one when a foot stands so far off, in the model's own centimetres.
	constexpr double FurAsIs = 0.86;          // Share of the fur's full length that a standard one has.
	constexpr double FurByGene = 0.45;        // How much of that the gene for long fur adds or takes,
	constexpr double FurOfBaby = 0.14;        // and how much more a baby has.
	constexpr int32 FurLightFrom = 64;        // Directions. Fewer leave grain in pale fur, and more cost too much.
	// How much of the height of the screen a wembit fills when its next simpler version takes over.
	constexpr float SimplerBelow[] = { 0.45f, 0.14f, 0.07f };
	constexpr double DrawnMarks[] = {0.05, 0.30}; // The hue of the markings, as the russet and the cream one were drawn.
	constexpr double DapplesLight = 0.55;
	constexpr double PalePartsLight = 0.86;
	constexpr double PalePartsTaken = 0.11;
	constexpr double PalePartsDarken = 0.35;  // Share of the color of its coat.
	constexpr double LeansToGenes = 0.55;     // How far the painted coat goes to the color in the genes.
	constexpr double FurGrayWhenOld[] = { 0.62, 0.5 };  // Russet, cream. Not all of it: under a blue sky plain gray looks cold.
	constexpr double SkinGrayWhenOld = 0.92;            // The fur painted on the skin is yellower. Its material leaves the nose pink.
	constexpr double FacesPerSecond = 7.0;

	// Light goes on from hair to hair, and pale fur is bright in the shade. The engine leaves that out, so the fur gets a share of
	// its own color: by day, at night, and by the lamps of a cottage.
	constexpr double FurGlowsByDay = 0.28;
	constexpr double FurGlowsAtNight = 0.012;
	constexpr double FurGlowsByLamp = 0.04;
	constexpr double FurPalerAtNight = 0.55;  // The light of lamps turns pale fur yellow, and not the skin beside it.
	constexpr float FurSeenFrom = 3000.0f;    // Centimetres. Farther off the new ones show their painted skin.
	constexpr double LegReaches = 5.4;        // Farther than this no foot stays behind.
	constexpr double SlidesSeconds = 0.14;    // From one push to the next its hands take so long.
	constexpr double StandsOff = 12.5;        // From the middle of its feet to the near side of the thing, in the model's own centimetres.
	constexpr double GripSeconds = 0.3;       // Until its hands are on what it takes, or off again.
	constexpr double WorksFrom = 0.2;         // Seconds until its hands are on what it pushes, pulls or hits,
	constexpr double PushesUntil = 0.42;      // until a push has sent it off,
	constexpr double PullsUntil = 0.7;        // until a pull has it where it goes,
	constexpr double HitsUntil = 0.27;        // until a blow has landed,
	constexpr double LeansUntil = 0.8;        // and how long it leans on what does not move.
	constexpr double PushesFar = 8.0;         // How far the hands go along with a push, in the model's own centimetres.
	constexpr double OffOther = 14.5;         // As StandsOff, for another wembit: there have to be two big heads between them.
	constexpr double OffFlat = 19.5;          // The same for a flat side, so that its head stays out of that.
	constexpr double TorsoTall = 11.0;         // and to its top.
	constexpr double TorsoFlatter = 6.0;      // Added to that along the side of one that lies.
	constexpr double HoldsHighest = 0.2;      // Nobody holds it higher than this share of the way to its top.
	constexpr double TorsoBelow = 2.4;        // Its middle, below the chest bone.
	constexpr double HoldsFrom = 22.0;       // It puts its arms round another from so near, from its middle to the other's side,
	constexpr double SitsToHoldBelow = 0.85; // It sits down to hold one that is smaller than this share of itself.
	constexpr double HoldsRound = 125.0;     // and so many degrees round it at most.
	constexpr double PlantHandsApart = 5.0;  // From the middle to each hand on a plant,
	constexpr double PlantArms = 8.5;        // They get so far with ease. For more it comes a little nearer, and leans.
	constexpr double PlantHandsUp = 14.0;    // and how far above its shoulders they go at most.
	constexpr double PlantStoneBeside = 60.0; // Degrees round the trunk from the middle of a stone to where it can stand.
	constexpr double ReachesUp = 13.0;        // Its hands are this high on a tall thing.
	constexpr double EffortLasts = 0.42;      // Seconds, for one bite, push, pull or blow.
	constexpr double TalkSeconds = 1.6;       // For a few words.
	constexpr double ListenSeconds = 2.6;     // It looks at a speaker for this long.
	constexpr double EnjoySeconds = 2.4;      // A little longer than the hand must wait to scratch again.
	constexpr double FlinchLasts = 1.1;
	constexpr double TouchShowsWithin = 0.6;
	constexpr double BlinkLasts = 0.2;
	constexpr double SleepyBlinkLasts = 0.7;
	constexpr double EyesTurn = 28.0;         // Degrees. What is farther aside than this the eyes reach only with the head.
	constexpr double EyesPerSecond = 26.0;    // They jump, and the head comes after.
	constexpr double EyesAside = 0.085;       // Share of the picture on the eye that it goes to the side at most,
	constexpr double EyesDown = 0.055;        // and up or down.
	constexpr double CalmBreathSeconds = 3.2;
	constexpr double FastBreathSeconds = 0.9;
	constexpr double FeltFrom = 0.4;          // A drive this strong shows. From 0.5 on a wembit speaks of it as well.
	constexpr int64 TouchSteps = 8 * 20;      // How long a scratch or a slap shows: 8 seconds of 20 steps.
	constexpr double ShortestMood = 3.0;      // Seconds.
	constexpr double LyingRoll = 80.0;        // On its side.
	constexpr double LyingLift = 0.12;        // Metres at a size of 1, so that it lies on the ground and not in it.
	// How much of the longer fur a gene shows, for longer and for shorter than the standard. The hairs are
	// about a centimeter, so that the gene by itself can hardly be seen.
	constexpr double LongFurShows = 2.0;      // At most twice as long.
	constexpr double ShortFurShows = 1.6;
	constexpr double BabyFluff = 0.7;         // Its fur is this much longer against its body, and it loses that as it grows.
	constexpr double LongestFur = 1.4;        // Longer than this it looks like straw.
	const TCHAR* const CoatParts[] = { TEXT("Body"), TEXT("Fur"), TEXT("Face") };

	// Hue, richness and lightness as the eye sees them, for a material.
	FLinearColor ColorOf(double Hue, double Richness, double Lightness)
	{
		return FLinearColor::FromSRGBColor(FLinearColor(FMath::Frac(Hue) * 360.0, Richness, Lightness).HSVToLinearRGB().ToFColor(false));
	}

	// A rich dark color is far darker to the eye than a grey as dark by its gene. By night it was black, and the face
	// was lost in it. This brings what is darker than Least some of the way there. The hue stays.
	FLinearColor NotBlack(const FLinearColor& Color, double Least)
	{
		const double Bright = FMath::Max(Color.GetLuminance(), 0.001f);
		return Bright < Least ? Color * static_cast<float>(FMath::Pow(Least / Bright, DarkLift)) : Color;
	}

	// The coat and the dapples as the model was painted, for a material and in richness.
	const FLinearColor PaintedCoat(0.716f, 0.638f, 0.527f);
	const FLinearColor PaintedMark(0.493f, 0.558f, 0.388f);
	constexpr double PaintedCoatRichness = 0.13;
	constexpr double PaintedMarkRichness = 0.15;

	// The paint is softer than the standard genes say, so richness starts from the paint.
	double SoftRichness(double Richness, double Standard, double Painted)
	{
		return Richness < Standard ? Painted * Richness / Standard : Painted + Richness - Standard;
	}

	// What turns the paint into another color.
	FLinearColor Dye(const FLinearColor& Paint, const FLinearColor& To)
	{
		return FLinearColor(To.R / Paint.R, To.G / Paint.G, To.B / Paint.B);
	}

	template <typename T>
	T* LoadQuietly(const TCHAR* Path)
	{
		return LoadObject<T>(nullptr, Path, FStringView(), LOAD_NoWarn | LOAD_Quiet);
	}

	// Round the color wheel, where red lies at both ends. From 0 to 0.5.
	double HuesApart(double One, double Other)
	{
		return FMath::Abs(FMath::Frac(One - Other + 0.5) - 0.5);
	}
}

ASimWembitActor::ASimWembitActor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ASimWembitActor::SetValley(ASimValleyActor* InValley)
{
	Valley = InValley;
	bNewLook = FParse::Param(FCommandLine::Get(), TEXT("NewWembits"));

	// In the order of EWembitMood.
	static const TCHAR* const Names[] = { TEXT("Idle"), TEXT("Happy"), TEXT("Sleepy"), TEXT("Hungry"), TEXT("Bored"), TEXT("Sad"), TEXT("Scared"), TEXT("Cross"), TEXT("Blink"), TEXT("Curious") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int>(EWembitMood::Count), "One animation for each mood");
	bool bReady = Valley != nullptr;
	Bodies.Reset();
	const auto AddBody = [this, &bReady](const FString& MeshPath, const FString& StandPath)
	{
		FWembitBody& Body = Bodies.AddDefaulted_GetRef();
		Body.Mesh = LoadQuietly<USkeletalMesh>(*MeshPath);
		bReady = bReady && Body.Mesh;
		for (const TCHAR* Name : Names)
		{
			Body.Stands.Add(LoadQuietly<UAnimSequence>(*(StandPath + Name)));
			bReady = bReady && Body.Stands.Last();
		}
	};
	if (bNewLook)
	{
		// The fur takes in the light around it evenly from every side. With the engine's usual way fur in the shade
		// goes black beside skin that does not, and with its quickest way pale fur is full of sparks by lamplight.
		const auto Choose = [](const TCHAR* Name, int32 Value)
		{
			if (IConsoleVariable* Setting = IConsoleManager::Get().FindConsoleVariable(Name))
			{
				Setting->Set(Value, ECVF_SetByGameSetting);
			}
		};
		Choose(TEXT("r.HairStrands.SkyLighting.IntegrationType"), 1);
		Choose(TEXT("r.HairStrands.SkyLighting.SampleCount"), FurLightFrom);
		// On slower computers the engine takes a simpler wembit than fits the distance, and close up that shows. Here the
		// size on the screen alone decides, on every computer.
		Choose(TEXT("r.SkeletalMeshLODBias"), 0);
		const auto SimplerFartherAway = [](USkeletalMesh* Mesh)
		{
			for (int32 Version = 1; Mesh && Version < Mesh->GetLODNum() && Version <= UE_ARRAY_COUNT(SimplerBelow); ++Version)
			{
				if (FSkeletalMeshLODInfo* Info = Mesh->GetLODInfo(Version))
				{
					Info->ScreenSize = FPerPlatformFloat(SimplerBelow[Version - 1]);
				}
			}
		};
		for (const TCHAR* Coat : { TEXT("Russet"), TEXT("Cream") })
		{
			const FString In = FString::Printf(TEXT("/Game/Wembit/New/%s/"), Coat);
			AddBody(In + TEXT("SK_") + Coat, In + TEXT("A_") + Coat + TEXT("_"));
			// Real hair looks different on every computer, and is slow. It is there to compare with.
			if (!FParse::Param(FCommandLine::Get(), TEXT("HairFur")))
			{
				Bodies.Last().FurLayers = LoadQuietly<USkeletalMesh>(*(In + TEXT("SK_") + Coat + TEXT("_Shell")));
			}
			if (!Bodies.Last().FurLayers)
			{
				Bodies.Last().Fur = LoadQuietly<UGroomAsset>(*(In + TEXT("G_") + Coat + TEXT("_Fur")));
				Bodies.Last().FurBinding = LoadQuietly<UGroomBindingAsset>(*(In + TEXT("G_") + Coat + TEXT("_Fur_Binding")));
				Bodies.Last().FurLook = LoadQuietly<UMaterialInterface>(*(In + TEXT("MI_") + Coat + TEXT("_Fur")));
			}
			SimplerFartherAway(Bodies.Last().Mesh);
			SimplerFartherAway(Bodies.Last().FurLayers);
		}
	}
	else
	{
		AddBody(TEXT("/Game/Wembit/SK_Wembit"), TEXT("/Game/Wembit/Animations/A_Wembit_"));
	}
	Coats.Reset();
	for (const TCHAR* Part : CoatParts)
	{
		Coats.Add(LoadQuietly<UMaterialInterface>(*FString::Printf(TEXT("/Game/Wembit/Materials/MG_Wembit_%s.MG_Wembit_%s"), Part, Part)));
	}
	SetActorTickEnabled(bReady);
	if (!bReady)
	{
		UE_LOG(LogSimWembit, Display, TEXT("The wembit model is not in Content/Wembit, so wembits are plain shapes"));
		return;
	}
	Valley->HidePlainWembits();
	AddTickPrerequisiteActor(Valley); // The valley steps the world first.
}

int32 ASimWembitActor::BodyOf(const FWorldCreature& Creature) const
{
	if (!bNewLook)
	{
		return 0;
	}
	// The russet one is dark with warm markings, and slim. The cream one is pale with green ones, and rounder.
	const FLooksGenes& Looks = Creature.Creature.GetGenes().Looks;
	const auto Off = [&Looks](double MarkingHue, double Richness, double Lightness, double Build)
	{
		return 0.8 * FMath::Square(HuesApart(Looks.MarkingHue, MarkingHue)) + FMath::Square(Looks.CoatRichness - Richness) + FMath::Square(Looks.CoatLightness - Lightness) + 0.05 * FMath::Square(Looks.Build - Build);
	};
	return Off(DrawnMarks[0], 0.40, 0.70, 0.3) < Off(DrawnMarks[1], 0.20, 0.88, 0.6) ? 0 : 1;
}

void ASimWembitActor::AddFur(FShownWembit& Wembit) const
{
	const FWembitBody& Body = Bodies[Wembit.Body];
	if (Body.FurLayers)
	{
		USkeletalMeshComponent* Coat = NewObject<USkeletalMeshComponent>(Wembit.Model->GetOwner());
		Coat->SetupAttachment(Wembit.Model);
		Coat->SetMobility(EComponentMobility::Movable);
		Coat->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Coat->SetCastShadow(false); // The body below it casts one.
		Coat->SetVisibleInRayTracing(false);
		Coat->SetSkeletalMeshAsset(Body.FurLayers);
		Coat->SetLeaderPoseComponent(Wembit.Model);
		Coat->RegisterComponent();
		Wembit.Fur = Coat;
		return;
	}
	if (!Body.Fur || !Body.FurBinding)
	{
		return;
	}
	Wembit.Model->SetVisibleInRayTracing(false); // Its fur is not there either, and a bare one would show in reflections.
	UGroomComponent* Hair = NewObject<UGroomComponent>(Wembit.Model->GetOwner());
	Hair->SetupAttachment(Wembit.Model);
	Hair->SetMobility(EComponentMobility::Movable);
	Hair->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Hair->SetCastShadow(false); // The body below it casts one.
	Hair->SetVisibleInRayTracing(false);
	Hair->SetCullDistance(FurSeenFrom);
	Hair->SetGroomAsset(Body.Fur, Body.FurBinding);
	Hair->SetMaterial(0, Body.FurLook);
	Hair->RegisterComponent();
	Wembit.Fur = Hair;
}

void ASimWembitActor::DressFur(FShownWembit& Wembit, const FWorldCreature& Creature, double Grey) const
{
	// Each body was painted for one color of coat. Others lean from there to their own.
	const FLooksGenes& Looks = Creature.Creature.GetGenes().Looks;
	const FLinearColor Painted = Wembit.Body == 0 ? ColorOf(0.08, 0.40, 0.75) : ColorOf(0.11, 0.20, 0.88);
	const FLinearColor Own = ColorOf(Looks.CoatHue, Looks.CoatRichness, Looks.CoatLightness);
	// A dark coat goes the whole way, and from russet to chocolate.
	const double Dark = FMath::SmoothStep(DarkCoatFully, DarkCoatBelow, Looks.CoatLightness);
	const double Leans = FMath::Lerp(1.0, LeansToGenes, Dark);
	const double Least = FMath::Lerp(0.2, 0.55, Dark);
	const auto Lean = [Grey, Leans, Least](float To, float From)
	{
		return static_cast<float>(FMath::Clamp(FMath::Lerp(1.0, static_cast<double>(To / FMath::Max(From, 0.02f)), Leans), Least, 1.2) * (1.0 + 0.35 * Grey));
	};
	const FLinearColor Chocolate = FMath::Lerp(FLinearColor(0.68f, 0.93f, 0.95f), FLinearColor::White, static_cast<float>(Wembit.Body == 0 ? Dark : 1.0));
	const FLinearColor Tint = FLinearColor(Lean(Own.R, Painted.R), Lean(Own.G, Painted.G), Lean(Own.B, Painted.B)) * Chocolate;

	// With markings and eyes of the drawn color it looks as it was drawn. The farther its genes are from there, the more it shows.
	const bool bCream = Wembit.Body != 0;
	const double Rich = FMath::Clamp(Looks.MarkingRichness * (1.0 - GreyRichness * Grey), 0.15, 0.7);
	// The russet one's are its pale parts, its face too. They only take on a breath of it.
	const FLinearColor Dapples = bCream ? ColorOf(Looks.MarkingHue, Rich, DapplesLight) : ColorOf(Looks.MarkingHue, 0.6 * Rich, PalePartsLight);
	const double Fewer = bCream ? 1.0 - FMath::Clamp(Looks.MarkingAmount / FLooksGenes().MarkingAmount, 0.0, 1.0) : 0.0;
	const FLinearColor Mark = FMath::Lerp(Dapples, Own, static_cast<float>(Fewer)); // Few of them, and they sink into the coat.
	const double Shows = FMath::Max(FMath::SmoothStep(0.02, 0.12, HuesApart(Looks.MarkingHue, DrawnMarks[Wembit.Body])), Fewer) * (bCream ? 1.0 : PalePartsTaken);

	// A dark coat makes the russet one's pale face and belly only a little darker.
	const FLinearColor PaleTint = FMath::Lerp(FLinearColor::White, Tint, static_cast<float>(PalePartsDarken));

	const auto Stain = [&Tint, &PaleTint, &Mark, Shows](UMaterialInstanceDynamic* Look, double Gray)
	{
		FLinearColor Base = FLinearColor::White;
		if (Look && Look->Parent && Look->Parent->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Tint")), Base))
		{
			Look->SetVectorParameterValue(TEXT("Tint"), Base * Tint);
			Look->SetVectorParameterValue(TEXT("PaleTint"), Base * PaleTint);
			Look->SetScalarParameterValue(TEXT("Gray"), static_cast<float>(Gray));
			Look->SetVectorParameterValue(TEXT("Mark"), Mark);
			Look->SetScalarParameterValue(TEXT("MarkStrength"), static_cast<float>(Shows));
		}
	};
	const auto OwnLook = [](UMeshComponent& Part, int32 Slot)
	{
		UMaterialInstanceDynamic* Look = Cast<UMaterialInstanceDynamic>(Part.GetMaterial(Slot));
		return Look ? Look : Part.CreateDynamicMaterialInstance(Slot);
	};
	Stain(OwnLook(*Wembit.Fur, 0), FurGrayWhenOld[Wembit.Body] * Grey);
	const int32 Skin = Wembit.Model->GetMaterialIndex(TEXT("skin"));
	if (Skin != INDEX_NONE)
	{
		Stain(OwnLook(*Wembit.Model, Skin), SkinGrayWhenOld * Grey);
	}
	// The eyelids go with the fur around the eyes. The russet one's face stays pale, whatever its coat.
	const FLinearColor LidTint = FMath::Lerp(FLinearColor::White, Tint, bCream ? 0.6f : 0.2f);
	for (const FName& Name : { FName(TEXT("blink")), FName(TEXT("lid")) })
	{
		const int32 Lid = Wembit.Model->GetMaterialIndex(Name);
		UMaterialInstanceDynamic* Look = Lid == INDEX_NONE ? nullptr : OwnLook(*Wembit.Model, Lid);
		FLinearColor Base = FLinearColor::White;
		if (Look && Look->Parent && Look->Parent->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")), Base))
		{
			Base *= LidTint;
			Look->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(Base, FLinearColor(Base.GetLuminance(), Base.GetLuminance(), Base.GetLuminance()), static_cast<float>(SkinGrayWhenOld * Grey)));
		}
	}
	const int32 Eyes = Wembit.Model->GetMaterialIndex(TEXT("eye"));
	if (UMaterialInstanceDynamic* Look = Eyes == INDEX_NONE ? nullptr : OwnLook(*Wembit.Model, Eyes))
	{
		FLinearColor Iris = ColorOf(Looks.EyeHue, 0.8, 0.9);
		Iris *= 1.0f / FMath::Max(Iris.GetLuminance(), 0.12f);
		Look->SetVectorParameterValue(TEXT("Eye"), Iris);
		Look->SetScalarParameterValue(TEXT("EyeStrength"), static_cast<float>(FMath::SmoothStep(0.01, 0.06, HuesApart(Looks.EyeHue, FLooksGenes().EyeHue))));
	}
}

void ASimWembitActor::LightFur(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds) const
{
	const FWorld& World = *Valley->GetSimWorld();
	const double Outside = FMath::Lerp(FurGlowsAtNight, FurGlowsByDay, World.GetDaylight());
	const double Goes = SimOpenValley::IsCottage(World, Creature.Area) ? FMath::Max(FurGlowsByLamp, 0.3 * Outside) : Outside;
	const double Now = Wembit.FurGlow < 0.0 ? Goes : FMath::FInterpTo(Wembit.FurGlow, Goes, Seconds, 3.0);
	const double Paler = FurPalerAtNight * (1.0 - World.GetDaylight());
	if (FMath::Abs(Now - Wembit.FurGlow) < 0.0005 && FMath::Abs(Paler - Wembit.FurPaler) < 0.005)
	{
		return;
	}
	Wembit.FurGlow = Now;
	Wembit.FurPaler = Paler;
	if (UMaterialInstanceDynamic* Look = Cast<UMaterialInstanceDynamic>(Wembit.Fur->GetMaterial(0)))
	{
		Look->SetScalarParameterValue(TEXT("Fill"), static_cast<float>(Now));
		Look->SetScalarParameterValue(TEXT("Paler"), static_cast<float>(Paler));
	}
}

void ASimWembitActor::ShowFace(FShownWembit& Wembit, double Mouth, double Open, double Seconds)
{
	static const FName Shapes[] = { TEXT("mouth_smile"), TEXT("mouth_frown"), TEXT("mouth_small"), TEXT("mouth_side"), TEXT("brow_up"), TEXT("brow_down"), TEXT("brow_worried"), TEXT("mouth_open") };
	static_assert(UE_ARRAY_COUNT(Shapes) == UE_ARRAY_COUNT(FShownWembit::Face), "One share for each shape");
	// In the order of EWembitMood.
	static constexpr double Faces[][UE_ARRAY_COUNT(Shapes)] = {
		{ 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 },   // Calm
		{ 1.0, 0.0, 0.0, 0.0, 0.7, 0.0, 0.0, 0.0 },   // Happy
		{ 0.0, 0.0, 0.4, 0.0, 0.2, 0.0, 0.0, 0.0 },   // Sleepy
		{ 0.0, 0.15, 0.55, 0.0, 0.0, 0.0, 1.0, 0.0 }, // Hungry
		{ 0.0, 0.35, 0.0, 1.0, 0.1, 0.0, 0.0, 0.0 },  // Bored
		{ 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0 },   // Sad
		{ 0.0, 0.6, 1.0, 0.0, 0.6, 0.0, 1.0, 0.35 },  // Scared
		{ 0.0, 1.0, 0.2, 0.0, 0.0, 1.0, 0.0, 0.0 },   // Cross
		{ 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 },   // Asleep
		{ 0.0, 0.0, 0.7, 0.0, 1.0, 0.0, 0.0, 0.12 },  // Curious
	};
	static_assert(UE_ARRAY_COUNT(Faces) == static_cast<int>(EWembitMood::Count), "One face for each mood");
	for (int32 Shape = 0; Shape < UE_ARRAY_COUNT(Shapes); ++Shape)
	{
		Wembit.Face[Shape] = FMath::FInterpTo(Wembit.Face[Shape], Faces[static_cast<int32>(Wembit.Mood)][Shape], Seconds, FacesPerSecond);
		const double Shown = FMath::Max(Wembit.Face[Shape], Shape == 2 ? Mouth : Shape == 7 ? Open : 0.0);
		Wembit.Model->SetMorphTarget(Shapes[Shape], Shown > 0.01 ? static_cast<float>(Shown) : 0.0f);
		if (USkeletalMeshComponent* Coat = Cast<USkeletalMeshComponent>(Wembit.Fur))
		{
			Coat->SetMorphTarget(Shapes[Shape], Shown > 0.01 ? static_cast<float>(Shown) : 0.0f);
		}
	}
}

USkeletalMeshComponent* ASimWembitActor::AddModel(int32 Body)
{
	USkeletalMeshComponent* Model = NewObject<USkeletalMeshComponent>(this);
	Model->SetupAttachment(RootComponent);
	Model->SetMobility(EComponentMobility::Movable);
	Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Model->SetSkeletalMeshAsset(Bodies[Body].Mesh);
	Model->SetAnimInstanceClass(USimWembitAnim::StaticClass());
	Model->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	Model->bEnableUpdateRateOptimizations = true; // Far away it moves in fewer frames.
	Model->RegisterComponent();
	if (bNewLook)
	{
		CastChecked<USimWembitAnim>(Model->GetAnimInstance())->Pose.Build = Body == 0 ? &FWembitBuild::Russet() : &FWembitBuild::Cream();
	}
	Model->AddTickPrerequisiteActor(this); // The bones move after it has been told how.
	return Model;
}

void ASimWembitActor::Dress(USkeletalMeshComponent& Model, const FWorldCreature& Creature, double Grey) const
{
	FLooksGenes Looks = Creature.Creature.GetGenes().Looks;
	Looks.CoatRichness *= 1.0 - GreyRichness * Grey;
	Looks.MarkingRichness *= 1.0 - GreyRichness * Grey;
	Looks.CoatLightness = FMath::Lerp(Looks.CoatLightness, SilverLightness, GreyLightness * Grey);

	// The model was painted as the standard wembit, cream with sage dapples. Others are dyed from there.
	const FLooksGenes Standard;
	const double CoatRichness = SoftRichness(Looks.CoatRichness, Standard.CoatRichness, PaintedCoatRichness);
	const double MarkRichness = SoftRichness(Looks.MarkingRichness, Standard.MarkingRichness, PaintedMarkRichness);
	const FLinearColor Coat = Dye(PaintedCoat, NotBlack(ColorOf(Looks.CoatHue, CoatRichness, Looks.CoatLightness), DarkestCoat));
	const double Dark = 1.0 - FMath::SmoothStep(DarkCoatFully, DarkCoatBelow, Looks.CoatLightness);
	const double MarkLightness = FMath::Lerp(0.9 * Looks.CoatLightness, Looks.CoatLightness + DarkCoatMark, Dark);
	const FLinearColor Mark = Dye(PaintedMark, NotBlack(ColorOf(Looks.MarkingHue, MarkRichness, MarkLightness), Dark * DarkestMark));
	FLinearColor Eye = ColorOf(Looks.EyeHue, 0.8, 0.9);
	Eye *= 1.0f / FMath::Max(Eye.GetLuminance(), 0.05f);
	const double OtherEye = FMath::Abs(FMath::Frac(Looks.EyeHue - Standard.EyeHue + 0.5) - 0.5); // How far round the color wheel.
	Eye.A = FMath::SmoothStep(0.01, 0.06, OtherEye);

	// Fewer dapples than the standard fade away. More come as new ones, in places of its own.
	const double Fewer = FMath::Min(1.0, Looks.MarkingAmount / Standard.MarkingAmount);
	const double More = FMath::Clamp((Looks.MarkingAmount - Standard.MarkingAmount) / 0.4, 0.0, 1.0);
	const FLinearColor Extra(Fewer, More, FMath::Frac(Creature.Id * 0.618) * 10.0, 0.0f);

	for (int32 Part = 0; Part < Coats.Num(); ++Part)
	{
		const int32 Slot = Model.GetMaterialIndex(*FString::Printf(TEXT("M_Wembit_%s"), CoatParts[Part]));
		if (!Coats[Part] || Slot == INDEX_NONE)
		{
			continue;
		}
		if (UMaterialInstanceDynamic* Own = Model.CreateDynamicMaterialInstance(Slot, Coats[Part]))
		{
			Own->SetVectorParameterValue(TEXT("Coat"), Coat);
			Own->SetVectorParameterValue(TEXT("Mark"), Mark);
			Own->SetVectorParameterValue(TEXT("Extra"), Extra);
			Own->SetVectorParameterValue(TEXT("Eye"), Eye);
		}
	}
}

void ASimWembitActor::Grow(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds) const
{
	const FCreatureGenes& Genes = Creature.Creature.GetGenes();
	const ELifeStage Stage = Creature.Creature.GetStage();
	const double Youth = Stage == ELifeStage::Baby ? 1.0 : Stage == ELifeStage::Child ? ChildYouth : 0.0;
	const double Age = Stage == ELifeStage::Old ? 1.0 : 0.0;
	const bool bAtOnce = Seconds < 0.0;
	Wembit.Size = bAtOnce ? Genes.Body.Size : FMath::FInterpConstantTo(Wembit.Size, Genes.Body.Size, Seconds, GrowsPerSecond);
	Wembit.Youth = bAtOnce ? Youth : FMath::FInterpConstantTo(Wembit.Youth, Youth, Seconds, ChangesPerSecond);
	Wembit.Age = bAtOnce ? Age : FMath::FInterpConstantTo(Wembit.Age, Age, Seconds, ChangesPerSecond);

	if (bAtOnce || FMath::Abs(Wembit.Age - Wembit.AgeDressed) > 0.05 || (Wembit.Age == Age && Wembit.AgeDressed != Age))
	{
		if (Wembit.Fur)
		{
			DressFur(Wembit, Creature, Wembit.Age);
		}
		else
		{
			Dress(*Wembit.Model, Creature, Wembit.Age);
		}
		Wembit.AgeDressed = Wembit.Age;
	}

	// A model without this shape (Tools/wembit_fur.py) keeps the fur that it has.
	const double Longer = Genes.Looks.FurLength - FLooksGenes().FurLength;
	const double Fluff = Longer * (Longer > 0.0 ? LongFurShows : ShortFurShows) + BabyFluff * Wembit.Youth;
	Wembit.Model->SetMorphTarget(TEXT("fur_long"), FMath::Min(Fluff, LongestFur));
	if (Wembit.Fur)
	{
		// The groom has its fur at the longest.
		const float Share = static_cast<float>(FMath::Clamp(FurAsIs + FurByGene * Longer + FurOfBaby * Wembit.Youth, 0.5, 1.0));
		if (FMath::Abs(Share - Wembit.FurShare) > 0.01f)
		{
			Wembit.FurShare = Share;
			if (UGroomComponent* Hair = Cast<UGroomComponent>(Wembit.Fur))
			{
				Hair->SetHairLengthScaleEnable(true);
				Hair->SetHairLengthScale(Share);
			}
			else if (UMaterialInstanceDynamic* Look = Cast<UMaterialInstanceDynamic>(Wembit.Fur->GetMaterial(0)))
			{
				Look->SetScalarParameterValue(TEXT("Share"), Share);
			}
		}
	}

	if (USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance()))
	{
		FWembitPose& Pose = Anim->Pose;
		Pose.EarSize = Genes.Looks.EarSize * (1.0 + BabyEars * Wembit.Youth);
		Pose.FeelerSize = Genes.Looks.AntennaLength;
		Pose.TailSize = Genes.Looks.TailFluff * (1.0 + BabyTail * Wembit.Youth);
		Pose.HeadSize = 1.0 + BabyHead * Wembit.Youth;
		Pose.Width = 1.0 + BuildWidth * (Genes.Looks.Build - 0.5) + BabyWidth * Wembit.Youth;
		Pose.Stoop = Wembit.Age;
	}
}

EWembitMood ASimWembitActor::MoodOf(const FWorldCreature& Creature, int64 Step)
{
	if (Creature.Creature.IsSleeping() || Creature.Creature.IsDead())
	{
		return EWembitMood::Asleep;
	}

	const FChemistry& Body = Creature.Creature.GetChemistry();
	if (Body.GetDrive(EDrive::Fear) >= FeltFrom)
	{
		return EWembitMood::Scared;
	}
	if (Step - Creature.HandTouchedAtStep < TouchSteps)
	{
		return Creature.bLastTouchWasSlap ? EWembitMood::Cross : EWembitMood::Happy;
	}

	// The strongest need shows, once it is strong enough to speak of.
	const struct { EDrive Drive; EWembitMood Mood; } Needs[] =
	{
		{ EDrive::Pain, EWembitMood::Sad },
		{ EDrive::Hunger, EWembitMood::Hungry },
		{ EDrive::Tiredness, EWembitMood::Sleepy },
		{ EDrive::Boredom, EWembitMood::Bored },
	};
	EWembitMood Mood = EWembitMood::Calm;
	double Strongest = FeltFrom;
	for (const auto& Need : Needs)
	{
		if (Body.GetDrive(Need.Drive) > Strongest)
		{
			Strongest = Body.GetDrive(Need.Drive);
			Mood = Need.Mood;
		}
	}

	// With no need worse than boredom, a thing it has never met makes it curious.
	const int Focus = Creature.Creature.GetFocusKind();
	if ((Mood == EWembitMood::Calm || Mood == EWembitMood::Bored) && Focus >= 0 && Focus < SimTypes::ObjectKindCount
		&& Creature.Sensed[static_cast<std::size_t>(Focus)].Nearness > 0.0 && Step < Creature.NewUntilStep[static_cast<std::size_t>(Focus)])
	{
		Mood = EWembitMood::Curious;
	}
	return Mood;
}

FVector2D ASimWembitActor::GetHalfSize(const FWorld& World, const FWorldObject& Thing)
{
	const FObjectType& Type = World.GetObjectType(Thing.Type);
	const double Left = Type.Bites > 0 ? 0.6 + 0.4 * Thing.BitesLeft / Type.Bites : 1.0;
	switch (Type.Kind)
	{
	case EObjectKind::Toy: return FVector2D(16.0, 16.0);
	case EObjectKind::Fruit: return FVector2D(10.0, 10.0) * Left;
	case EObjectKind::Food: return FVector2D(10.0, 6.5) * Left;
	case EObjectKind::Egg: return ASimEggActor::GetHalfSize(World, Thing.Id);
	default: return FVector2D(100.0 * FMath::Min(Type.Radius, 0.2));
	}
}

void ASimWembitActor::TakeInHands(FShownWembit& Wembit, const FWorldObject& Thing) const
{
	USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance());
	const double Scale = Wembit.Model->GetComponentScale().Z;
	if (!Anim || Scale < 0.01)
	{
		return;
	}
	Wembit.InHandsId = Thing.Id;

	const FVector2D Size = GetHalfSize(*Valley->GetSimWorld(), Thing);
	Anim->Pose.GripRound = Size.X / Scale;
	Anim->Pose.GripTall = Size.Y / Scale;
}

void ASimWembitActor::TakesUpOrPutsDown(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds) const
{
	USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance());
	if (!Anim)
	{
		return;
	}
	const FWorld& World = *Valley->GetSimWorld();
	const FVector Feet = Wembit.Model->GetComponentLocation();
	const bool bAwake = !Creature.Creature.IsSleeping() && !Creature.Creature.IsDead();
	const int Has = Wembit.InHandsId;
	Wembit.FetchSeconds += Seconds;

	if (Has != SimWorld::NoObject && Has != Wembit.HadId)
	{
		// It takes it from where it was drawn in the last frame.
		const bool bSame = Has == Wembit.PutsId;
		Wembit.PutsId = SimWorld::NoObject;
		FVector From;
		const bool bFromGround = !bSame && Valley->FindShownThing(Has, From) && FVector::Dist2D(From, Feet) < FetchWithin && FMath::Abs(From.Z - Feet.Z) < 45.0;
		Wembit.FetchSeconds = bFromGround ? 0.0 : 1000.0;
		Wembit.bArrived = !bFromGround;
		Wembit.StepsSeconds = 0.0;
		Wembit.FetchAt = bFromGround ? From : Feet;
	}
	else if (Has == SimWorld::NoObject && Wembit.HadId != SimWorld::NoObject && bAwake)
	{
		Wembit.PutsId = Wembit.HadId;
		Wembit.FetchSeconds = 0.0;
		Wembit.bArrived = false;
		Wembit.StepsSeconds = 0.0;
	}
	Wembit.HadId = Has;

	if (Wembit.PutsId != SimWorld::NoObject)
	{
		// Nobody else may have it, and it must not have gone.
		const FWorldObject* Thing = World.FindObject(Wembit.PutsId);
		FPlaySpot Spot;
		FVector No;
		const bool bLies = Thing && !Thing->bRemoved && !Thing->bInHand && Thing->CarriedById == SimWorld::NoCreature && !Valley->FindInMouth(*Thing, No, No)
			&& Valley->GetSession()->GetObjectPose(Thing->Id, Spot);
		bool bPushedAway = false; // By somebody else. The first tenth of a second it is on its way there from the body.
		if (bLies)
		{
			Wembit.FetchAt = ASimValleyActor::ToUnrealOnFloor(World, Spot.Area, Spot.Position, 0.01 * GetHalfSize(World, *Thing).Y);
			if (Wembit.FetchSeconds < 0.1)
			{
				Wembit.PutDownAt = Wembit.FetchAt;
			}
			bPushedAway = FVector::Dist2D(Wembit.PutDownAt, Wembit.FetchAt) > 3.0;
		}
		if (!bLies || bPushedAway || !bAwake || FVector::Dist2D(Wembit.FetchAt, Feet) > FetchWithin || Wembit.FetchSeconds > StandsUpAt)
		{
			Wembit.PutsId = SimWorld::NoObject;
			Wembit.FetchSeconds = 1000.0;
		}
		else if (Wembit.FetchSeconds < LetsGoAt && Valley->HoldInPaws(Thing->Id, Creature.Id, Wembit.FetchAt))
		{
			TakeInHands(Wembit, *Thing);
		}
	}

	const double Time = Wembit.FetchSeconds;
	double Away = 0.0;
	if (Wembit.PutsId != SimWorld::NoObject)
	{
		Away = FMath::SmoothStep(0.0, LowersUntil, Time);
		Wembit.FetchLean = Away * (1.0 - FMath::SmoothStep(LetsGoAt, StandsUpAt, Time));
		Wembit.FetchFree = FMath::SmoothStep(LowersUntil - 0.12, LowersUntil, Time);
	}
	else if (Time < LiftsUntil && Has != SimWorld::NoObject)
	{
		Away = 1.0 - FMath::SmoothStep(LiftsFrom, LiftsUntil, Time);
		Wembit.FetchLean = FMath::SmoothStep(0.0, BendsDown, Time) * Away;
		Wembit.FetchFree = 1.0 - FMath::SmoothStep(BendsDown - 0.12, BendsDown, Time);
	}
	else
	{
		Wembit.FetchLean = FMath::FInterpConstantTo(Wembit.FetchLean, 0.0, Seconds, 4.0);
		Wembit.FetchFree = 0.0;
		Away = Has == SimWorld::NoObject ? Anim->Pose.GripAway : 0.0; // The hands come away from where it was put.
	}
	Anim->Pose.GripAway = Away;
	if (Wembit.PutsId != SimWorld::NoObject || Time < LiftsUntil)
	{
		Anim->Pose.GripLies = Wembit.Model->GetComponentTransform().InverseTransformPosition(Wembit.FetchAt);
		Anim->Pose.Crouch = Wembit.FetchLean * FMath::Clamp((14.0 - Anim->Pose.GripLies.Z) / 9.0, 0.0, 1.0);
		// It steps up until the thing is where its arms can get round it.
		const FVector Way = Wembit.FetchAt - (Feet - Wembit.FetchStep);
		const double Off = StandsOff * Wembit.Model->GetComponentScale().Z + Anim->Pose.GripRound * Wembit.Model->GetComponentScale().Z;
		const FVector Goes = Way.GetSafeNormal2D() * FMath::Clamp(Way.Size2D() - Off, -25.0, 70.0);
		if (StepsUpTo(Wembit, Goes, Seconds))
		{
			Wembit.FetchSeconds = 0.0;
		}
	}
	else if (Wembit.WorksAct < 0)
	{
		Wembit.FetchStep = FMath::VInterpConstantTo(Wembit.FetchStep, FVector::ZeroVector, Seconds, 120.0);
		Anim->Pose.Crouch = FMath::FInterpConstantTo(Anim->Pose.Crouch, 0.0, Seconds, 4.0);
	}
}

// A foot that is down stays where it is on the ground. It is lifted when its turn comes, and set down where the body will be.
void ASimWembitActor::PlaceFeet(FShownWembit& Wembit, double Seconds)
{
	FWembitPose& Pose = CastChecked<USimWembitAnim>(Wembit.Model->GetAnimInstance())->Pose;
	const FTransform& Body = Wembit.Model->GetComponentTransform();
	const double Scale = FMath::Max(Body.GetScale3D().Z, 0.01);
	const double HalfStep = 100.0 * Pose.HalfStep * Scale;
	const double Down = 2.0 * Pose.HalfStep / FMath::Max(USimWembitAnim::MetresPerRound(Pose.HalfStep, Pose.Scamper), 0.001); // Share of a round.
	const bool bMoves = Wembit.Speed > MovesFrom;
	const bool bStands = FMath::Max3(Pose.Sit, Pose.Curl, Pose.Thrown) < 0.5 && Wembit.ThrownSeconds > ThrowSeconds;
	const FVector Looks = FRotator(0.0, Wembit.Yaw, 0.0).Vector();
	for (int32 Side = 0; Side < 2; ++Side)
	{
		FShownFoot& Foot = Wembit.Feet[Side];
		const FVector Rests = USimWembitAnim::FootRests(*Pose.Build, Side, Pose.Width);
		const FVector Home = Body.TransformPosition(Rests);
		if (!bStands || Seconds <= 0.0 || FVector::Dist2D(Home, Foot.Home) > 60.0)
		{
			Foot = FShownFoot();
			Foot.At = Home;
			Foot.Home = Home;
			Foot.Yaw = Wembit.Yaw;
			Pose.FootGoes[Side] = FVector::ZeroVector;
			Pose.FootPitch[Side] = 0.0;
			Pose.FootTurn[Side] = 0.0;
			continue;
		}
		Foot.Speed = FMath::VInterpTo(Foot.Speed, (Home - Foot.Home) / Seconds, Seconds, 14.0);
		Foot.Home = Home;
		const FVector Lead = Foot.Speed * (HalfStep / FMath::Max3(100.0 * Wembit.Speed, Foot.Speed.Size2D(), 1.0));
		const double Forward = FMath::Clamp((Lead | Looks) / HalfStep, 0.0, 1.0);
		const double Round = FMath::Frac(Pose.Round + 0.5 * Side);
		const double Off = FVector::Dist2D(Foot.At, Home);
		if (Foot.bDown)
		{
			Foot.Heel = bMoves ? Forward * FMath::SmoothStep(0.55, 1.0, Round / Down) : 0.0; // It rolls off over its toes.
			const bool bItsTurn = bMoves ? Round >= Down : Wembit.Feet[1 - Side].bDown && (Off > StepsFrom * Scale || FMath::Abs(FRotator::NormalizeAxis(Wembit.Yaw - Foot.Yaw)) > 15.0);
			if (bItsTurn || Off > LegReaches * Scale)
			{
				Foot.bDown = false;
				Foot.bOnTheSpot = !bMoves || Round < Down;
				Foot.From = Foot.At;
				Foot.FromYaw = Foot.Yaw;
				Foot.Part = 0.0;
			}
		}
		double Up = 0.0;
		double Toes = 0.0;
		if (!Foot.bDown)
		{
			Foot.bOnTheSpot = Foot.bOnTheSpot || !bMoves;
			const double Goes = Foot.bOnTheSpot ? Foot.Part + Seconds / StepSeconds : Round < Down ? 1.0 : (Round - Down) / FMath::Max(1.0 - Down, 0.01);
			Foot.Part = FMath::Clamp(Goes, Foot.Part, FMath::Min(1.0, Foot.Part + Seconds / 0.07));
			const FVector To = Home + Lead;
			const double Way = 0.5 - 0.5 * FMath::Cos(UE_DOUBLE_PI * Foot.Part);
			Foot.At = FMath::Lerp(Foot.From, To, Way);
			Foot.Yaw = Foot.FromYaw + FRotator::NormalizeAxis(Wembit.Yaw - Foot.FromYaw) * Way;
			const double Long = FMath::Clamp(0.35 + FVector::Dist2D(Foot.From, To) / FMath::Max(1.6 * HalfStep, 0.1), 0.0, 1.0);
			Up = Long * Pose.Build->StepsHigh * FMath::Lerp(1.4, 2.4, Pose.Scamper) * FMath::Sin(UE_DOUBLE_PI * Foot.Part);
			Toes = 14.0 * Forward * FMath::Sin(UE_DOUBLE_PI * FMath::Clamp(2.0 * Foot.Part - 1.0, 0.0, 1.0));
			Foot.bDown = Foot.Part >= 1.0;
		}
		const double Heel = Foot.bDown ? Foot.Heel : Foot.Heel * (1.0 - FMath::SmoothStep(0.0, 0.5, Foot.Part));
		Pose.FootGoes[Side] = Body.InverseTransformPosition(FVector(Foot.At.X, Foot.At.Y, Home.Z)) - Rests;
		Pose.FootGoes[Side].Z = Up + 1.1 * Heel;
		Pose.FootPitch[Side] = Toes - 26.0 * Heel;
		Pose.FootTurn[Side] = FMath::Clamp(FRotator::NormalizeAxis(Foot.Yaw - Wembit.Yaw), -45.0, 45.0);
	}
}

// It walks the last bit to a thing on its own feet. True while its hands have to wait for that.
bool ASimWembitActor::StepsUpTo(FShownWembit& Wembit, const FVector& Goes, double Seconds) const
{
	const double Scale = Wembit.Model->GetComponentScale().Z;
	Wembit.FetchStep = FMath::VInterpConstantTo(Wembit.FetchStep, Goes, Seconds, StepsUpAt * Scale);
	const bool bFar = FVector::Dist2D(Wembit.FetchStep, Goes) > 2.0 * Scale;
	Wembit.bArrived = Wembit.bArrived || !bFar;
	Wembit.StepsSeconds += Seconds;
	Wembit.bStepsUp = !Wembit.bArrived && Wembit.StepsSeconds < StepsUpLongest;
	return Wembit.bStepsUp;
}

// It steps up, lays its palms on the near side, and sends the thing off, draws it in or strikes it. In the world the thing goes at once.
// It steps in under the crown, as near to the trunk as its big head can come without going in among the branches, and
// not where a stone lies. Its hands go to the trunk, or up to the leaves if that is out of reach.
void ASimWembitActor::FindPlantHold(FShownWembit& Wembit, const FWorldObject& Plant) const
{
	const USimWembitAnim* Anim = CastChecked<USimWembitAnim>(Wembit.Model->GetAnimInstance());
	const double Scale = Wembit.Model->GetComponentScale().Z;
	const FVector StoodAt = Wembit.Model->GetComponentLocation() - Wembit.FetchStep;
	const double Shoulder = 0.5 * (Wembit.Model->GetBoneLocation(TEXT("upperarm_l")).Z + Wembit.Model->GetBoneLocation(TEXT("upperarm_r")).Z) - StoodAt.Z;
	const ASimGrowthActor::FPlantShape Shape = ASimGrowthActor::FindShape(*Valley->GetSimWorld(), Plant);
	const auto RoundAt = [&](const FVector2D& Half, double Height) { return Half.X * FMath::Sqrt(FMath::Max(0.0, 1.0 - FMath::Square((StoodAt.Z + Height - Shape.Middle.Z) / Half.Y))); };

	const double HeadSize = Anim->Pose.HeadSize * Scale;
	const double Face = Wembit.Model->GetBoneLocation(TEXT("head")).Z - StoodAt.Z + Anim->Pose.Build->FaceAbove * HeadSize;
	double Stands = Shape.Trunk + StandsOff * Scale;
	for (double Part = -1.0; Part < 1.01; Part += 0.1)
	{
		const double Dense = RoundAt(Shape.Core, Face + Part * Anim->Pose.Build->FaceTall * HeadSize);
		Stands = Dense > 0.0 ? FMath::Max(Stands, Dense + Anim->Pose.Build->FaceRound * HeadSize * FMath::Sqrt(FMath::Max(0.0, 1.0 - Part * Part))) : Stands;
	}

	double Best = Stands - Shape.Trunk;
	Wembit.PlantMiddle = FVector(Shape.Middle.X, Shape.Middle.Y, StoodAt.Z + Shoulder - 1.0 * Scale);
	Wembit.PlantHalf = FVector2D(Shape.Trunk, 100.0);
	Wembit.PlantUnder = 0.0;
	for (double Height = Shoulder; Height <= Shoulder + PlantHandsUp * Scale; Height += 0.5 * Scale)
	{
		const double Leaves = RoundAt(Shape.Leaves, Height);
		const double Far = FMath::Sqrt(FMath::Square(Stands - Leaves) + FMath::Square(Height - Shoulder));
		if (Leaves > 0.0 && Far < Best && Stands - Shape.Trunk > (StandsOff + 1.0) * Scale)
		{
			Best = Far;
			const double Below = (Shape.Middle.Z - StoodAt.Z - Height) / Shape.Leaves.Y;
			Wembit.PlantMiddle = Shape.Middle;
			Wembit.PlantHalf = Shape.Leaves;
			Wembit.PlantUnder = Below / FMath::Sqrt(FMath::Max(0.01, 1.0 - Below * Below));
		}
	}

	Stands -= FMath::Clamp(Best - PlantArms * Scale, 0.0, 2.0 * Scale);

	// Beside the stones, by the shorter way round.
	const FVector From = (StoodAt - Shape.Middle).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::XAxisVector);
	const FVector Nearer = (From | Shape.Stones) < 0.0 ? -Shape.Stones : Shape.Stones;
	const double Beside = FMath::RadiansToDegrees(FMath::Atan2(FVector::CrossProduct(Nearer, From).Z, Nearer | From));
	const double Round = FMath::Abs(Beside) >= PlantStoneBeside ? 0.0 : (Beside < 0.0 ? -PlantStoneBeside : PlantStoneBeside) - Beside;
	Wembit.PlantStands = Shape.Middle + FRotator(0.0, Round, 0.0).RotateVector(From) * Stands;
	Wembit.PlantStands.Z = StoodAt.Z;
}

// Two that hold each other: a parent has its arms round the baby, and that holds on as far round as it gets.
bool ASimWembitActor::HoldsClose(FShownWembit& Wembit) const
{
	USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance());
	const FShownWembit* Other = Wembit.HoldsId != SimWorld::NoCreature ? Shown.Find(Wembit.HoldsId) : nullptr;
	const double Scale = Wembit.Model->GetComponentScale().Z;
	if (!Anim || !Other || !Other->Model || Other->Size <= 0.0 || Scale < 0.01 || Wembit.InHandsId != SimWorld::NoObject || Wembit.WorksAct >= 0)
	{
		return false;
	}
	FWembitPose& Pose = Anim->Pose;
	const double Theirs = Other->Model->GetComponentScale().Z;
	const FTransform Chest = Other->Model->GetBoneTransform(TEXT("spine_02"));
	const FWembitBuild& Build = *CastChecked<USimWembitAnim>(Other->Model->GetAnimInstance())->Pose.Build;
	FVector Middle = Chest.GetLocation() + (Chest.GetUnitAxis(EAxis::Y) * TorsoBelow + Chest.GetUnitAxis(EAxis::Z) * Build.TorsoAhead) * Theirs;
	if (FVector::Dist2D(Middle, Wembit.Model->GetComponentLocation()) > (Build.TorsoRound * Theirs + HoldsFrom * Scale))
	{
		return false; // Not there yet.
	}
	// Each holds the other where its own hands are: a small one low, a big one high on the back, so that it need not bend far.
	const double Hands = Wembit.Model->GetBoneLocation(TEXT("upperarm_l")).Z + 2.0 * Scale;
	const double Below = FMath::Clamp((Middle.Z - Hands) / (TorsoTall * Theirs), -HoldsHighest, 0.7);
	Pose.GripLies = Wembit.Model->GetComponentTransform().InverseTransformPosition(Middle);
	Pose.GripAside = FVector::ZeroVector;
	Pose.GripAway = 1.0;
	Pose.GripAtMouth = 0.0;
	Pose.GripRound = (Build.TorsoRound - Build.TorsoNarrows * FMath::Max(0.0, -Below / HoldsHighest)) * Theirs / Scale;
	Pose.GripTall = TorsoTall * Theirs / Scale;
	Pose.GripShape = EWembitGripShape::Round;
	Pose.GripUnder = Below / FMath::Sqrt(1.0 - Below * Below);
	Pose.GripWithin = HoldsRound;
	Pose.GripLeft = 1.0;
	Pose.bGripStays = true;
	return true;
}

void ASimWembitActor::WorksAt(FShownWembit& Wembit, const FWorldCreature& Creature, bool bBegins, double Seconds) const
{
	USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance());
	const FWorld& World = *Valley->GetSimWorld();
	const double Scale = Wembit.Model->GetComponentScale().Z;
	const EAction Action = Creature.Creature.GetAction();
	const int Focus = Creature.Creature.GetFocusKind();
	const bool bBusy = Wembit.InHandsId != SimWorld::NoObject || Wembit.PutsId != SimWorld::NoObject || Creature.CarryingId != SimWorld::NoObject;
	Wembit.WorksSeconds += Seconds;
	if (bBegins && !bBusy && Scale > 0.01 && Focus >= 0 && Focus < SimTypes::ObjectKindCount && (Action == EAction::Push || Action == EAction::Pull || Action == EAction::Hit))
	{
		const FSensedKind& Sensed = Creature.Sensed[static_cast<std::size_t>(Focus)];
		Wembit.WorksAct = static_cast<int>(Action);
		Wembit.WorksId = Sensed.ObjectId;
		Wembit.WorksOther = Sensed.ObjectId == SimWorld::NoObject ? Sensed.CreatureId : SimWorld::NoCreature;
		Wembit.WorksSeconds = 0.0;
		Wembit.bArrived = false;
		Wembit.StepsSeconds = 0.0;
		Wembit.GripSlides = Anim->Pose.Grip > 0.0 ? 2.0 : 0.0;
		if (!Valley->FindShownThing(Wembit.WorksId, Wembit.WorksFrom))
		{
			Wembit.WorksFrom = FVector::ZeroVector;
		}
	}
	if (Wembit.WorksAct < 0)
	{
		return;
	}

	FWembitPose& Pose = Anim->Pose;
	const bool bPushes = Wembit.WorksAct == static_cast<int>(EAction::Push);
	const bool bPulls = Wembit.WorksAct == static_cast<int>(EAction::Pull);
	const double Time = Wembit.WorksSeconds;
	const FVector Feet = Wembit.Model->GetComponentLocation();
	const FVector StoodAt = Feet - Wembit.FetchStep;
	const FWorldObject* Thing = Wembit.WorksId != SimWorld::NoObject ? World.FindObject(Wembit.WorksId) : nullptr;
	const FShownWembit* Other = Wembit.WorksOther != SimWorld::NoCreature ? Shown.Find(Wembit.WorksOther) : nullptr;
	double Until = bPushes || bPulls ? LeansUntil : HitsUntil;
	double Round = 0.0;
	double Tall = 0.0;
	FVector Middle = FVector::ZeroVector;
	FVector Faces = FVector::ZeroVector;
	EWembitGripShape Shape = EWembitGripShape::Round;
	bool bThere = false;
	bool bMoves = false;
	FPlaySpot Spot;
	if (Thing && !Thing->bRemoved && !Thing->bInHand && Thing->CarriedById == SimWorld::NoCreature && Valley->GetSession()->GetObjectPose(Thing->Id, Spot))
	{
		const FObjectType& Type = World.GetObjectType(Thing->Type);
		if (Type.Kind == EObjectKind::Plant)
		{
			if (bBegins)
			{
				FindPlantHold(Wembit, *Thing);
			}
			Round = Wembit.PlantHalf.X;
			Tall = Wembit.PlantHalf.Y;
			Middle = Wembit.PlantMiddle;
			bThere = true;
		}
		else if (Type.bLoose)
		{
			const FVector2D Half = GetHalfSize(World, *Thing);
			const FVector Goes = ASimValleyActor::ToUnrealOnFloor(World, Spot.Area, Spot.Position, 0.01 * Half.Y);
			Round = Half.X;
			Tall = Half.Y;
			bMoves = true;
			bThere = !Wembit.WorksFrom.IsZero() && FVector::Dist2D(Goes, Wembit.WorksFrom) < FetchWithin;
			Until = bPushes ? PushesUntil : bPulls ? PullsUntil : HitsUntil;
			const FVector Way = Goes - Wembit.WorksFrom;
			Middle = bPulls ? FMath::Lerp(Wembit.WorksFrom, Goes, FMath::SmoothStep(WorksFrom, PullsUntil, Time))
				: Wembit.WorksFrom + Way.GetClampedToMaxSize(PushesFar * Scale) * FMath::Square(FMath::Clamp((Time - WorksFrom) / (PushesUntil - WorksFrom), 0.0, 1.0));
		}
		else if (ASimValleyActor::FBox3 Box; Valley->FindBox(*Thing, Spot, Box))
		{
			// The side that it stands before, as high as its hands come.
			const FVector Off = Box.Turn.UnrotateVector(StoodAt - Box.Middle);
			const bool bByX = FMath::Abs(Off.X) - Box.Half.X > FMath::Abs(Off.Y) - Box.Half.Y;
			const FVector Side = bByX ? FVector(FMath::Sign(Off.X), 0.0, 0.0) : FVector(0.0, FMath::Sign(Off.Y), 0.0);
			const double Hands = 6.0 * Scale;
			FVector On(FMath::Clamp(Off.X, FMath::Min(0.0, Hands - Box.Half.X), FMath::Max(0.0, Box.Half.X - Hands)), FMath::Clamp(Off.Y, FMath::Min(0.0, Hands - Box.Half.Y), FMath::Max(0.0, Box.Half.Y - Hands)),
				FMath::Min(Feet.Z + ReachesUp * Scale - Box.Middle.Z, Box.Half.Z - 3.0 * Scale));
			(bByX ? On.X : On.Y) = bByX ? Side.X * Box.Half.X : Side.Y * Box.Half.Y;
			Middle = Box.Middle + Box.Turn.RotateVector(On);
			Faces = Box.Turn.RotateVector(Side);
			Shape = EWembitGripShape::Flat;
			bThere = true;
		}
	}
	else if (Other && Other->Model && Other->Size > 0.0)
	{
		const double Theirs = Other->Model->GetComponentScale().Z;
		const FTransform Chest = Other->Model->GetBoneTransform(TEXT("spine_02"));
		const FWembitBuild& Build = *CastChecked<USimWembitAnim>(Other->Model->GetAnimInstance())->Pose.Build;
		Middle = Chest.GetLocation() + (Chest.GetUnitAxis(EAxis::Y) * TorsoBelow + Chest.GetUnitAxis(EAxis::Z) * Build.TorsoAhead) * Theirs;
		Round = Build.TorsoRound * Theirs;
		Tall = FMath::Lerp(TorsoTall, Build.TorsoRound, Other->Lying) * Theirs;
		// Along the side of one that lies there it is less round than across.
		const FVector Out = (StoodAt - Middle).GetSafeNormal2D();
		const double Flatter = Other->Lying * TorsoFlatter * Theirs * (1.0 - FMath::Abs(Out | Chest.GetUnitAxis(EAxis::Y)));
		Middle -= Out * Flatter;
		Round += Flatter;
		bThere = true;
	}
	const double Near = FVector::Dist2D(Middle, StoodAt) - Round;
	if (!bThere || bBusy || Creature.Creature.IsSleeping() || Creature.Creature.IsDead() || Near > FetchWithin || Time > Until)
	{
		Wembit.WorksAct = -1;
		Wembit.WorksSeconds = 1000.0;
		return;
	}

	if (bMoves)
	{
		if (!Valley->HoldInPaws(Thing->Id, Creature.Id, Middle))
		{
			Wembit.WorksAct = -1; // Somebody else has it.
			return;
		}
		Valley->KeepOnGround(Thing->Id);
		Wembit.InHandsId = Thing->Id;
	}
	Wembit.FetchAt = Middle;
	Wembit.FetchFree = 1.0;
	Pose.GripAway = 1.0;
	const FVector Lay = Pose.GripLies + Pose.GripAside;
	Pose.GripLies = Wembit.Model->GetComponentTransform().InverseTransformPosition(Middle);
	if (Wembit.GripSlides > 1.0)
	{
		Wembit.GripFrom = Lay - Pose.GripLies;
		Wembit.GripSlides = 1.0;
	}
	Wembit.GripSlides = FMath::Max(0.0, Wembit.GripSlides - Seconds / SlidesSeconds);
	Pose.GripAside = Wembit.GripFrom * FMath::SmoothStep(0.0, 1.0, Wembit.GripSlides);
	Pose.GripRound = Round / Scale;
	Pose.GripTall = Tall / Scale;
	Pose.GripShape = Shape;
	Pose.GripFaces = Wembit.Model->GetComponentTransform().InverseTransformVectorNoScale(Faces);
	Pose.GripWithin = bPulls && bMoves ? 88.0 : bPushes || bPulls ? 38.0 : 20.0;
	const bool bPlant = Thing && World.GetObjectType(Thing->Type).Kind == EObjectKind::Plant;
	Pose.GripUnder = bPlant ? Wembit.PlantUnder : 0.0;
	if (bPlant)
	{
		// Before its shoulders, on a crown that is much wider than it is, or on both sides of a thin trunk.
		const double Ring = Pose.GripRound / FMath::Sqrt(1.0 + FMath::Square(Pose.GripUnder));
		Pose.GripWithin = Ring > PlantHandsApart ? FMath::RadiansToDegrees(FMath::Asin(PlantHandsApart / Ring)) : 60.0;
	}
	Pose.GripLeft = bPushes || bPulls ? 1.0 : 0.0;
	Pose.bGripStays = true;
	const double Lean = FMath::SmoothStep(0.0, 0.85 * WorksFrom, Time);
	Pose.Crouch = Lean * FMath::Clamp((14.0 - Pose.GripLies.Z) / 9.0, 0.0, 1.0);
	const FVector Way = Middle - StoodAt;
	const double OffBy = (Shape == EWembitGripShape::Flat ? (StoodAt - Middle) | Faces : Way.Size2D() - Round) - (Other ? OffOther : Shape == EWembitGripShape::Flat ? OffFlat : StandsOff) * Scale;
	const FVector Goes = (Shape == EWembitGripShape::Flat ? -Faces : Way.GetSafeNormal2D()) * FMath::Clamp(OffBy, -25.0, 70.0);
	if (StepsUpTo(Wembit, bPlant ? Wembit.PlantStands - FVector(StoodAt.X, StoodAt.Y, Wembit.PlantStands.Z) : Goes, Seconds))
	{
		Wembit.WorksSeconds = 0.0;
	}
	else if (!Wembit.bArrived)
	{
		Wembit.WorksAct = -1; // It got away.
		Wembit.WorksSeconds = 1000.0;
	}
}

void ASimWembitActor::PlaceWhatIsHeld() const
{
	for (const TPair<int32, FShownWembit>& Each : Shown)
	{
		const FShownWembit& Wembit = Each.Value;
		const USimWembitAnim* Anim = Wembit.Model && Wembit.InHandsId != SimWorld::NoObject ? Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance()) : nullptr;
		if (Anim && !Anim->GripMiddle.IsZero())
		{
			// Once both hands are on it, it goes wherever they go. Far away the bones are not worked out in every frame.
			FVector Middle = Wembit.Model->GetComponentTransform().TransformPosition(Anim->GripMiddle);
			if (Anim->Pose.Grip >= 1.0)
			{
				Middle = 0.5 * (Wembit.Model->GetBoneTransform(TEXT("hand_l")).TransformPosition(Anim->GripFromHands[0]) + Wembit.Model->GetBoneTransform(TEXT("hand_r")).TransformPosition(Anim->GripFromHands[1]));
			}
			Valley->MoveInPaws(Wembit.InHandsId, Each.Key, FMath::Lerp(Middle, Wembit.FetchAt, Wembit.FetchFree));
		}
	}
}

// It hugs a thing that it carries to its belly. Its arms are too short to reach over its head.
bool ASimWembitActor::HugsWhatItCarries(FShownWembit& Wembit, const FWorldCreature& Creature)
{
	const FWorld& World = *Valley->GetSimWorld();
	const FWorldObject* Thing = Creature.CarryingId != SimWorld::NoObject ? World.FindObject(Creature.CarryingId) : nullptr;
	if (!Thing || Creature.Creature.IsSleeping() || Creature.Creature.IsDead())
	{
		return false;
	}
	// The hands say where it really is, once the bones have moved.
	if (Valley->HoldInPaws(Thing->Id, Creature.Id, Wembit.Model->GetBoneLocation(TEXT("spine_02"))))
	{
		TakeInHands(Wembit, *Thing);
	}
	if (USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance()))
	{
		Anim->Pose.CarryWide = FMath::Clamp((Anim->Pose.GripRound - 6.0) / 3.6, 0.0, 1.0);
	}
	return Wembit.InHandsId == Thing->Id;
}

bool ASimWembitActor::HoldsFood(FShownWembit& Wembit, const FWorldCreature& Creature)
{
	const int Before = Wembit.FoodId;
	Wembit.FoodId = SimWorld::NoObject;
	const int Focus = Creature.Creature.GetFocusKind();
	if (Creature.Creature.IsSleeping() || Creature.Creature.IsDead() || Creature.Creature.GetAction() != EAction::Eat || Focus < 0 || Focus >= SimTypes::ObjectKindCount
		|| Creature.CarryingId != SimWorld::NoObject || Creature.bWalkedLastStep || Wembit.Size < HoldsFromSize)
	{
		return false;
	}
	const FSensedKind& Sensed = Creature.Sensed[static_cast<std::size_t>(Focus)];
	const FWorld& World = *Valley->GetSimWorld();
	const FWorldObject* Food = Sensed.bTouching && Sensed.ObjectId != SimWorld::NoObject ? World.FindObject(Sensed.ObjectId) : nullptr;
	if (!Food || Food->bRemoved || Food->bInHand || Food->CarriedById != SimWorld::NoCreature || Food->BitesLeft <= 0 || !World.GetObjectType(Food->Type).bLoose
		|| (Food->Id != Before && Creature.ActWaitSteps <= 0)) // It takes it up after the first bite.
	{
		return false;
	}
	// Two at the same meal leave it on the ground between them.
	for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
	{
		const FWorldCreature& Other = World.GetCreatureAt(Index);
		const FSensedKind& Theirs = Other.Sensed[static_cast<std::size_t>(Focus)];
		if (Other.Id != Creature.Id && Other.Creature.GetFocusKind() == Focus && Other.Creature.GetAction() == EAction::Eat && Theirs.bTouching && Theirs.ObjectId == Food->Id
			&& !Other.Creature.IsSleeping() && !Other.Creature.IsDead())
		{
			return false;
		}
	}
	const bool bHolds = Valley->HoldInPaws(Food->Id, Creature.Id, Wembit.Model->GetBoneLocation(TEXT("hand_l")));
	Wembit.FoodId = bHolds ? Food->Id : SimWorld::NoObject;
	if (bHolds)
	{
		TakeInHands(Wembit, *Food);
	}
	return bHolds;
}

void ASimWembitActor::ShowActs(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds)
{
	USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance());
	if (!Anim)
	{
		return;
	}
	const FWorld& World = *Valley->GetSimWorld();
	const bool bAwake = !Creature.Creature.IsSleeping() && !Creature.Creature.IsDead();
	const EAction Action = Creature.Creature.GetAction();
	const int Focus = Creature.Creature.GetFocusKind();
	const bool bTouching = bAwake && Focus >= 0 && Focus < SimTypes::ObjectKindCount && Creature.Sensed[static_cast<std::size_t>(Focus)].bTouching;

	// The wait until its next bite or push starts again with each one.
	const bool bBegins = Creature.ActWaitSteps > Wembit.ActWait;
	if (bBegins)
	{
		Wembit.EffortSeconds = 0.0;
	}
	Wembit.ActWait = Creature.ActWaitSteps;
	Wembit.EffortSeconds += Seconds;

	bool bTalks = false;
	for (int Index = 0; Index < World.GetUtteranceCount() && bAwake && !bTalks; ++Index)
	{
		const FUtterance& Said = World.GetUtteranceAt(Index);
		bTalks = Said.SpeakerId == Creature.Id && (World.GetStepCount() - Said.Step) * FSimClock::StepSeconds < TalkSeconds;
	}

	FWembitPose& Pose = Anim->Pose;
	const auto Ease = [Seconds](double& Share, bool bOn)
	{
		Share = FMath::FInterpTo(Share, bOn ? 1.0 : 0.0, Seconds, 9.0);
	};
	Wembit.InHandsId = SimWorld::NoObject;
	const bool bEatsFromHands = HoldsFood(Wembit, Creature);
	HugsWhatItCarries(Wembit, Creature);
	TakesUpOrPutsDown(Wembit, Creature, Seconds);
	WorksAt(Wembit, Creature, bBegins && bTouching, Seconds);
	if (Wembit.WorksAct < 0 && Wembit.PutsId == SimWorld::NoObject && Wembit.FetchSeconds > LiftsUntil)
	{
		Wembit.bStepsUp = false;
	}
	const bool bWorks = Wembit.WorksAct >= 0;
	const bool bHoldsClose = HoldsClose(Wembit);
	if (!bWorks)
	{
		Pose.GripAside = FVector::ZeroVector;
	}
	if (!bWorks && Wembit.InHandsId != SimWorld::NoObject)
	{
		Pose.GripShape = EWembitGripShape::Round;
		Pose.GripWithin = 88.0;
		Pose.GripLeft = 1.0;
		Pose.bGripStays = false;
	}
	Ease(Pose.Holds, bEatsFromHands);
	Pose.Grip = FMath::FInterpConstantTo(Pose.Grip, (Wembit.InHandsId != SimWorld::NoObject || bWorks || bHoldsClose) && !(Wembit.bStepsUp && Wembit.PutsId == SimWorld::NoObject) ? 1.0 : 0.0, Seconds, 1.0 / (bWorks ? 0.85 * WorksFrom : GripSeconds));
	Wembit.Model->bEnableUpdateRateOptimizations = Wembit.InHandsId == SimWorld::NoObject && !bWorks && !bHoldsClose; // A frame left out, and the hands are beside the thing.
	Ease(Pose.GripAtMouth, bEatsFromHands);
	Ease(Pose.EatsLow, bTouching && Action == EAction::Eat && Wembit.FoodId < 0 && Wembit.Size >= HoldsFromSize);
	Ease(Pose.Eat, bTouching && Action == EAction::Eat);
	Ease(Pose.Push, bTouching && Action == EAction::Push);
	Ease(Pose.Pull, bTouching && Action == EAction::Pull);
	Ease(Pose.Grab, bTouching && Action == EAction::Get && Creature.CarryingId == SimWorld::NoObject);
	Pose.Grab = FMath::Max(Pose.Grab, Wembit.FetchLean);
	Ease(Pose.Hit, bTouching && Action == EAction::Hit);
	Ease(Pose.Carry, bAwake && Creature.CarryingId != SimWorld::NoObject);
	Ease(Pose.Talk, bTalks);
	Ease(Pose.Pant, bAwake && Creature.BreathStepsLeft > 0);
	Pose.Effort = Wembit.EffortSeconds < EffortLasts ? FMath::Sin(UE_DOUBLE_PI * Wembit.EffortSeconds / EffortLasts) : 0.0;
	Pose.Clock = FMath::Fmod((Pose.Clock > 0.0 ? Pose.Clock : 37.3 * Creature.Id) + Seconds, 1000.0); // No two of them move in step.

	// The mouth of the old one cannot open, so it goes small and wide. At zero the mood has the mouth again.
	const double Chews = Pose.Eat * (0.5 + 0.5 * FMath::Sin(UE_DOUBLE_TWO_PI * 2.6 * Pose.Clock));
	const double Talks = Pose.Talk * (0.5 + 0.5 * FMath::Sin(UE_DOUBLE_TWO_PI * 4.3 * Pose.Clock));
	const double Mouth = FMath::Max3(Chews, Talks, Pose.Yawn);
	if (Wembit.Fur)
	{
		// The new ones open it: between two bites of the teeth, for each word, to pant, to shout and to yawn.
		const double Bites = 0.6 * (Pose.Eat - Chews);
		const double Words = 0.65 * Talks * (0.7 + 0.3 * FMath::Sin(UE_DOUBLE_TWO_PI * 1.3 * Pose.Clock));
		const double Pants = Pose.Pant * (0.45 + 0.2 * FMath::Sin(UE_DOUBLE_TWO_PI * 1.9 * Pose.Clock));
		const double Shouts = FMath::Max(0.85 * Pose.Cheer, Pose.Scold * (0.45 + 0.25 * FMath::Sin(UE_DOUBLE_TWO_PI * 2.2 * Pose.Clock)));
		ShowFace(Wembit, 0.4 * Mouth, bAwake ? FMath::Max(FMath::Max3(Bites, Words, Pants), FMath::Max3(Shouts, Pose.Stretch, Pose.Yawn)) : 0.0, Seconds);
		return;
	}
	Wembit.Model->SetMorphTarget(TEXT("mouth_small"), Mouth > 0.02 ? Mouth : 0.0);
}

void ASimWembitActor::ShowEyesAndBreath(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds)
{
	USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance());
	if (!Anim)
	{
		return;
	}
	FWembitPose& Pose = Anim->Pose;
	Pose.Blink = Bodies[Wembit.Body].Stands[static_cast<int32>(EWembitMood::Asleep)];
	const bool bAwake = !Creature.Creature.IsSleeping() && !Creature.Creature.IsDead();

	// Now and then, and sometimes twice. This is only for show, so it need not repeat with the world.
	const double Lasts = Wembit.Mood == EWembitMood::Sleepy ? SleepyBlinkLasts : BlinkLasts;
	Wembit.BlinkIn -= Seconds;
	if (Wembit.BlinkIn < -Lasts)
	{
		Wembit.BlinkIn = FMath::FRand() < 0.15 ? 0.1 : Wembit.Mood == EWembitMood::Scared ? FMath::FRandRange(4.0, 9.0) : FMath::FRandRange(1.8, 6.0);
	}
	const double Blink = Wembit.BlinkIn < 0.0 ? FMath::Sin(UE_DOUBLE_PI * FMath::Clamp(-Wembit.BlinkIn / Lasts, 0.0, 1.0)) : 0.0;

	// Its eyes go first to what it looks at, and back to the middle as its head gets there. In between they jump about a little.
	Wembit.EyesRoamIn -= Seconds;
	if (Wembit.EyesRoamIn < 0.0)
	{
		const bool bScared = Wembit.Mood == EWembitMood::Scared;
		Wembit.EyesRoamIn = bScared ? FMath::FRandRange(0.3, 0.9) : Wembit.Mood == EWembitMood::Sleepy ? FMath::FRandRange(2.5, 6.0) : FMath::FRandRange(0.7, 3.4);
		Wembit.EyesRoam = !bScared && FMath::FRand() < 0.4 ? FVector2D::ZeroVector : FVector2D(FMath::FRandRange(-0.65, 0.65), FMath::FRandRange(-0.4, 0.4));
	}
	const FVector2D Goes = bAwake ? FVector2D(FMath::Clamp(Wembit.ToGaze.X / EyesTurn + Wembit.EyesRoam.X, -1.0, 1.0), FMath::Clamp(Wembit.ToGaze.Y / EyesTurn + Wembit.EyesRoam.Y, -1.0, 1.0)) : FVector2D::ZeroVector;
	const FVector2D Were = Wembit.Eyes;
	Wembit.Eyes = FMath::Vector2DInterpTo(Wembit.Eyes, Goes, Seconds, EyesPerSecond);
	const int32 EyeSlot = FVector2D::Distance(Were, Wembit.Eyes) > 0.002 ? Wembit.Model->GetMaterialIndex(TEXT("eye")) : INDEX_NONE;
	if (UMaterialInstanceDynamic* Look = EyeSlot == INDEX_NONE ? nullptr : Cast<UMaterialInstanceDynamic>(Wembit.Model->GetMaterial(EyeSlot)))
	{
		Look->SetScalarParameterValue(TEXT("LookX"), static_cast<float>(EyesAside * Wembit.Eyes.X));
		Look->SetScalarParameterValue(TEXT("LookY"), static_cast<float>(EyesDown * Wembit.Eyes.Y));
	}

	// Shut in sleep, nearly shut under a scratch, and squeezed shut at the moment of a slap.
	const double Squeeze = bAwake && (Wembit.FlinchSeconds < 0.45 || (Wembit.Settle > 0.9 && Wembit.LaidSeconds > LaidRests) || Wembit.LaidSeconds < 0.3) ? 1.0 : 0.0;
	const double Held = FMath::Max3(bAwake ? 0.0 : 1.0, FMath::Max(0.85 * Pose.Enjoy, 0.9 * Pose.Wash), FMath::Max3(Pose.Stretch, Pose.Yawn, 0.5 * Pose.ScratchEar));
	Wembit.LidsHeld = FMath::FInterpTo(Wembit.LidsHeld, FMath::Max(Held, Squeeze), Seconds, Squeeze > 0.0 ? 25.0 : 7.0);
	Pose.Lids = FMath::Max3(Blink, Wembit.LidsHeld, Wembit.Mood == EWembitMood::Scared ? 0.0 : OldLids * Wembit.Age);

	// Sleepy it yawns now and then, unless its mouth is at something.
	const bool bCanYawn = bAwake && (Wembit.Mood == EWembitMood::Sleepy || (Wembit.YawnCaught > 0.0 && Wembit.Mood != EWembitMood::Scared && Wembit.Mood != EWembitMood::Cross)) && FMath::Max3(Pose.Eat, Pose.Talk, Pose.Pant) < 0.1 && FMath::Max3(Pose.Flinch, Pose.GripAtMouth, Pose.Wash) < 0.1;
	Wembit.YawnIn -= Seconds;
	if (Wembit.YawnIn < -YawnLasts || (Wembit.YawnIn < 0.0 && !bCanYawn))
	{
		Wembit.YawnIn = bCanYawn ? FMath::FRandRange(11.0, 26.0) : FMath::FRandRange(2.0, 9.0);
		Wembit.YawnCaught = 0.0;
		Wembit.bYawnSeen = false;
	}
	Wembit.YawnedSeconds = Wembit.YawnIn < 0.0 ? 0.0 : Wembit.YawnedSeconds + Seconds;
	if (Wembit.YawnIn < -0.5 * YawnLasts && !Wembit.bYawnSeen)
	{
		Wembit.bYawnSeen = true;
		SpreadYawn(Wembit, Wembit.YawnCaught > 0.0 ? Wembit.YawnCaught : YawnSpreads);
	}
	const double Yawned = FMath::Clamp(-Wembit.YawnIn / YawnLasts, 0.0, 1.0);
	Pose.Yawn = FMath::FInterpTo(Pose.Yawn, FMath::SmoothStep(0.0, 0.4, Yawned) - FMath::SmoothStep(0.72, 1.0, Yawned), Seconds, 12.0);

	// Not when it has somewhere to be.
	const bool bStretches = bAwake && Wembit.WokeSeconds < StretchSeconds && Pose.Move < 0.1 && Wembit.Mood != EWembitMood::Scared && Pose.Carry < 0.1 && Pose.Flinch < 0.1;
	const double Since = Wembit.IdleAct == 4 ? Wembit.IdleSeconds : Wembit.WokeSeconds;
	const double Stretched = bStretches || Wembit.IdleAct == 4 ? FMath::Square(FMath::Sin(UE_DOUBLE_PI * FMath::Clamp(Since / StretchSeconds, 0.0, 1.0))) : 0.0;
	Pose.Stretch = FMath::FInterpTo(Pose.Stretch, Stretched, Seconds, 12.0);

	const bool bPuffed = bAwake && (Pose.Pant > 0.5 || Pose.Scamper * Pose.Move > 0.5 || Wembit.Mood == EWembitMood::Scared);
	Wembit.OutOfBreath = FMath::FInterpTo(Wembit.OutOfBreath, bPuffed ? 1.0 : 0.0, Seconds, bPuffed ? 1.5 : 0.35);
	Wembit.BreathRound = FMath::Frac(Wembit.BreathRound + Seconds / FMath::Lerp(bAwake ? CalmBreathSeconds : SleepBreathSeconds, FastBreathSeconds, Wembit.OutOfBreath));
	Pose.Deep = bAwake ? Wembit.OutOfBreath : FMath::Max(Wembit.OutOfBreath, 0.5);
	Pose.Breath = FMath::FInterpTo(Pose.Breath, !Creature.Creature.IsDead() ? FMath::Sin(UE_DOUBLE_TWO_PI * Wembit.BreathRound) : 0.0, Seconds, 14.0);
}

// Who sees another yawn may have to yawn too.
void ASimWembitActor::SpreadYawn(const FShownWembit& From, double Chance)
{
	for (TPair<int, FShownWembit>& Pair : Shown)
	{
		FShownWembit& Other = Pair.Value;
		const FVector Way = From.LastPlace - Other.LastPlace;
		if (&Other == &From || Other.YawnIn < 3.0 || Other.YawnedSeconds < YawnRests || Way.Size() > YawnSeenFrom || (FRotator(0.0, Other.Yaw, 0.0).Vector() | Way) < 0.0 || FMath::FRand() > Chance)
		{
			continue;
		}
		Other.YawnIn = FMath::FRandRange(0.8, 2.8);
		Other.YawnCaught = 0.5 * Chance;
	}
}

void ASimWembitActor::ShowTouches(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds)
{
	USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance());
	if (!Anim)
	{
		return;
	}
	const FWorld& World = *Valley->GetSimWorld();
	const bool bAwake = !Creature.Creature.IsSleeping() && !Creature.Creature.IsDead();
	constexpr std::size_t Others = static_cast<std::size_t>(EObjectKind::Creature);

	Wembit.ScratchSeconds += Seconds;
	Wembit.FlinchSeconds += Seconds;
	if (Creature.HandTouchedAtStep > Wembit.TouchedAt)
	{
		(Creature.bLastTouchWasSlap ? Wembit.FlinchSeconds : Wembit.ScratchSeconds) = 0.0;
		Wembit.TouchedFrom = ASimValleyActor::ToUnreal(World.GetHand().Position, 0.0);
	}
	else if (Creature.HurtUntilStep[Others] > Wembit.StruckUntil && Creature.Sensed[Others].Nearness > 0.0)
	{
		Wembit.FlinchSeconds = 0.0;
		Wembit.TouchedFrom = ASimValleyActor::ToUnreal(Creature.Sensed[Others].Position, 0.0);
	}
	Wembit.TouchedAt = Creature.HandTouchedAtStep;
	Wembit.StruckUntil = Creature.HurtUntilStep[Others];

	FWembitPose& Pose = Anim->Pose;
	const bool bFlinches = bAwake && Wembit.FlinchSeconds < FlinchLasts;
	const bool bEnjoys = bAwake && !bFlinches && Wembit.ScratchSeconds < EnjoySeconds;
	Pose.Flinch = FMath::FInterpTo(Pose.Flinch, bFlinches ? 1.0 : 0.0, Seconds, bFlinches ? 22.0 : 5.0);
	Pose.Enjoy = FMath::FInterpTo(Pose.Enjoy, bEnjoys ? 1.0 : 0.0, Seconds, 6.0);
	Pose.Listen = FMath::FInterpTo(Pose.Listen, bAwake && !bFlinches && !bEnjoys && FindWhatItListensTo(Creature) ? 1.0 : 0.0, Seconds, 8.0);
	if (bFlinches || bEnjoys)
	{
		// From where it stands. Straight above it counts as ahead.
		const FVector Way = Wembit.TouchedFrom - Wembit.LastPlace;
		const double Turn = Way.Size2D() > 5.0 ? FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(Wembit.Yaw, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)))) : 0.0;
		Pose.FromFront = FMath::FInterpTo(Pose.FromFront, FMath::Cos(Turn), Seconds, 12.0);
		Pose.FromLeft = FMath::FInterpTo(Pose.FromLeft, -FMath::Sin(Turn), Seconds, 12.0);
	}
}

// The last thing that another said within its hearing, a moment ago.
const FUtterance* ASimWembitActor::FindWhatItListensTo(const FWorldCreature& Creature) const
{
	const FWorld& World = *Valley->GetSimWorld();
	const double Range = Creature.Creature.GetGenes().Senses.HearingRange;
	const FUtterance* Last = nullptr;
	for (int Index = 0; Index < World.GetUtteranceCount(); ++Index)
	{
		const FUtterance& Said = World.GetUtteranceAt(Index);
		if (Said.SpeakerId != Creature.Id && (World.GetStepCount() - Said.Step) * FSimClock::StepSeconds < ListenSeconds
			&& FVector2D(Said.Position.X - Creature.Position.X, Said.Position.Y - Creature.Position.Y).Size() <= Range
			&& (!Last || Said.Step > Last->Step))
		{
			Last = &Said;
		}
	}
	return Last;
}

// Somebody who speaks to it, or who touched it a moment ago.
bool ASimWembitActor::FindWhoWantsIt(const FShownWembit& Wembit, const FWorldCreature& Creature, FVector& Out) const
{
	const FWorld& World = *Valley->GetSimWorld();
	if (Creature.Creature.IsSleeping() || Creature.Creature.IsDead())
	{
		return false;
	}
	const FWorldCreature* Mate = Wembit.CourtSeconds < CourtLasts ? World.FindCreature(Wembit.CourtsId) : nullptr;
	if (Mate)
	{
		Out = ASimValleyActor::ToUnrealOnFloor(World, Mate->Area, Mate->Position, 0.4);
		return true;
	}
	if (const FWorldCreature* Held = Wembit.HoldsId != SimWorld::NoCreature ? World.FindCreature(Wembit.HoldsId) : nullptr)
	{
		Out = ASimValleyActor::ToUnrealOnFloor(World, Held->Area, Held->Position, Held->Creature.GetStage() == ELifeStage::Baby ? 0.2 : 0.5);
		return true;
	}
	if (Wembit.ScoldsId >= 0 && Wembit.ScoldsId < World.GetSnaggleCount())
	{
		const FSnaggle& Thief = World.GetSnaggleAt(Wembit.ScoldsId);
		Out = ASimValleyActor::ToUnrealOnFloor(World, Thief.Area, Thief.Position, 0.6);
		return true;
	}
	const FWorldCreature* Friend = Creature.PlaysWithId != SimWorld::NoCreature ? World.FindCreature(Creature.PlaysWithId) : nullptr;
	if (Friend && (Creature.bChases || !Creature.bWalkedLastStep))
	{
		Out = ASimValleyActor::ToUnrealOnFloor(World, Friend->Area, Friend->Position, 0.4);
		return true;
	}
	if (const FWorldCreature* Lost = Wembit.MournsId != SimWorld::NoCreature ? World.FindCreature(Wembit.MournsId) : nullptr)
	{
		Out = ASimValleyActor::ToUnrealOnFloor(World, Lost->Area, Lost->Position, 0.3);
		return true;
	}
	if (const FWorldCreature* Other = Wembit.GreetSeconds < GreetLasts ? World.FindCreature(Wembit.GreetsId) : nullptr)
	{
		Out = ASimValleyActor::ToUnrealOnFloor(World, Other->Area, Other->Position, Other->Creature.GetStage() == ELifeStage::Baby ? 0.25 : 0.45);
		return true;
	}
	if (const FWorldCreature* Wooed = Wembit.WoosId != SimWorld::NoCreature ? World.FindCreature(Wembit.WoosId) : nullptr)
	{
		Out = ASimValleyActor::ToUnrealOnFloor(World, Wooed->Area, Wooed->Position, 0.5);
		return true;
	}
	if (Wembit.LaidSeconds > LaidTurns && Wembit.LaidSeconds < LaidLooks)
	{
		Out = Wembit.LaidAt;
		return true;
	}
	if (Wembit.FlinchSeconds >= FlinchLasts && Wembit.ScratchSeconds >= EnjoySeconds)
	{
		if (const FUtterance* Said = FindWhatItListensTo(Creature))
		{
			const FWorldCreature* Speaker = Said->SpeakerId != SimWorld::NoCreature ? World.FindCreature(Said->SpeakerId) : nullptr;
			Out = ASimValleyActor::ToUnrealOnFloor(World, Speaker ? Speaker->Area : Said->Area, Speaker ? Speaker->Position : Said->Position, Speaker ? 0.4 : 0.5);
			return true;
		}
		if (FMath::Min(Wembit.FlinchSeconds - FlinchLasts, Wembit.ScratchSeconds - EnjoySeconds) < LooksRoundSeconds)
		{
			Out = Wembit.TouchedFrom + FVector(0.0, 0.0, 40.0);
			return true;
		}
		if (Wembit.WatchesId >= 0 && Wembit.WatchesId < World.GetSnaggleCount())
		{
			const FSnaggle& Player = World.GetSnaggleAt(Wembit.WatchesId);
			Out = ASimValleyActor::ToUnrealOnFloor(World, Player.Area, Player.Position, 0.4);
			return true;
		}
		if (Wembit.bFond)
		{
			Out = Wembit.FondAt;
			return true;
		}
	}
	return false;
}

// Sad, beside one that has just died. Not while it runs for its own life.
void ASimWembitActor::ShowMourning(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds) const
{
	const FCreature& Self = Creature.Creature;
	const bool bCan = !Self.IsSleeping() && !Self.IsDead() && Self.GetChemistry().GetDrive(EDrive::Fear) < FeltFrom;
	const FWorldCreature* Lost = bCan ? Valley->GetSimWorld()->FindDeathNear(Creature, MournsSeconds, MournsKinSeconds) : nullptr;
	Wembit.MournsId = Lost ? Lost->Id : SimWorld::NoCreature;

	// With nothing else to do, a baby looks up at its mother and a parent looks at its egg.
	const FWorld& World = *Valley->GetSimWorld();
	FWorld::FDearOne Dear;
	Wembit.bFond = bCan && !Lost && !Creature.bWalkedLastStep && Self.GetAction() == EAction::Wander && World.FindDearOne(Creature, Dear)
		&& FMath::Square(Dear.Position.X - Creature.Position.X) + FMath::Square(Dear.Position.Y - Creature.Position.Y) < FMath::Square(FondWithin);
	if (Wembit.bFond)
	{
		const FWorldCreature* Parent = World.FindCreature(Dear.CreatureId);
		Wembit.FondAt = ASimValleyActor::ToUnrealOnFloor(World, Dear.Area, Dear.Position, Parent && !Parent->Creature.IsSleeping() ? 0.5 : 0.2);
	}
	else if (const FWorldCreature* Partner = bCan && !Lost && !Creature.bWalkedLastStep && CanGreet(Creature) && Creature.ActWaitSteps == 0 ? World.GetPartner(Creature) : nullptr;
		Partner && FMath::Square(Partner->Position.X - Creature.Position.X) + FMath::Square(Partner->Position.Y - Creature.Position.Y) < FMath::Square(FondWithin))
	{
		Wembit.bFond = true;
		Wembit.FondAt = ASimValleyActor::ToUnrealOnFloor(World, Partner->Area, Partner->Position, Partner->Creature.IsSleeping() ? 0.2 : 0.5);
	}
	else if (const FWorldCreature* Other = bCan && !Lost && !Creature.bWalkedLastStep && Self.GetAction() == EAction::Wander ? World.FindCompany(Creature) : nullptr)
	{
		// A child and an old one that keep each other company.
		Wembit.bFond = FMath::Square(Other->Position.X - Creature.Position.X) + FMath::Square(Other->Position.Y - Creature.Position.Y) < FMath::Square(FondWithin + 0.4);
		Wembit.FondAt = ASimValleyActor::ToUnrealOnFloor(World, Other->Area, Other->Position, 0.4);
	}

	// A Snaggle that plays with a ball: it stops and stares, from where it is safe. One that walks only looks, if it need not look back.
	const FSnaggle* Player = nullptr;
	const int Game = bCan && !Lost && CanGreet(Creature) && Creature.ActWaitSteps == 0 ? World.FindGameToWatch(Creature) : -1;
	if (Game >= 0)
	{
		Player = &World.GetSnaggleAt(Game);
		const double Way = FMath::Atan2(Player->Position.Y - Creature.Position.Y, Player->Position.X - Creature.Position.X);
		Player = !Creature.bWalkedLastStep || FMath::Abs(FMath::FindDeltaAngleRadians(Creature.Facing, Way)) < 1.75 ? Player : nullptr;
	}
	const bool bWatched = Wembit.WatchSeconds > 0.0;
	Wembit.WatchSeconds = Player || Wembit.WatchSeconds < 0.0 ? Wembit.WatchSeconds + Seconds : bWatched ? -WatchRests : 0.0;
	if (Wembit.WatchSeconds > (Self.GetStage() == ELifeStage::Baby || Self.GetStage() == ELifeStage::Child ? WatchYoung : WatchLasts))
	{
		Wembit.WatchSeconds = -WatchRests;
	}
	Wembit.WatchesId = Player && Wembit.WatchSeconds > 0.0 ? Game : -1;

	// It hops when a game begins and when it is caught, and always lands again.
	const bool bHops = bCan && Creature.PlaysWithId != SimWorld::NoCreature && World.GetStepCount() < Creature.PlayWaitUntilStep;
	const double Hopped = Wembit.HopSeconds + Seconds;
	const bool bLands = FMath::FloorToInt(Hopped / HopLasts) != FMath::FloorToInt(Wembit.HopSeconds / HopLasts);
	Wembit.HoldsId = bCan || Self.GetStage() == ELifeStage::Baby ? World.GetHeldId(Creature) : SimWorld::NoCreature;
	const int Embraced = bCan && !Lost && Wembit.HoldsId == SimWorld::NoCreature ? World.GetEmbracedId(Creature) : SimWorld::NoCreature;
	Wembit.HoldsId = Embraced != SimWorld::NoCreature ? Embraced : Wembit.HoldsId;
	Wembit.ScoldsId = World.GetScoldedId(Creature);
	Wembit.HopSeconds = bHops || (Wembit.HopSeconds > 0.0 && !bLands) ? Hopped : 0.0;
	if (USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance()))
	{
		Anim->Pose.Scold = FMath::FInterpTo(Anim->Pose.Scold, Wembit.ScoldsId >= 0 ? 1.0 : 0.0, Seconds, 8.0);
		const bool bHolds = Wembit.HoldsId != SimWorld::NoCreature;
		Anim->Pose.Hug = FMath::FInterpTo(Anim->Pose.Hug, bHolds ? 1.0 : 0.0, Seconds, 5.0);
		if (bHolds)
		{
			Anim->Pose.HugDown = Self.GetStage() == ELifeStage::Baby ? 0.0 : Embraced != SimWorld::NoCreature ? 0.5 : 1.0;
		}
		Anim->Pose.Cheer = FMath::FInterpTo(Anim->Pose.Cheer, Wembit.HopSeconds > 0.0 ? 1.0 : 0.0, Seconds, 12.0);
		Anim->Pose.Mourn = FMath::FInterpTo(Anim->Pose.Mourn, Lost && !Creature.bWalkedLastStep ? 1.0 : 0.0, Seconds, 2.5);
	}
}

// Two that meet after a while look at each other and nod. Family and young ones wave.
void ASimWembitActor::ShowGreeting(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds) const
{
	const FWorld& World = *Valley->GetSimWorld();
	const double Time = World.GetSeconds();
	const auto IsYoung = [](const FWorldCreature& One) { return One.Creature.GetStage() == ELifeStage::Baby || One.Creature.GetStage() == ELifeStage::Child; };
	const bool bCan = CanGreet(Creature);
	const FWorldCreature* Before = Wembit.GreetSeconds < GreetLasts ? World.FindCreature(Wembit.GreetsId) : nullptr;
	Wembit.GreetSeconds = bCan && Before && CanTurnTo(Creature, *Before) ? Wembit.GreetSeconds + Seconds : 1000.0;
	for (int Index = 0; Index < World.GetCreatureCount(); ++Index)
	{
		const FWorldCreature& Other = World.GetCreatureAt(Index);
		if (Other.Id == Creature.Id)
		{
			continue;
		}
		const double Far = FMath::Square(Other.Position.X - Creature.Position.X) + FMath::Square(Other.Position.Y - Creature.Position.Y);
		if (Far > FMath::Square(PartsFrom))
		{
			Wembit.Beside.Remove(Other.Id);
		}
		else if ((Far < FMath::Square(MeetsWithin) || !Wembit.bMetAll) && !Wembit.Beside.Contains(Other.Id)
			&& (!Wembit.bMetAll || !bCan || !CanGreet(Other) || (CanTurnTo(Creature, Other) && CanTurnTo(Other, Creature))))
		{
			Wembit.Beside.Add(Other.Id);
			const double* Last = Wembit.Met.Find(Other.Id);
			if (Wembit.bMetAll && bCan && CanGreet(Other) && Wembit.GreetSeconds > GreetLasts && (!Last || Time - *Last > MeetsAgainAfter))
			{
				Wembit.Met.Add(Other.Id, Time);
				Wembit.GreetsId = Other.Id;
				Wembit.GreetSeconds = 0.0;
				Wembit.bWaves = (IsYoung(Creature) && IsYoung(Other)) || World.AreKin(Creature.Id, Other.Id)
					|| Creature.Creature.GetStage() == ELifeStage::Baby || Other.Creature.GetStage() == ELifeStage::Baby;
			}
		}
	}
	Wembit.bMetAll = true;
	if (USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance()))
	{
		const bool bGreets = Wembit.GreetSeconds < GreetLasts;
		Anim->Pose.Greet = FMath::FInterpTo(Anim->Pose.Greet, bGreets ? 1.0 : 0.0, Seconds, 9.0);
		Anim->Pose.Wave = FMath::FInterpTo(Anim->Pose.Wave, bGreets && Wembit.bWaves ? 1.0 : 0.0, Seconds, 9.0);
	}
}

// One that would like to mate shows itself off to a grown one of the other sex, whether that one cares or not.
void ASimWembitActor::ShowWooing(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds) const
{
	const FWorld& World = *Valley->GetSimWorld();
	const bool bCan = Creature.Creature.IsReadyToMate() && !Creature.bWalkedLastStep && Creature.ActWaitSteps == 0 && Creature.CarryingId == SimWorld::NoObject
		&& CanGreet(Creature) && Wembit.CourtSeconds >= CourtLasts && Wembit.GreetSeconds >= GreetLasts && Wembit.HoldsId == SimWorld::NoCreature
		&& Wembit.MournsId == SimWorld::NoCreature && Wembit.ScoldsId < 0;
	int Wooed = SimWorld::NoCreature;
	double Nearest = FMath::Square(WoosWithin);
	for (int Index = 0; bCan && Wembit.WooSeconds >= 0.0 && Index < World.GetCreatureCount(); ++Index)
	{
		const FWorldCreature& Other = World.GetCreatureAt(Index);
		const double Far = FMath::Square(Other.Position.X - Creature.Position.X) + FMath::Square(Other.Position.Y - Creature.Position.Y);
		if (Far < Nearest && Other.Area == Creature.Area && Other.Creature.GetSex() != Creature.Creature.GetSex() && Other.Creature.IsBreedingAge()
			&& !Other.Creature.IsSleeping() && !Other.Creature.IsDead() && !World.AreKin(Creature.Id, Other.Id))
		{
			Nearest = Far;
			Wooed = Other.Id;
		}
	}
	Wembit.WoosId = Wooed;
	Wembit.WooSeconds = Wooed != SimWorld::NoCreature || Wembit.WooSeconds < 0.0 ? Wembit.WooSeconds + Seconds : 0.0;
	if (Wembit.WooSeconds > WooLasts)
	{
		Wembit.WooSeconds = -WooRests;
		Wembit.WoosId = SimWorld::NoCreature;
	}
	if (USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance()))
	{
		// Not at once, so that it does not flicker between two steps.
		const bool bWoos = Wembit.WoosId != SimWorld::NoCreature && Wembit.WooSeconds > 0.4;
		Anim->Pose.Woo = FMath::FInterpTo(Anim->Pose.Woo, bWoos ? 1.0 : 0.0, Seconds, bWoos ? 5.0 : 9.0);
	}
}

// Courting, an egg on the way, and the laying of it.
void ASimWembitActor::ShowBreeding(FShownWembit& Wembit, const FWorldCreature& Creature, double Seconds) const
{
	const FWorld& World = *Valley->GetSimWorld();
	const FCreature& Self = Creature.Creature;
	const bool bAwake = !Self.IsSleeping() && !Self.IsDead();

	// The world keeps the pair on the female.
	int Mate = Creature.MatePartnerId;
	const FSensedKind& Near = Creature.Sensed[static_cast<std::size_t>(EObjectKind::Creature)];
	if (Mate == SimWorld::NoCreature && Near.bTouching)
	{
		const FWorldCreature* Other = World.FindCreature(Near.CreatureId);
		Mate = Other && Other->MatePartnerId == Creature.Id ? Other->Id : SimWorld::NoCreature;
	}
	Wembit.CourtSeconds += Seconds;
	if (Mate != SimWorld::NoCreature)
	{
		Wembit.CourtsId = Mate;
		Wembit.CourtSeconds = 0.0;
	}
	else if (!bAwake || Creature.bWalkedLastStep)
	{
		Wembit.CourtSeconds = CourtLasts;
	}

	Wembit.LaidSeconds += Seconds;
	if (Creature.EggsLaid > Wembit.EggsLaid)
	{
		Wembit.LaidSeconds = 0.0;
		Wembit.LaidAt = ASimValleyActor::ToUnrealOnFloor(World, Creature.Area, Creature.Position, 0.15);
		Wembit.StepWay = FRotator(0.0, Wembit.Yaw, 0.0).Vector();
	}
	Wembit.EggsLaid = Creature.EggsLaid;
	const bool bStays = bAwake && !Creature.bWalkedLastStep;
	const bool bLays = bStays && ((Self.IsCarryingEgg() && Self.IsLaying()) || Wembit.LaidSeconds < LaidRests);
	Wembit.Settle = FMath::FInterpConstantTo(Wembit.Settle, bLays ? 1.0 : 0.0, Seconds, bStays ? 1.3 : 4.0);
	if (Wembit.LaidSeconds > LaidRests)
	{
		// Back to where the wembit itself is once it walks on.
		const bool bOff = Wembit.LaidSeconds < LaidRests + 0.2 || (Wembit.StepOff > 0.0 && !Creature.bWalkedLastStep);
		Wembit.StepOff = FMath::FInterpConstantTo(Wembit.StepOff, bOff && bAwake ? 1.0 : 0.0, Seconds, 1.1);
	}

	if (USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance()))
	{
		FWembitPose& Pose = Anim->Pose;
		Pose.Court = FMath::FInterpTo(Pose.Court, Wembit.CourtSeconds < CourtLasts ? 1.0 : 0.0, Seconds, 6.0);
		const double Way = Self.GetSex() == ESex::Female ? 1.0 : -1.0;
		Pose.CourtSway = Way * FMath::Sin(UE_DOUBLE_TWO_PI * 0.7 * GetWorld()->GetTimeSeconds());
		const double Whole = FMath::Max(1.0, Self.GetGenes().Breeding.CarryEggSeconds);
		const double Belly = Self.IsCarryingEgg() ? 0.3 + 0.7 * FMath::Clamp(1.0 - Self.GetCarrySecondsLeft() / Whole, 0.0, 1.0) : 0.0;
		Pose.Belly = FMath::FInterpTo(Pose.Belly, Belly, Seconds, 3.0);
	}
}

void ASimWembitActor::ShowIdling(FShownWembit& Wembit, const FWorldCreature& Creature, EWembitMood Mood, double Seconds) const
{
	USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance());
	if (!Anim)
	{
		return;
	}
	FWembitPose& Pose = Anim->Pose;
	const double Busy = FMath::Max3(FMath::Max3(Pose.Eat, Pose.Push, Pose.Pull), FMath::Max3(Pose.Grab, Pose.Hit, Pose.Carry), FMath::Max3(Pose.Talk, Pose.Pant, Pose.Hug));
	const bool bWithAnother = Wembit.HoldsId != SimWorld::NoCreature || Wembit.MournsId != SimWorld::NoCreature || Wembit.ScoldsId >= 0
		|| Wembit.CourtSeconds < CourtLasts || Wembit.GreetSeconds < GreetLasts || Wembit.WoosId != SimWorld::NoCreature || Creature.PlaysWithId != SimWorld::NoCreature || Wembit.WatchesId >= 0;
	const bool bAbout = Mood != EWembitMood::Asleep && Mood != EWembitMood::Scared && Mood != EWembitMood::Cross && Wembit.Lying <= 0.0 && Wembit.WokeSeconds > StretchSeconds
		&& Wembit.Settle <= 0.0 && Wembit.StepOff <= 0.0 && Wembit.Perch <= 0.0 && Wembit.ThrownSeconds > DazedSeconds && FMath::Min(Wembit.ScratchSeconds, Wembit.FlinchSeconds) > TouchShowsWithin;
	const bool bIdles = bAbout && !bWithAnother && Busy < 0.1 && !Creature.bWalkedLastStep && Wembit.Speed < MovesFrom;
	const bool bShowsMood = Mood == EWembitMood::Hungry || Mood == EWembitMood::Bored;
	if (!bIdles)
	{
		Wembit.StillSeconds = 0.0;
		Wembit.IdleAct = 0;
		Wembit.IdleSeconds = bShowsMood ? FMath::FRandRange(MoodWaitLeast, MoodWaitMost) : FMath::FRandRange(0.3, 0.7 * IdleWaitMost);
		Wembit.SitsAfter = FMath::FRandRange(SitsAfterLeast, SitsAfterMost) * (1.0 - 0.6 * Wembit.Age);
	}
	else
	{
		Wembit.StillSeconds += Seconds;
		Wembit.IdleSeconds -= Seconds;
		if (Wembit.IdleSeconds <= 0.0 && Wembit.IdleAct != 0)
		{
			Wembit.IdleAct = 0;
			Wembit.IdleSeconds = bShowsMood ? FMath::FRandRange(MoodWaitLeast, MoodWaitMost) : FMath::FRandRange(IdleWaitLeast, IdleWaitMost);
		}
		else if (Wembit.IdleSeconds <= 0.0 && Mood != EWembitMood::Sleepy && Mood != EWembitMood::Sad) // Those two are not up to it.
		{
			// Down on its bottom it does not sniff at the ground.
			Wembit.IdleAct = Wembit.Rests > 0.0 ? FMath::RandRange(1, 2) : FMath::RandRange(1, 4);
			Wembit.IdleSeconds = Wembit.IdleAct == 1 ? FMath::FRandRange(1.8, 3.2) : Wembit.IdleAct == 4 ? StretchSeconds : FMath::FRandRange(1.0, 2.0);
			Pose.EarSide = Pose.ScratchEar < 0.05 && FMath::RandBool() ? -Pose.EarSide : Pose.EarSide;
		}
	}
	// A baby is too small to be held by one that stands.
	const FShownWembit* Held = Pose.HugDown > 0.5 && Wembit.HoldsId != SimWorld::NoCreature ? Shown.Find(Wembit.HoldsId) : nullptr;
	const bool bSitsToHold = Held && Held->Size < SitsToHoldBelow * Wembit.Size && !Creature.bWalkedLastStep && Wembit.Lying <= 0.0 && Wembit.Perch <= 0.0 && Wembit.ThrownSeconds > DazedSeconds;
	const bool bSits = bSitsToHold || (bIdles && Mood != EWembitMood::Hungry && Wembit.StillSeconds > Wembit.SitsAfter && (Wembit.Rests > 0.0 || Wembit.IdleAct == 0));
	Wembit.Rests = FMath::FInterpConstantTo(Wembit.Rests, bSits ? 1.0 : 0.0, Seconds, bSits ? 1.4 : 5.0);

	const double Fast = bIdles ? 6.0 : 14.0;
	Pose.Wash = FMath::FInterpTo(Pose.Wash, Wembit.IdleAct == 1 ? 1.0 : 0.0, Seconds, Fast);
	Pose.ScratchEar = FMath::FInterpTo(Pose.ScratchEar, Wembit.IdleAct == 2 ? 1.0 : 0.0, Seconds, Fast);
	Pose.Sniff = FMath::FInterpTo(Pose.Sniff, Wembit.IdleAct == 3 ? 1.0 : 0.0, Seconds, Fast);
	const bool bNothingElse = bIdles && Wembit.IdleAct == 0 && Wembit.StillSeconds > MoodAfter;
	Pose.Peckish = FMath::FInterpTo(Pose.Peckish, bNothingElse && Mood == EWembitMood::Hungry ? 1.0 : 0.0, Seconds, Fast);
	Pose.Fidget = FMath::FInterpTo(Pose.Fidget, bNothingElse && Mood == EWembitMood::Bored ? 1.0 : 0.0, Seconds, bIdles ? 3.0 : 14.0);
	Pose.Nod = FMath::FInterpTo(Pose.Nod, bNothingElse && Mood == EWembitMood::Sleepy ? 1.0 : 0.0, Seconds, bIdles ? 3.0 : 14.0);
	Pose.Nurse = FMath::FInterpTo(Pose.Nurse, bNothingElse && Mood == EWembitMood::Sad ? 1.0 : 0.0, Seconds, Fast);
	// Fear leaves it no time for the other things, but it stands still between two runs.
	const bool bCowers = Mood == EWembitMood::Scared && !bWithAnother && Busy < 0.1 && Pose.Flinch < 0.1 && Wembit.Lying <= 0.0 && Wembit.Perch <= 0.0
		&& Wembit.ThrownSeconds > DazedSeconds && !Creature.bWalkedLastStep && Wembit.Speed < MovesFrom;
	Pose.Cower = FMath::FInterpTo(Pose.Cower, bCowers ? 1.0 : 0.0, Seconds, bCowers ? 7.0 : 14.0);
}

// In the world a wembit walks through a fruit, a ball or another wembit, and falls asleep on top of one. On screen it goes round,
// and lies beside it.
FVector ASimWembitActor::ToBody(const FShownWembit& Sleeper)
{
	return Sleeper.Model ? FRotator(0.0, Sleeper.Yaw + 90.0, 0.0).Vector() * 100.0 * LiesAside * Sleeper.Model->GetComponentScale().Z : FVector::ZeroVector;
}

FVector ASimWembitActor::FindWayRound(const FShownWembit& Wembit, const FWorldCreature& Creature, const FVector& Place, double Size) const
{
	const FWorld& World = *Valley->GetSimWorld();
	const bool bSleeps = Creature.Creature.IsSleeping();
	const bool bWithAnother = Wembit.HoldsId != SimWorld::NoCreature || Wembit.CourtSeconds < CourtLasts || Creature.PlaysWithId != SimWorld::NoCreature;
	if (Creature.Area < 0 || Creature.Area >= World.GetAreaCount() || Creature.Creature.IsDead() || Wembit.HatchedSeconds < HatchShellSeconds || Wembit.LaidSeconds < LaidLooks || !Wembit.BedStep.IsNearlyZero())
	{
		return FVector::ZeroVector;
	}
	const int Focus = Creature.Creature.GetFocusKind();
	const int Wanted = Focus >= 0 && Focus < SimTypes::ObjectKindCount ? Creature.Sensed[static_cast<std::size_t>(Focus)].ObjectId : SimWorld::NoObject;
	const FVector Ahead = FRotator(0.0, ASimValleyActor::ToYaw(Creature.Facing), 0.0).Vector();
	const FVector Left(Ahead.Y, -Ahead.X, 0.0);
	const double Own = (bSleeps ? RoomAsleep : RoomAwake) * Size;
	FVector Goal = FVector::ZeroVector;
	const FVector Body = bSleeps ? ToBody(Wembit) : FVector::ZeroVector;
	const auto Avoid = [&](const FVector& At, double Room, double Share)
	{
		const FVector Off = Body + FVector(Place.X + Goal.X - At.X, Place.Y + Goal.Y - At.Y, 0.0) + Ahead * (Creature.bWalkedLastStep ? 100.0 * AsideAhead : 0.0);
		const double Whole = 100.0 * (Own + Room);
		if (Off.SizeSquared() >= Whole * Whole)
		{
			return;
		}
		if (Creature.bWalkedLastStep)
		{
			// To the side that it passes on anyway.
			const double Side = Off | Left;
			const double Along = Off | Ahead;
			Goal += Left * (Share * (Side < 0.0 ? -1.0 : 1.0) * FMath::Max(0.0, FMath::Sqrt(Whole * Whole - Along * Along) - FMath::Abs(Side)));
		}
		else
		{
			Goal += (Off.SizeSquared() > 1.0 ? Off.GetSafeNormal() : Left) * (Share * (Whole - Off.Size()));
		}
	};
	for (int Index = 0; Index < World.GetObjectCount(); ++Index)
	{
		const FWorldObject& Object = World.GetObjectAt(Index);
		if (Object.bRemoved || Object.bInHand || Object.CarriedById != SimWorld::NoCreature || Object.Area != Creature.Area || (Object.Id == Wanted && !bSleeps) || Object.Id == Wembit.FoodId)
		{
			continue;
		}
		const EObjectKind Kind = World.GetObjectType(Object.Type).Kind;
		if (Kind == EObjectKind::Fruit || Kind == EObjectKind::Food || Kind == EObjectKind::Toy)
		{
			Avoid(ASimValleyActor::ToUnreal(Object.Position, 0.0), Kind == EObjectKind::Toy ? RoomToy : RoomFruit, 1.0);
		}
	}
	for (int Index = 0; !bWithAnother && Index < World.GetCreatureCount(); ++Index)
	{
		const FWorldCreature& Other = World.GetCreatureAt(Index);
		const FShownWembit* Drawn = Other.Id != Creature.Id && Other.Area == Creature.Area && !Other.Creature.IsDead() ? Shown.Find(Other.Id) : nullptr;
		// The one that walks makes way for one that stands or sleeps. Two that do the same make way by half each.
		const int Rank = bSleeps ? 2 : Creature.bWalkedLastStep ? 0 : 1;
		const int OtherRank = Other.Creature.IsSleeping() ? 2 : Other.bWalkedLastStep ? 0 : 1;
		if (Drawn && Rank <= OtherRank)
		{
			// A sleeper is where its body lies, and not where its feet are.
			const FVector At = Drawn->bWasLying ? Drawn->SleepsAt + Drawn->BedGoal + ToBody(*Drawn) : ASimValleyActor::ToUnreal(Other.Position, 0.0);
			Avoid(At, (OtherRank == 2 ? RoomAsleep : RoomAwake) * Drawn->Size, Rank == OtherRank ? 0.5 : 1.0);
		}
	}
	Goal = Goal.GetClampedToMaxSize(100.0 * AsideMost);

	// Not into a wall, nor off a tree house. Unreal's Y runs south.
	const FAreaSetup& Ground = World.GetArea(Creature.Area).Setup;
	const FVec2 Half{Ground.HalfSize.X - AsideOffWalls, Ground.HalfSize.Y - AsideOffWalls};
	const FVec2 From{Creature.Position.X - Ground.Centre.X, Creature.Position.Y - Ground.Centre.Y};
	if (FMath::Abs(From.X) > Half.X || FMath::Abs(From.Y) > Half.Y)
	{
		return FVector::ZeroVector; // In a doorway, or close to it.
	}
	Goal.X = 100.0 * (FMath::Clamp(From.X + Goal.X / 100.0, -Half.X, Half.X) - From.X);
	Goal.Y = -100.0 * (FMath::Clamp(From.Y - Goal.Y / 100.0, -Half.Y, Half.Y) - From.Y);
	return Goal;
}

// Turns it round to somebody behind it. It stays that way until it does something else.
void ASimWembitActor::TurnAside(FShownWembit& Wembit, const FWorldCreature& Creature, double Facing) const
{
	const bool bBusy = Creature.bWalkedLastStep || Creature.ActWaitSteps > 0 || Creature.CarryingId != SimWorld::NoObject
		|| Creature.Creature.IsSleeping() || Creature.Creature.IsDead() || FMath::Abs(FMath::FindDeltaAngleDegrees(Wembit.FacedLast, Facing)) > 1.0;
	Wembit.FacedLast = Facing;
	FVector At;
	if (bBusy)
	{
		Wembit.TurnedAside = 0.0;
	}
	else if (FindWhoWantsIt(Wembit, Creature, At) && FVector::Dist2D(At, Wembit.LastPlace) > 5.0)
	{
		const FVector Way = At - Wembit.LastPlace;
		const double Off = FMath::FindDeltaAngleDegrees(Facing + Wembit.TurnedAside, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)));
		if (FMath::Abs(Off) > TurnsRoundFrom)
		{
			Wembit.TurnedAside = FRotator::NormalizeAxis(Wembit.TurnedAside + Off - FMath::Sign(Off) * TurnsRoundShort);
		}
	}
}

bool ASimWembitActor::FindWhatItLooksAt(const FShownWembit& Wembit, const FWorldCreature& Creature, FVector& Out) const
{
	if (FindWhoWantsIt(Wembit, Creature, Out))
	{
		return true;
	}
	const int Focus = Creature.Creature.GetFocusKind();
	if (Focus < 0 || Focus >= SimTypes::ObjectKindCount || Creature.Creature.IsSleeping() || Creature.Creature.IsDead())
	{
		return false;
	}
	const FSensedKind& Thing = Creature.Sensed[static_cast<std::size_t>(Focus)];
	if (Thing.Nearness <= 0.0 || Thing.bSmellOnly)
	{
		return false;
	}
	// The face of another wembit or of a Snaggle, the hand, or a thing on the floor.
	const double Height = Thing.bHand ? 0.5 : Focus == static_cast<int>(EObjectKind::Critter) ? 0.65 : Thing.CreatureId != SimWorld::NoCreature ? 0.35 : 0.1;
	Out = ASimValleyActor::ToUnrealOnFloor(*Valley->GetSimWorld(), Creature.Area, Thing.Position, Height);
	return true;
}

void ASimWembitActor::ShowMoves(FShownWembit& Wembit, const FWorldCreature& Creature, EWembitMood Mood, double Scale, double Seconds)
{
	USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance());
	if (!Anim)
	{
		return;
	}
	const double Own = FMath::Fmod(Creature.Id * 0.618, 1.0); // Each starts somewhere else, or they would all move as one.

	const bool bLying = Mood == EWembitMood::Asleep;

	// Waking, falling asleep, fright and a touch of the hand show at once. The rest does not flicker.
	Wembit.MoodSeconds += Seconds;
	const bool bAtOnce = bLying || Wembit.ScoldsId >= 0 || Wembit.MournsId != SimWorld::NoCreature || Wembit.CourtSeconds < CourtLasts || (Wembit.bWaves && Wembit.GreetSeconds < GreetLasts) || Wembit.Mood == EWembitMood::Asleep || Mood == EWembitMood::Scared || Wembit.Mood == EWembitMood::Count
		|| FMath::Min(Wembit.ScratchSeconds, Wembit.FlinchSeconds) < TouchShowsWithin;
	if (Mood != Wembit.Mood && (bAtOnce || Wembit.MoodSeconds >= ShortestMood))
	{
		// A sleeper is held halfway through a blink, with its eyes shut.
		UAnimSequence* Stand = Bodies[Wembit.Body].Stands[static_cast<int32>(Mood)];
		if (Anim->SetStand(Stand, (bLying ? 0.5 : Own) * Stand->GetPlayLength(), bLying ? 0.0 : 1.0))
		{
			Wembit.Mood = Mood;
			Wembit.MoodSeconds = 0.0;
		}
	}

	Anim->Advance(Seconds);

	// The feet go by the ground covered. Faster means longer steps, and then a hop from foot to foot.
	FWembitPose& Pose = Anim->Pose;
	const bool bInAir = Wembit.ThrownSeconds < ThrowSeconds;
	const double OwnSpeed = Wembit.Speed / Scale;
	Pose.Move = FMath::FInterpTo(Pose.Move, !bLying && !bInAir && Wembit.Speed > MovesFrom ? 1.0 : 0.0, Seconds, 11.0);
	Pose.Scamper = FMath::FInterpTo(Pose.Scamper, FMath::SmoothStep(ScamperFrom, ScamperAt, OwnSpeed), Seconds, 9.0);
	Pose.HalfStep = FMath::Lerp(ShortStep, FarStep, FMath::Clamp(OwnSpeed / ScamperAt, 0.0, 1.0));
	Pose.Round += OwnSpeed * Seconds / USimWembitAnim::MetresPerRound(Pose.HalfStep, Pose.Scamper);

	double Left = 0.0;
	double Down = 0.0;
	FVector At;
	if (FindWhatItLooksAt(Wembit, Creature, At))
	{
		const FVector Way = At - Wembit.LastPlace;
		if (Way.Size2D() > 5.0)
		{
			Left = -FMath::FindDeltaAngleDegrees(Wembit.Yaw, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)));
			Down = FMath::RadiansToDegrees(FMath::Atan2(27.0 * Scale - Way.Z, FMath::Max(Way.Size2D(), 20.0)));
		}
		// Not over its own shoulder.
		if (FMath::Abs(Left) > 120.0)
		{
			Left = 0.0;
			Down = 0.0;
		}
	}
	const bool bHeadFirst = FMath::Abs(Wembit.ToTurn) > HeadFirstFrom;
	Left = bHeadFirst ? -Wembit.ToTurn : Left;
	Pose.LookLeft = FMath::FInterpTo(Pose.LookLeft, FMath::Clamp(Left, -FurthestLook, FurthestLook), Seconds, bHeadFirst ? 14.0 : 7.0);
	Pose.LookDown = FMath::FInterpTo(Pose.LookDown, FMath::Clamp(Down, -30.0, 28.0), Seconds, 7.0);
	Wembit.ToGaze = FVector2D(FMath::Clamp(Left, -FurthestLook, FurthestLook) - Pose.LookLeft, FMath::Clamp(Down, -30.0, 28.0) - Pose.LookDown);

	Pose.Thrown = Wembit.ThrownSeconds >= DazedSeconds ? 0.0
		: FMath::SmoothStep(0.0, 0.12, Wembit.ThrownSeconds) * (1.0 - FMath::SmoothStep(ThrowSeconds + 0.3, DazedSeconds, Wembit.ThrownSeconds));
}

// Its ears, feelers and tail are soft, and its upper body sits loosely on its hips. Each has a weight at its tip, on a spring: when the head or the hips turn, nod, bob or
// stop, the tip comes after and swings out. Only the angle of that is shown, so nothing gets longer.
void ASimWembitActor::SwingSoftParts(FShownWembit& Wembit, double Seconds)
{
	struct FSoft
	{
		FName Holds, Root, Next;
		double PerSecond; // How often it swings.
		double Dies;      // Share of the damping that would let it come to rest without swinging.
		double Most;      // Radians.
		double Strong;
	};
	static const FSoft Softs[] =
	{
		{ TEXT("head"), TEXT("ear_01_l"), TEXT("ear_02_l"), 4.5, 0.40, 0.50, 0.7 },
		{ TEXT("head"), TEXT("ear_01_r"), TEXT("ear_02_r"), 4.5, 0.40, 0.50, 0.7 },
		{ TEXT("head"), TEXT("antenna_01_l"), TEXT("antenna_02_l"), 6.0, 0.20, 0.45, 0.6 },
		{ TEXT("head"), TEXT("antenna_01_r"), TEXT("antenna_02_r"), 6.0, 0.20, 0.45, 0.6 },
		{ TEXT("pelvis"), TEXT("tail_01"), TEXT("tail_02"), 3.0, 0.50, 0.50, 0.8 },
		{ TEXT("pelvis"), TEXT("spine_01"), TEXT("spine_02"), 3.2, 0.50, 0.21, 0.4 },
	};
	static_assert(UE_ARRAY_COUNT(Softs) == UE_ARRAY_COUNT(FWembitPose::Swing), "One swing for each soft part");
	constexpr double SwingStep = 1.0 / 120.0;
	constexpr double LinksLong = 2.0;      // The weight sits so many of its first links out.
	constexpr double PutElsewhere = 500.0; // Centimetres per second. Nothing swings after such a jump.

	USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance());
	const USkeletalMesh* Mesh = Wembit.Model->GetSkeletalMeshAsset();
	if (!Anim || !Mesh || Seconds <= 0.0)
	{
		return;
	}
	const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
	const FTransform Whole = Wembit.Model->GetComponentTransform();
	const bool bStarts = !Wembit.bSwings || Seconds > 0.25;
	Wembit.bSwings = true;
	for (int32 Part = 0; Part < UE_ARRAY_COUNT(Softs); ++Part)
	{
		const FSoft& Soft = Softs[Part];
		const int32 Root = Skeleton.FindBoneIndex(Soft.Root);
		const int32 Next = Skeleton.FindBoneIndex(Soft.Next);
		if (Root == INDEX_NONE || Next == INDEX_NONE)
		{
			continue;
		}
		const FTransform& FromHolder = Skeleton.GetRefBonePose()[Root];
		const FTransform Holder = Wembit.Model->GetSocketTransform(Soft.Holds);
		const FVector Out = Holder.TransformVector(FromHolder.TransformVector(LinksLong * Skeleton.GetRefBonePose()[Next].GetTranslation()));
		const FVector Rest = Holder.TransformPosition(FromHolder.GetTranslation()) + Out;
		const double Long = Out.Size();
		if (Long < 0.1)
		{
			continue;
		}
		FVector& At = Wembit.SwingAt[Part];
		FVector& Speed = Wembit.SwingSpeed[Part];
		FVector& Was = Wembit.SwingRest[Part];
		if (bStarts || FVector::Dist(Rest, Was) > PutElsewhere * FMath::Max(Seconds, 1.0 / 60.0))
		{
			At = Rest;
			Speed = FVector::ZeroVector;
		}
		else
		{
			const int32 Steps = FMath::Max(1, FMath::CeilToInt32(Seconds / SwingStep));
			const double Step = Seconds / Steps;
			const FVector RestSpeed = (Rest - Was) / Seconds;
			const double Pull = FMath::Square(UE_DOUBLE_TWO_PI * Soft.PerSecond);
			const double Slows = 2.0 * Soft.Dies * UE_DOUBLE_TWO_PI * Soft.PerSecond;
			for (int32 Index = 1; Index <= Steps; ++Index)
			{
				const FVector Aims = FMath::Lerp(Was, Rest, static_cast<double>(Index) / Steps);
				Speed += Step * (Pull * (Aims - At) + Slows * (RestSpeed - Speed));
				At += Step * Speed;
			}
		}
		Was = Rest;

		FVector Turn = Soft.Strong / FMath::Square(Long) * FVector::CrossProduct(Out, At - Rest);
		const double Angle = Turn.Size();
		if (Angle > UE_KINDA_SMALL_NUMBER)
		{
			Turn *= Soft.Most * FMath::Tanh(Angle / Soft.Most) / Angle;
		}
		Anim->Pose.Swing[Part] = Whole.InverseTransformVectorNoScale(Turn);
	}
}

void ASimWembitActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FWorld* World = Valley->GetSimWorld();
	const FPlaySession* Session = Valley->GetSession();
	const bool bOtherWorld = WorldsShown != Valley->GetWorldsShown();
	WorldsShown = Valley->GetWorldsShown();

	Valley->ClearPaws();
	for (TPair<int32, FShownWembit>& Each : Shown)
	{
		Each.Value.bSeen = false;
	}

	const int Count = World && Session && !bOtherWorld ? World->GetCreatureCount() : 0;
	for (int Index = 0; Index < Count; ++Index)
	{
		const FWorldCreature& Creature = World->GetCreatureAt(Index);
		FPlaySpot Spot;
		if (!Session->GetCreaturePose(Creature.Id, Spot))
		{
			continue;
		}

		const bool bLying = Creature.Creature.IsSleeping() || Creature.Creature.IsDead();
		FShownWembit& Wembit = Shown.FindOrAdd(Creature.Id);
		if (!Wembit.Model)
		{
			Wembit.Body = BodyOf(Creature);
			Wembit.Model = AddModel(Wembit.Body);
			AddFur(Wembit);
			Grow(Wembit, Creature, -1.0);
			Wembit.ActWait = Creature.ActWaitSteps;
			Wembit.TouchedAt = Creature.HandTouchedAtStep;
			Wembit.BlinkIn = FMath::FRandRange(0.2, 5.0);
			Wembit.BreathRound = FMath::FRand();
			Wembit.StruckUntil = Creature.HurtUntilStep[static_cast<std::size_t>(EObjectKind::Creature)];
			Wembit.LastPlace = ASimValleyActor::ToUnreal(Spot.Position, 0.0);
			Wembit.Lying = bLying ? 1.0 : 0.0;
			Wembit.EggsLaid = Creature.EggsLaid;
			Wembit.Dead = Creature.Creature.IsDead() ? 1.0 : 0.0;
			Wembit.FacedLast = ASimValleyActor::ToYaw(Spot.Facing);
			const FLifeRecord* Record = World->FindRecord(Creature.Id);
			if (Record && World->GetSeconds() > 0.0 && World->GetSeconds() - Record->HatchedAtSeconds < 2.0)
			{
				Wembit.HatchedSeconds = 0.0;
				Wembit.Lying = HatchLying;
				Wembit.Perch = 1.0;
			}
			Wembit.Yaw = ASimValleyActor::ToYaw(Spot.Facing);
			Wembit.HurtUntil = Creature.HurtUntilStep[static_cast<std::size_t>(EObjectKind::Critter)];
		}
		Wembit.bSeen = true;
		Grow(Wembit, Creature, DeltaSeconds);
		if (Wembit.Fur)
		{
			LightFur(Wembit, Creature, DeltaSeconds);
		}
		const double Size = Wembit.Size;
		Wembit.HatchedSeconds += DeltaSeconds;
		const bool bLeft = Wembit.Speed >= MovesFrom || Wembit.HatchedSeconds > HatchShellSeconds;
		Wembit.Perch = bLeft || Wembit.Perch < 1.0 ? FMath::Max(0.0, Wembit.Perch - 5.0 * DeltaSeconds) : 1.0;
		const double Pop = FMath::Min(1.0, Wembit.HatchedSeconds / HatchPopSeconds);
		const double InShell = Wembit.HatchedSeconds < HatchSitsSeconds + HatchGetUpSeconds ? FMath::Clamp(Wembit.Lying / HatchLying, 0.0, 1.0) : 0.0;
		const double Scale = Size * MetresAtSizeOne / ModelMetres * FMath::Lerp(1.0, HatchSnug, InShell) * (0.75 + 0.25 * FMath::Sin(0.75 * UE_DOUBLE_PI * Pop) / FMath::Sin(0.75 * UE_DOUBLE_PI)); // A little too far, and back.
		const bool bSitsInShell = Wembit.HatchedSeconds < HatchSitsSeconds && Wembit.Speed < MovesFrom;
		const double GettingUp = bSitsInShell ? 0.0 : DeltaSeconds / (Wembit.HatchedSeconds < HatchSitsSeconds + HatchGetUpSeconds ? HatchGetUpSeconds
			: Creature.Creature.GetChemistry().GetDrive(EDrive::Fear) < 0.4 ? GetUpSeconds : JumpUpSeconds);
		Wembit.Lying = FMath::Clamp(Wembit.Lying + (bLying ? DeltaSeconds / (Creature.Creature.IsDead() ? DropSeconds : LieDownSeconds) : -GettingUp), 0.0, 1.0);
		Wembit.WokeSeconds = Wembit.Lying > 0.0 ? 0.0 : Wembit.WokeSeconds + DeltaSeconds;
		Wembit.Dead = FMath::FInterpConstantTo(Wembit.Dead, Creature.Creature.IsDead() ? 1.0 : 0.0, static_cast<double>(DeltaSeconds), 1.0 / DropSeconds);
		ShowMourning(Wembit, Creature, DeltaSeconds);
		ShowGreeting(Wembit, Creature, DeltaSeconds);
		ShowBreeding(Wembit, Creature, DeltaSeconds);
		ShowWooing(Wembit, Creature, DeltaSeconds);
		const double Sit = FMath::Max(FMath::SmoothStep(0.0, 0.5, Wembit.Lying) * FMath::Lerp(1.0, DeadSit, Wembit.Dead), FMath::Max(SettleSit * FMath::SmoothStep(0.0, 1.0, Wembit.Settle), RestSit * FMath::SmoothStep(0.0, 1.0, Wembit.Rests)));
		const double Lying = FMath::SmoothStep(0.35, 1.0, Wembit.Lying);
		FVector Place = ASimValleyActor::ToUnrealOnFloor(*World, Spot.Area, Spot.Position, Lying * Lying * (LyingLift - 0.01 * CastChecked<USimWembitAnim>(Wembit.Model->GetAnimInstance())->Pose.Build->LiesLower) * Size - (1.0 - Lying * Lying) * USimWembitAnim::SitsDown(*CastChecked<USimWembitAnim>(Wembit.Model->GetAnimInstance())->Pose.Build, Sit) * Scale + Wembit.Perch * HatchLift);

		Place.Z += 100.0 * HopMetres * Size * FMath::Abs(FMath::Sin(UE_DOUBLE_PI * Wembit.HopSeconds / HopLasts));
		// In the world it is off at once. On screen it turns round first.
		const FVector InWorld(Place.X, Place.Y, 0.0);
		const FVector Went = InWorld - Wembit.Stood;
		Wembit.Stood = InWorld;
		const bool bWaits = FMath::Abs(Wembit.ToTurn) > TurnsFirstFrom && Went.Size2D() < 10.0;
		Wembit.Behind = Went.Size2D() >= 100.0 ? FVector::ZeroVector
			: bWaits ? (Wembit.Behind - Went).GetClampedToMaxSize(BehindMost)
			: FMath::VInterpConstantTo(Wembit.Behind, FVector::ZeroVector, DeltaSeconds, CatchesUp);
		if (!Wembit.Behind.IsNearlyZero())
		{
			// On a ramp the ground is higher or lower there. Unreal's Y runs south.
			const FVec2 Drawn{Spot.Position.X + Wembit.Behind.X / 100.0, Spot.Position.Y - Wembit.Behind.Y / 100.0};
			Place.Z += ASimValleyActor::ToUnrealOnFloor(*World, Spot.Area, Drawn, 0.0).Z - ASimValleyActor::ToUnrealOnFloor(*World, Spot.Area, Spot.Position, 0.0).Z;
		}
		Place += Wembit.Behind;
		Place += Wembit.StepWay * (100.0 * StepOffMetres * Size * FMath::SmoothStep(0.0, 1.0, Wembit.StepOff));
		const FWorldCreature* Mate = Wembit.CourtStep > 0.0 || Wembit.CourtSeconds < CourtLasts ? World->FindCreature(Wembit.CourtsId) : nullptr;
		Wembit.CourtStep = Mate ? FMath::FInterpConstantTo(Wembit.CourtStep, Wembit.CourtSeconds < CourtLasts ? 1.0 : 0.0, static_cast<double>(DeltaSeconds), 1.4) : 0.0;
		if (Mate && Mate->Area == Creature.Area)
		{
			// Each comes half of the way.
			const FVector Way = ASimValleyActor::ToUnreal(Mate->Position, 0.0) - ASimValleyActor::ToUnreal(Creature.Position, 0.0);
			const double Closer = FMath::Clamp(0.5 * (Way.Size2D() - 100.0 * CourtApart * Size), 0.0, 40.0);
			Place += Way.GetSafeNormal2D() * (Closer * FMath::SmoothStep(0.0, 1.0, Wembit.CourtStep));
		}
		// Two that hold each other each come half of the way.
		FVector HoldTo = FVector::ZeroVector;
		if (const FWorldCreature* Held = Wembit.HoldsId != SimWorld::NoCreature ? World->FindCreature(Wembit.HoldsId) : nullptr)
		{
			const FVector Way = ASimValleyActor::ToUnreal(Held->Position, 0.0) - ASimValleyActor::ToUnreal(Creature.Position, 0.0);
			// Belly to belly, with a little give.
			const FShownWembit* Other = Shown.Find(Held->Id);
			const auto Front = [](const FShownWembit& One)
			{
				const USimWembitAnim* Its = One.Model ? Cast<USimWembitAnim>(One.Model->GetAnimInstance()) : nullptr;
				return Its ? (Its->Pose.Build->TorsoRound + Its->Pose.Build->TorsoAhead + ChestAhead) * One.Model->GetComponentScale().Z : 0.0;
			};
			const double Apart = Other ? HoldGives * (Front(Wembit) + Front(*Other)) : Way.Size2D();
			HoldTo = Way.GetSafeNormal2D() * FMath::Clamp(0.5 * (Way.Size2D() - Apart), -15.0, 30.0);
		}
		Wembit.HoldStep = FMath::VInterpTo(Wembit.HoldStep, HoldTo, static_cast<double>(DeltaSeconds), 4.0);
		Place += Wembit.HoldStep + Wembit.FetchStep;
		// One that falls asleep at the edge of a bed would lie half in it and half beside it.
		const double Floor = World->GetFloorHeight(Spot.Area, Spot.Position);
		const bool bSleeps = Creature.Creature.IsSleeping() && !Creature.Creature.IsDead();
		const FVector Lies = ASimValleyActor::ToUnreal(Spot.Position, 0.0);
		if (bSleeps && (!Wembit.bWasLying || FVector::Dist2D(Lies, Wembit.SleepsAt) > 1.0))
		{
			const bool bStays = Wembit.bWasLying && !Wembit.BedGoal.IsZero() && FVector::Dist2D(Lies, Wembit.SleepsAt) < 100.0 * BedLiesAt;
			const FVector Lay = Wembit.SleepsAt + Wembit.BedGoal;
			Wembit.SleepsAt = Lies;
			FVector Middle = Lies;
			Valley->FindBedUnder(Lies, Floor, BedFrom, &Middle);
			Wembit.bLiesInBed = Middle != Lies;
			// On its own side of the bed, or on the other half if someone lies there.
			const FVector Out = (Lies + ToBody(Wembit) - Middle).GetClampedToMaxSize2D(100.0 * BedLiesAt);
			const auto IsFree = [&](const FVector& Body)
			{
				for (const TPair<int32, FShownWembit>& Other : Shown)
				{
					if (Other.Key != Creature.Id && Other.Value.bWasLying && Other.Value.Model && FVector::Dist2D(Other.Value.SleepsAt + Other.Value.BedGoal + ToBody(Other.Value), Body) < 100.0 * BedRoom)
					{
						return false;
					}
				}
				return true;
			};
			FVector Goal = FVector::ZeroVector;
			for (int32 Turned = 0; Wembit.bLiesInBed && !bStays && Goal.IsZero() && Turned < 8; ++Turned)
			{
				const FVector Body = Middle + FRotator(0.0, 45.0 * (Turned % 2 == 0 ? Turned / 2 : -(Turned + 1) / 2), 0.0).RotateVector(FVector(Out.X, Out.Y, 0.0).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector) * (Turned == 0 ? Out.Size2D() : 100.0 * BedLiesAt));
				if (IsFree(Body))
				{
					Goal = Body - ToBody(Wembit) - Lies;
				}
			}
			Goal = bStays ? Lay - Lies : Goal;
			Wembit.BedGoal = FVector(Goal.X, Goal.Y, 0.0);
		}
		Wembit.bWasLying = bSleeps;
		Wembit.BedStep = FMath::VInterpConstantTo(Wembit.BedStep, bSleeps ? Wembit.BedGoal : FVector::ZeroVector, static_cast<double>(DeltaSeconds), 40.0);
		Place += Wembit.BedStep;
		Wembit.AsideStep = FMath::VInterpTo(Wembit.AsideStep, bSleeps && Wembit.bLiesInBed ? FVector::ZeroVector : FindWayRound(Wembit, Creature, ASimValleyActor::ToUnreal(Spot.Position, 0.0), Size), static_cast<double>(DeltaSeconds), AsideSpeed);
		Place += Wembit.AsideStep;
		Place.Z += 100.0 * Valley->FindBedUnder(Place, Floor, BedReach * FMath::Max(Size, 0.5));
		double Left = 1.0; // Of its size.
		if (Creature.Creature.IsDead())
		{
			// The world counts in whole seconds.
			const bool bLeaves = Creature.DeadSeconds >= World->GetRules().BodyStaysSeconds - LeavesSeconds;
			Wembit.Sunk = FMath::FInterpConstantTo(Wembit.Sunk, bLeaves ? 1.0 : 0.0, static_cast<double>(DeltaSeconds), 1.2 / LeavesSeconds);
			// Up in a tree house there is nothing to sink into, so it dwindles there.
			const double Gone = FMath::SmoothStep(0.0, 1.0, Wembit.Sunk);
			const bool bRaised = World->GetFloorHeight(Spot.Area, Spot.Position) > RaisedFrom;
			Left = bRaised ? 1.0 - 0.99 * Gone : 1.0;
			Place.Z -= bRaised ? Lying * Lying * 100.0 * LyingLift * Size * Gone : 100.0 * LeavesMetres * Size * Gone;
		}

		// A Snaggle's charge puts it elsewhere at once. On screen it flies there.
		const int64 HurtUntil = Creature.HurtUntilStep[static_cast<std::size_t>(EObjectKind::Critter)];
		if (HurtUntil > Wembit.HurtUntil)
		{
			Wembit.ThrownFrom = Wembit.LastPlace;
			Wembit.ThrownSeconds = 0.0;
		}
		Wembit.HurtUntil = HurtUntil;
		Wembit.ThrownSeconds += DeltaSeconds;
		if (Wembit.ThrownSeconds < ThrowSeconds)
		{
			const double Way = Wembit.ThrownSeconds / ThrowSeconds;
			Place = FMath::Lerp(Wembit.ThrownFrom, Place, Way);
			Place.Z += 100.0 * ThrowHeight * FMath::Sin(UE_DOUBLE_PI * Way);
		}

		if (DeltaSeconds > 0.0f)
		{
			const double Most = TurnFastest * DeltaSeconds;
			const double Facing = ASimValleyActor::ToYaw(Spot.Facing);
			TurnAside(Wembit, Creature, Facing);
			// With its hands on a thing on the ground it stays turned to that.
			const FVector ToThing = Wembit.FetchAt - Place;
			const bool bAtThing = (Wembit.WorksAct >= 0 || (Wembit.PutsId != SimWorld::NoObject ? Wembit.FetchSeconds < LetsGoAt : Wembit.InHandsId != SimWorld::NoObject && Wembit.FetchSeconds < LiftsUntil)) && ToThing.Size2D() > 8.0;
			const double ToTurn = FMath::FindDeltaAngleDegrees(Wembit.Yaw, bAtThing ? ToThing.Rotation().Yaw : Facing + Wembit.TurnedAside);
			// It gets going and comes to rest softly, except in a chase or in fear.
			const bool bQuick = Creature.PlaysWithId != SimWorld::NoCreature || Creature.Creature.GetChemistry().GetDrive(EDrive::Fear) >= 0.4;
			Wembit.TurnRate = FMath::FInterpTo(Wembit.TurnRate, FMath::Clamp(9.0 * ToTurn, -TurnFastest, TurnFastest), static_cast<double>(DeltaSeconds), TurnGetsGoing);
			const double Soft = Wembit.TurnRate * DeltaSeconds;
			const double Turned = bLying ? 0.0 : bQuick ? FMath::Clamp(ToTurn * FMath::Min(1.0, 12.0 * DeltaSeconds), -Most, Most)
				: FMath::Clamp(Soft, FMath::Min(0.0, ToTurn), FMath::Max(0.0, ToTurn));
			Wembit.ToTurn = bLying || bQuick ? 0.0 : ToTurn - Turned;
			Wembit.Yaw = FRotator::NormalizeAxis(Wembit.Yaw + Turned);
			if (Creature.CarryingId != SimWorld::NoObject)
			{
				Valley->TurnThing(Creature.CarryingId, Turned);
			}
			Wembit.TurnSpeed = FMath::FInterpTo(Wembit.TurnSpeed, Turned / DeltaSeconds, static_cast<double>(DeltaSeconds), 12.0);
			// Carried or put elsewhere is not walking.
			const double Walked = FVector::Dist2D(Place, Wembit.LastPlace) / 100.0;
			const double Now = FMath::Max(Walked, FMath::DegreesToRadians(FMath::Abs(Turned)) * FeetApart * Scale) / DeltaSeconds;
			Wembit.Speed = FMath::FInterpTo(Wembit.Speed, Now > 10.0 ? 0.0 : Now, static_cast<double>(DeltaSeconds), 16.0);
		}
		Wembit.LastPlace = Place;

		// Lying down turns it about the way it faces, before the model's own turn.
		// On a ramp it lies along the slope. Unreal's Y runs south.
		FQuat Slope = FQuat::Identity;
		if (Lying > 0.0 && Spot.Area >= 0 && Spot.Area < World->GetAreaCount())
		{
			const FAreaSetup& Ground = World->GetArea(Spot.Area).Setup;
			const FVector Upward = FVector(-Ground.RiseEast, Ground.RiseNorth, 1.0).GetSafeNormal();
			Slope = FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(FVector::UpVector, Upward), Lying);
		}
		const FQuat Turn = Slope * FRotator(0.0, Wembit.Yaw, 0.0).Quaternion()
			* FRotator(0.0, 0.0, Lying * LyingRoll).Quaternion()
			* FRotator(0.0, ModelYaw, 0.0).Quaternion();
		Wembit.Model->SetWorldTransform(FTransform(Turn, Place, FVector(Scale * Left)));
		EWembitMood Mood = MoodOf(Creature, World->GetStepCount());
		if (Wembit.CourtSeconds < CourtLasts && Mood != EWembitMood::Asleep && Mood != EWembitMood::Scared)
		{
			Mood = EWembitMood::Happy;
		}
		else if (Wembit.ScoldsId >= 0)
		{
			Mood = EWembitMood::Cross;
		}
		else if (Wembit.MournsId != SimWorld::NoCreature)
		{
			Mood = EWembitMood::Sad;
		}
		else if (Wembit.WatchesId >= 0 && (Mood == EWembitMood::Calm || Mood == EWembitMood::Bored))
		{
			Mood = EWembitMood::Curious;
		}
		else if ((Wembit.bFond || Wembit.WoosId != SimWorld::NoCreature || (Wembit.bWaves && Wembit.GreetSeconds < GreetLasts) || Creature.PlaysWithId != SimWorld::NoCreature) && Mood != EWembitMood::Asleep && Mood != EWembitMood::Cross)
		{
			Mood = EWembitMood::Happy;
		}
		ShowMoves(Wembit, Creature, Mood, Scale, DeltaSeconds);
		ShowActs(Wembit, Creature, DeltaSeconds);
		ShowTouches(Wembit, Creature, DeltaSeconds);
		ShowIdling(Wembit, Creature, Wembit.Mood, DeltaSeconds); // The mood on its face, which does not flicker.
		ShowEyesAndBreath(Wembit, Creature, DeltaSeconds);
		if (USimWembitAnim* Anim = Cast<USimWembitAnim>(Wembit.Model->GetAnimInstance()))
		{
			Anim->Pose.Sit = Sit;
			Anim->Pose.Curl = Lying * FMath::Lerp(1.0, DeadCurl, Wembit.Dead);
			PlaceFeet(Wembit, DeltaSeconds);
			SwingSoftParts(Wembit, DeltaSeconds);
		}
	}

	for (auto It = Shown.CreateIterator(); It; ++It)
	{
		if (!It.Value().bSeen)
		{
			if (It.Value().Model)
			{
				if (It.Value().Fur)
				{
					It.Value().Fur->DestroyComponent();
				}
				It.Value().Model->DestroyComponent();
			}
			It.RemoveCurrent();
		}
	}
}
