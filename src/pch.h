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

// CommonLibF4 gives Actor no TYPE_ID of its own, so it inherits ObjectReference's and natives
// that use Actor fail to bind.
namespace RE::BSScript
{
	template <>
	[[nodiscard]] constexpr std::uint32_t GetVMTypeID<RE::Actor>() noexcept
	{
		return static_cast<std::uint32_t>(kActor);
	}
}

namespace PMMJIP
{
	inline constexpr auto SCRIPT_NAME = "PMMJIP"sv;
	inline constexpr std::int32_t API_VERSION = 1;

	using VM = RE::BSScript::IVirtualMachine;
	using Static = std::monostate;
}
