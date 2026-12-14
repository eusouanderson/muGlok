// Offline unit tests for the 16-class OpenMU/Client protocol & bit-layout codec.
// Not compiled into production binaries.
#include "Platform/Class16Codec.h"

#include <cstdint>
#include <cstdio>

namespace
{
	int g_passed = 0;
	int g_failed = 0;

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
}

int main()
{
	using namespace muglok::classes16;

	// 1. Backward compatibility: classes 0..7 (server number 0..31) must never set extended bit 0x10 or 0x01.
	bool compatOk = true;
	for (std::uint8_t base = 0; base < 8; ++base)
	{
		for (std::uint8_t evo = 0; evo < 4; ++evo)
		{
			const std::uint8_t srvNum = static_cast<std::uint8_t>((base << 2) | evo);
			const std::uint8_t b0 = EncodeServerClassByte0(srvNum, 2);
			const std::uint8_t b17 = EncodeServerClassPreview17(srvNum, 0x01 /*GoldFenrir*/ | 0x40 /*SmallWings*/);
			const std::uint8_t created = EncodeCreatedCharacterClassByte(srvNum);

			if ((b17 & kPreviewExtendedBit) != 0 || (created & 0x01) != 0)
			{
				compatOk = false;
			}
			// GoldFenrir (0x01) & SmallWings (0x40) preserved
			if ((b17 & 0x41) != 0x41)
			{
				compatOk = false;
			}

			const std::uint8_t dec = DecodeServerClassTypeToClient16(b0, b17);
			if (GetBaseClass16(dec) != base ||
				IsSecondClass16(dec) != (((evo >> 1) & 1) != 0) ||
				IsThirdClass16(dec) != ((evo & 1) != 0))
			{
				compatOk = false;
			}
		}
	}
	Check(compatOk, "Roundtrip & backward compatibility for classes 0..7 (numbers 0..31)");

	// 2. Extended classes 8..15 (server number 32..63) roundtrip across all poses, Fenrir & SmallWings.
	bool extOk = true;
	for (std::uint8_t base = 8; base < 16; ++base)
	{
		for (std::uint8_t evo = 0; evo < 4; ++evo)
		{
			const std::uint8_t srvNum = static_cast<std::uint8_t>((base << 2) | evo);
			for (std::uint8_t pose = 0; pose < 8; ++pose)
			{
				const std::uint8_t b0 = EncodeServerClassByte0(srvNum, pose);
				const std::uint8_t existing17 = 0x01 /*GoldFenrir*/ | 0xC0 /*SmallCloak*/;
				const std::uint8_t b17 = EncodeServerClassPreview17(srvNum, existing17);

				if ((b17 & kPreviewExtendedBit) == 0 || (b17 & 0xC1) != 0xC1)
				{
					extOk = false;
				}

				const std::uint8_t dec = DecodeServerClassTypeToClient16(b0, b17);
				if (GetBaseClass16(dec) != base ||
					IsSecondClass16(dec) != (((evo >> 1) & 1) != 0) ||
					IsThirdClass16(dec) != ((evo & 1) != 0))
				{
					extOk = false;
				}
			}
		}
	}
	Check(extOk, "Roundtrip all extended classes 8..15 (numbers 32..63) with pose & preview17 flags preserved");

	// 3. Stale extended bit 0x10 cleared when re-encoding class < 32
	const std::uint8_t cleared17 = EncodeServerClassPreview17(29 /*MirageLancer*/, 0x10 | 0x21);
	Check((cleared17 & kPreviewExtendedBit) == 0 && (cleared17 & 0x21) == 0x21,
		"Clears extended preview17 bit when encoding server class < 32 without touching Fenrir/Wing bits");

	// 4. CharacterCreationSuccessful class byte (0xF3 0x01) roundtrip for all 16 base classes (0,4,...,60)
	bool createOk = true;
	for (std::uint8_t base = 0; base < 16; ++base)
	{
		const std::uint8_t srvNum = static_cast<std::uint8_t>(base << 2);
		const std::uint8_t created = EncodeCreatedCharacterClassByte(srvNum);
		const std::uint8_t extPreview = ExtractExtendedPreviewFromCreatedClassByte(created);
		const std::uint8_t dec = DecodeServerClassTypeToClient16(created, extPreview);
		if (GetBaseClass16(dec) != base || IsSecondClass16(dec) || IsThirdClass16(dec))
		{
			createOk = false;
		}
	}
	Check(createOk, "CharacterCreationSuccessful (0xF3 0x01) roundtrip for all 16 base classes");

	// 5. SkinModelIndex mapping across all 16 classes
	Check(GetSkinModelIndex16(0x00, 16) == 0, "DarkWizard base skin model index = 0");
	Check(GetSkinModelIndex16(0x10 | 0x00, 16) == 16, "SoulMaster 2nd skin model index = 16");
	Check(GetSkinModelIndex16(0x20 | 0x10 | 0x00, 16) == 32, "GrandMaster 3rd skin model index = 32");
	Check(GetSkinModelIndex16(0x07, 16) == 7, "GrowLancer base skin model index = 7");
	Check(GetSkinModelIndex16(0x20 | 0x07, 16) == 39, "MirageLancer 3rd skin model index = 39");
	Check(GetSkinModelIndex16(0x08, 16) == 8, "RuneWizard base skin model index = 8");
	Check(GetSkinModelIndex16(0x20 | 0x08, 16) == 40, "GrandRuneMaster 3rd skin model index = 40");
	Check(GetSkinModelIndex16(0x20 | 0x0F, 16) == 47, "Crusader 3rd skin model index = 47 (< MODEL_BODY_NUM 48)");

	std::printf("\nTotal: %d passed, %d failed\n", g_passed, g_failed);
	return g_failed == 0 ? 0 : 1;
}
