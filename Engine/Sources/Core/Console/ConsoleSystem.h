#pragma once

#include "OrionEngine.h"

#include "Core/Assert.h"
#include "Core/Log/Logger.h"
#include "Core/Standard/Containers/Function.h"
#include "Core/Standard/Containers/HashMap.h"
#include "Core/Standard/Containers/Span.h"
#include "Core/Standard/Containers/String.h"
#include "Core/Standard/Containers/StringView.h"
#include "Core/Standard/EnumFlag.h"
#include "Core/Standard/Memory/Allocators/ArenaAllocator.h"
#include "Core/Standard/Utility/MoveAndForward.h"

namespace Orion::Engine::Console
{
	/// @brief Concept that defines ConsoleVariable types supported by the ConsoleSystem.
	template <typename T>
	concept ConsoleVariableTypeKind = Traits::SameAs<T, Bool8>    //
	                               || Traits::SameAs<T, Int32>    //
	                               || Traits::SameAs<T, Int64>    //
	                               || Traits::SameAs<T, UInt32>   //
	                               || Traits::SameAs<T, UInt64>   //
	                               || Traits::SameAs<T, Float32>  //
	                               || Traits::SameAs<T, Float64>  //
	                               || Traits::SameAs<T, String>   //
		;

	/// @brief Represents properties of a given ConsoleVariable.
	/// Any and all modifications via code are still possible no matter the flags set.
	enum class ConsoleVariableFlags : UInt8
	{
		/// ConsoleVariable that cannot be accessed by users, i.e. has no flags set.
		None = 0x0,

		/// ConsoleVariable can be only accessed in non-distribution builds of the engine.
		Debug = 0x1,

		/// ConsoleVariable can be only read by from console, but not written.
		Read = 0x2,

		/// ConsoleVariable can be written to from console, but not read.
		Write = 0x4,

		/// ConsoleVariable can be modified only by a server, not a client.
		Server = 0x8,

		/// ConsoleVariable's value will be saved into a config file and read upon next startup.
		Persistent = 0x10,

		// -- Combined flags.
		/// ConsoleVariable can be both written AND read from console.
		ReadWrite = Read | Write,

		/// ConsoleVariable that can be only used (modified and read) in non-distribution builds of the engine.
		DebugVariable = Debug | Read | Write,
	};
	ORION_ENUM_FLAG(ConsoleVariableFlags)

	/// @brief Represents properties of a given ConsoleCommand.
	/// Any and all modifications via code are still possible no matter the flags set.
	enum class ConsoleCommandFlags : UInt8
	{
		/// ConsoleCommand that cannot be accessed by users, i.e. has no flags set.
		None = 0x0,

		/// ConsoleCommand can be only accessed in non-distribution builds of the engine.
		Debug = 0x1,

		/// ConsoleCommand can be only read by from console, but not written.
		Read = 0x2,

		/// ConsoleCommand can be only called from console, but not read.
		Call = 0x4,

		/// ConsoleCommand can be called by a server, not a client.
		Server = 0x8,

		// -- Combined flags.
		/// ConsoleCommand can be both read AND called from console.
		ReadCall = Read | Call,

		/// ConsoleCommand that can be only used (read and called) in non-distribution builds of the engine.
		DebugVariable = Debug | Read | Call,
	};
	ORION_ENUM_FLAG(ConsoleCommandFlags)

	/// @brief Enumeration describing result status of executing ConsoleCommand's function.
	enum class ConsoleCommandResult : UInt8
	{
		/// @brief ConsoleCommand has finished its execution successfully.
		Success,

		/// @brief ConsoleCommand cannot be executed, because the amount of arguments doesn't match.
		InvalidArgumentsCount,

		/// @brief ConsoleCommand cannot be executed, because argument's type doesn't match.
		InvalidArgumentType,
	};

	/// @brief Base class for all the different kind of objects handled by the ConsoleSystem, such as ConsoleVariable(s)
	/// or ConsoleCommand(s).
	class IConsoleObject
	{
		private:
		String _name;
		String _description;
		String _usage;

		public:
		constexpr IConsoleObject(StringView name, StringView description, StringView usage);

		/// @brief Returns UNIQUE name of this console object.
		[[nodiscard]] ORION_FORCE_INLINE constexpr StringView Name() const noexcept;

		/// @brief Returns description describing purpose of this console object.
		[[nodiscard]] ORION_FORCE_INLINE constexpr StringView Description() const noexcept;

		/// @brief Returns usage hint to the user.
		[[nodiscard]] ORION_FORCE_INLINE constexpr StringView Usage() const noexcept;
	};

	/// @brief Represents a variable parameter accessible and/or modifiable from the console by a user.
	template <ConsoleVariableTypeKind T>
	class ConsoleVariable : public IConsoleObject
	{
		public:
		using BaseType           = IConsoleObject;
		using ThisType           = ConsoleVariable;
		using ValueType          = T;
		using PointerType        = ValueType*;
		using ConstPointerType   = const ValueType*;
		using ReferenceType      = ValueType&;
		using ConstReferenceType = const ValueType&;

		private:
		ValueType _default_value{};
		ValueType _current_value{};
		ConsoleVariableFlags _flags{ ConsoleVariableFlags::None };

		public:
		ORION_FORCE_INLINE constexpr ConsoleVariable(StringView name,
		                                             ValueType default_value,
		                                             StringView description,
		                                             StringView usage,
		                                             ConsoleVariableFlags flags) noexcept;

		/// @brief Sets value to \p value of this ConsoleVariable.
		/// @param[IN, REQUIRED] value Value to be set to.
		ORION_FORCE_INLINE void SetValue(ValueType value) noexcept;

		/// @brief Returns the current value of this ConsoleVariable.
		ORION_FORCE_INLINE ConstReferenceType Value() const noexcept;

		/// @brief Returns the default value of this ConsoleVariable.
		ORION_FORCE_INLINE ConstReferenceType DefaultValue() const noexcept;

		/// @brief Returns flags associated with this ConsoleVariable.
		ORION_FORCE_INLINE ConsoleVariableFlags Flags() const noexcept;
	};

	/// @brief Represents a function to be called when executing the ConsoleCommand.
	using ConsoleCommandFn = Function<ConsoleCommandResult(ReadonlySpan<StringView>)>;

	/// @brief Represents a console command accessible and/or callable from the console by a user.
	class ConsoleCommand : public IConsoleObject
	{
		public:
		using BaseType = IConsoleObject;
		using ThisType = ConsoleCommand;

		private:
		ConsoleCommandFn _function{ nullptr };
		ConsoleCommandFlags _flags{ ConsoleCommandFlags::None };

		public:
		ORION_FORCE_INLINE constexpr ConsoleCommand(StringView name,
		                                            ConsoleCommandFn function,
		                                            StringView description,
		                                            StringView usage,
		                                            ConsoleCommandFlags flags) noexcept;

		/// @brief Executes this ConsoleCommand with a given set of \p arguments.
		/// @param[IN, REQUIRED] arguments Arguments to be passed into the function.
		ORION_FORCE_INLINE ConsoleCommandResult Execute(ReadonlySpan<StringView> arguments) noexcept;

		/// @brief Returns flags associated with this ConsoleCommand.
		ORION_FORCE_INLINE ConsoleCommandFlags Flags() const noexcept;
	};

	/// @brief ConsoleSystem is a system responsible for managing ConsoleVariables and ConsoleCommands.
	class ConsoleSystem final
	{
		public:
		using ThisType = ConsoleSystem;
		using SizeType = USize;

		private:
		HashMap<StringView, IConsoleObject*> _console_objects_mapping;
		Memory::ArenaAllocator _console_objects_allocator;

		public:
		/// @brief Returns singleton for the ConsoleSystem.
		[[nodiscard]] static constexpr ConsoleSystem& Get() noexcept;

		/// @brief Registers new ConsoleVariable of a given type.
		/// @param[IN, REQUIRED] name Name of the ConsoleVariable to be referred by (MUST BE UNIQUE).
		/// @param[IN, REQUIRED] default_value Initial/default value of this ConsoleVariable.
		/// @param[IN, REQUIRED] description Useful description explaining the purpose of a ConsoleVariable.
		/// @param[IN, REQUIRED] usage Helper description describing the intended use.
		/// @param[IN, OPTIONAL] flags Usage flags associated with this ConsoleVariable.
		template <ConsoleVariableTypeKind T>
		constexpr ConsoleVariable<T>* RegisterConsoleVariable(StringView name,
		                                                      T default_value,
		                                                      StringView description,
		                                                      StringView usage,
		                                                      ConsoleVariableFlags flags
		                                                      = ConsoleVariableFlags::None) noexcept;

		/// @brief Registers new ConsoleCommand.
		/// @param[IN, REQUIRED] name Name of the ConsoleCommand to be referred by (MUST BE UNIQUE).
		/// @param[IN, REQUIRED] function Function to execute when calling this ConsoleCommand.
		/// @param[IN, REQUIRED] description Useful description explaining the purpose of a ConsoleCommand.
		/// @param[IN, REQUIRED] usage Helper description describing the intended use.
		/// @param[IN, OPTIONAL] flags Usage flags associated with this ConsoleCommand.
		constexpr ConsoleCommand* RegisterConsoleCommand(StringView name,
		                                                 ConsoleCommandFn function,
		                                                 StringView description,
		                                                 StringView usage,
		                                                 ConsoleCommandFlags flags
		                                                 = ConsoleCommandFlags::None) noexcept;

		private:
		ConsoleSystem() noexcept = default;
	};

	/// @brief Represents a variable parameter accessible and/or modifiable from the console by a user, and which
	/// automatically registers itself into the ConsoleSystem upon creation.
	template <ConsoleVariableTypeKind T>
	class AutoConsoleVariable final
	{
		public:
		using ThisType           = AutoConsoleVariable;
		using StorageType        = ConsoleVariable<T>;
		using ValueType          = StorageType::ValueType;
		using PointerType        = StorageType::PointerType;
		using ConstPointerType   = StorageType::ConstPointerType;
		using ReferenceType      = StorageType::ReferenceType;
		using ConstReferenceType = StorageType::ConstReferenceType;

		private:
		StorageType* _console_variable{ nullptr };

		public:
		ORION_FORCE_INLINE constexpr AutoConsoleVariable(CString name,
		                                                 ValueType&& default_value,
		                                                 CString description,
		                                                 CString usage,
		                                                 ConsoleVariableFlags flags) noexcept;

		/// @brief Sets value to \p value of this AutoConsoleVariable.
		/// @param[IN, REQUIRED] value Value to be set to.
		ORION_FORCE_INLINE void SetValue(ValueType value) noexcept;

		/// @brief Returns the current value of this AutoConsoleVariable.
		ORION_FORCE_INLINE ConstReferenceType Value() const noexcept;

		/// @brief Returns the default value of this AutoConsoleVariable.
		ORION_FORCE_INLINE ConstReferenceType DefaultValue() const noexcept;

		/// @brief Returns flags associated with this AutoConsoleVariable.
		ORION_FORCE_INLINE ConsoleVariableFlags Flags() const noexcept;
	};

	/// @brief Represents a console command accessible and/or callable from the console by a user, and which
	/// automatically registers itself into the ConsoleSystem upon creation.
	class AutoConsoleCommand final
	{
		public:
		using ThisType    = AutoConsoleCommand;
		using StorageType = ConsoleCommand;

		private:
		StorageType* _console_command{ nullptr };

		public:
		ORION_FORCE_INLINE constexpr AutoConsoleCommand(CString name,
		                                                ConsoleCommandFn function,
		                                                CString description,
		                                                CString usage,
		                                                ConsoleCommandFlags flags) noexcept;

		/// @brief Executes this AutoConsoleCommand with a given set of \p arguments.
		/// @param[IN, REQUIRED] arguments Arguments to be passed into the function.
		ORION_FORCE_INLINE ConsoleCommandResult Execute(ReadonlySpan<StringView> arguments) noexcept;

		/// @brief Returns flags associated with this AutoConsoleCommand.
		ORION_FORCE_INLINE ConsoleCommandFlags Flags() const noexcept;
	};

	// -- Implementation.
	constexpr IConsoleObject::IConsoleObject(StringView name, StringView description, StringView usage)
		: _name(name.Data(), name.Size()),
		  _description(description.Data(), description.Size()),
		  _usage(usage.Data(), usage.Size())
	{
	}

	ORION_FORCE_INLINE constexpr StringView IConsoleObject::Name() const noexcept
	{
		return StringView(_name.Data(), _name.Size());
	}

	ORION_FORCE_INLINE constexpr StringView IConsoleObject::Description() const noexcept
	{
		return StringView(_description.Data(), _description.Size());
	}

	ORION_FORCE_INLINE constexpr StringView IConsoleObject::Usage() const noexcept
	{
		return StringView(_usage.Data(), _usage.Size());
	}

	template <ConsoleVariableTypeKind T>
	ORION_FORCE_INLINE constexpr ConsoleVariable<T>::ConsoleVariable(StringView name,
	                                                                 ValueType default_value,
	                                                                 StringView description,
	                                                                 StringView usage,
	                                                                 ConsoleVariableFlags flags) noexcept
		: BaseType(name, description, usage),
		  _default_value(default_value),
		  _current_value(default_value),
		  _flags(flags)
	{
	}

	template <ConsoleVariableTypeKind T>
	ORION_FORCE_INLINE auto ConsoleVariable<T>::SetValue(ValueType value) noexcept -> void
	{
		_current_value = value;
	}

	template <ConsoleVariableTypeKind T>
	ORION_FORCE_INLINE auto ConsoleVariable<T>::Value() const noexcept -> ConstReferenceType
	{
		return _current_value;
	}

	template <ConsoleVariableTypeKind T>
	ORION_FORCE_INLINE auto ConsoleVariable<T>::DefaultValue() const noexcept -> ConstReferenceType
	{
		return _default_value;
	}

	template <ConsoleVariableTypeKind T>
	ORION_FORCE_INLINE auto ConsoleVariable<T>::Flags() const noexcept -> ConsoleVariableFlags
	{
		return _flags;
	}

	ORION_FORCE_INLINE constexpr ConsoleCommand::ConsoleCommand(StringView name,
	                                                            ConsoleCommandFn function,
	                                                            StringView description,
	                                                            StringView usage,
	                                                            ConsoleCommandFlags flags) noexcept
		: BaseType(name, description, usage), _function(Move(function)), _flags(flags)
	{
	}

	ORION_FORCE_INLINE auto ConsoleCommand::Execute(ReadonlySpan<StringView> arguments) noexcept -> ConsoleCommandResult
	{
		ORION_ASSERT_DEBUG_SLOW(_function.IsValid());
		return _function(arguments);
	}

	ORION_FORCE_INLINE auto ConsoleCommand::Flags() const noexcept -> ConsoleCommandFlags
	{
		return _flags;
	}

	constexpr auto ConsoleSystem::Get() noexcept -> ThisType&
	{
		static ConsoleSystem console_system;
		return console_system;
	}

	template <ConsoleVariableTypeKind T>
	constexpr auto ConsoleSystem::RegisterConsoleVariable(StringView name,
	                                                      T default_value,
	                                                      StringView description,
	                                                      StringView usage,
	                                                      ConsoleVariableFlags flags) noexcept -> ConsoleVariable<T>*
	{
		ORION_ASSERT_DEBUG(!name.IsEmpty(),
		                   "Cannot create ConsoleVariable, because name was not provided (size == 0).");
		ORION_ASSERT_DEBUG(!description.IsEmpty(),
		                   "Cannot create ConsoleVariable, because description was not provided (size == 0).");
		ORION_ASSERT_DEBUG(!usage.IsEmpty(),
		                   "Cannot create ConsoleVariable, because usage was not provided (size == 0).");

		if (_console_objects_mapping.Contains(name)) {
			ORION_LOG_WARN(
				"Cannot create ConsoleVariable, because ConsoleObject with this name already exists (name == '{}').",
				name);
			return nullptr;
		}

		ConsoleVariable<T>* variable = Memory::AllocateConstruct<ConsoleVariable<T>>(
			_console_objects_allocator, name, Move(default_value), description, usage, flags);
		if (!variable) {
			ORION_LOG_WARN("Cannot create ConsoleVariable, because its allocation failed (nullptr).");
			return nullptr;
		}

		_console_objects_mapping.Insert(name, variable);
		return variable;
	}

	constexpr auto ConsoleSystem::RegisterConsoleCommand(StringView name,
	                                                     ConsoleCommandFn function,
	                                                     StringView description,
	                                                     StringView usage,
	                                                     ConsoleCommandFlags flags) noexcept -> ConsoleCommand*
	{
		ORION_ASSERT_DEBUG(!name.IsEmpty(), "Cannot create ConsoleCommand, because name was not provided (size == 0).");
		ORION_ASSERT_DEBUG(!description.IsEmpty(),
		                   "Cannot create ConsoleCommand, because description was not provided (size == 0).");
		ORION_ASSERT_DEBUG(!usage.IsEmpty(),
		                   "Cannot create ConsoleCommand, because usage was not provided (size == 0).");

		if (_console_objects_mapping.Contains(name)) {
			ORION_LOG_WARN(
				"Cannot create ConsoleCommand, because ConsoleObject with this name already exists (name == '{}').",
				name);
			return nullptr;
		}

		ConsoleCommand* command = Memory::AllocateConstruct<ConsoleCommand>(
			_console_objects_allocator, name, Move(function), description, usage, flags);
		if (!command) {
			ORION_LOG_WARN("Cannot create ConsoleCommand, because its allocation failed (nullptr).");
			return nullptr;
		}

		_console_objects_mapping.Insert(name, command);
		return command;
	}

	template <ConsoleVariableTypeKind T>
	ORION_FORCE_INLINE constexpr AutoConsoleVariable<T>::AutoConsoleVariable(CString name,
	                                                                         ValueType&& default_value,
	                                                                         CString description,
	                                                                         CString usage,
	                                                                         ConsoleVariableFlags flags) noexcept
		: _console_variable(ConsoleSystem::Get().RegisterConsoleVariable(StringView(name),
		                                                                 Move(default_value),
		                                                                 StringView(description),
		                                                                 StringView(usage),
		                                                                 flags))
	{
	}

	template <ConsoleVariableTypeKind T>
	ORION_FORCE_INLINE auto AutoConsoleVariable<T>::SetValue(ValueType value) noexcept -> void
	{
		ORION_ASSERT_DEBUG_SLOW(_console_variable);
		return _console_variable->SetValue(Move(value));
	}

	template <ConsoleVariableTypeKind T>
	ORION_FORCE_INLINE auto AutoConsoleVariable<T>::Value() const noexcept -> ConstReferenceType
	{
		ORION_ASSERT_DEBUG_SLOW(_console_variable);
		return _console_variable->Value();
	}

	template <ConsoleVariableTypeKind T>
	ORION_FORCE_INLINE auto AutoConsoleVariable<T>::DefaultValue() const noexcept -> ConstReferenceType
	{
		ORION_ASSERT_DEBUG_SLOW(_console_variable);
		return _console_variable->DefaultValue();
	}

	template <ConsoleVariableTypeKind T>
	ORION_FORCE_INLINE auto AutoConsoleVariable<T>::Flags() const noexcept -> ConsoleVariableFlags
	{
		ORION_ASSERT_DEBUG_SLOW(_console_variable);
		return _console_variable->Flags();
	}

	ORION_FORCE_INLINE constexpr AutoConsoleCommand::AutoConsoleCommand(CString name,
	                                                                    ConsoleCommandFn function,
	                                                                    CString description,
	                                                                    CString usage,
	                                                                    ConsoleCommandFlags flags) noexcept
		: _console_command(ConsoleSystem::Get().RegisterConsoleCommand(StringView(name),
		                                                               Move(function),
		                                                               StringView(description),
		                                                               StringView(usage),
		                                                               flags))
	{
	}

	ORION_FORCE_INLINE auto AutoConsoleCommand::Execute(ReadonlySpan<StringView> arguments) noexcept
		-> ConsoleCommandResult
	{
		ORION_ASSERT_DEBUG_SLOW(_console_command);
		return _console_command->Execute(arguments);
	}

	ORION_FORCE_INLINE auto AutoConsoleCommand::Flags() const noexcept -> ConsoleCommandFlags
	{
		ORION_ASSERT_DEBUG_SLOW(_console_command);
		return _console_command->Flags();
	}

}  // namespace Orion::Engine::Console
