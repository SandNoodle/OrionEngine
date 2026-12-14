#pragma once

/// @brief Defines opaque handle to some structure. Useful for hiding implementation details.
/// @param[IN, REQUIRED] type Type for which handle will get generated.
#define ORION_DEFINE_OPAQUE_HANDLE(type) typedef struct type* type##Handle;

/// @brief Defines opaque handle to some class. Useful for hiding implementation details.
/// @param[IN, REQUIRED] type Type for which handle will get generated.
#define ORION_DEFINE_OPAQUE_HANDLE_CLASS(type) typedef class type* type##Handle;

/// @brief Defines untyped handle to some structure.
/// @warning This is an alias to a `void*`. User MUST know the correct type to cast to.
/// @param[IN, REQUIRED] name Name of the handle.
#define ORION_DEFINE_UNTYPED_HANDLE(name) typedef void* name;
