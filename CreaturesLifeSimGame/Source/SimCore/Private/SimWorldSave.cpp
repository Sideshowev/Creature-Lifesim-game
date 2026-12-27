// Saving a world to bytes and reading it back.
//
// Every field is written by itself, in the order SimSaveFields.h lists it,
// and each structure has its length in front. That gives a save four things:
//
//   It is exact. A loaded world carries on step for step as the saved one
//   would have.
//   It outlives changes to the game. A structure that was saved before a
//   field was added is simply shorter, and the new field keeps its starting
//   value. So a player's creatures survive an update.
//   It is checked. An altered save is refused, or it runs: it never sends
//   the game outside a list. Players may hand saves to each other.
//   It holds nothing else. The same world always gives the same bytes.
//
// A save made by a later build, with fields this one does not know, is
// refused rather than read with something missing.

#include "SimWorld.h"
#include "SimSaveFields.h"

#include <array>
#include <bit>
#include <cstring>
#include <limits>
#include <type_traits>
#include <vector>

// Numbers are written as they stand in memory. Every machine the game runs on
// puts the low byte first.
static_assert(std::endian::native == std::endian::little);
static_assert(sizeof(int) == 4 && sizeof(double) == 8 && std::numeric_limits<double>::is_iec559);

namespace
{
	constexpr std::uint8_t Magic[8] = {'W', 'E', 'M', 'B', 'S', 'A', 'V', 'E'};
	constexpr std::uint32_t FormatVersion = 2;   // 1 was the structures as they stood in memory.
	constexpr std::size_t HeaderSize = 32;

	// The lists a creature's brain is built on. Its links are numbered by
	// them, so a save made with other lists does not fit.
	constexpr std::uint8_t ListSizes[4] = {
		static_cast<std::uint8_t>(SimTypes::ObjectKindCount), static_cast<std::uint8_t>(SimTypes::ActionCount),
		static_cast<std::uint8_t>(SimTypes::ChemicalCount), static_cast<std::uint8_t>(SimTypes::DriveCount)};

	std::uint64_t Checksum(const std::uint8_t* Data, std::size_t Size)
	{
		std::uint64_t Sum = 1469598103934665603ULL;
		for (std::size_t At = 0; At < Size; ++At)
		{
			Sum = (Sum ^ Data[At]) * 1099511628211ULL;
		}
		return Sum;
	}

	template <typename T>
	struct TIsArray : std::false_type
	{
	};
	template <typename T, std::size_t N>
	struct TIsArray<std::array<T, N>> : std::true_type
	{
	};
	template <typename T>
	struct TIsList : std::false_type
	{
	};
	template <typename T>
	struct TIsList<std::vector<T>> : std::true_type
	{
	};

	// Numbers and enums: written as they stand. A bool is one byte, 0 or 1.
	template <typename T>
	constexpr bool IsPlain = std::is_arithmetic_v<T> || std::is_enum_v<T>;

	// No number in a world comes near these. A save with a larger one was
	// altered, and larger ones do not fit where the simulation counts steps.
	constexpr double LargestNumber = 1.0e8;
	constexpr std::int64_t LargestCount32 = 1000000000;
	constexpr std::int64_t LargestCount64 = 1000000000000000;

	template <typename T>
	bool IsSensible(T Value)
	{
		if constexpr (std::is_enum_v<T>)
		{
			return static_cast<int>(Value) < FSaveFields::CountOf(Value);
		}
		else if constexpr (std::is_floating_point_v<T>)
		{
			return Value >= -LargestNumber && Value <= LargestNumber;   // Not true of what is not a number.
		}
		else if constexpr (std::is_same_v<T, std::int32_t>)
		{
			return Value >= -LargestCount32 && Value <= LargestCount32;
		}
		else if constexpr (std::is_same_v<T, std::int64_t>)
		{
			return Value >= -LargestCount64 && Value <= LargestCount64;
		}
		else
		{
			return true;
		}
	}

	class FWriter
	{
	public:
		explicit FWriter(std::vector<std::uint8_t>& InOut)
			: Out(InOut)
		{
		}

		template <typename... T>
		void All(const T&... Values)
		{
			(Field(Values), ...);
		}

		template <typename T, std::size_t N>
		void FirstOf(const std::array<T, N>& Values, int Count)
		{
			const std::size_t Used = Count <= 0 ? 0 : (static_cast<std::size_t>(Count) < N ? static_cast<std::size_t>(Count) : N);
			Elements(Values.data(), Used);
		}

		template <typename T>
		void Field(const T& Value)
		{
			if constexpr (IsPlain<T>)
			{
				Bytes(&Value, sizeof(T));
			}
			else if constexpr (TIsArray<T>::value || TIsList<T>::value)
			{
				Elements(Value.data(), Value.size());
			}
			else
			{
				// The same lists serve reading, so they take the structure as one that may change. Writing changes nothing.
				const std::size_t LengthAt = Out.size();
				const std::uint32_t Unknown = 0;
				Bytes(&Unknown, sizeof(Unknown));
				FSaveFields::Of(*this, const_cast<T&>(Value));
				const std::uint32_t Length = static_cast<std::uint32_t>(Out.size() - LengthAt - sizeof(Unknown));
				std::memcpy(Out.data() + LengthAt, &Length, sizeof(Length));
			}
		}

	private:
		template <typename T>
		void Elements(const T* Values, std::size_t Count)
		{
			const std::uint32_t Written = static_cast<std::uint32_t>(Count);
			Bytes(&Written, sizeof(Written));
			if constexpr (IsPlain<T>)
			{
				Bytes(Values, Count * sizeof(T));
			}
			else
			{
				for (std::size_t Index = 0; Index < Count; ++Index)
				{
					Field(Values[Index]);
				}
			}
		}

		void Bytes(const void* From, std::size_t Size)
		{
			if (Size == 0)
			{
				return;
			}
			const std::size_t At = Out.size();
			Out.resize(At + Size);
			std::memcpy(Out.data() + At, From, Size);
		}

		std::vector<std::uint8_t>& Out;
	};

	// A blank one of each kind of thing a list can hold.
	template <typename T>
	T MakeBlank()
	{
		if constexpr (std::is_same_v<T, FWorldCreature>)
		{
			return FWorldCreature(SimWorld::NoCreature, FCreature(FCreatureGenes(), 0, 0));
		}
		else
		{
			return T();
		}
	}

	class FReader
	{
	public:
		FReader(const std::uint8_t* InData, std::size_t InSize)
			: Data(InData)
			, End(InSize)
		{
		}

		template <typename... T>
		void All(T&... Values)
		{
			(Field(Values), ...);
		}

		template <typename T, std::size_t N>
		void FirstOf(std::array<T, N>& Values, int)
		{
			ReadArray(Values);
		}

		template <typename T>
		void Field(T& Value)
		{
			if (Stopped())
			{
				return;
			}
			// The structure ended before this field: it was saved before the
			// field was added. The field keeps its starting value.
			if (At == End)
			{
				return;
			}
			if constexpr (std::is_same_v<T, bool>)
			{
				std::uint8_t Byte = 0;
				Bytes(&Byte, sizeof(Byte));
				Value = Byte != 0;
			}
			else if constexpr (IsPlain<T>)
			{
				T Read = Value;
				Bytes(&Read, sizeof(T));
				if (!IsSensible(Read))
				{
					bDamaged = true;
					return;
				}
				Value = Read;
			}
			else if constexpr (TIsArray<T>::value)
			{
				ReadArray(Value);
				if constexpr (std::is_same_v<typename T::value_type, char>)
				{
					Value.back() = '\0';   // Text always ends.
				}
			}
			else if constexpr (TIsList<T>::value)
			{
				std::uint32_t Count = 0;
				Bytes(&Count, sizeof(Count));
				if (Count > End - At)
				{
					bDamaged = true;   // Even at one byte each they would not fit.
					return;
				}
				Value.clear();
				for (std::uint32_t Index = 0; Index < Count && !Stopped(); ++Index)
				{
					Value.push_back(MakeBlank<typename T::value_type>());
					Field(Value.back());
				}
			}
			else
			{
				std::uint32_t Length = 0;
				Bytes(&Length, sizeof(Length));
				if (Length > End - At)
				{
					bDamaged = true;
					return;
				}
				const std::size_t OuterEnd = End;
				End = At + Length;
				FSaveFields::Of(*this, Value);
				bNewer = bNewer || (!bDamaged && At != End);   // Fields this build does not know.
				bDamaged = bDamaged || !FSaveFields::Finish(Value);
				End = OuterEnd;
			}
		}

		bool IsDamaged() const
		{
			return bDamaged;
		}

		bool IsNewer() const
		{
			return bNewer;
		}

		bool AtEnd() const
		{
			return At == End;
		}

	private:
		bool Stopped() const
		{
			return bDamaged || bNewer;
		}

		template <typename T, std::size_t N>
		void ReadArray(std::array<T, N>& Values)
		{
			if (Stopped() || At == End)
			{
				return;
			}
			std::uint32_t Count = 0;
			Bytes(&Count, sizeof(Count));
			if (Count > N)
			{
				bNewer = true;   // This build has less room.
				return;
			}
			for (std::uint32_t Index = 0; Index < Count; ++Index)
			{
				if (At == End)
				{
					bDamaged = true;
				}
				Field(Values[Index]);
			}
		}

		void Bytes(void* To, std::size_t Size)
		{
			if (Size > End - At)
			{
				bDamaged = true;
				return;
			}
			std::memcpy(To, Data + At, Size);
			At += Size;
		}

		const std::uint8_t* Data;
		std::size_t End;             // Of the structure being read.
		std::size_t At = 0;
		bool bDamaged = false;
		bool bNewer = false;
	};
}

void FWorld::Save(std::vector<std::uint8_t>& Out) const
{
	Out.assign(HeaderSize, 0);
	FWriter Writer(Out);
	Writer.Field(*this);

	const std::uint64_t PayloadSize = static_cast<std::uint64_t>(Out.size() - HeaderSize);
	const std::uint64_t PayloadSum = Checksum(Out.data() + HeaderSize, Out.size() - HeaderSize);
	std::memcpy(Out.data(), Magic, sizeof(Magic));
	std::memcpy(Out.data() + 8, &FormatVersion, 4);
	std::memcpy(Out.data() + 12, ListSizes, 4);
	std::memcpy(Out.data() + 16, &PayloadSize, 8);
	std::memcpy(Out.data() + 24, &PayloadSum, 8);
}

ELoadResult FWorld::Load(const std::uint8_t* Data, std::size_t Size)
{
	if (Data == nullptr || Size < sizeof(Magic) || std::memcmp(Data, Magic, sizeof(Magic)) != 0)
	{
		return ELoadResult::NotASave;
	}
	if (Size < HeaderSize)
	{
		return ELoadResult::Damaged;
	}
	std::uint32_t Version = 0;
	std::uint64_t SavedSize = 0;
	std::uint64_t SavedSum = 0;
	std::memcpy(&Version, Data + 8, 4);
	std::memcpy(&SavedSize, Data + 16, 8);
	std::memcpy(&SavedSum, Data + 24, 8);
	if (Version != FormatVersion)
	{
		return ELoadResult::WrongVersion;
	}
	const std::uint8_t* Payload = Data + HeaderSize;
	const std::size_t PayloadSize = Size - HeaderSize;
	if (SavedSize != static_cast<std::uint64_t>(PayloadSize) || SavedSum != Checksum(Payload, PayloadSize))
	{
		return ELoadResult::Damaged;
	}
	if (std::memcmp(Data + 12, ListSizes, sizeof(ListSizes)) != 0)
	{
		return ELoadResult::WrongBuild;
	}

	// Read into a world of its own first, so that a save that turns out not
	// to fit leaves this world untouched.
	FWorld Read;
	FReader Reader(Payload, PayloadSize);
	Reader.Field(Read);
	if (Reader.IsNewer())
	{
		return ELoadResult::WrongBuild;
	}
	if (Reader.IsDamaged() || !Reader.AtEnd())
	{
		return ELoadResult::Damaged;
	}
	*this = Read;
	return ELoadResult::Ok;
}
