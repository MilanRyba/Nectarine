#pragma once

#include <string>
#include <vector>
#include <array>
#include <queue>
#include <span>
#include <ostream>
#include <cstdint>
#include <cstdarg>
#include <sstream>
#include <system_error>
#include <format>
#include <mutex>

#ifdef NCR_DEBUG
	#define NCR_IF_DEBUG(...) __VA_ARGS__
	#define NCR_IF_NOT_DEBUG(...)
#else
	#define NCR_IF_DEBUG(...)
	#define NCR_IF_NOT_DEBUG(...) __VA_ARGS__
#endif

#define DECLARE_ENUM_CLASS_OPERATORS(Enum) \
	inline constexpr Enum& operator|=(Enum& Lhs, Enum Rhs) { return Lhs = (Enum)((std::underlying_type_t<Enum>)Lhs | (std::underlying_type_t<Enum>)Rhs); } \
	inline constexpr Enum& operator&=(Enum& Lhs, Enum Rhs) { return Lhs = (Enum)((std::underlying_type_t<Enum>)Lhs & (std::underlying_type_t<Enum>)Rhs); } \
	inline constexpr Enum& operator^=(Enum& Lhs, Enum Rhs) { return Lhs = (Enum)((std::underlying_type_t<Enum>)Lhs ^ (std::underlying_type_t<Enum>)Rhs); } \
	inline constexpr Enum  operator| (Enum  Lhs, Enum Rhs) { return (Enum)((std::underlying_type_t<Enum>)Lhs | (std::underlying_type_t<Enum>)Rhs); } \
	inline constexpr Enum  operator& (Enum  Lhs, Enum Rhs) { return (Enum)((std::underlying_type_t<Enum>)Lhs & (std::underlying_type_t<Enum>)Rhs); } \
	inline constexpr Enum  operator^ (Enum  Lhs, Enum Rhs) { return (Enum)((std::underlying_type_t<Enum>)Lhs ^ (std::underlying_type_t<Enum>)Rhs); } \
	inline constexpr bool  operator! (Enum  E) { return !(std::underlying_type_t<Enum>)E; } \
	inline constexpr Enum  operator~ (Enum  E) { return (Enum)~(std::underlying_type_t<Enum>)E; }

template<typename Enum, typename = std::enable_if_t<std::is_enum_v<Enum>>>
constexpr inline bool EnumHasAllFlags(Enum Flags, Enum Contains)
{
	return (((std::underlying_type_t<Enum>)Flags) & (std::underlying_type_t<Enum>)Contains) == ((std::underlying_type_t<Enum>)Contains);
}

template<typename Enum, typename = std::enable_if_t<std::is_enum_v<Enum>>>
constexpr inline bool EnumHasAnyFlags(Enum Flags, Enum Contains)
{
	return (((std::underlying_type_t<Enum>)Flags) & (std::underlying_type_t<Enum>)Contains) != 0;
}

#define NCR_CONCAT_IMPL(a, b) a##b
#define NCR_CONCAT(a, b) NCR_CONCAT_IMPL(a, b)
