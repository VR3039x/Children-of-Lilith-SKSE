#pragma once

// Replaces what the Papyrus layer does with MiscUtil.GetRaceEditorID string comparison, which only
// knows the two vanilla beast races and breaks on every custom race, and with the `<Race>Vampire`
// EditorID string surgery in CoL_PlayerAliasScript.OnVampirismStateChanged.
//
// Everything here is a read. No behaviour, no writes, no hooks.
namespace Races
{
	struct Verdict
	{
		std::string raceEdid{ "<none>"s };
		std::string baseRaceEdid{ "<none>"s };
		std::string raceName{ "<unnamed>"s };

		bool isBeastForm{ false };
		bool isVampireRace{ false };
		bool isVampire{ false };
		bool isVampireLordRace{ false };

		std::string beastBecause{ "none"s };
		std::string vampireBecause{ "none"s };

		[[nodiscard]] std::string Describe() const;
	};

	// Indexes every RACE record once. Logs the count and every race that matched a configured
	// pattern, so the log states what the classifier can actually see.
	void Install();

	// Pure read, but not const: Actor::HasKeywordString and TESNPC::GetRace are non-const
	// engine accessors, so a const pointer cannot call them. Main thread only; call through AddTask.
	[[nodiscard]] Verdict Classify(RE::Actor* a_actor);

	// Logs one consolidated block for the player. Used at data load and after a load game.
	void AuditPlayer(const char* a_when);

	// Names of extra races configured by explicit form, resolved or not. Logged by Install.
	void LogFormOverrides();
}
