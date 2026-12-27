#include "SimShelf.h"

#include "SimClock.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <system_error>

namespace
{
	namespace fs = std::filesystem;

	// A world's file: this card, then the world as FWorld::Save writes it.
	// The card has its own sum, so it can be trusted without reading the rest.
	constexpr std::uint8_t CardMagic[8] = {'W', 'E', 'M', 'B', 'C', 'A', 'R', 'D'};
	constexpr std::uint32_t CardVersion = 1;
	constexpr std::size_t NameSize = static_cast<std::size_t>(FWorldShelf::MaxNameBytes) + 1;
	constexpr std::size_t CardSize = 8 + 4 + 4 + NameSize + 8 + 4 + 4 + 8;
	using FCardBytes = std::array<std::uint8_t, CardSize>;

	constexpr const char* Ending = ".world";
	constexpr const char* NewEnding = ".world.new";
	constexpr const char* OldEnding = ".world.old";

	std::uint64_t SumOf(const std::uint8_t* Data, std::size_t Size)
	{
		std::uint64_t Sum = 1469598103934665603ULL;
		for (std::size_t At = 0; At < Size; ++At)
		{
			Sum = (Sum ^ Data[At]) * 1099511628211ULL;
		}
		return Sum;
	}

	fs::path PathOf(const std::string& Folder)
	{
		return fs::path(std::u8string(Folder.begin(), Folder.end()));
	}

	fs::path FileOf(const std::string& Folder, int Id, const char* End)
	{
		return PathOf(Folder) / fs::path("world-" + std::to_string(Id) + End);
	}

	// The number in a file name of ours, whichever of the three endings it has. 0 if it is not one.
	int IdOf(const fs::path& File)
	{
		const std::u8string Raw = File.filename().u8string();
		const std::string Name(Raw.begin(), Raw.end());
		const std::string Start = "world-";
		if (Name.compare(0, Start.size(), Start) != 0)
		{
			return 0;
		}
		std::size_t At = Start.size();
		int Id = 0;
		while (At < Name.size() && Name[At] >= '0' && Name[At] <= '9' && Id < 100000000)
		{
			Id = Id * 10 + (Name[At] - '0');
			++At;
		}
		const std::string End = Name.substr(At);
		return End == Ending || End == NewEnding || End == OldEnding ? Id : 0;
	}

	// Cut to fit, never in the middle of a letter, with no line breaks or the like.
	std::string TidyName(const std::string& Name, int Id)
	{
		std::string Tidy;
		for (const char Letter : Name)
		{
			const unsigned char Byte = static_cast<unsigned char>(Letter);
			if (Byte >= 32 && Byte != 127)
			{
				Tidy.push_back(Letter);
			}
		}
		std::size_t Length = std::min(Tidy.size(), NameSize - 1);
		while (Length > 0 && Length < Tidy.size() && (static_cast<unsigned char>(Tidy[Length]) & 0xC0) == 0x80)
		{
			--Length;
		}
		Tidy.resize(Length);
		const std::size_t First = Tidy.find_first_not_of(' ');
		if (First == std::string::npos)
		{
			return "World " + std::to_string(Id);
		}
		return Tidy.substr(First, Tidy.find_last_not_of(' ') - First + 1);
	}

	FCardBytes WriteCard(const FWorldCard& Card)
	{
		FCardBytes Out{};
		std::uint8_t* At = Out.data();
		const auto Put = [&At](const void* From, std::size_t Size)
		{
			std::memcpy(At, From, Size);
			At += Size;
		};
		std::array<char, NameSize> Name{};
		std::memcpy(Name.data(), Card.Name.data(), std::min(Card.Name.size(), NameSize - 1));
		const std::uint32_t Spare = 0;
		const std::int32_t Living = Card.Living;
		const std::int32_t Eggs = Card.Eggs;
		Put(CardMagic, sizeof(CardMagic));
		Put(&CardVersion, sizeof(CardVersion));
		Put(&Spare, sizeof(Spare));
		Put(Name.data(), Name.size());
		Put(&Card.Steps, sizeof(Card.Steps));
		Put(&Living, sizeof(Living));
		Put(&Eggs, sizeof(Eggs));
		const std::uint64_t Sum = SumOf(Out.data(), CardSize - sizeof(std::uint64_t));
		Put(&Sum, sizeof(Sum));
		return Out;
	}

	bool ReadCard(const FCardBytes& Bytes, int Id, FWorldCard& Out)
	{
		std::uint64_t Sum = 0;
		std::memcpy(&Sum, Bytes.data() + CardSize - sizeof(Sum), sizeof(Sum));
		if (std::memcmp(Bytes.data(), CardMagic, sizeof(CardMagic)) != 0 || Sum != SumOf(Bytes.data(), CardSize - sizeof(Sum)))
		{
			return false;
		}
		const std::uint8_t* At = Bytes.data() + 16;
		std::array<char, NameSize> Name{};
		std::memcpy(Name.data(), At, NameSize - 1);
		std::int32_t Living = 0;
		std::int32_t Eggs = 0;
		std::memcpy(&Out.Steps, At + NameSize, 8);
		std::memcpy(&Living, At + NameSize + 8, 4);
		std::memcpy(&Eggs, At + NameSize + 12, 4);
		Out.Id = Id;
		Out.Name = Name.data();
		Out.Living = Living;
		Out.Eggs = Eggs;
		Out.HoursPlayed = static_cast<double>(Out.Steps) / (3600.0 * FSimClock::StepsPerSecond);
		Out.bBroken = false;
		return true;
	}

	bool ReadCardOf(const fs::path& File, int Id, FWorldCard& Out)
	{
		std::ifstream In(File, std::ios::binary);
		FCardBytes Bytes{};
		return In.read(reinterpret_cast<char*>(Bytes.data()), static_cast<std::streamsize>(CardSize)) && ReadCard(Bytes, Id, Out);
	}

	bool ReadAll(const fs::path& File, std::vector<std::uint8_t>& Out)
	{
		std::error_code Error;
		const std::uintmax_t Size = fs::file_size(File, Error);
		if (Error)
		{
			return false;
		}
		Out.resize(static_cast<std::size_t>(Size));
		std::ifstream In(File, std::ios::binary);
		return Size == 0 || In.read(reinterpret_cast<char*>(Out.data()), static_cast<std::streamsize>(Size));
	}

	// Writes the file beside the old one, then puts it in its place.
	bool PutFile(const std::string& Folder, int Id, const FCardBytes& Card, const std::uint8_t* World, std::size_t WorldSize)
	{
		std::error_code Error;
		fs::create_directories(PathOf(Folder), Error);
		const fs::path New = FileOf(Folder, Id, NewEnding);
		const fs::path Now = FileOf(Folder, Id, Ending);
		const fs::path Old = FileOf(Folder, Id, OldEnding);
		{
			std::ofstream Out(New, std::ios::binary | std::ios::trunc);
			Out.write(reinterpret_cast<const char*>(Card.data()), static_cast<std::streamsize>(CardSize));
			Out.write(reinterpret_cast<const char*>(World), static_cast<std::streamsize>(WorldSize));
			Out.close();
			if (!Out)
			{
				fs::remove(New, Error);
				return false;
			}
		}
		if (fs::exists(Now, Error))
		{
			// Renaming over a file replaces it.
			fs::rename(Now, Old, Error);
			if (Error)
			{
				fs::remove(New, Error);
				return false;
			}
		}
		fs::rename(New, Now, Error);
		return !Error;
	}

	// The world's files, the best to read first. The new one counts before the
	// old one: it is there alone only if the game stopped between the two renames.
	constexpr const char* const ReadOrder[] = {Ending, NewEnding, OldEnding};
}

FWorldShelf::FWorldShelf(const std::string& InFolder)
	: Folder(InFolder)
{
}

std::vector<FWorldCard> FWorldShelf::List() const
{
	std::vector<int> Ids;
	std::error_code Error;
	for (fs::directory_iterator At(PathOf(Folder), Error), Last; !Error && At != Last; At.increment(Error))
	{
		const int Id = IdOf(At->path());
		if (Id > 0)
		{
			Ids.push_back(Id);
		}
	}
	std::sort(Ids.begin(), Ids.end());
	Ids.erase(std::unique(Ids.begin(), Ids.end()), Ids.end());

	std::vector<FWorldCard> Cards;
	for (const int Id : Ids)
	{
		FWorldCard Card;
		if (Find(Id, Card))
		{
			Cards.push_back(Card);
		}
	}
	return Cards;
}

bool FWorldShelf::Find(int Id, FWorldCard& Out) const
{
	bool bAny = false;
	for (const char* End : ReadOrder)
	{
		const fs::path File = FileOf(Folder, Id, End);
		std::error_code Error;
		if (fs::exists(File, Error))
		{
			bAny = true;
			if (ReadCardOf(File, Id, Out))
			{
				return true;
			}
		}
	}
	if (bAny)
	{
		Out = FWorldCard();
		Out.Id = Id;
		Out.Name = TidyName(std::string(), Id);
		Out.bBroken = true;
	}
	return bAny;
}

EShelfResult FWorldShelf::Add(const std::string& Name, const FWorld& World, int& OutId)
{
	OutId = 0;
	int Id = 1;
	for (const FWorldCard& Card : List())
	{
		Id = std::max(Id, Card.Id + 1);
	}
	FWorldCard Card;
	Card.Name = TidyName(Name, Id);
	Card.Steps = World.GetStepCount();
	Card.Living = World.GetLivingCreatureCount();
	Card.Eggs = World.GetEggCount();
	std::vector<std::uint8_t> Bytes;
	World.Save(Bytes);
	if (!PutFile(Folder, Id, WriteCard(Card), Bytes.data(), Bytes.size()))
	{
		return EShelfResult::CannotWrite;
	}
	OutId = Id;
	return EShelfResult::Ok;
}

EShelfResult FWorldShelf::Save(int Id, const FWorld& World)
{
	FWorldCard Card;
	if (!Find(Id, Card))
	{
		return EShelfResult::NoSuchWorld;
	}
	if (Card.Steps > World.GetStepCount())
	{
		return EShelfResult::WouldGoBack;
	}
	Card.Steps = World.GetStepCount();
	Card.Living = World.GetLivingCreatureCount();
	Card.Eggs = World.GetEggCount();
	std::vector<std::uint8_t> Bytes;
	World.Save(Bytes);
	return PutFile(Folder, Id, WriteCard(Card), Bytes.data(), Bytes.size()) ? EShelfResult::Ok : EShelfResult::CannotWrite;
}

EShelfResult FWorldShelf::Load(int Id, FWorld& Out) const
{
	EShelfResult Result = EShelfResult::NoSuchWorld;
	std::vector<std::uint8_t> Bytes;
	for (const char* End : ReadOrder)
	{
		const fs::path File = FileOf(Folder, Id, End);
		std::error_code Error;
		if (!fs::exists(File, Error))
		{
			continue;
		}
		Result = EShelfResult::Broken;
		if (!ReadAll(File, Bytes) || Bytes.size() < CardSize)
		{
			continue;
		}
		const ELoadResult Read = Out.Load(Bytes.data() + CardSize, Bytes.size() - CardSize);
		if (Read == ELoadResult::Ok)
		{
			return EShelfResult::Ok;
		}
		if (Read == ELoadResult::WrongBuild || Read == ELoadResult::WrongVersion)
		{
			// Not broken: an older copy must not quietly take its place.
			return EShelfResult::NewerGame;
		}
	}
	return Result;
}

bool FWorldShelf::Rename(int Id, const std::string& Name)
{
	FWorldCard Card;
	if (!Find(Id, Card) || Card.bBroken)
	{
		return false;
	}
	for (const char* End : ReadOrder)
	{
		std::vector<std::uint8_t> Bytes;
		if (ReadCardOf(FileOf(Folder, Id, End), Id, Card) && ReadAll(FileOf(Folder, Id, End), Bytes) && Bytes.size() >= CardSize)
		{
			Card.Name = TidyName(Name, Id);
			return PutFile(Folder, Id, WriteCard(Card), Bytes.data() + CardSize, Bytes.size() - CardSize);
		}
	}
	return false;
}

bool FWorldShelf::Remove(int Id)
{
	bool bRemoved = false;
	// The one in use goes last, so that a removal cut short leaves the world as it was and not an older one.
	for (const char* End : {OldEnding, NewEnding, Ending})
	{
		std::error_code Error;
		bRemoved = fs::remove(FileOf(Folder, Id, End), Error) || bRemoved;
	}
	return bRemoved;
}
