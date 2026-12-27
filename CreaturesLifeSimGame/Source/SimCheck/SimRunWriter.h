// Writes a run of the world out: its event log as it goes and its world
// graphs at the end (scope doc, Step 11). Shared by the checks and by watching.

#pragma once

#include "SimClock.h"
#include "SimInspect.h"
#include "SimWorld.h"

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace SimRun
{
	constexpr int StepsPerSecond = FSimClock::StepsPerSecond;
	constexpr std::int64_t StepsPerHour = 3600 * static_cast<std::int64_t>(StepsPerSecond);

	inline std::string Text(const char* Format, ...)
	{
		char Buffer[512];
		va_list Args;
		va_start(Args, Format);
		std::vsnprintf(Buffer, sizeof(Buffer), Format, Args);
		va_end(Args);
		return std::string(Buffer);
	}

	class FRunWriter
	{
	public:
		FRunWriter(bool bFiles, const std::string& OutDir, const std::string& Name)
		{
			if (!bFiles)
			{
				return;
			}
			std::error_code Error;
			std::filesystem::create_directories(OutDir, Error);
			Base = OutDir + "/" + Name;
			Events.open(Base + "-events.csv");
			if (Events.is_open())
			{
				Events << "serial,hour,event,notice,creature,other,object,area,x,y,value,word\n";
			}
		}

		// Call after every step. Once an hour of play it writes what is new.
		void Tick(const FWorld& World)
		{
			if (World.GetStepCount() % StepsPerHour == 0)
			{
				Drain(World);
			}
		}

		void Drain(const FWorld& World)
		{
			if (!Events.is_open())
			{
				return;
			}
			for (int Index = World.FirstEventAfter(LastSerial); Index < World.GetEventCount(); ++Index)
			{
				const FWorldEvent& Event = World.GetEventAt(Index);
				Events << Event.Serial << ',' << Text("%.4f", static_cast<double>(Event.Step) / static_cast<double>(StepsPerHour)) << ','
					<< SimInspect::NameOf(Event.Type) << ',' << (Event.bNotice ? 1 : 0) << ',' << Event.CreatureId << ','
					<< Event.OtherId << ',' << Event.ObjectId << ',' << Event.Area << ',' << Text("%.2f", Event.Position.X) << ','
					<< Text("%.2f", Event.Position.Y) << ',' << Text("%.3f", Event.Value) << ',' << Event.Word.data() << '\n';
				LastSerial = Event.Serial;
			}
		}

		void Finish(const FWorld& World)
		{
			Drain(World);
			if (Base.empty())
			{
				return;
			}
			std::ofstream Graphs(Base + "-graphs.csv");
			if (!Graphs.is_open())
			{
				return;
			}
			Graphs << "hour,living,babies,children,adults,old,eggs,food,hatched,starved,hurt,died_old,mean_energy,mean_health\n";
			for (int Index = 0; Index < World.GetHourSampleCount(); ++Index)
			{
				const FWorldHourSample& Hour = World.GetHourSampleAt(Index);
				Graphs << Hour.Hour << ',' << Hour.Living << ',' << Hour.Babies << ',' << Hour.Children << ',' << Hour.Adults << ','
					<< Hour.Old << ',' << Hour.Eggs << ',' << Hour.Food << ',' << Hour.Hatched << ',' << Hour.Starved << ','
					<< Hour.Hurt << ',' << Hour.DiedOld << ',' << Text("%.3f", Hour.MeanEnergy) << ',' << Text("%.3f", Hour.MeanHealth)
					<< '\n';
			}
		}

	private:
		std::string Base;
		std::ofstream Events;
		std::int64_t LastSerial = 0;
	};
}
