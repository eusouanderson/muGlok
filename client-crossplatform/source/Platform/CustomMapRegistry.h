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

	inline bool IsManagedCustomGateMap(unsigned char map)
	{
		return map == static_cast<unsigned char>(kWorldSwampOfDarkness);
	}

	inline const CustomGateDef* GetCustomMapGates(std::size_t* outCount)
	{
		// Keep strictly synchronized with server-openmu/.../VersionSeasonSix/Gates.cs (Map 83 / Lorencia 17)
		static const CustomGateDef kGates[] = {
			{350, 2, 83, 136, 113, 140, 116, 0,   0, 300, 1000}, // Safezone spawn / warp landing
			{354, 1, 83, 136, 103, 139, 105, 17,  0, 0,   1000}, // Safezone South exit -> Lorencia
			{406, 2, 83, 192, 10,  193, 11,  0,   0, 0,   1000}, // Boss room landing
			{407, 1, 83, 126, 128, 127, 129, 419, 0, 0,   1000}, // Portal 1 -> Wing
			{408, 1, 83, 107, 154, 108, 155, 420, 0, 0,   1000}, // Return 1 -> Safezone
			{409, 1, 83, 148, 111, 148, 113, 421, 0, 0,   1000}, // Portal 2 -> Wing
			{410, 1, 83, 177, 102, 177, 104, 422, 0, 0,   1000}, // Return 2 -> Safezone
			{411, 1, 83, 132, 102, 133, 103, 423, 0, 0,   1000}, // Portal 3 -> Wing
			{412, 1, 83, 133, 73,  135, 73,  424, 0, 0,   1000}, // Return 3 -> Safezone
			{413, 1, 83, 120, 113, 121, 114, 425, 0, 0,   1000}, // Portal 4 -> Wing
			{414, 1, 83, 92,  105, 92,  107, 426, 0, 0,   1000}, // Return 4 -> Safezone
			{415, 1, 83, 142, 128, 144, 129, 427, 0, 0,   1000}, // Portal 5 -> Wing
			{416, 1, 83, 158, 150, 160, 151, 428, 0, 0,   1000}, // Return 5 -> Safezone
			{417, 1, 83, 241, 91,  242, 92,  406, 0, 0,   1000}, // Boss entrance East -> Boss room
			{418, 1, 83, 12,  158, 13,  158, 406, 0, 0,   1000}, // Boss entrance West -> Boss room
			{419, 2, 83, 103, 159, 104, 160, 0,   0, 0,   1000}, // Wing 1 landing
			{420, 2, 83, 128, 125, 129, 126, 0,   0, 0,   1000}, // Wing 1 return landing
			{421, 2, 83, 182, 102, 183, 103, 0,   0, 0,   1000}, // Wing 2 landing
			{422, 2, 83, 142, 112, 143, 113, 0,   0, 0,   1000}, // Wing 2 return landing
			{423, 2, 83, 132, 68,  133, 69,  0,   0, 0,   1000}, // Wing 3 landing
			{424, 2, 83, 133, 107, 134, 108, 0,   0, 0,   1000}, // Wing 3 return landing
			{425, 2, 83, 88,  104, 89,  105, 0,   0, 0,   1000}, // Wing 4 landing
			{426, 2, 83, 125, 114, 126, 115, 0,   0, 0,   1000}, // Wing 4 return landing
			{427, 2, 83, 160, 152, 161, 153, 0,   0, 0,   1000}, // Wing 5 landing
			{428, 2, 83, 139, 125, 140, 126, 0,   0, 0,   1000}, // Wing 5 return landing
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
