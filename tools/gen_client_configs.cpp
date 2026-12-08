#include "Protect.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#if defined(_WIN32)
#include <direct.h>
#define MKDIR_SINGLE(path) _mkdir(path)
#else
#include <sys/stat.h>
#define MKDIR_SINGLE(path) mkdir(path, 0755)
#endif

namespace
{
	void PrintUsage(const char* argv0)
	{
		std::printf(
			"Usage: %s --out-dir <dir> [--ip <host>] [--port <port>] "
			"[--version <X.YY.ZZ>] [--serial <16chars>] [--window-name <name>] [--charlist-s13 <0|1>]\n",
			argv0);
	}

	bool EnsureDirectory(const std::string& path)
	{
		if (path.empty())
		{
			return false;
		}
		std::string current;
		for (size_t i = 0; i < path.size(); ++i)
		{
			char ch = path[i];
			current.push_back(ch);
			if (ch == '\\' || ch == '/')
			{
				if (current.size() > 1 && current[current.size() - 2] != ':')
				{
					MKDIR_SINGLE(current.c_str());
				}
			}
		}
		MKDIR_SINGLE(current.c_str());
		return true;
	}

	void CopyFixed(char* dst, size_t dst_size, const std::string& src)
	{
		std::memset(dst, 0, dst_size);
		if (dst_size == 0 || src.empty())
		{
			return;
		}
		const size_t n = src.size() < (dst_size - 1) ? src.size() : (dst_size - 1);
		std::memcpy(dst, src.data(), n);
	}

	bool WriteExact(const std::string& path, const void* data, size_t size)
	{
		FILE* f = std::fopen(path.c_str(), "wb");
		if (!f)
		{
			return false;
		}
		const size_t written = std::fwrite(data, 1, size, f);
		std::fclose(f);
		return written == size;
	}
}

int main(int argc, char** argv)
{
	std::string out_dir;
	std::string ip = "127.0.0.1";
	WORD port = 44405;
	std::string version = "1.04.04";
	std::string serial = "k1Pk2jcET48mxL3b";
	std::string window_name = "MuGlok Local";
	int charlist_s13 = 0;

	for (int i = 1; i < argc; ++i)
	{
		const std::string arg = argv[i];
		if (arg == "--out-dir" && i + 1 < argc)
		{
			out_dir = argv[++i];
		}
		else if (arg == "--ip" && i + 1 < argc)
		{
			ip = argv[++i];
		}
		else if (arg == "--port" && i + 1 < argc)
		{
			const int parsed = std::atoi(argv[++i]);
			if (parsed <= 0 || parsed > 65535)
			{
				std::fprintf(stderr, "Invalid port: %d\n", parsed);
				return 1;
			}
			port = static_cast<WORD>(parsed);
		}
		else if (arg == "--version" && i + 1 < argc)
		{
			version = argv[++i];
		}
		else if (arg == "--serial" && i + 1 < argc)
		{
			serial = argv[++i];
		}
		else if (arg == "--window-name" && i + 1 < argc)
		{
			window_name = argv[++i];
		}
		else if (arg == "--charlist-s13" && i + 1 < argc)
		{
			charlist_s13 = std::atoi(argv[++i]);
		}
		else
		{
			PrintUsage(argv[0]);
			return 1;
		}
	}

	if (out_dir.empty())
	{
		PrintUsage(argv[0]);
		return 1;
	}
	if (version.size() != 7 || version[1] != '.' || version[4] != '.')
	{
		std::fprintf(stderr, "ClientVersion must be X.YY.ZZ (e.g. 1.04.04), got: %s\n", version.c_str());
		return 1;
	}
	if (serial.size() != 16)
	{
		std::fprintf(stderr, "ClientSerial must be exactly 16 chars, got %zu\n", serial.size());
		return 1;
	}

	EnsureDirectory(out_dir);

	const char sep = (out_dir.back() == '\\' || out_dir.back() == '/') ? '\0' : '/';
	const std::string configs_path = sep ? (out_dir + sep + "Configs.xtm") : (out_dir + "Configs.xtm");
	const std::string jewel_path = sep ? (out_dir + sep + "CustomJewel.xtm") : (out_dir + "CustomJewel.xtm");

	MAIN_FILE_INFO main_info;
	std::memset(&main_info, 0, sizeof(main_info));
	CopyFixed(main_info.CustomerName, sizeof(main_info.CustomerName), "MuGlok");
	CopyFixed(main_info.IpAddress, sizeof(main_info.IpAddress), ip);
	main_info.IpAddressPort = port;
	CopyFixed(main_info.ClientVersion, sizeof(main_info.ClientVersion), version);
	std::memcpy(main_info.ClientSerial, serial.data(), 16);
	main_info.ClientSerial[16] = '\0';
	CopyFixed(main_info.WindowName, sizeof(main_info.WindowName), window_name);
	CopyFixed(main_info.ScreenShotPath, sizeof(main_info.ScreenShotPath), "ScreenShots");
	main_info.CharListS13 = charlist_s13;
	main_info.LuaCrypt = 0;

	MAIN_FILE_INFO encoded_main = main_info;
	const BYTE bux_code[3] = { 0xF2, 0x95, 0x54 };
	BYTE* main_bytes = reinterpret_cast<BYTE*>(&encoded_main);
	for (int n = 0; n < static_cast<int>(sizeof(MAIN_FILE_INFO)); ++n)
	{
		main_bytes[n] ^= bux_code[n % 3];
	}

	if (!WriteExact(configs_path, &encoded_main, sizeof(encoded_main)))
	{
		std::fprintf(stderr, "Failed to write %s\n", configs_path.c_str());
		return 1;
	}

	LOAD_CUSTOM_JEWEL_INFO jewel_info;
	std::memset(&jewel_info, 0, sizeof(jewel_info));
	for (int i = 0; i < MAX_CUSTOM_JEWEL; ++i)
	{
		jewel_info.CustomJewelInfo[i].Index = -1;
		jewel_info.CustomJewelInfo[i].ItemIndex = -1;
	}

	LOAD_CUSTOM_JEWEL_INFO encoded_jewel = jewel_info;
	BYTE* jewel_bytes = reinterpret_cast<BYTE*>(&encoded_jewel);
	for (int n = 0; n < static_cast<int>(sizeof(LOAD_CUSTOM_JEWEL_INFO)); ++n)
	{
		jewel_bytes[n] ^= static_cast<BYTE>(0xCA ^ (n & 0xFF));
		jewel_bytes[n] = static_cast<BYTE>(jewel_bytes[n] - static_cast<BYTE>(0xFC ^ ((n >> 8) & 0xFF)));
	}

	if (!WriteExact(jewel_path, &encoded_jewel, sizeof(encoded_jewel)))
	{
		std::fprintf(stderr, "Failed to write %s\n", jewel_path.c_str());
		return 1;
	}

	CProtect verify;
	if (!verify.ReadMainFile(configs_path.c_str()))
	{
		std::fprintf(stderr, "Self-check failed: CProtect::ReadMainFile(%s)\n", configs_path.c_str());
		return 1;
	}
	if (!verify.ReadCustomJewelConfig(jewel_path.c_str()))
	{
		std::fprintf(stderr, "Self-check failed: CProtect::ReadCustomJewelConfig(%s)\n", jewel_path.c_str());
		return 1;
	}
	if (std::memcmp(&verify.m_MainInfo, &main_info, sizeof(MAIN_FILE_INFO)) != 0 ||
		std::memcmp(&verify.m_CustomJewel, &jewel_info, sizeof(LOAD_CUSTOM_JEWEL_INFO)) != 0)
	{
		std::fprintf(stderr, "Self-check failed: decoded structs differ from source.\n");
		return 1;
	}

	std::printf(
		"Generated & verified Configs.xtm (%zu B) + CustomJewel.xtm (%zu B)\n"
		"  Endpoint: %s:%u\n"
		"  Version : %s\n"
		"  Serial  : %.16s\n"
		"  Window  : %s\n",
		sizeof(MAIN_FILE_INFO),
		sizeof(LOAD_CUSTOM_JEWEL_INFO),
		verify.m_MainInfo.IpAddress,
		static_cast<unsigned>(verify.m_MainInfo.IpAddressPort),
		verify.m_MainInfo.ClientVersion,
		verify.m_MainInfo.ClientSerial,
		verify.m_MainInfo.WindowName);
	return 0;
}
