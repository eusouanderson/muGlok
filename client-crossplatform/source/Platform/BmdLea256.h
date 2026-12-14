#pragma once

#include <cstddef>
#include <cstdint>

namespace platform
{
	constexpr std::size_t kBmdV15BlockSize = 16;

	// Decrypts a Webzen BMD version 15 (0x0F) payload using LEA-256 ECB.
	// Returns false if pointers are null, size is zero, or size is not a multiple of 16 bytes.
	// Supports in-place (input == output) or out-of-place decryption.
	bool DecryptBmdV15Payload(const std::uint8_t* input, std::size_t size, std::uint8_t* output);
}
