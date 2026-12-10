#include "Platform/FileSystem/Storage/MemoryStorage.h"

namespace Orion::Engine::Platform::FileSystem
{
	StringView MemoryStorageProvider::Protocol() noexcept
	{
		return StringView("memory://");
	}

	Optional<IOError> MemoryStorageProvider::Create([[maybe_unused]] StringView path) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	Optional<IOError> MemoryStorageProvider::Remove([[maybe_unused]] StringView path) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	IOResult<IStorageFileWriter*> MemoryStorageProvider::Write([[maybe_unused]] StringView path) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	IOResult<IStorageFileReader*> MemoryStorageProvider::Read([[maybe_unused]] StringView path) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	IOResult<StorageStatInfo> MemoryStorageProvider::Stat([[maybe_unused]] StringView path) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}

	Vector<StorageStatInfo> MemoryStorageProvider::List([[maybe_unused]] StringView path,
	                                                    [[maybe_unused]] StorageListOption list_option) noexcept
	{
		ORION_NOT_IMPLEMENTED();
	}
}  // namespace Orion::Engine::Platform::FileSystem
