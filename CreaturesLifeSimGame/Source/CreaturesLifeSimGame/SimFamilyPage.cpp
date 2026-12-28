#include "SimFamilyPage.h"
#include "SimWorld.h"

namespace
{
	FString NameAndFate(const FLifeRecord& Record)
	{
		const FString Name = Record.Name[0] != 0 ? FString(UTF8_TO_TCHAR(Record.Name.data())) : FString(TEXT("no name"));
		return Name + (Record.bDead ? TEXT(", dead") : TEXT(", alive"));
	}

	bool IsParentOf(int ParentId, const FLifeRecord& Child)
	{
		return Child.MotherId == ParentId || Child.FatherId == ParentId;
	}

	void AddParents(const FWorld& World, const FLifeRecord& Child, const FString& Before, TArray<FString>& Lines)
	{
		const FLifeRecord* Mother = World.FindRecord(Child.MotherId);
		if (Mother != nullptr)
		{
			Lines.Add(Before + TEXT("mother: ") + NameAndFate(*Mother));
		}
		const FLifeRecord* Father = World.FindRecord(Child.FatherId);
		if (Father != nullptr)
		{
			Lines.Add(Before + TEXT("father: ") + NameAndFate(*Father));
		}
	}
}

TArray<FString> SimFamilyPage::ReadLines(const FWorld& World, int CreatureId)
{
	TArray<FString> Lines;
	const FLifeRecord* Self = World.FindRecord(CreatureId);
	if (Self == nullptr)
	{
		return Lines;
	}

	const FLifeRecord* Mother = World.FindRecord(Self->MotherId);
	const FLifeRecord* Father = World.FindRecord(Self->FatherId);

	if (Mother == nullptr && Father == nullptr)
	{
		Lines.Add(TEXT("It came from the first eggs."));
	}
	else
	{
		if (Mother != nullptr)
		{
			Lines.Add(TEXT("Mother: ") + NameAndFate(*Mother));
			AddParents(World, *Mother, TEXT("   Her "), Lines);
		}
		if (Father != nullptr)
		{
			Lines.Add(TEXT("Father: ") + NameAndFate(*Father));
			AddParents(World, *Father, TEXT("   His "), Lines);
		}
	}

	Lines.Add(FString());

	TArray<int> ChildIds;
	TArray<FString> Children;

	for (int i = 0; i < World.GetRecordCount(); ++i)
	{
		const FLifeRecord& Record = World.GetRecordAt(i);
		if (IsParentOf(CreatureId, Record))
		{
			ChildIds.Add(Record.Id);
			Children.Add(FString(TEXT("   ")) + (Record.Sex == ESex::Female ? TEXT("Daughter: ") : TEXT("Son: ")) + NameAndFate(Record));
		}
	}

	int Grandchildren = 0;
	for (int i = 0; i < World.GetRecordCount(); ++i)
	{
		const FLifeRecord& Record = World.GetRecordAt(i);
		if (ChildIds.Contains(Record.MotherId) || ChildIds.Contains(Record.FatherId))
		{
			++Grandchildren;
		}
	}

	Lines.Add(FString::Printf(TEXT("Children: %d"), Children.Num()));
	Lines.Append(Children);
	Lines.Add(FString::Printf(TEXT("Grandchildren: %d"), Grandchildren));

	return Lines;
}
