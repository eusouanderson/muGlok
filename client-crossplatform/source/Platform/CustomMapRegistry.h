#pragma once

#include <cstddef>

namespace platform
{
	constexpr int kWorldSwampOfDarkness = 83;
	constexpr int kSwampOfDarknessLegacyHeaderId = 123;
	constexpr int kSwampOfDarknessWarpIndex = 49;
	constexpr unsigned short kSwampOfDarknessSpawnGate = 350;

	struct CustomGateDef
	{
		unsigned short id;
		unsigned char flag;
		unsigned char map;
		unsigned char x1;
		unsigned char y1;
		unsigned char x2;
		unsigned char y2;
		unsigned short target;
		unsigned char angle;
		unsigned short level;
		unsigned short maxLevel;
	};

	struct CustomWarpDef
	{
		int index;
		const char* mainName;
		const char* subName;
		int reqLevel;
		int reqMaxLevel;
		int reqZen;
		int gateNum;
	};

	inline bool IsAcceptedWorldFileMapId(int worldActive, int expectedWorldFolderId, int fileMapId)
	{
		if (fileMapId == expectedWorldFolderId)
		{
			return true;
		}
		if (worldActive == kWorldSwampOfDarkness && fileMapId == kSwampOfDarknessLegacyHeaderId)
		{
			return true;
		}
		return false;
	}

	inline const char* GetCustomMapName(int worldActive)
	{
		if (worldActive == kWorldSwampOfDarkness)
		{
			return "Swamp of Darkness";
		}
		return nullptr;
	}

	inline const CustomGateDef* GetCustomMapGates(std::size_t* outCount)
	{
		// Keep strictly synchronized with server-openmu/.../VersionSeasonSix/Gates.cs (Map 83 / Lorencia 17)
		static const CustomGateDef kGates[] = {
			{350, 2, 83, 136, 113, 140, 116, 0,   0, 300, 400}, // Safezone spawn / warp landing
			{351, 2, 83, 132, 159, 135, 161, 0,   0, 300, 400}, // Hunting grounds landing
			{352, 1, 83, 132, 128, 135, 130, 351, 0, 300, 400}, // Safezone North portal -> Hunting
			{353, 1, 83, 128, 156, 130, 158, 350, 0, 0,   400}, // Hunting return portal -> Safezone
			{354, 1, 83, 136, 103, 139, 105, 17,  0, 0,   400}, // Safezone South exit -> Lorencia
		};
		if (outCount != nullptr)
		{
			*outCount = sizeof(kGates) / sizeof(kGates[0]);
		}
		return kGates;
	}

	inline const CustomWarpDef* GetCustomMapWarps(std::size_t* outCount)
	{
		static const CustomWarpDef kWarps[] = {
			{kSwampOfDarknessWarpIndex, "Swamp_of_Darkness", "Swamp of Darkness", 300, 400, 15000, kSwampOfDarknessSpawnGate},
		};
		if (outCount != nullptr)
		{
			*outCount = sizeof(kWarps) / sizeof(kWarps[0]);
		}
		return kWarps;
	}
}
