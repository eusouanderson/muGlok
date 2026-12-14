// Offline unit tests for Webzen BMD v15 (0x0F) LEA-256 ECB decryption.
// Not compiled into production binaries.
#include "Platform/BmdLea256.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace
{
	int g_failed = 0;
	int g_passed = 0;

	void Check(bool condition, const char* name)
	{
		if (condition)
		{
			++g_passed;
			std::printf("PASS: %s\n", name);
		}
		else
		{
			++g_failed;
			std::printf("FAIL: %s\n", name);
		}
	}

	bool ReadWholeFile(const char* path, std::vector<std::uint8_t>* out)
	{
		if (out == nullptr)
		{
			return false;
		}
		FILE* fp = std::fopen(path, "rb");
		if (fp == nullptr)
		{
			return false;
		}
		std::fseek(fp, 0, SEEK_END);
		const long len = std::ftell(fp);
		std::fseek(fp, 0, SEEK_SET);
		if (len <= 0)
		{
			std::fclose(fp);
			return false;
		}
		out->resize(static_cast<std::size_t>(len));
		const std::size_t got = std::fread(out->data(), 1, static_cast<std::size_t>(len), fp);
		std::fclose(fp);
		return got == static_cast<std::size_t>(len);
	}

	std::vector<std::uint8_t> MapFileDecryptLegacyV12(const std::uint8_t* src, std::size_t size)
	{
		constexpr std::uint8_t kXorKey[16] = {
			0xd1, 0x73, 0x52, 0xf6, 0xd2, 0x9a, 0xcb, 0x27,
			0x3e, 0xaf, 0x59, 0x31, 0x37, 0xb3, 0xe7, 0xa2
		};
		std::vector<std::uint8_t> out(size);
		std::uint8_t map_key = 0x5E;
		for (std::size_t i = 0; i < size; ++i)
		{
			out[i] = static_cast<std::uint8_t>((src[i] ^ kXorKey[i % 16]) - map_key);
			map_key = static_cast<std::uint8_t>(src[i] + 0x3D);
		}
		return out;
	}

	std::uint16_t ReadU16Le(const std::uint8_t* p)
	{
		return static_cast<std::uint16_t>(p[0]) | (static_cast<std::uint16_t>(p[1]) << 8);
	}

	std::uint32_t ReadU32Le(const std::uint8_t* p)
	{
		return static_cast<std::uint32_t>(p[0])
			| (static_cast<std::uint32_t>(p[1]) << 8)
			| (static_cast<std::uint32_t>(p[2]) << 16)
			| (static_cast<std::uint32_t>(p[3]) << 24);
	}
}

int main()
{
	// 1. Parameter validation
	std::uint8_t dummy[32] = { 0 };
	Check(!platform::DecryptBmdV15Payload(nullptr, 16, dummy), "Rejects null input pointer");
	Check(!platform::DecryptBmdV15Payload(dummy, 16, nullptr), "Rejects null output pointer");
	Check(!platform::DecryptBmdV15Payload(dummy, 0, dummy), "Rejects zero payload size");
	Check(!platform::DecryptBmdV15Payload(dummy, 15, dummy), "Rejects non-block size (15 bytes)");
	Check(!platform::DecryptBmdV15Payload(dummy, 17, dummy), "Rejects non-block size (17 bytes)");

	// 2. Known-answer test vector (first 16-byte block from Webzen BMD v15)
	const std::uint8_t cipher16[16] = {
		0x64u, 0xd8u, 0x2bu, 0x4bu, 0x56u, 0x16u, 0xf0u, 0x81u,
		0x6bu, 0x94u, 0x43u, 0xecu, 0x63u, 0x3au, 0xc3u, 0x8au
	};
	const std::uint8_t expected_plain16[16] = {
		0x44u, 0x3au, 0x5cu, 0x57u, 0x65u, 0x62u, 0x7au, 0x65u,
		0x6eu, 0x20u, 0x57u, 0x6fu, 0x72u, 0x6bu, 0x5cu, 0x4du
	};
	std::uint8_t out_of_place[16] = { 0 };
	Check(platform::DecryptBmdV15Payload(cipher16, sizeof(cipher16), out_of_place)
		&& std::memcmp(out_of_place, expected_plain16, 16) == 0,
		"Known-answer 16-byte LEA-256 ECB vector decrypts out-of-place");

	std::uint8_t in_place[16];
	std::memcpy(in_place, cipher16, sizeof(in_place));
	Check(platform::DecryptBmdV15Payload(in_place, sizeof(in_place), in_place)
		&& std::memcmp(in_place, expected_plain16, 16) == 0,
		"Known-answer 16-byte LEA-256 ECB vector decrypts identically in-place");

	// 3. Optional local file parity check when I:\RealMu & staging exist
	std::vector<std::uint8_t> realmu_angel;
	std::vector<std::uint8_t> staging_angel;
	if (ReadWholeFile("/mnt/i/RealMu/Data/Player/Angel.bmd", &realmu_angel)
		&& ReadWholeFile("/mnt/i/MuGlok-Dev/run-pc-test/Data/Player/Angel.bmd", &staging_angel))
	{
		const std::uint32_t v15_len = ReadU32Le(&realmu_angel[4]);
		const std::uint32_t v12_len = ReadU32Le(&staging_angel[4]);
		std::vector<std::uint8_t> v15_dec(v15_len);
		const bool ok = realmu_angel[3] == 15
			&& staging_angel[3] == 12
			&& v15_len + 8 <= realmu_angel.size()
			&& v12_len + 8 <= staging_angel.size()
			&& platform::DecryptBmdV15Payload(&realmu_angel[8], v15_len, v15_dec.data());
		const std::vector<std::uint8_t> v12_dec = MapFileDecryptLegacyV12(&staging_angel[8], v12_len);
		const std::uint16_t meshes = ReadU16Le(&v15_dec[32]);
		const std::uint16_t bones = ReadU16Le(&v15_dec[34]);
		const std::uint16_t actions = ReadU16Le(&v15_dec[36]);
		Check(ok && meshes == 2 && bones == 51 && actions == 1
			&& std::memcmp(v15_dec.data(), v12_dec.data(), v12_dec.size()) == 0,
			"Local parity: RealMu Angel.bmd v15 matches staging v12 byte-for-byte");
	}

	std::vector<std::uint8_t> helm74;
	if (ReadWholeFile("/mnt/i/RealMu/Data/Player/HelmMale74.bmd", &helm74))
	{
		const std::uint32_t v15_len = ReadU32Le(&helm74[4]);
		std::vector<std::uint8_t> dec(v15_len);
		const bool ok = helm74[3] == 15
			&& v15_len + 8 <= helm74.size()
			&& platform::DecryptBmdV15Payload(&helm74[8], v15_len, dec.data());
		const std::uint16_t meshes = ReadU16Le(&dec[32]);
		const std::uint16_t bones = ReadU16Le(&dec[34]);
		const std::uint16_t actions = ReadU16Le(&dec[36]);
		Check(ok && meshes > 0 && meshes < 64 && bones > 0 && bones <= 200 && actions > 0 && actions < 64,
			"Local sample: RealMu HelmMale74.bmd v15 decrypts valid BMD header");
	}

	std::printf("\nTotal: %d, Passed: %d, Failed: %d\n", g_passed + g_failed, g_passed, g_failed);
	return g_failed == 0 ? 0 : 1;
}
