// Saving a world to bytes and reading it back.
//
// Everything the simulation keeps is plain numbers in fixed-size structures,
// so a save is those structures written out as they stand, each list with its
// length in front. That makes a loaded world exact: it carries on step for
// step as the saved one would have.
//
// The price is that a save belongs to the build that wrote it. If a later
// build adds a number to a creature, an old save no longer fits, and Load
// says so instead of guessing. A save format that outlives such changes is
// worth writing once the structures have settled.

#include "SimWorld.h"

#include <cstring>
#include <type_traits>

namespace
{
	constexpr char Magic[8] = {'W', 'E', 'M', 'B', 'S', 'A', 'V', 'E'};
	constexpr std::uint32_t FormatVersion = 1;

	// A fingerprint of how this build lays its structures out.
	std::uint64_t LayoutMark()
	{
		const std::size_t Sizes[] = {
			sizeof(FWorldRules), sizeof(FArea), sizeof(FAreaLink), sizeof(FObjectType), sizeof(FWorldObject),
			sizeof(FWorldCreature), sizeof(FWorldEgg), sizeof(FLifeRecord), sizeof(FWorldHand), sizeof(FUtterance),
			sizeof(FWorldEvent), sizeof(FWorldHourSample),
			sizeof(FSimRandom), sizeof(double), sizeof(std::size_t)};
		std::uint64_t Mark = 1469598103934665603ULL;
		for (const std::size_t Size : Sizes)
		{
			Mark = (Mark ^ static_cast<std::uint64_t>(Size)) * 1099511628211ULL;
		}
		// Which end of a number comes first in memory.
		const std::uint32_t One = 1;
		unsigned char FirstByte = 0;
		std::memcpy(&FirstByte, &One, 1);
		return (Mark ^ FirstByte) * 1099511628211ULL;
	}

	std::uint64_t Checksum(const std::uint8_t* Data, std::size_t Size)
	{
		std::uint64_t Sum = 1469598103934665603ULL;
		for (std::size_t At = 0; At < Size; ++At)
		{
			Sum = (Sum ^ Data[At]) * 1099511628211ULL;
		}
		return Sum;
	}

	struct FHeader
	{
		char Magic[8];
		std::uint32_t Version;
		std::uint32_t Spare;
		std::uint64_t Layout;
		std::uint64_t PayloadSize;
		std::uint64_t PayloadSum;
	};

	class FWriter
	{
	public:
		explicit FWriter(std::vector<std::uint8_t>& InOut)
			: Out(InOut)
		{
		}

		template <typename T>
		void Put(const T& Value)
		{
			static_assert(std::is_trivially_copyable_v<T>, "Only plain data can be saved this way.");
			const std::size_t At = Out.size();
			Out.resize(At + sizeof(T));
			std::memcpy(Out.data() + At, &Value, sizeof(T));
		}

		template <typename T>
		void PutList(const std::vector<T>& List)
		{
			static_assert(std::is_trivially_copyable_v<T>, "Only plain data can be saved this way.");
			Put(static_cast<std::uint64_t>(List.size()));
			if (!List.empty())
			{
				const std::size_t At = Out.size();
				Out.resize(At + List.size() * sizeof(T));
				std::memcpy(Out.data() + At, List.data(), List.size() * sizeof(T));
			}
		}

	private:
		std::vector<std::uint8_t>& Out;
	};

	class FReader
	{
	public:
		FReader(const std::uint8_t* InData, std::size_t InSize)
			: Data(InData)
			, Size(InSize)
		{
		}

		template <typename T>
		bool Get(T& Value)
		{
			static_assert(std::is_trivially_copyable_v<T>, "Only plain data can be read this way.");
			if (Size - At < sizeof(T))
			{
				return false;
			}
			std::memcpy(&Value, Data + At, sizeof(T));
			At += sizeof(T);
			return true;
		}

		template <typename T>
		bool GetList(std::vector<T>& List)
		{
			static_assert(std::is_trivially_copyable_v<T>, "Only plain data can be read this way.");
			std::uint64_t Count = 0;
			if (!Get(Count) || Count > (Size - At) / sizeof(T))
			{
				return false;
			}
			List.clear();
			List.reserve(static_cast<std::size_t>(Count));
			for (std::uint64_t Index = 0; Index < Count; ++Index)
			{
				// One at a time, so a type with no default value can be read too.
				alignas(T) unsigned char Raw[sizeof(T)];
				std::memcpy(Raw, Data + At, sizeof(T));
				At += sizeof(T);
				List.push_back(*reinterpret_cast<const T*>(Raw));
			}
			return true;
		}

		bool AtEnd() const
		{
			return At == Size;
		}

	private:
		const std::uint8_t* Data;
		std::size_t Size;
		std::size_t At = 0;
	};
}

void FWorld::Save(std::vector<std::uint8_t>& Out) const
{
	Out.clear();
	Out.resize(sizeof(FHeader));

	FWriter Writer(Out);
	Writer.Put(Seed);
	Writer.Put(Rules);
	Writer.Put(Random);
	Writer.Put(StepCount);
	Writer.Put(Daylight);
	Writer.Put(NextObjectId);
	Writer.Put(NextCreatureId);
	Writer.Put(StepsUntilSecond);
	Writer.Put(EggTypeIndex);
	Writer.Put(Hand);
	Writer.PutList(Areas);
	Writer.PutList(Links);
	Writer.PutList(Types);
	Writer.PutList(Objects);
	Writer.PutList(NewObjects);
	Writer.PutList(Creatures);
	Writer.PutList(Eggs);
	Writer.PutList(Records);
	Writer.PutList(Utterances);
	Writer.PutList(SaidBack);
	Writer.PutList(Events);
	Writer.Put(NextEventSerial);
	Writer.PutList(HourSamples);
	Writer.Put(ThisHour);
	Writer.Put(SecondsThisHour);

	FHeader Header{};
	std::memcpy(Header.Magic, Magic, sizeof(Magic));
	Header.Version = FormatVersion;
	Header.Spare = 0;
	Header.Layout = LayoutMark();
	Header.PayloadSize = static_cast<std::uint64_t>(Out.size() - sizeof(FHeader));
	Header.PayloadSum = Checksum(Out.data() + sizeof(FHeader), Out.size() - sizeof(FHeader));
	std::memcpy(Out.data(), &Header, sizeof(FHeader));
}

ELoadResult FWorld::Load(const std::uint8_t* Data, std::size_t Size)
{
	if (Data == nullptr || Size < sizeof(FHeader))
	{
		return (Data != nullptr && Size >= sizeof(Magic) && std::memcmp(Data, Magic, sizeof(Magic)) == 0)
			? ELoadResult::Damaged
			: ELoadResult::NotASave;
	}
	FHeader Header{};
	std::memcpy(&Header, Data, sizeof(FHeader));
	if (std::memcmp(Header.Magic, Magic, sizeof(Magic)) != 0)
	{
		return ELoadResult::NotASave;
	}
	if (Header.Version != FormatVersion)
	{
		return ELoadResult::WrongVersion;
	}
	if (Header.Layout != LayoutMark())
	{
		return ELoadResult::WrongBuild;
	}
	const std::uint8_t* Payload = Data + sizeof(FHeader);
	const std::size_t PayloadSize = Size - sizeof(FHeader);
	if (Header.PayloadSize != static_cast<std::uint64_t>(PayloadSize) || Header.PayloadSum != Checksum(Payload, PayloadSize))
	{
		return ELoadResult::Damaged;
	}

	// Read into a world of its own first, so that a save that turns out not
	// to fit leaves this world untouched.
	FWorld Read;
	FReader Reader(Payload, PayloadSize);
	const bool bRead = Reader.Get(Read.Seed)
		&& Reader.Get(Read.Rules)
		&& Reader.Get(Read.Random)
		&& Reader.Get(Read.StepCount)
		&& Reader.Get(Read.Daylight)
		&& Reader.Get(Read.NextObjectId)
		&& Reader.Get(Read.NextCreatureId)
		&& Reader.Get(Read.StepsUntilSecond)
		&& Reader.Get(Read.EggTypeIndex)
		&& Reader.Get(Read.Hand)
		&& Reader.GetList(Read.Areas)
		&& Reader.GetList(Read.Links)
		&& Reader.GetList(Read.Types)
		&& Reader.GetList(Read.Objects)
		&& Reader.GetList(Read.NewObjects)
		&& Reader.GetList(Read.Creatures)
		&& Reader.GetList(Read.Eggs)
		&& Reader.GetList(Read.Records)
		&& Reader.GetList(Read.Utterances)
		&& Reader.GetList(Read.SaidBack)
		&& Reader.GetList(Read.Events)
		&& Reader.Get(Read.NextEventSerial)
		&& Reader.GetList(Read.HourSamples)
		&& Reader.Get(Read.ThisHour)
		&& Reader.Get(Read.SecondsThisHour);
	if (!bRead || !Reader.AtEnd())
	{
		return ELoadResult::Damaged;
	}

	// The ways between areas are worked out again from the areas and links.
	Read.bRoutesStale = true;
	*this = Read;
	return ELoadResult::Ok;
}
