#include "PCH.h"

#include "Races.h"
#include "Settings.h"

namespace
{
	constexpr auto kPluginName = "ChildrenOfLilith_SKSE"sv;
	constexpr auto kVersion    = "0.1.0"sv;

#if defined(ENABLE_SKYRIM_SE) && defined(ENABLE_SKYRIM_AE)
	constexpr auto kBuildName = "SE+AE"sv;
#elif defined(ENABLE_SKYRIM_SE)
	constexpr auto kBuildName = "SE"sv;
#elif defined(ENABLE_SKYRIM_AE)
	constexpr auto kBuildName = "AE"sv;
#else
	constexpr auto kBuildName = "unknown"sv;
#endif

	void SetupLog()
	{
		auto logsFolder = SKSE::log::log_directory();
		if (!logsFolder) {
			return;
		}

		const auto logPath = (*logsFolder / (std::string{ kPluginName } + ".log")).string();
		auto       sink    = std::make_shared<spdlog::sinks::basic_file_sink_mt>(logPath, true);
		auto logger = std::make_shared<spdlog::logger>("log", std::move(sink));
		spdlog::set_default_logger(std::move(logger));
		spdlog::set_level(spdlog::level::trace);
		spdlog::flush_on(spdlog::level::trace);
	}

	void OnMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		if (!a_msg) {
			return;
		}

		switch (a_msg->type) {
		case SKSE::MessagingInterface::kDataLoaded:
			// Settings first: the race index is built from the configured patterns.
			Settings::Load();
			Settings::StartWatcher();
			Races::Install();
			if (Settings::Get().auditOnLoad) {
				Races::AuditPlayer("dataLoaded");
			}
			logger::info("Phase 0 ready. Measurement only: no behaviour, no hooks, no writes.");
			break;

		case SKSE::MessagingInterface::kPostLoadGame:
			// A load replaces the player reference object, so re-audit. Never act inside the
			// dispatch; post one task.
			SKSE::GetTaskInterface()->AddTask([] {
				Races::AuditPlayer("postLoadGame");
			});
			break;

		case SKSE::MessagingInterface::kNewGame:
			SKSE::GetTaskInterface()->AddTask([] {
				Races::AuditPlayer("newGame");
			});
			break;

		default:
			break;
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse);
	SetupLog();

	logger::info("{} v{} | build {} | {}", kPluginName, kVersion, kBuildName, Settings::OverwriteHint());

	auto* messaging = SKSE::GetMessagingInterface();
	if (!messaging) {
		logger::critical("No messaging interface; the plugin cannot do anything.");
		return false;
	}
	if (!messaging->RegisterListener(OnMessage)) {
		logger::critical("Could not register the messaging listener.");
		return false;
	}

	return true;
}
