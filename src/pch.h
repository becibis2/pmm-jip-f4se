#pragma once

#include <RE/Fallout.h>
#include <F4SE/F4SE.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

using namespace std::literals;

namespace PMMJIP
{
	inline constexpr auto SCRIPT_NAME = "PMMJIP"sv;
	inline constexpr std::int32_t API_VERSION = 1;

	using VM = RE::BSScript::IVirtualMachine;
	using Static = std::monostate;
}
