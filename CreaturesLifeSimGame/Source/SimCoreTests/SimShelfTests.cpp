// The player's worlds on disk (scope doc, Step 1: Saving; Step 10: Worlds).

#include "SimTest.h"
#include "SimPlay.h"
#include "SimShelf.h"
#include "SimWorldKit.h"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <vector>

namespace
{
	namespace fs = std::filesystem;

	// A folder of its own for one test, gone when the test is over.
	struct FTestFolder
	{
		fs::path Path;

		explicit FTestFolder(const char* Name)
		{
			const auto Now = std::chrono::steady_clock::now().time_since_epoch().count();
			Path = fs::temp_directory_path() / (std::string("wembit-shelf-") + Name + "-" + std::to_string(Now));
		}

		~FTestFolder()
		{
			std::error_code Error;
			fs::remove_all(Path, Error);
		}

		std::string Text() const
		{
			const std::u8string Raw = Path.u8string();
			return std::string(Raw.begin(), Raw.end());
		}

		fs::path File(const char* Name) const { return Path / Name; }

		int Count() const
		{
			int Files = 0;
			std::error_code Error;
			for (fs::directory_iterator At(Path, Error), Last; !Error && At != Last; At.increment(Error))
			{
				++Files;
			}
			return Files;
		}
	};

	void BuildSmallWorld(FWorld& World)
	{
		const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
		World.AddCreature(SimGenome::MakeStarter(0), ESex::Female, Valley.Cradle, FVec2{0.0, 0.0});
		World.AddCreature(SimGenome::MakeStarter(1), ESex::Male, Valley.Cradle, FVec2{1.0, 0.0});
	}

	void Steps(FWorld& World, int Count)
	{
		for (int Step = 0; Step < Count; ++Step)
		{
			World.Step();
		}
	}

	std::vector<std::uint8_t> BytesOf(const FWorld& World)
	{
		std::vector<std::uint8_t> Bytes;
		World.Save(Bytes);
		return Bytes;
	}

	// Changes one byte near the end of a file.
	void Spoil(const fs::path& File)
	{
		std::fstream Stream(File, std::ios::binary | std::ios::in | std::ios::out);
		Stream.seekg(-40, std::ios::end);
		const char Was = static_cast<char>(Stream.get());
		Stream.seekp(-40, std::ios::end);
		Stream.put(static_cast<char>(Was ^ 0x55));
	}

	void CutTo(const fs::path& File, std::uintmax_t Size)
	{
		std::error_code Error;
		fs::resize_file(File, Size, Error);
		SIM_CHECK(!Error);
	}
}

SIM_TEST(Shelf_KeepsSeveralWorldsEachWithItsOwnSave)
{
	const FTestFolder Folder("several");
	FWorldShelf Shelf(Folder.Text());
	SIM_CHECK(Shelf.List().empty());   // There is no folder yet.

	FWorld First(1);
	FWorld Second(2);
	BuildSmallWorld(First);
	BuildSmallWorld(Second);
	Steps(First, 100);
	int FirstId = 0;
	int SecondId = 0;
	SIM_CHECK(Shelf.Add("The Hollow", First, FirstId) == EShelfResult::Ok);
	SIM_CHECK(Shelf.Add("  ", Second, SecondId) == EShelfResult::Ok);
	SIM_CHECK(FirstId != 0 && SecondId != 0 && FirstId != SecondId);

	Steps(First, 72000 / 2 - 100);
	SIM_CHECK(Shelf.Save(FirstId, First) == EShelfResult::Ok);

	const std::vector<FWorldCard> Cards = Shelf.List();
	SIM_CHECK(Cards.size() == 2);
	SIM_CHECK(Cards[0].Name == "The Hollow" && Cards[0].HoursPlayed == 0.5 && Cards[0].Living == 2 && !Cards[0].bBroken);
	SIM_CHECK(Cards[1].Name == "World 2" && Cards[1].Steps == 0);

	// A second shelf on the same folder, as after a restart.
	FWorldShelf Again(Folder.Text());
	FWorld Loaded;
	SIM_CHECK(Again.Load(FirstId, Loaded) == EShelfResult::Ok);
	SIM_CHECK(BytesOf(Loaded) == BytesOf(First));
	SIM_CHECK(Again.Load(99, Loaded) == EShelfResult::NoSuchWorld);
	SIM_CHECK(Again.Save(99, First) == EShelfResult::NoSuchWorld);
}

SIM_TEST(Shelf_ASaveNeverGoesBack)
{
	const FTestFolder Folder("forward");
	FWorldShelf Shelf(Folder.Text());
	FWorld World(3);
	BuildSmallWorld(World);
	Steps(World, 200);
	int Id = 0;
	SIM_CHECK(Shelf.Add("One", World, Id) == EShelfResult::Ok);

	FWorld Earlier;
	SIM_CHECK(Shelf.Load(Id, Earlier) == EShelfResult::Ok);
	Steps(World, 200);
	SIM_CHECK(Shelf.Save(Id, World) == EShelfResult::Ok);
	SIM_CHECK(Shelf.Save(Id, Earlier) == EShelfResult::WouldGoBack);

	FWorld Loaded;
	SIM_CHECK(Shelf.Load(Id, Loaded) == EShelfResult::Ok);
	SIM_CHECK(Loaded.GetStepCount() == 400);
	// The same moment twice is no step back: quitting straight after a save.
	SIM_CHECK(Shelf.Save(Id, World) == EShelfResult::Ok);
}

SIM_TEST(Shelf_ACrashInTheMiddleOfASaveCostsNoWorld)
{
	const FTestFolder Folder("crash");
	FWorldShelf Shelf(Folder.Text());
	FWorld World(4);
	BuildSmallWorld(World);
	int Id = 0;
	SIM_CHECK(Shelf.Add("One", World, Id) == EShelfResult::Ok);
	Steps(World, 100);
	SIM_CHECK(Shelf.Save(Id, World) == EShelfResult::Ok);
	const fs::path Now = Folder.File("world-1.world");
	const fs::path New = Folder.File("world-1.world.new");
	SIM_CHECK(fs::exists(Now) && fs::exists(Folder.File("world-1.world.old")) && !fs::exists(New));

	FWorld Loaded;
	FWorldCard Card;
	// It stopped while writing: half a new file lies beside the good one.
	fs::copy_file(Now, New);
	CutTo(New, 500);
	SIM_CHECK(Shelf.Load(Id, Loaded) == EShelfResult::Ok && Loaded.GetStepCount() == 100);

	// It stopped between the two renames: only the new file has the latest.
	fs::remove(New);
	fs::rename(Now, New);
	SIM_CHECK(Shelf.Find(Id, Card) && Card.Steps == 100);
	SIM_CHECK(Shelf.Load(Id, Loaded) == EShelfResult::Ok && Loaded.GetStepCount() == 100);

	// The next save clears up.
	Steps(World, 100);
	SIM_CHECK(Shelf.Save(Id, World) == EShelfResult::Ok);
	SIM_CHECK(!fs::exists(New) && Shelf.List().size() == 1);
	SIM_CHECK(Shelf.Load(Id, Loaded) == EShelfResult::Ok && Loaded.GetStepCount() == 200);

	// The newest is damaged: the one before it is read.
	Steps(World, 100);
	SIM_CHECK(Shelf.Save(Id, World) == EShelfResult::Ok);
	Spoil(Now);
	SIM_CHECK(Shelf.Load(Id, Loaded) == EShelfResult::Ok && Loaded.GetStepCount() == 200);

	// Both are: it says so, and changes nothing.
	Spoil(Folder.File("world-1.world.old"));
	FWorld Untouched(5);
	SIM_CHECK(Shelf.Load(Id, Untouched) == EShelfResult::Broken && Untouched.GetSeed() == 5);
}

SIM_TEST(Shelf_ABrokenWorldIsStillListed)
{
	const FTestFolder Folder("broken");
	FWorldShelf Shelf(Folder.Text());
	FWorld World(6);
	BuildSmallWorld(World);
	int Id = 0;
	SIM_CHECK(Shelf.Add("One", World, Id) == EShelfResult::Ok);
	CutTo(Folder.File("world-1.world"), 10);
	std::ofstream(Folder.File("notes.txt")) << "not a world";
	std::ofstream(Folder.File("world-x.world")) << "not a world either";
	const std::vector<FWorldCard> Cards = Shelf.List();
	SIM_CHECK(Cards.size() == 1 && Cards[0].bBroken && Cards[0].Id == Id);
	SIM_CHECK(Shelf.Load(Id, World) == EShelfResult::Broken);
	SIM_CHECK(!Shelf.Rename(Id, "Two"));

	// A new world does not take its number.
	int Other = 0;
	SIM_CHECK(Shelf.Add("Two", World, Other) == EShelfResult::Ok && Other != Id);
	SIM_CHECK(Shelf.Remove(Id) && Shelf.List().size() == 1);
}

SIM_TEST(Shelf_ASaveFromALaterGameIsLeftAlone)
{
	const FTestFolder Folder("later");
	FWorldShelf Shelf(Folder.Text());
	FWorld World(7);
	BuildSmallWorld(World);
	int Id = 0;
	SIM_CHECK(Shelf.Add("One", World, Id) == EShelfResult::Ok);
	Steps(World, 10);
	SIM_CHECK(Shelf.Save(Id, World) == EShelfResult::Ok);
	// The number of the save's format stands eight bytes into the world, after the card.
	{
		std::ifstream In(Folder.File("world-1.world"), std::ios::binary);
		std::vector<char> Bytes((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());
		In.close();
		const std::string All(Bytes.begin(), Bytes.end());
		const std::size_t At = All.find("WEMBSAVE");
		SIM_CHECK(At != std::string::npos);
		Bytes[At + 8] = 99;
		std::ofstream Out(Folder.File("world-1.world"), std::ios::binary | std::ios::trunc);
		Out.write(Bytes.data(), static_cast<std::streamsize>(Bytes.size()));
	}
	// The older copy would load, and must not: the player would lose what came after it.
	FWorld Loaded;
	SIM_CHECK(Shelf.Load(Id, Loaded) == EShelfResult::NewerGame);
}

SIM_TEST(Shelf_NamesAreTidiedAndCanBeChanged)
{
	const FTestFolder Folder("names \xC3\xA9");   // A folder with an accent and a space in it.
	FWorldShelf Shelf(Folder.Text());
	FWorld World(8);
	BuildSmallWorld(World);
	int Id = 0;
	std::string Long;
	for (int Letter = 0; Letter < 50; ++Letter)
	{
		Long += "\xC3\xA9";   // Two bytes each. 63 bytes would cut one in half.
	}
	SIM_CHECK(Shelf.Add(Long, World, Id) == EShelfResult::Ok);
	FWorldCard Card;
	SIM_CHECK(Shelf.Find(Id, Card) && Card.Name.size() == 62);
	SIM_CHECK(Shelf.Rename(Id, " Mossy\n Bank "));
	SIM_CHECK(Shelf.Find(Id, Card) && Card.Name == "Mossy Bank");
	FWorld Loaded;
	SIM_CHECK(Shelf.Load(Id, Loaded) == EShelfResult::Ok && BytesOf(Loaded) == BytesOf(World));
	SIM_CHECK(!Shelf.Rename(44, "None"));

	SIM_CHECK(Shelf.Remove(Id) && Folder.Count() == 0);
	SIM_CHECK(!Shelf.Remove(Id));
}

SIM_TEST(Shelf_SaysWhenItCannotWrite)
{
	const FTestFolder Folder("blocked");
	fs::create_directories(Folder.Path);
	std::ofstream(Folder.File("file")) << "a file, where the shelf wants a folder";
	FWorldShelf Shelf(Folder.Text() + "/file");
	FWorld World(9);
	int Id = 5;
	SIM_CHECK(Shelf.Add("One", World, Id) == EShelfResult::CannotWrite && Id == 0);
	SIM_CHECK(Shelf.List().empty());
}

SIM_TEST(Play_SavesComeDueWithPlayAndNotWithPause)
{
	const FTestFolder Folder("due");
	FWorldShelf Shelf(Folder.Text());
	FWorld World(10);
	BuildSmallWorld(World);
	FPlaySession Session(World);
	int Id = 0;
	SIM_CHECK(Shelf.Add("One", World, Id) == EShelfResult::Ok);
	int Saves = 0;
	// Twelve minutes of play, with an hour's pause in the middle.
	for (int Second = 0; Second < 720 + 3600; ++Second)
	{
		Session.SetPaused(Second >= 360 && Second < 360 + 3600);
		for (int Shown = 0; Shown < 20; ++Shown)
		{
			Session.Advance(0.05);
		}
		if (Session.IsSaveDue() && Shelf.Save(Id, World) == EShelfResult::Ok)
		{
			Session.NoteSaved();
			++Saves;
		}
	}
	SIM_CHECK(Saves == 2);
}

SIM_TEST(Play_AWorldSavedWithAFullHandComesBackWithAnEmptyOne)
{
	FWorld World(11);
	const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
	const SimWorldKit::FStandardTypes Types = SimWorldKit::AddStandardTypes(World);
	const int Toy = World.AddObject(Types.Toy, Valley.Cradle, FVec2{2.0, 2.0});
	World.MoveHand(Valley.Cradle, FVec2{2.0, 2.0});
	SIM_CHECK(World.PickUp(Toy));
	const std::vector<std::uint8_t> Bytes = BytesOf(World);
	FWorld Loaded;
	SIM_CHECK(Loaded.Load(Bytes.data(), Bytes.size()) == ELoadResult::Ok);
	SIM_CHECK(Loaded.GetHand().CarryingId == Toy);
	const FPlaySession Session(Loaded);
	SIM_CHECK(Loaded.GetHand().CarryingId == SimWorld::NoObject);
	SIM_CHECK(!Loaded.FindObject(Toy)->bInHand);
}

SIM_TEST(World_TheLimitOnCreaturesCanBeChangedInPlay)
{
	FWorld World(12);
	const SimWorldKit::FTestValley Valley = SimWorldKit::BuildTestValley(World);
	const int Starters[3] = {0, 1, 2};
	SimPlay::LayFirstEggs(World, Valley.Cradle, FVec2{0.0, 0.0}, Starters, 3);
	World.SetMaxCreatures(1);
	Steps(World, 20 * 180);
	SIM_CHECK(World.GetLivingCreatureCount() == 1 && World.GetEggCount() == 2);
	World.SetMaxCreatures(0);
	Steps(World, 40);
	SIM_CHECK(World.GetLivingCreatureCount() == 3 && World.GetEggCount() == 0);
	World.SetMaxCreatures(-3);
	SIM_CHECK(World.GetRules().MaxCreatures == 0);
}
