#pragma once

// Windows headers first, with the two macros that stop min/max and the GDI name collisions.
// wingdi.h maps GetObject to GetObjectW and defines ERROR as 0; nothing here uses either, but the
// engine headers are pulled in after this block on purpose.
#ifndef WIN32_LEAN_AND_MEAN
#	define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#	define NOMINMAX
#endif

// This file is the mandatory precompiled header. CommonLibSSE-NG's generated
// __<Project>Plugin.cpp depends on it to bring in <functional> and the rest of the std library,
// so it cannot simply be dropped: without a PCH, REL/Version.h fails on std::greater.
//
// Keep it small. Every heavy header here multiplies into the .pch file, and a 700 MB pch on a
// nearly full drive is what stalls the compiler. <format> and <thread> are deliberately NOT
// included; they belong in the translation unit that uses them.
#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>

#include <spdlog/sinks/basic_file_sink.h>

#include <atomic>
#include <filesystem>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

using namespace std::literals;

namespace logger = SKSE::log;
