#pragma once

#include "OrionEngine.h"

#if defined(ORION_COMPILER_CLANG)
#include "Platform/Internal/Compiler.Clang.h"

#elif defined(ORION_COMPILER_GCC)
#include "Platform/Internal/Compiler.Gcc.h"

#elif defined(ORION_COMPILER_MSVC)
#include "Platform/Internal/Compiler.Msvc.h"

#else
#include "Platform/Internal/Compiler.None.h"
#endif
