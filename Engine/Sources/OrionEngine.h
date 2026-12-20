#pragma once

#include "OrionConfig.h"

#include "StdAfx.h"

// ---- [ Platform ] ----
#if defined(ORION_PLATFORM_WINDOWS)

#ifndef _WIN64
#error "Only 64-bit Windows is supported."
#endif

#elif defined(ORION_PLATFORM_LINUX)

#elif defined(ORION_PLATFORM_ANDROID)
#error "Android is not supported (yet)."

#elif defined(ORION_PLATFORM_MAC)
#error "Mac OS is not supported."

#else
#error "Unknown platform detected."
#endif

// ---- [ Build Type ] ----
#if defined(ORION_BUILD_DEBUG)
static constexpr bool k_orion_build_debug        = true;
static constexpr bool k_orion_build_release      = false;
static constexpr bool k_orion_build_distribution = false;
#elif defined(ORION_BUILD_RELEASE)
static constexpr bool k_orion_build_debug        = false;
static constexpr bool k_orion_build_release      = true;
static constexpr bool k_orion_build_distribution = false;
#elif defined(ORION_BUILD_DISTRIBUTION)
static constexpr bool k_orion_build_debug        = false;
static constexpr bool k_orion_build_release      = false;
static constexpr bool k_orion_build_distribution = true;
#endif

// ---- [ Compiler detection ] ----
#if defined(__clang__)
#define ORION_COMPILER_CLANG 1

#define ORION_FORCE_INLINE __attribute__((always_inline)) inline
#define ORION_NEVER_INLINE __attribute__((noinline))
#define ORION_RESTRICT_PTR __restrict

#define ORION_BUILTIN_TRAP() __builtin_trap()

#elif defined(__GNUC__) || defined(__GNUG__)
#define ORION_COMPILER_GCC 1

#define ORION_FORCE_INLINE __attribute__((always_inline)) inline
#define ORION_NEVER_INLINE __attribute__((noinline))
#define ORION_RESTRICT_PTR __restrict

#define ORION_BUILTIN_TRAP() __builtin_trap()

#elif defined(_MSC_VER)
#warning "MSCV is not oficially supported and might not work / compile correctly."

#define ORION_COMPILER_MSVC 1

#define ORION_FORCE_INLINE __forceinline
#define ORION_NEVER_INLINE __declspec(noinline)
#define ORION_RESTRICT_PTR __declspec(restrict)

#define ORION_BUILTIN_TRAP() __debugbreak()

#else
#define ORION_COMPILER_NONE 1

#error "Unknown compiler detected."
#endif

// ---- [ Compiler Warnings ] ----
#if defined(ORION_COMPILER_CLANG)
#define ORION_COMPILER_PRAGMA(x) _Pragma(#x)
#define ORION_IGNORE_ALL_WARNINGS_BEGIN                                            \
	ORION_COMPILER_PRAGMA(clang diagnostic push)                                   \
	ORION_COMPILER_PRAGMA(clang diagnostic ignored "-Wmissing-field-initializers") \
	ORION_COMPILER_PRAGMA(clang diagnostic ignored "-Wnullability-completeness")   \
	ORION_COMPILER_PRAGMA(clang diagnostic ignored "-Wsign-conversion")            \
	ORION_COMPILER_PRAGMA(clang diagnostic ignored "-Wunused-parameter")           \
	ORION_COMPILER_PRAGMA(clang diagnostic ignored "-Wunused-private-field")       \
	ORION_COMPILER_PRAGMA(clang diagnostic ignored "-Wunused-variable")
#define ORION_IGNORE_ALL_WARNINGS_END ORION_COMPILER_PRAGMA(clang diagnostic pop)

#elif defined(ORION_COMPILER_GCC)
#define ORION_COMPILER_PRAGMA(x) _Pragma(#x)
#define ORION_IGNORE_ALL_WARNINGS_BEGIN                                          \
	ORION_COMPILER_PRAGMA(GCC diagnostic push)                                   \
	ORION_COMPILER_PRAGMA(GCC diagnostic ignored "-Wmissing-field-initializers") \
	ORION_COMPILER_PRAGMA(GCC diagnostic ignored "-Wunused-parameter")           \
	ORION_COMPILER_PRAGMA(GCC diagnostic ignored "-Wunused-variable")
#define ORION_IGNORE_ALL_WARNINGS_END ORION_COMPILER_PRAGMA(GCC diagnostic pop)

#elif defined(ORION_COMPILER_MSVC)
#define ORION_COMPILER_PRAGMA(x) _Pragma(#x)
#define ORION_IGNORE_ALL_WARNINGS_BEGIN
#define ORION_IGNORE_ALL_WARNINGS_END

#else
#define ORION_COMPILER_PRAGMA(x)
#define ORION_IGNORE_ALL_WARNINGS_BEGIN
#define ORION_IGNORE_ALL_WARNINGS_END
#endif

// ---- [ Dynamic Linking ]  ----
// Export
#ifdef ORION_EXPORT
#if defined(ORION_COMPILER_CLANG) || defined(ORION_COMPILER_GCC)
#define ORION_API extern "C" __attribute__((visibility("default")))
#elif defined(ORION_COMPILER_MSVC)
#define ORION_API extern "C" __decltype(ddlexport)
#else
#error "Cannot define ORION_API, because compiler is unknown."
#endif

// Import
#else
#if defined(ORION_COMPILER_CLANG) || defined(ORION_COMPILER_GCC)
#define ORION_API extern "C"
#elif defined(ORION_COMPILER_MSVC)
#define ORION_API extern "C" __decltype(ddlimport)
#else
#error "Cannot define ORION_API - unknown compiler."
#endif
#endif

// ---- [ Units ] ----
#define ORION_GIGABYTES(x) ((x) * 1024ULL * 1024ULL * 1024ULL)
#define ORION_MEGABYTES(x) ((x) * 1024ULL * 1024ULL)
#define ORION_KILOBYTES(x) ((x) * 1024ULL)
#define ORION_BYTES(x) ((x))

// TODO(SandNoodle): Introduce unit conversion instead of hardcoding these magic numbers.
#define ORION_NANOSECONDS(x) ((x))
#define ORION_MICROSECONDS(x) ((x) * 1'000LL)
#define ORION_MILLISECONDS(x) ((x) * 1'000'000LL)
#define ORION_SECONDS(x) ((x) * 1'000'000'000LL)

// ---- [ Miscellaneous ] ----
#define ORION_EXIT_SUCCESS 0
#define ORION_EXIT_FAILURE 1

// ---- [ Base types ] ----
namespace Orion
{
	using Byte = uint8_t;

	using Bool8  = uint8_t;
	using Bool16 = uint16_t;
	using Bool32 = uint32_t;
	using Bool64 = uint64_t;

	using UInt8  = uint8_t;
	using UInt16 = uint16_t;
	using UInt32 = uint32_t;
	using UInt64 = uint64_t;

	using Int8  = int8_t;
	using Int16 = int16_t;
	using Int32 = int32_t;
	using Int64 = int64_t;

	using Float32 = float;
	using Float64 = double;

	using Char8  = uint8_t;
	using Char16 = uint16_t;
	using Char32 = uint32_t;

	using USize = UInt64;
	using ISize = Int64;

	using IntPtr  = ISize;
	using UIntPtr = USize;
	using NullPtr = decltype(nullptr);

	using CString = const char*;

#if defined(ORION_COMPILER_CLANG) || defined(ORION_COMPILER_GCC)
	using UInt128 = __uint128_t;
	using Int128  = __int128_t;

	static_assert(sizeof(UInt128) == 16, "Expected UInt128 to be 16 bytes.");
	static_assert(sizeof(Int128) == 16, "Expected Int128 to be 16 bytes.");
#else
#error "Cannot declare 128 bit integer types."
#endif
	static_assert(sizeof(Bool8) == 1, "Expected Bool8 to be 1 byte.");
	static_assert(sizeof(Bool16) == 2, "Expected Bool16 to be 2 bytes.");
	static_assert(sizeof(Bool32) == 4, "Expected Bool32 to be 4 bytes.");
	static_assert(sizeof(Bool64) == 8, "Expected Bool64 to be 8 bytes.");

	static_assert(sizeof(UInt8) == 1, "Expected UInt8 to be 1 byte.");
	static_assert(sizeof(UInt16) == 2, "Expected UInt16 to be 2 bytes.");
	static_assert(sizeof(UInt32) == 4, "Expected UInt32 to be 4 bytes.");
	static_assert(sizeof(UInt64) == 8, "Expected UInt64 to be 8 bytes.");

	static_assert(sizeof(Int8) == 1, "Expected Int8 to be 1 byte.");
	static_assert(sizeof(Int16) == 2, "Expected Int16 to be 2 bytes.");
	static_assert(sizeof(Int32) == 4, "Expected Int32 to be 4 bytes.");
	static_assert(sizeof(Int64) == 8, "Expected Int64 to be 8 bytes.");

	static_assert(sizeof(Float32) == 4, "Expected Float32 to be 4 bytes.");
	static_assert(sizeof(Float64) == 8, "Expected Float64 to be 8 bytes.");

	static_assert(sizeof(Char8) == 1, "Expected Char8 to be 1 byte.");
	static_assert(sizeof(Char16) == 2, "Expected Char16 to be 2 bytes.");
	static_assert(sizeof(Char32) == 4, "Expected Char32 to be 4 bytes.");
}  // namespace Orion
