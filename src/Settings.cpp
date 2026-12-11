#include "Settings.h"

// Not in the PCH on purpose; see PCH.h.
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <thread>

namespace
{
	std::mutex        g_mutex;
	Settings::Data    g_data;
	std::atomic<bool> g_started{ false };
	std::filesystem::file_time_type g_stamp{};

	void AnonToken() {}

	std::filesystem::path ModuleDir()
	{
		HMODULE h{ nullptr };
		::GetModuleHandleExW(
			GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			reinterpret_cast<LPCWSTR>(static_cast<void (*)()>(&AnonToken)),
			&h);
		wchar_t buf[MAX_PATH]{};
		::GetModuleFileNameW(h, buf, MAX_PATH);
		return std::filesystem::path{ buf }.parent_path();
	}

	std::string Trim(std::string s)
	{
		const auto notSpace = [](unsigned char c) { return !std::isspace(c); };
		s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
		s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
		return s;
	}

	std::string Lower(std::string s)
	{
		std::ranges::transform(s, s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		return s;
	}

	std::vector<std::string> SplitList(const std::string& a_value)
	{
		std::vector<std::string> out;
		std::string              cur;
		for (const char c : a_value) {
			if (c == ',' || c == ';') {
				auto item = Trim(cur);
				if (!item.empty()) {
					out.push_back(std::move(item));
				}
				cur.clear();
			} else {
				cur.push_back(c);
			}
		}
		auto item = Trim(cur);
		if (!item.empty()) {
			out.push_back(std::move(item));
		}
		return out;
	}
}

std::filesystem::path Settings::IniPath()
{
	return ModuleDir() / "ChildrenOfLilith_SKSE.ini";
}

std::string Settings::OverwriteHint()
{
	return "read from " + IniPath().string();
}

Settings::Data Settings::Get()
{
	std::scoped_lock lock{ g_mutex };
	return g_data;
}

void Settings::Load()
{
	const auto path = IniPath();

	Settings::Data parsed{};   // defaults, then last-value-wins from the file
	std::error_code ec;
	if (!std::filesystem::exists(path, ec)) {
		logger::warn("Settings: no INI at {} - using built-in defaults", path.string());
	} else {
		std::ifstream in{ path };
		std::string   line;
		while (std::getline(in, line)) {
			if (const auto hash = line.find_first_of(";#"); hash != std::string::npos) {
				line.erase(hash);
			}
			line = Trim(line);
			if (line.empty() || line.front() == '[') {
				continue;
			}
			const auto eq = line.find('=');
			if (eq == std::string::npos) {
				continue;
			}
			const auto key = Lower(Trim(line.substr(0, eq)));
			const auto val = Trim(line.substr(eq + 1));

			if (key == "sbeastracematches") {
				parsed.beastRaceMatches = SplitList(val);
			} else if (key == "svampireracematches") {
				parsed.vampireRaceMatches = SplitList(val);
			} else if (key == "sbeastformkeywords") {
				parsed.beastFormKeywords = SplitList(val);
			} else if (key == "svampirekeywords") {
				parsed.vampireKeywords = SplitList(val);
			} else if (key == "sbeastraceforms") {
				parsed.beastRaceForms = SplitList(val);
			} else if (key == "svampireraceforms") {
				parsed.vampireRaceForms = SplitList(val);
			} else if (key == "ilogauditlevel") {
				parsed.logLevel = std::clamp(std::atoi(val.c_str()), 0, 2);
			} else if (key == "bauditonload") {
				parsed.auditOnLoad = (val == "1" || Lower(val) == "true");
			}
		}

		std::error_code tec;
		g_stamp = std::filesystem::last_write_time(path, tec);
	}

	{
		std::scoped_lock lock{ g_mutex };
		g_data = std::move(parsed);
	}

	logger::info(
		"Settings: {} beast race pattern(s), {} vampire race pattern(s), {} beast form keyword(s), {} vampire keyword(s), logLevel={}",
		g_data.beastRaceMatches.size(), g_data.vampireRaceMatches.size(),
		g_data.beastFormKeywords.size(), g_data.vampireKeywords.size(), g_data.logLevel);
}

void Settings::StartWatcher()
{
	if (g_started.exchange(true)) {
		return;
	}

	const auto path = IniPath();
	std::thread{ [path] {
		for (;;) {
			std::this_thread::sleep_for(std::chrono::seconds(1));

			std::error_code ec;
			const auto      now = std::filesystem::last_write_time(path, ec);
			if (ec) {
				continue;
			}
			if (now == g_stamp) {
				continue;
			}

			// Only std::filesystem and std::ifstream run on this thread. Nothing here touches the
			// engine, so no AddTask is needed.
			logger::info("Settings: INI changed on disk, reloading");
			Load();
		}
	} }.detach();
}
