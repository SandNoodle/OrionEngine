#pragma once

#include "OrionEngine.h"

#include "Core/Assert.h"
#include "Core/Standard/Memory/Lifetime.h"
#include "Core/Standard/Traits/TypeComparison.h"
#include "Core/Standard/Traits/TypeQualifiers.h"
#include "Core/Standard/Utility/MoveAndForward.h"

namespace Orion::Engine
{
	template <typename Signature, USize StorageSize = ORION_CONTAINERS_FUNCTION_DEFAULT_STORAGE_SIZE>
	class Function;

	/// @brief Concept that is satisfied by a callable types. Example(s): function pointers, member functions, etc.
	template <typename T, USize StorageSize, typename R, typename... Args>
	concept FunctionCallableKind = !Traits::IsSame<Traits::Decay<T>, Function<R(Args...), StorageSize>>;

	namespace Internal
	{
		template <typename Signature, USize StorageSize>
		class FunctionBase;

		/// @brief Checks whenever a given type T is a function pointer and if so, it's not null.
		template <typename T>
		bool IsFunctionPointerNull(const T&);

		/// @brief Represents a helper structure, that guarantees the correct alignment of the stored callable.
		/// @details Inspired by eastl::function's implementation.
		union FunctionStorageAlignmentHelper
		{
			// clang-format off
			class FunctionStorageAlignmentDummy {};
			// clang-format on

			void (*unused_fn)();
			void (FunctionStorageAlignmentDummy::*unused_member_fn)();
			void* unused_ptr;
			Int64 unused_var;
		};

		/// @brief Represents the actual (inline) storage for the type-erased callable function/object.
		/// @tparam StorageSize Amount of bytes capable of storing the callable.
		template <USize StorageSize>
			requires(StorageSize > 0UL)
		struct FunctionStorage
		{
			public:
			using SizeType      = USize;
			using AlignmentType = FunctionStorageAlignmentHelper;

			static constexpr SizeType k_inline_alignment = alignof(AlignmentType);
			static constexpr SizeType k_inline_size      = sizeof(AlignmentType);

			public:
			alignas(k_inline_alignment) Byte data[k_inline_size];
		};

		/// @brief Enumeration describing the operation, which FunctorManager should perform.
		enum class FunctorManagerOperation : UInt8
		{
			/// @brief Destroy the functor in the storage.
			Destroy,

			/// @brief Copy the functor from source to destination.
			Copy,

			/// @brief Move the functor from source to destination.
			Move,
		};

		/// @brief Helper class for managing functor's inline storage.
		template <typename Functor, typename R, typename... Args>
		class FunctorManager final
		{
			public:
			/// @brief Returns pointer to a Functor, essentially casts \p storage into the correct type.
			/// @param[IN, REQUIRED] storage Storage location of the Functor.
			static Functor* GetFunctorPointer(void* storage) noexcept;

			/// @brief Creates and initializes new Functor from \p fn in a \p storage.
			/// @param[IN, REQUIRED] storage Storage location of the Functor.
			/// @param[IN, REQUIRED] fn Function to be stored.
			template <typename Fn>
			static void CreateFunctor(void* storage, Fn&& fn);

			/// @brief Helper function for managing functor storage operations.
			/// @param[IN, REQUIRED] dst Pointer to a destination storage.
			/// @param[IN, REQUIRED] src Pointer to a source storage.
			/// @param[IN, REQUIRED] op Operation to perform.
			static void Manager(void* dst, void* src, FunctorManagerOperation op) noexcept;

			/// @brief Helper function for calling a functor with given \p args.
			/// @param[IN, REQUIRED] args Arguments to be passed into a functor.
			/// @param[IN, REQUIRED] storage Storage address of the functor.
			/// @returns Result returned by the function.
			static R Invoker(Args... args, void* storage);
		};

		/// @brief Helper class for managing functor's heap storage.
		template <typename Functor, typename R, typename... Args>
		class HeapFunctorManager final
		{
			public:
			/// @brief Returns pointer to a Functor, essentially casts \p storage into the correct type.
			/// @param[IN, REQUIRED] storage Storage location of the Functor.
			static Functor* GetFunctorPointer(void* storage) noexcept;

			/// @brief Creates and initializes new Functor from \p fn in a \p storage.
			/// @param[IN, REQUIRED] storage Storage location of the Functor.
			/// @param[IN, REQUIRED] fn Function to be stored.
			template <typename Fn>
			static void CreateFunctor(void* storage, Fn&& fn);

			/// @brief Helper function for managing functor storage operations.
			/// @param[IN, REQUIRED] dst Pointer to a destination storage.
			/// @param[IN, REQUIRED] src Pointer to a source storage.
			/// @param[IN, REQUIRED] op Operation to perform.
			static void Manager(void* dst, void* src, FunctorManagerOperation op) noexcept;

			/// @brief Helper function for calling a functor with given \p args.
			/// @param[IN, REQUIRED] args Arguments to be passed into a functor.
			/// @param[IN, REQUIRED] storage Storage address of the functor.
			/// @returns Result returned by the function.
			static R Invoker(Args... args, void* storage);
		};

		/// @brief Base class for all function types.
		/// @tparam R Functor's return type.
		/// @tparam Args Functor's signature.
		/// @tparam StorageSize Size of the functor's inline storage.
		template <typename R, typename... Args, USize StorageSize>
		class FunctionBase<R(Args...), StorageSize>
		{
			public:
			using ThisType = FunctionBase;

			private:
			using StorageType      = FunctionStorage<StorageSize>;
			using FunctorInvokeFn  = R (*)(Args..., void*);
			using FunctorManagerFn = void (*)(void*, void*, FunctorManagerOperation);

			private:
			StorageType _storage{};
			FunctorInvokeFn _functor_invoke{ nullptr };
			FunctorManagerFn _functor_manager{ nullptr };

			public:
			FunctionBase() = default;
			FunctionBase(NullPtr) noexcept;
			template <typename Fn>
				requires(FunctionCallableKind<Fn, StorageSize, R, Args...>)
			FunctionBase(Fn&& fn) noexcept;
			FunctionBase(const FunctionBase& other) noexcept;
			FunctionBase(FunctionBase&& other) noexcept;
			~FunctionBase();

			ThisType& operator=(const FunctionBase& other) noexcept;
			ThisType& operator=(FunctionBase&& other) noexcept;
			ThisType& operator=(NullPtr) noexcept;
			template <typename Fn>
				requires(FunctionCallableKind<Fn, StorageSize, R, Args...>)
			ThisType& operator=(Fn&& fn) noexcept;

			/// @brief Invokes the stored callable object with given \p args.
			/// @param[IN, REQUIRED] args Arguments matching the signature of the stored callable.
			/// @return Returns result of the called function.
			R operator()(Args... args) const noexcept;

			/// @brief Verifies if the callable object stored is invokable, i.e., not a nullptr.
			[[nodiscard]] ORION_FORCE_INLINE Bool8 IsValid() const noexcept;

			private:
			template <typename Fn>
				requires(FunctionCallableKind<Fn, StorageSize, R, Args...>)
			void DoCreate(Fn&& fn);
			void DoDestroy() noexcept;
			void DoCopy(const ThisType& other) noexcept;
			void DoMove(ThisType&& other) noexcept;
		};

	}  // namespace Internal

	/// @brief Represents a general-purpose function wrapper capable of storing any callable object (functions, member
	/// functions, etc.) in a typesafe manner.
	/// @warning This implementation does NOT allocate memory on the heap, i.e., storage is fully inlined on the
	/// stack - meaning, that some capturing lambdas may exceed the StorageLimit that was put in place. In that case,
	/// you have to evaluate if you want to remove some captures or increase the StorageSize passed.
	/// @details Implementation is heavily inspired by EASTL and libc++.
	template <typename R, typename... Args, USize StorageSize>
	class Function<R(Args...), StorageSize> : public Internal::FunctionBase<R(Args...), StorageSize>
	{
		public:
		using ThisType   = Function;
		using BaseType   = Internal::FunctionBase<R(Args...), StorageSize>;
		using ReturnType = R;
		using SizeType   = USize;

		public:
		Function() = default;
		Function(NullPtr) noexcept;
		template <typename Fn>
			requires(FunctionCallableKind<Fn, StorageSize, R, Args...>)
		Function(Fn&& fn) noexcept;
		Function(const ThisType&) noexcept;
		Function(ThisType&&) noexcept;
		~Function() noexcept = default;

		Function& operator=(const ThisType&) noexcept;
		Function& operator=(ThisType&&) noexcept;
		ThisType& operator=(NullPtr) noexcept;
		template <typename Fn>
			requires(FunctionCallableKind<Fn, StorageSize, R, Args...>)
		ThisType& operator=(Fn&& fn) noexcept;

		/// @brief Invokes the stored callable object with given \p args.
		/// @param[IN, REQUIRED] args Arguments matching the signature of the stored callable.
		/// @return Returns result of the called function.
		ReturnType operator()(Args... args) const noexcept;

		/// @brief Verifies if the callable object stored is invokable, i.e., not a nullptr.
		[[nodiscard]] ORION_FORCE_INLINE Bool8 IsValid() const noexcept;
	};

	// -- Implementation.
	namespace Internal
	{
		template <typename T>
		bool IsFunctionPointerNull(const T&)
		{
			return false;
		}

		template <typename Result, typename... Arguments>
		bool IsFunctionPointerNull(Result (*const& fn)(Arguments...)) noexcept
		{
			return fn == nullptr;
		}

		template <typename Result, typename Class, typename... Arguments>
		bool IsFunctionPointerNull(Result (Class::* const& fn)(Arguments...)) noexcept
		{
			return fn == nullptr;
		}

		template <typename Result, typename Class, typename... Arguments>
		bool IsFunctionPointerNull(Result (Class::* const& fn)(Arguments...) const) noexcept
		{
			return fn == nullptr;
		}

		template <typename Functor, typename R, typename... Args>
		auto FunctorManager<Functor, R, Args...>::GetFunctorPointer(void* storage) noexcept -> Functor*
		{
			ORION_ASSERT_DEBUG_SLOW(storage);
			return static_cast<Functor*>(storage);
		}

		template <typename Functor, typename R, typename... Args>
		template <typename Fn>
		auto FunctorManager<Functor, R, Args...>::CreateFunctor(void* storage, Fn&& fn) -> void
		{
			::new (GetFunctorPointer(storage)) Functor(Forward<Fn>(fn));
		}

		template <typename Functor, typename R, typename... Args>
		auto FunctorManager<Functor, R, Args...>::Manager(void* dst, void* src, FunctorManagerOperation op) noexcept
			-> void
		{
			switch (op) {
				case FunctorManagerOperation::Destroy:
				{
					ORION_ASSERT_DEBUG_SLOW(dst);
					Memory::DestructItems(GetFunctorPointer(dst), 1);
				} break;
				case FunctorManagerOperation::Copy:
				{
					ORION_ASSERT_DEBUG_SLOW(dst);
					ORION_ASSERT_DEBUG_SLOW(src);
					Memory::ConstructItem(GetFunctorPointer(dst), *GetFunctorPointer(src));
				} break;
				case FunctorManagerOperation::Move:
				{
					ORION_ASSERT_DEBUG_SLOW(dst);
					ORION_ASSERT_DEBUG_SLOW(src);
					Memory::ConstructItem(GetFunctorPointer(dst), Move(*GetFunctorPointer(src)));
					Memory::DestructItems(GetFunctorPointer(src), 1);
				} break;
				default:
					break;
			}
		}

		template <typename Functor, typename R, typename... Args>
		auto FunctorManager<Functor, R, Args...>::Invoker(Args... args, void* storage) -> R
		{
			ORION_ASSERT_DEBUG_SLOW(storage);
			return (*GetFunctorPointer(storage))(Forward<Args>(args)...);
		}
		template <typename R, typename... Args, USize StorageSize>
		FunctionBase<R(Args...), StorageSize>::FunctionBase(NullPtr) noexcept
		{
		}

		template <typename R, typename... Args, USize StorageSize>
		template <typename Fn>
			requires(FunctionCallableKind<Fn, StorageSize, R, Args...>)
		FunctionBase<R(Args...), StorageSize>::FunctionBase(Fn&& fn) noexcept
		{
			DoCreate(Forward<Fn>(fn));
		}

		template <typename R, typename... Args, USize StorageSize>
		FunctionBase<R(Args...), StorageSize>::FunctionBase(const FunctionBase& other) noexcept
		{
			if (other.IsValid()) {
				DoCopy(other);
			}
		}

		template <typename R, typename... Args, USize StorageSize>
		FunctionBase<R(Args...), StorageSize>::FunctionBase(FunctionBase&& other) noexcept
		{
			if (other.IsValid()) {
				DoMove(Move(other));
			}
		}

		template <typename R, typename... Args, USize StorageSize>
		FunctionBase<R(Args...), StorageSize>::~FunctionBase()
		{
			DoDestroy();
		}

		template <typename R, typename... Args, USize StorageSize>
		auto FunctionBase<R(Args...), StorageSize>::operator=(const FunctionBase& other) noexcept -> ThisType&
		{
			if (this != &other) {
				DoDestroy();
				DoCopy(other);
			}
			return *this;
		}

		template <typename R, typename... Args, USize StorageSize>
		auto FunctionBase<R(Args...), StorageSize>::operator=(FunctionBase&& other) noexcept -> ThisType&
		{
			if (this != &other) {
				DoDestroy();
				DoMove(Move(other));
			}
			return *this;
		}

		template <typename R, typename... Args, USize StorageSize>
		auto FunctionBase<R(Args...), StorageSize>::operator=(NullPtr) noexcept -> ThisType&
		{
			DoDestroy();
			_functor_invoke  = nullptr;
			_functor_manager = nullptr;
			return *this;
		}

		template <typename R, typename... Args, USize StorageSize>
		template <typename Fn>
			requires(FunctionCallableKind<Fn, StorageSize, R, Args...>)
		auto FunctionBase<R(Args...), StorageSize>::operator=(Fn&& fn) noexcept -> ThisType&
		{
			DoDestroy();
			DoCreate(Forward<Fn>(fn));
			return *this;
		}

		template <typename R, typename... Args, USize StorageSize>
		auto FunctionBase<R(Args...), StorageSize>::operator()(Args... args) const noexcept -> R
		{
			ORION_ASSERT_DEBUG_SLOW(_functor_invoke);
			return (*_functor_invoke)(Forward<Args>(args)..., const_cast<Byte*>(_storage.data));
		}

		template <typename R, typename... Args, USize StorageSize>
		ORION_FORCE_INLINE auto FunctionBase<R(Args...), StorageSize>::IsValid() const noexcept -> Bool8
		{
			return !!_functor_manager;
		}

		template <typename R, typename... Args, USize StorageSize>
		template <typename Fn>
			requires(FunctionCallableKind<Fn, StorageSize, R, Args...>)
		auto FunctionBase<R(Args...), StorageSize>::DoCreate(Fn&& fn) -> void
		{
			if (!IsFunctionPointerNull<Fn>(fn)) [[likely]] {
				using FunctorManagerType = FunctorManager<Traits::Decay<Fn>, R, Args...>;
				_functor_manager         = &FunctorManagerType::Manager;
				_functor_invoke          = &FunctorManagerType::Invoker;
				FunctorManagerType::CreateFunctor(_storage.data, Forward<Fn>(fn));
			} else {
				_functor_manager = nullptr;
				_functor_invoke  = nullptr;
			}
		}

		template <typename R, typename... Args, USize StorageSize>
		auto FunctionBase<R(Args...), StorageSize>::DoDestroy() noexcept -> void
		{
			if (_functor_manager) {
				_functor_manager(_storage.data, nullptr, FunctorManagerOperation::Destroy);
			}
		}

		template <typename R, typename... Args, USize StorageSize>
		auto FunctionBase<R(Args...), StorageSize>::DoCopy(const ThisType& other) noexcept -> void
		{
			if (other._functor_manager) {
				void* dst = _storage.data;
				void* src = const_cast<Byte*>(other._storage.data);
				(*other._functor_manager)(dst, src, FunctorManagerOperation::Copy);
			}

			_functor_manager = other._functor_manager;
			_functor_invoke  = other._functor_invoke;
		}

		template <typename R, typename... Args, USize StorageSize>
		auto FunctionBase<R(Args...), StorageSize>::DoMove(ThisType&& other) noexcept -> void
		{
			if (other._functor_manager) {
				void* dst = _storage.data;
				void* src = other._storage.data;
				(*other._functor_manager)(dst, src, FunctorManagerOperation::Move);
			}

			_functor_manager       = other._functor_manager;
			_functor_invoke        = other._functor_invoke;
			other._functor_manager = nullptr;
			other._functor_invoke  = nullptr;
		}

	}  // namespace Internal

	template <typename R, typename... Args, USize StorageSize>
	Function<R(Args...), StorageSize>::Function(NullPtr ptr) noexcept : BaseType(ptr)
	{
	}

	template <typename R, typename... Args, USize StorageSize>
	template <typename Fn>
		requires(FunctionCallableKind<Fn, StorageSize, R, Args...>)
	Function<R(Args...), StorageSize>::Function(Fn&& fn) noexcept : BaseType(Forward<Fn>(fn))
	{
	}

	template <typename R, typename... Args, USize StorageSize>
	Function<R(Args...), StorageSize>::Function(const ThisType& other) noexcept : BaseType(other)
	{
	}

	template <typename R, typename... Args, USize StorageSize>
	Function<R(Args...), StorageSize>::Function(ThisType&& other) noexcept : BaseType(Move(other))
	{
	}

	template <typename R, typename... Args, USize StorageSize>
	auto Function<R(Args...), StorageSize>::operator=(const ThisType& other) noexcept -> ThisType&
	{
		BaseType::operator=(other);
		return *this;
	}

	template <typename R, typename... Args, USize StorageSize>
	auto Function<R(Args...), StorageSize>::operator=(ThisType&& other) noexcept -> ThisType&
	{
		BaseType::operator=(Move(other));
		return *this;
	}

	template <typename R, typename... Args, USize StorageSize>
	auto Function<R(Args...), StorageSize>::operator=(NullPtr ptr) noexcept -> ThisType&
	{
		BaseType::operator=(ptr);
		return *this;
	}

	template <typename R, typename... Args, USize StorageSize>
	template <typename Fn>
		requires(FunctionCallableKind<Fn, StorageSize, R, Args...>)
	auto Function<R(Args...), StorageSize>::operator=(Fn&& fn) noexcept -> ThisType&
	{
		BaseType::operator=(Forward<Fn>(fn));
		return *this;
	}

	template <typename R, typename... Args, USize StorageSize>
	auto Function<R(Args...), StorageSize>::operator()(Args... args) const noexcept -> ReturnType
	{
		return BaseType::operator()(Forward<Args>(args)...);
	}

	template <typename R, typename... Args, USize StorageSize>
	ORION_FORCE_INLINE auto Function<R(Args...), StorageSize>::IsValid() const noexcept -> Bool8
	{
		return BaseType::IsValid();
	}
}  // namespace Orion::Engine
