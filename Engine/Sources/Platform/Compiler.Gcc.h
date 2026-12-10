#pragma once

#if defined(ORION_COMPILER_GCC)

namespace Orion::Engine::Platform::Compiler
{
	// NOLINTBEGIN(readability-identifier-naming)
	template <typename T>
	inline constexpr bool IsTriviallyConstructible = __is_trivially_constructible(T);

	template <class T>
	inline constexpr bool IsTriviallyCopyable = __is_trivially_copyable(T);

#if __has_builtin(__is_trivially_destructible)
	template <class T>
	inline constexpr bool IsTriviallyDestructible = __is_trivially_destructible(T);
#elif __has_builtin(__has_trivial_destructor)
	template <class T>
	inline constexpr bool IsTriviallyDestructible = __has_trivial_destructor(T);
#else
#error "__is_trivially_destructible nor __has_trivial_destructor is available for this version of the GCC compiler."
#endif

	template <typename T, typename... Args>
	inline constexpr bool IsConstructible = __is_constructible(T, Args...);

	template <typename T, typename U>
	inline constexpr bool IsAssignable = __is_assignable(T, U);

	template <typename T>
	inline constexpr bool IsEnum = __is_enum(T);

	template <typename T>
	inline constexpr bool IsScopedEnum = __is_scoped_enum(T);

	template <typename T>
	inline constexpr bool IsFunction = __is_function(T);

	namespace Internal
	{
		template <typename T>
		struct UnderlyingType
		{
			using Type = __underlying_type(T);
		};
	}  // namespace Internal

	template <typename T>
		requires(IsEnum<T>)
	using UnderlyingType = Internal::UnderlyingType<T>::Type;
	// NOLINTEND(readability-identifier-naming)

	namespace Atomic
	{
		static constexpr UInt8 k_memory_order_relaxed                 = __ATOMIC_RELAXED;
		static constexpr UInt8 k_memory_order_consume                 = __ATOMIC_CONSUME;
		static constexpr UInt8 k_memory_order_acquire                 = __ATOMIC_ACQUIRE;
		static constexpr UInt8 k_memory_order_release                 = __ATOMIC_RELEASE;
		static constexpr UInt8 k_memory_order_acquire_release         = __ATOMIC_ACQ_REL;
		static constexpr UInt8 k_memory_order_sequentially_consistent = __ATOMIC_SEQ_CST;

		template <typename T>
		ORION_FORCE_INLINE void AtomicStore(volatile T* ptr, T desired_value, UInt8 memory_order) noexcept
		{
			__atomic_store(ptr, &desired_value, memory_order);
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE T AtomicLoad(const volatile T* ptr, UInt8 memory_order) noexcept
		{
			// NOTE: We can't use __atomic_load_n here, because GCC does not provide float/double overloads for it.
			alignas(T) Byte buffer[sizeof(T)];
			T* dst = reinterpret_cast<T*>(buffer);
			__atomic_load(ptr, dst, memory_order);
			return *dst;
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE T AtomicExchange(volatile T* ptr, T desired_value, UInt8 memory_order) noexcept
		{
			// NOTE: We can't use __atomic_exchange_n here, because GCC does not provide float/double overloads for it.
			alignas(T) Byte buffer[sizeof(T)];
			T* dst = reinterpret_cast<T*>(buffer);
			__atomic_exchange(ptr, &desired_value, dst, memory_order);
			return *dst;
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE Bool8 AtomicCompareExchangeWeak(volatile T* ptr,
		                                                                 T& expected_value,
		                                                                 T desired_value,
		                                                                 UInt8 success_order,
		                                                                 UInt8 failure_order) noexcept
		{
			return __atomic_compare_exchange(ptr, &expected_value, &desired_value, true, success_order, failure_order);
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE Bool8 AtomicCompareExchangeStrong(volatile T* ptr,
		                                                                   T& expected_value,
		                                                                   T desired_value,
		                                                                   UInt8 success_order,
		                                                                   UInt8 failure_order) noexcept
		{
			return __atomic_compare_exchange(ptr, &expected_value, &desired_value, false, success_order, failure_order);
		}

		ORION_FORCE_INLINE void AtomicThreadFence(UInt8 memory_order) noexcept
		{
			__atomic_thread_fence(memory_order);
		}

		template <typename T>
		concept HasAtomicFetchAddOverload = requires(T t) { __atomic_fetch_sub(&t, t, 0); };

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE T AtomicFetchAdd(volatile T* ptr, T desired_value, UInt8 memory_order) noexcept
		{
			if constexpr (HasAtomicFetchAddOverload<T>) {
				return __atomic_fetch_add(ptr, desired_value, memory_order);
			} else {
				T old_value = AtomicLoad(ptr, k_memory_order_relaxed);
				T new_value = old_value + desired_value;
				while (!AtomicCompareExchangeWeak(ptr, old_value, new_value, memory_order, k_memory_order_relaxed)) {
					new_value = old_value + desired_value;
				}
				return old_value;
			}
		}

		template <typename T>
		concept HasAtomicFetchSubOverload = requires(T t) { __atomic_fetch_sub(&t, t, 0); };

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE T AtomicFetchSub(volatile T* ptr, T desired_value, UInt8 memory_order) noexcept
		{
			if constexpr (HasAtomicFetchSubOverload<T>) {
				return __atomic_fetch_sub(ptr, desired_value, memory_order);
			} else {
				T old_value = AtomicLoad(ptr, k_memory_order_relaxed);
				T new_value = old_value - desired_value;
				while (!AtomicCompareExchangeWeak(ptr, old_value, new_value, memory_order, k_memory_order_relaxed)) {
					new_value = old_value - desired_value;
				}
				return old_value;
			}
		}

		template <typename T>
		concept HasAtomicFetchMinMax = requires(T t) {
			__atomic_fetch_min(&t, t, 0);
			__atomic_fetch_max(&t, t, 0);
		};

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE T AtomicFetchMax(volatile T* ptr, T desired_value, UInt8 memory_order) noexcept
		{
			if constexpr (HasAtomicFetchMinMax<T>) {
				return __atomic_fetch_max(ptr, desired_value, memory_order);
			} else {
				T old_value = AtomicLoad(ptr, k_memory_order_relaxed);
				T new_value = old_value > desired_value ? old_value : desired_value;
				while (!AtomicCompareExchangeWeak(ptr, old_value, new_value, memory_order, k_memory_order_relaxed)) {
					new_value = old_value > desired_value ? old_value : desired_value;
				}
				return old_value;
			}
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE T AtomicFetchMin(volatile T* ptr, T desired_value, UInt8 memory_order) noexcept
		{
			if constexpr (HasAtomicFetchMinMax<T>) {
				return __atomic_fetch_min(ptr, desired_value, memory_order);
			} else {
				T old_value = AtomicLoad(ptr, k_memory_order_relaxed);
				T new_value = old_value < desired_value ? old_value : desired_value;
				while (!AtomicCompareExchangeWeak(ptr, old_value, new_value, memory_order, k_memory_order_relaxed)) {
					new_value = old_value < desired_value ? old_value : desired_value;
				}
				return old_value;
			}
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE T AtomicFetchAnd(volatile T* ptr, T desired_value, UInt8 memory_order) noexcept
		{
			return __atomic_fetch_and(ptr, desired_value, memory_order);
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE T AtomicFetchOr(volatile T* ptr, T desired_value, UInt8 memory_order) noexcept
		{
			return __atomic_fetch_or(ptr, desired_value, memory_order);
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE T AtomicFetchXor(volatile T* ptr, T desired_value, UInt8 memory_order) noexcept
		{
			return __atomic_fetch_xor(ptr, desired_value, memory_order);
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE T AtomicIsLockFree(const volatile T* ptr) noexcept
		{
			return __atomic_is_lock_free(sizeof(T), ptr);
		}
	}  // namespace Atomic

	namespace Memory
	{
		[[nodiscard]] ORION_FORCE_INLINE constexpr void* MemoryAllocate(USize size_in_bytes) noexcept
		{
			return __builtin_malloc(size_in_bytes);
		}

		ORION_FORCE_INLINE constexpr void MemoryFree(void* ptr) noexcept
		{
			return __builtin_free(ptr);
		}

		ORION_FORCE_INLINE constexpr void MemoryCopy(void* dst, const void* src, USize size_in_bytes) noexcept
		{
			__builtin_memcpy(dst, src, size_in_bytes);
		}

		ORION_FORCE_INLINE constexpr void MemoryMove(void* dst, const void* src, USize size_in_bytes) noexcept
		{
			__builtin_memmove(dst, src, size_in_bytes);
		}

		ORION_FORCE_INLINE constexpr void MemorySet(void* dst, Int32 value, USize size_in_bytes) noexcept
		{
			__builtin_memset(dst, value, size_in_bytes);
		}

		ORION_FORCE_INLINE constexpr void MemoryZero(void* dst, USize size_in_bytes) noexcept
		{
			__builtin_memset(dst, 0, size_in_bytes);
		}

		ORION_FORCE_INLINE constexpr int MemoryCompare(const void* lhs, const void* rhs, USize size_in_bytes) noexcept
		{
			return __builtin_memcmp(lhs, rhs, size_in_bytes);
		}
	}  // namespace Memory

	namespace Math
	{
		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Int32 PopCount(T value) noexcept
		{
			return __builtin_popcountg(value);
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Int32 CountLeadingZeroes(T value, Int32 fallback_value) noexcept
		{
			return __builtin_clzg(value, fallback_value);
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Int32 CountTrailingZeroes(T value, Int32 fallback_value) noexcept
		{
			return __builtin_ctzg(value, fallback_value);
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Int32 CountLeadingOnes(T value, Int32 fallback_value) noexcept
		{
			return __builtin_clzg(~value, fallback_value);
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Int32 CountTrailingOnes(T value, Int32 fallback_value) noexcept
		{
			return __builtin_ctzg(~value, fallback_value);
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE constexpr T Abs(T v) noexcept
		{
			ORION_IGNORE_PARAM(v);
			static_assert(false && "Abs is not implemented for type.");
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE constexpr T Sin(T v) noexcept
		{
			ORION_IGNORE_PARAM(v);
			static_assert(false && "Sin is not implemented for type.");
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE constexpr T Cos(T v) noexcept
		{
			ORION_IGNORE_PARAM(v);
			static_assert(false && "Cos is not implemented for type.");
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE constexpr T Tan(T v) noexcept
		{
			ORION_IGNORE_PARAM(v);
			static_assert(false && "Tan is not implemented for type.");
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE constexpr T ACos(T v) noexcept
		{
			ORION_IGNORE_PARAM(v);
			static_assert(false && "ACos is not implemented for type.");
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE constexpr T ASin(T v) noexcept
		{
			ORION_IGNORE_PARAM(v);
			static_assert(false && "ASin is not implemented for type.");
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE constexpr T ATan(T v) noexcept
		{
			ORION_IGNORE_PARAM(v);
			static_assert(false && "ATan is not implemented for type.");
		}

		template <typename T>
		[[nodiscard]] ORION_FORCE_INLINE constexpr T ATan2(T y, T x) noexcept
		{
			ORION_IGNORE_PARAM(y);
			ORION_IGNORE_PARAM(x);
			static_assert(false && "ATan2 is not implemented for type.");
		}

		// -- Implementation.
		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float32 Abs<Float32>(Float32 v) noexcept
		{
			return __builtin_fabsf(v);
		}

		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float64 Abs<Float64>(Float64 v) noexcept
		{
			return __builtin_fabs(v);
		}

		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float32 Sin<Float32>(Float32 v) noexcept
		{
			return __builtin_sinf(v);
		}

		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float64 Sin<Float64>(Float64 v) noexcept
		{
			return __builtin_sin(v);
		}

		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float32 Cos<Float32>(Float32 v) noexcept
		{
			return __builtin_cosf(v);
		}

		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float64 Cos<Float64>(Float64 v) noexcept
		{
			return __builtin_cos(v);
		}

		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float32 Tan<Float32>(Float32 v) noexcept
		{
			return __builtin_tanf(v);
		}

		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float64 Tan<Float64>(Float64 v) noexcept
		{
			return __builtin_tan(v);
		}

		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float32 ACos<Float32>(Float32 v) noexcept
		{
			return __builtin_acosf(v);
		}

		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float64 ACos<Float64>(Float64 v) noexcept
		{
			return __builtin_acos(v);
		}

		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float32 ASin<Float32>(Float32 v) noexcept
		{
			return __builtin_asinf(v);
		}

		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float64 ASin<Float64>(Float64 v) noexcept
		{
			return __builtin_asin(v);
		}

		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float32 ATan<Float32>(Float32 v) noexcept
		{
			return __builtin_atanf(v);
		}

		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float64 ATan<Float64>(Float64 v) noexcept
		{
			return __builtin_atan(v);
		}

		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float32 ATan2<Float32>(Float32 y, Float32 x) noexcept
		{
			return __builtin_atan2f(y, x);
		}

		template <>
		[[nodiscard]] ORION_FORCE_INLINE constexpr Float64 ATan2<Float64>(Float64 y, Float64 x) noexcept
		{
			return __builtin_atan2(y, x);
		}
	}  // namespace Math
}  // namespace Orion::Engine::Platform::Compiler

#endif
