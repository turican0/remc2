#pragma once

// RNC ProPack decompression (methods 1 and 2), as used by all packed files of Magic Carpet 1 / Hidden Worlds / 2:
// "RNC" + method byte, then big endian: unpacked size, packed size, unpacked CRC, packed CRC, leeway, chunk count.

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Rnc
{
	constexpr size_t kHeaderSize = 0x12;

	enum class Error
	{
		None = 0,
		CorruptedData = 4,
		UnpackedCrc = 5,
		WrongHeader = 6,
		PackedSizeTooBig = 7,
		Locked = 9,
		NeedsKey = 10,
	};

	// true when data starts with "RNC" 01 (the only method the games use)
	bool IsPacked(const uint8_t* data, size_t size);

	uint32_t UnpackedSize(const uint8_t* header);
	uint32_t PackedSize(const uint8_t* header); // without the header

	// Unpacks one RNC block starting at data. The result has UnpackedSize bytes even on an error (the part that was
	// decoded, the rest zero); the error is returned in error when given.
	std::vector<uint8_t> Unpack(const uint8_t* data, size_t size, Error* error = nullptr);

	// The file unpacked when it is RNC, otherwise as it is. Empty when it can not be read.
	std::vector<uint8_t> ReadFile(const char* path, Error* error = nullptr);

	const char* ErrorText(Error error);
}
