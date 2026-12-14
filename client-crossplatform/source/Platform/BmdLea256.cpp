#include "Platform/BmdLea256.h"

#include <array>

namespace platform
{
	namespace
	{
		constexpr std::size_t kLea256Rounds = 32;
		constexpr std::size_t kRoundKeyWords = kLea256Rounds * 6;

		constexpr std::uint8_t kBmdV15LeaKey[32] = {
			0xcc, 0x50, 0x45, 0x13, 0xc2, 0xa6, 0x57, 0x4e,
			0xd6, 0x9a, 0x45, 0x89, 0xbf, 0x2f, 0xbc, 0xd9,
			0x39, 0xb3, 0xb3, 0xbd, 0x50, 0xbd, 0xcc, 0xb6,
			0x85, 0x46, 0xd1, 0xd6, 0x16, 0x54, 0xe0, 0x87
		};

		constexpr std::uint32_t kKeyDelta[8] = {
			0xc3efe9dbu, 0x44626b02u, 0x79e27c8au, 0x78df30ecu,
			0x715ea49eu, 0xc785da0au, 0xe04ef22au, 0xe5c40957u
		};

		constexpr std::uint32_t Rol32(std::uint32_t x, unsigned int bits)
		{
			const unsigned int shift = bits & 31u;
			return shift == 0u ? x : ((x << shift) | (x >> (32u - shift)));
		}

		constexpr std::uint32_t Ror32(std::uint32_t x, unsigned int bits)
		{
			const unsigned int shift = bits & 31u;
			return shift == 0u ? x : ((x >> shift) | (x << (32u - shift)));
		}

		std::uint32_t ReadLe32(const std::uint8_t* ptr)
		{
			return static_cast<std::uint32_t>(ptr[0])
				| (static_cast<std::uint32_t>(ptr[1]) << 8)
				| (static_cast<std::uint32_t>(ptr[2]) << 16)
				| (static_cast<std::uint32_t>(ptr[3]) << 24);
		}

		void WriteLe32(std::uint8_t* ptr, std::uint32_t val)
		{
			ptr[0] = static_cast<std::uint8_t>(val & 0xffu);
			ptr[1] = static_cast<std::uint8_t>((val >> 8) & 0xffu);
			ptr[2] = static_cast<std::uint8_t>((val >> 16) & 0xffu);
			ptr[3] = static_cast<std::uint8_t>((val >> 24) & 0xffu);
		}

		std::array<std::uint32_t, kRoundKeyWords> BuildRoundKeys()
		{
			std::array<std::uint32_t, 8> t{};
			for (std::size_t i = 0; i < 8; ++i)
			{
				t[i] = ReadLe32(&kBmdV15LeaKey[i * 4]);
			}

			std::array<std::uint32_t, kRoundKeyWords> rk{};
			constexpr unsigned int shifts[6] = { 1u, 3u, 6u, 11u, 13u, 17u };
			for (std::size_t i = 0; i < kLea256Rounds; ++i)
			{
				const std::uint32_t d = kKeyDelta[i & 7u];
				const std::size_t s = (i * 6u) & 7u;
				for (std::size_t k = 0; k < 6u; ++k)
				{
					const std::size_t idx = (s + k) & 7u;
					t[idx] = Rol32(t[idx] + Rol32(d, static_cast<unsigned int>(i + k)), shifts[k]);
					rk[i * 6u + k] = t[idx];
				}
			}
			return rk;
		}

		const std::array<std::uint32_t, kRoundKeyWords>& GetRoundKeys()
		{
			static const std::array<std::uint32_t, kRoundKeyWords> round_keys = BuildRoundKeys();
			return round_keys;
		}
	}

	bool DecryptBmdV15Payload(const std::uint8_t* input, std::size_t size, std::uint8_t* output)
	{
		if (input == nullptr || output == nullptr || size == 0 || (size % kBmdV15BlockSize) != 0)
		{
			return false;
		}

		const std::array<std::uint32_t, kRoundKeyWords>& rk_all = GetRoundKeys();

		for (std::size_t off = 0; off < size; off += kBmdV15BlockSize)
		{
			std::uint32_t s0 = ReadLe32(input + off + 0);
			std::uint32_t s1 = ReadLe32(input + off + 4);
			std::uint32_t s2 = ReadLe32(input + off + 8);
			std::uint32_t s3 = ReadLe32(input + off + 12);

			for (std::size_t r = kLea256Rounds; r > 0; --r)
			{
				const std::uint32_t* rk = &rk_all[(r - 1u) * 6u];
				const std::uint32_t t0 = s3;
				const std::uint32_t t1 = (Ror32(s0, 9u) - (t0 ^ rk[0])) ^ rk[1];
				const std::uint32_t t2 = (Rol32(s1, 5u) - (t1 ^ rk[2])) ^ rk[3];
				const std::uint32_t t3 = (Rol32(s2, 3u) - (t2 ^ rk[4])) ^ rk[5];
				s0 = t0;
				s1 = t1;
				s2 = t2;
				s3 = t3;
			}

			WriteLe32(output + off + 0, s0);
			WriteLe32(output + off + 4, s1);
			WriteLe32(output + off + 8, s2);
			WriteLe32(output + off + 12, s3);
		}

		return true;
	}
}
