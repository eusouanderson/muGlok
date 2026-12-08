#if defined(_WIN32)
#include "stdafx.h"
#endif

#include "Platform/ProtocolProfile.h"

#include <atomic>
#include <cctype>
#include <cstring>
#include <string>

namespace platform
{
	namespace
	{
		const ProtocolProfileConfig kRoxGaming52Profile = {
			ProtocolProfileId::RoxGaming52,
			"roxgaming52",
			{
				0xE7, 0x6D, 0x3A, 0x89, 0xBC, 0xB2, 0x9F, 0x73,
				0x23, 0xA8, 0xFE, 0xB6, 0x49, 0x5D, 0x39, 0x5D,
				0x8A, 0xCB, 0x63, 0x8D, 0xEA, 0x7D, 0x2B, 0x5F,
				0xC3, 0xB1, 0xE9, 0x83, 0x29, 0x51, 0xE8, 0x56
			},
			{ 0xFC, 0xCF, 0xAB },
			"10405",
			"TbYehR2hFUPBKgZj",
			44405,
			55901,
			{ 128079u, 164742u, 70235u, 106898u },
			{ 23489u, 11911u, 19816u, 13647u },
			{ 48413u, 46165u, 15171u, 37433u },
			{ 73326u, 109989u, 98843u, 171058u },
			{ 18035u, 30340u, 24701u, 11141u },
			{ 62004u, 64409u, 35374u, 64599u }
		};

		const ProtocolProfileConfig kOpenMuSeason6Profile = {
			ProtocolProfileId::OpenMuSeason6,
			"openmu_s6",
			{
				0xAB, 0x11, 0xCD, 0xFE, 0x18, 0x23, 0xC5, 0xA3,
				0xCA, 0x33, 0xC1, 0xCC, 0x66, 0x67, 0x21, 0xF3,
				0x32, 0x12, 0x15, 0x35, 0x29, 0xFF, 0xFE, 0x1D,
				0x44, 0xEF, 0xCD, 0x41, 0x26, 0x3C, 0x4E, 0x4D
			},
			{ 0xFC, 0xCF, 0xAB },
			"10404",
			"k1Pk2jcET48mxL3b",
			44405,
			45901,
			{ 128079u, 164742u, 70235u, 106898u },
			{ 23489u, 11911u, 19816u, 13647u },
			{ 48413u, 46165u, 15171u, 37433u },
			{ 73326u, 109989u, 98843u, 171058u },
			{ 18035u, 30340u, 24701u, 11141u },
			{ 62004u, 64409u, 35374u, 64599u }
		};

		std::atomic<int> g_active_profile(static_cast<int>(ProtocolProfileId::RoxGaming52));

		std::string NormalizeProfileName(const char* name)
		{
			if (name == nullptr)
			{
				return std::string();
			}

			std::string normalized;
			for (size_t i = 0; name[i] != '\0'; ++i)
			{
				const unsigned char ch = static_cast<unsigned char>(name[i]);
				if (std::isspace(ch))
				{
					continue;
				}
				normalized.push_back(static_cast<char>(std::tolower(ch)));
			}
			return normalized;
		}
	}

	const ProtocolProfileConfig& GetProtocolProfile(ProtocolProfileId id)
	{
		switch (id)
		{
		case ProtocolProfileId::OpenMuSeason6:
			return kOpenMuSeason6Profile;
		case ProtocolProfileId::RoxGaming52:
		default:
			return kRoxGaming52Profile;
		}
	}

	const ProtocolProfileConfig& GetActiveProtocolProfile()
	{
		const int raw_id = g_active_profile.load(std::memory_order_acquire);
		return GetProtocolProfile(static_cast<ProtocolProfileId>(raw_id));
	}

	void SetActiveProtocolProfile(ProtocolProfileId id)
	{
		g_active_profile.store(static_cast<int>(id), std::memory_order_release);
	}

	bool TryParseProtocolProfileName(const char* name, ProtocolProfileId* out_id)
	{
		if (out_id == nullptr)
		{
			return false;
		}

		const std::string normalized = NormalizeProfileName(name);
		if (normalized == "roxgaming" || normalized == "roxgaming52" || normalized == "default")
		{
			*out_id = ProtocolProfileId::RoxGaming52;
			return true;
		}
		if (normalized == "openmu" || normalized == "openmu_s6" || normalized == "season6")
		{
			*out_id = ProtocolProfileId::OpenMuSeason6;
			return true;
		}

		return false;
	}
}
