#pragma once

#include <cstdint>

namespace platform
{
	enum class ProtocolProfileId
	{
		RoxGaming52 = 0,
		OpenMuSeason6 = 1
	};

	struct ProtocolProfileConfig
	{
		ProtocolProfileId id;
		const char* name;
		unsigned char xor32_key[32];
		unsigned char bux_key[3];
		char default_client_version[6];
		char default_client_serial[17];
		unsigned short default_connect_port;
		unsigned short default_game_port;
		std::uint32_t c2s_modulus[4];
		std::uint32_t c2s_encrypt_key[4];
		std::uint32_t c2s_xor_key[4];
		std::uint32_t s2c_modulus[4];
		std::uint32_t s2c_decrypt_key[4];
		std::uint32_t s2c_xor_key[4];
	};

	const ProtocolProfileConfig& GetProtocolProfile(ProtocolProfileId id);
	const ProtocolProfileConfig& GetActiveProtocolProfile();
	void SetActiveProtocolProfile(ProtocolProfileId id);
	bool TryParseProtocolProfileName(const char* name, ProtocolProfileId* out_id);
}
