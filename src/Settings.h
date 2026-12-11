#pragma once

// One INI, last value wins, hot reloaded by file timestamp. No second override file, no JContainers.
// See SKSE_DLL_RULES.md RULE 7, including the MO2 Overwrite trap documented in the INI header.
class Settings
{
public:
	struct Data
	{
		// [Race] EditorID substrings. Case insensitive. Data, not code, so a custom race can be
		// recognised by adding a name here rather than by rebuilding the plugin.
		std::vector<std::string> beastRaceMatches{ "Werewolf"s, "DLC1VampireBeastRace"s };
		std::vector<std::string> vampireRaceMatches{ "Vampire"s };
		std::vector<std::string> beastFormKeywords{ "ActorTypeWerewolf"s };
		std::vector<std::string> vampireKeywords{ "Vampire"s };

		// [Race] extra races by explicit form, "PluginName.esp:0012AB34". The escape hatch for a
		// race whose EditorID matches nothing above.
		std::vector<std::string> beastRaceForms{};
		std::vector<std::string> vampireRaceForms{};

		// [Audit]
		int  logLevel{ 1 };   // 0 quiet, 1 one block per load, 2 verbose per predicate
		bool auditOnLoad{ true };
	};

	static Data Get();
	static void Load();
	static void StartWatcher();
	static std::filesystem::path IniPath();
	static std::string OverwriteHint();
};
