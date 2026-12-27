// The player's worlds (scope doc, Step 1: Saving, and Step 10: the Worlds
// screen).
//
// A player can keep several worlds. Each has one save, and it only moves
// forward: a world cannot be saved over a later moment of itself, and there is
// no earlier save to go back to. Each world is one file in the shelf's folder.
//
// A save is written beside the old one and then takes its place, so a crash or
// a power cut in the middle never costs a world. The save before it is kept
// until the next one, only for that: it is read when the newest one is broken.
//
// Nothing else in the simulation core touches the disk.

#pragma once

#include "SimApi.h"
#include "SimWorld.h"

#include <cstdint>
#include <string>
#include <vector>

// One line of the Worlds screen. It is read without loading the world.
struct FWorldCard
{
	int Id = 0;                      // Never 0 for a world on the shelf.
	std::string Name;                // UTF-8.
	double HoursPlayed = 0.0;
	int Living = 0;
	int Eggs = 0;
	std::int64_t Steps = 0;          // How far the world has come.
	bool bBroken = false;            // Its files are there, but none of them can be read.
};

enum class EShelfResult : std::uint8_t
{
	Ok,
	NoSuchWorld,
	Broken,          // The save is damaged, and so is the one before it.
	NewerGame,       // Saved by a later version of the game. Nothing is wrong with it.
	WouldGoBack,     // The shelf holds a later moment of this world.
	CannotWrite      // The disk is full, or the folder cannot be written to.
};

class SIMCORE_API FWorldShelf
{
public:
	static constexpr int MaxNameBytes = 63;

	// The folder, in UTF-8. It is made when the first world is.
	explicit FWorldShelf(const std::string& InFolder);

	// Every world, the oldest first.
	std::vector<FWorldCard> List() const;
	bool Find(int Id, FWorldCard& Out) const;

	// Puts a new world on the shelf and saves it. A name that is too long is
	// cut. A world with no name is called "World" and its number.
	EShelfResult Add(const std::string& Name, const FWorld& World, int& OutId);

	// Saves over the world's own save. Refused if that would take it back in time.
	EShelfResult Save(int Id, const FWorld& World);

	// Reads a world. Changes nothing unless it returns Ok.
	EShelfResult Load(int Id, FWorld& Out) const;

	bool Rename(int Id, const std::string& Name);

	// Takes a world off the shelf for good. The game asks the player first.
	bool Remove(int Id);

private:
	std::string Folder;
};
