#include "Races.h"

#include "Settings.h"

// Not in the PCH on purpose; see PCH.h.
#include <algorithm>
#include <cctype>

namespace
{
	struct RaceEntry
	{
		RE::TESRace* race{ nullptr };
		std::string  edid;
		std::string  lowerEdid;
	};

	std::vector<RaceEntry>    g_all;
	std::vector<RE::TESRace*> g_beastByForm;
	std::vector<RE::TESRace*> g_vampireByForm;
	std::vector<std::string>  g_beastPatterns;
	std::vector<std::string>  g_vampirePatterns;
	std::vector<std::string>  g_beastKeywords;
	std::vector<std::string>  g_vampireKeywords;
	std::unordered_map<std::string, std::string> g_missingForms;

	std::string Lower(std::string s)
	{
		std::ranges::transform(s, s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		return s;
	}

	std::string EdidOf(const RE::TESForm* a_form)
	{
		if (!a_form) {
			return "<null>"s;
		}
		const char* edid = a_form->GetFormEditorID();
		return (edid && *edid) ? std::string{ edid } : "<no-edid>"s;
	}

	bool MatchesAny(const std::string& a_lowerEdid, const std::vector<std::string>& a_patterns)
	{
		for (const auto& p : a_patterns) {
			if (!p.empty() && a_lowerEdid.find(Lower(p)) != std::string::npos) {
				return true;
			}
		}
		return false;
	}

	// "Plugin.esp:0012AB34" -> resolved race, or nullptr with the reason recorded.
	RE::TESRace* ResolveOverride(const std::string& a_spec)
	{
		const auto colon = a_spec.find(':');
		if (colon == std::string::npos) {
			g_missingForms.emplace(a_spec, "malformed, expected Plugin.esp:LOCALID"sv);
			return nullptr;
		}

		const auto    plugin = a_spec.substr(0, colon);
		const auto    hex    = a_spec.substr(colon + 1);
		std::uint32_t local  = 0;
		try {
			local = static_cast<std::uint32_t>(std::stoul(hex, nullptr, 16));
		} catch (...) {
			g_missingForms.emplace(a_spec, "local id is not hex"sv);
			return nullptr;
		}

		// LookupForm adds the compile index to this value, so it must carry no index of its own.
		if (local & 0xFF000000u) {
			g_missingForms.emplace(a_spec, "local id has a load index in the high byte; pass the local id only"sv);
			return nullptr;
		}

		auto* handler = RE::TESDataHandler::GetSingleton();
		if (!handler) {
			g_missingForms.emplace(a_spec, "no TESDataHandler"sv);
			return nullptr;
		}

		auto* race = handler->LookupForm<RE::TESRace>(local, plugin);
		if (!race) {
			g_missingForms.emplace(a_spec, "not found, or not a RACE"sv);
		}
		return race;
	}

	void ReportPatterns(const char* a_label, const std::vector<std::string>& a_patterns)
	{
		for (const auto& p : a_patterns) {
			std::vector<std::string> hits;
			for (const auto& e : g_all) {
				if (!p.empty() && e.lowerEdid.find(Lower(p)) != std::string::npos) {
					hits.push_back(e.edid);
				}
			}
			if (hits.empty()) {
				logger::warn("Races: {} pattern '{}' matched 0 races", a_label, p);
				continue;
			}
			std::string joined;
			for (std::size_t i = 0; i < hits.size(); ++i) {
				if (i) {
					joined += ", ";
				}
				joined += hits[i];
			}
			logger::info("Races: {} pattern '{}' matched {} race(s): {}", a_label, p, hits.size(), joined);
		}
	}
}

void Races::Install()
{
	g_all.clear();
	g_beastByForm.clear();
	g_vampireByForm.clear();
	g_missingForms.clear();

	const auto cfg    = Settings::Get();
	g_beastPatterns   = cfg.beastRaceMatches;
	g_vampirePatterns = cfg.vampireRaceMatches;
	g_beastKeywords   = cfg.beastFormKeywords;
	g_vampireKeywords = cfg.vampireKeywords;

	auto* handler = RE::TESDataHandler::GetSingleton();
	if (!handler) {
		logger::critical("Races: no TESDataHandler at install; the audit will report nothing");
		return;
	}

	for (auto* race : handler->GetFormArray<RE::TESRace>()) {
		if (!race) {
			continue;
		}
		auto edid = EdidOf(race);
		g_all.push_back(RaceEntry{ race, edid, Lower(edid) });
	}

	logger::info("Races: indexed {} RACE record(s)", g_all.size());

	// State what the classifier can see, so a wrong expectation shows up in the log rather than
	// being inferred later.
	ReportPatterns("beast", g_beastPatterns);
	ReportPatterns("vampire", g_vampirePatterns);

	for (const auto& spec : cfg.beastRaceForms) {
		if (auto* r = ResolveOverride(spec)) {
			g_beastByForm.push_back(r);
			logger::info("Races: beast form override {} -> {}", spec, EdidOf(r));
		}
	}
	for (const auto& spec : cfg.vampireRaceForms) {
		if (auto* r = ResolveOverride(spec)) {
			g_vampireByForm.push_back(r);
			logger::info("Races: vampire form override {} -> {}", spec, EdidOf(r));
		}
	}

	LogFormOverrides();
}

void Races::LogFormOverrides()
{
	for (const auto& [spec, why] : g_missingForms) {
		logger::warn("Races: override '{}' rejected: {}", spec, why);
	}
}

Races::Verdict Races::Classify(RE::Actor* a_actor)
{
	Verdict v{};
	if (!a_actor) {
		v.raceEdid = v.baseRaceEdid = "<null actor>"s;
		return v;
	}

	auto* race = a_actor->GetRace();
	if (!race) {
		v.raceEdid = v.baseRaceEdid = "<null race>"s;
		return v;
	}

	v.raceEdid = EdidOf(race);
	if (const char* n = race->GetFullName(); n && *n) {
		v.raceName = n;
	}

	if (auto* base = a_actor->GetActorBase()) {
		v.baseRaceEdid = EdidOf(base->GetRace());
	}

	const auto lowerRace = Lower(v.raceEdid);

	// --- beast form -------------------------------------------------------------------------
	if (std::ranges::find(g_beastByForm, race) != g_beastByForm.end()) {
		v.isBeastForm  = true;
		v.beastBecause = "race-form:configured"s;
	} else if (MatchesAny(lowerRace, g_beastPatterns)) {
		v.isBeastForm  = true;
		v.beastBecause = "race-edid:"s + v.raceEdid;
	} else {
		for (const auto& kw : g_beastKeywords) {
			if (a_actor->HasKeywordString(kw)) {
				v.isBeastForm  = true;
				v.beastBecause = "actor-kw:"s + kw;
				break;
			}
			if (race->HasKeywordString(kw)) {
				v.isBeastForm  = true;
				v.beastBecause = "race-kw:"s + kw;
				break;
			}
		}
	}

	// --- vampire ---------------------------------------------------------------------------
	if (std::ranges::find(g_vampireByForm, race) != g_vampireByForm.end()) {
		v.isVampire      = true;
		v.isVampireRace  = true;
		v.vampireBecause = "race-form:configured"s;
	} else if (MatchesAny(lowerRace, g_vampirePatterns)) {
		v.isVampire      = true;
		v.isVampireRace  = true;
		v.vampireBecause = "race-edid:"s + v.raceEdid;
	} else {
		for (const auto& kw : g_vampireKeywords) {
			if (a_actor->HasKeywordString(kw)) {
				v.isVampire      = true;
				v.vampireBecause = "actor-kw:"s + kw;
				break;
			}
			if (race->HasKeywordString(kw)) {
				v.isVampire      = true;
				v.isVampireRace  = true;
				v.vampireBecause = "race-kw:"s + kw;
				break;
			}
		}
	}

	// Vampire Lord form is a beast race that also carries the vampire keyword. Reported separately
	// because a transform must refuse while it is active, and Growl's gate 1 tests the same form.
	v.isVampireLordRace = v.isBeastForm && v.isVampire;

	return v;
}

void Races::AuditPlayer(const char* a_when)
{
	const std::string when = a_when ? a_when : "?"s;

	auto* player = RE::PlayerCharacter::GetSingleton();
	if (!player) {
		logger::warn("Audit[{}]: no player singleton yet", when);
		return;
	}

	const auto v   = Classify(player);
	const auto cfg = Settings::Get();

	logger::info("Audit[{}] race={} baseRace={} name=\"{}\"", when, v.raceEdid, v.baseRaceEdid, v.raceName);
	logger::info("Audit[{}] isVampire={} because={} | isBeastForm={} because={} | isVampireLordRace={}",
		when, v.isVampire, v.vampireBecause, v.isBeastForm, v.beastBecause, v.isVampireLordRace);

	if (cfg.logLevel >= 2) {
		logger::info("Audit[{}] predicates: beastPatterns={} vampirePatterns={} beastKw={} vampireKw={} beastForms={} vampireForms={}",
			when, g_beastPatterns.size(), g_vampirePatterns.size(),
			g_beastKeywords.size(), g_vampireKeywords.size(),
			g_beastByForm.size(), g_vampireByForm.size());
	}
}
