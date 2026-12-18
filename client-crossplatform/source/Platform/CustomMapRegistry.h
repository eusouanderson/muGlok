#pragma once

#include <cstddef>

namespace platform
{
	constexpr int kWorldSwampOfDarkness = 83;
	constexpr int kSwampOfDarknessLegacyHeaderId = 123;
	constexpr int kSwampOfDarknessWarpIndex = 49;
	constexpr unsigned short kSwampOfDarknessSpawnGate = 350;

	struct CustomMapDef
	{
		int worldId;
		const char* name;
		int legacyFileId1;
		int legacyFileId2;
		float exitPortalX;
		float exitPortalY;
	};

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

	inline const CustomMapDef* GetCustomMaps(std::size_t* outCount)
	{
		static const CustomMapDef kMaps[] = {
			{75, "Uruk Coast",        95,  -1, 174.0f, 145.0f},
			{76, "Acheron Sanctuary", 94,  -1, 127.0f, 144.0f},
			{82, "Event Square",      41,  -1, 124.0f, 138.0f},
			{83, "Swamp of Darkness", 123, -1, 137.5f, 104.0f},
			{84, "Acheron",           83,  -1, 125.0f, 21.0f},
			{85, "Debenter",          87,   0, 238.0f, 159.0f},
			{87, "Ferea",             88,  -1, 27.0f,  127.0f},
			{92, "Custom Arena",      7,   -1, 66.0f,  60.0f},
		};
		if (outCount != nullptr)
		{
			*outCount = sizeof(kMaps) / sizeof(kMaps[0]);
		}
		return kMaps;
	}

	inline const CustomMapDef* FindCustomMap(int worldActive)
	{
		std::size_t count = 0;
		const CustomMapDef* maps = GetCustomMaps(&count);
		for (std::size_t i = 0; i < count; ++i)
		{
			if (maps[i].worldId == worldActive)
			{
				return &maps[i];
			}
		}
		return nullptr;
	}

	inline bool IsAcceptedWorldFileMapId(int worldActive, int expectedWorldFolderId, int fileMapId)
	{
		if (fileMapId == expectedWorldFolderId)
		{
			return true;
		}
		const CustomMapDef* def = FindCustomMap(worldActive);
		if (def != nullptr)
		{
			if (def->legacyFileId1 >= 0 && fileMapId == def->legacyFileId1)
			{
				return true;
			}
			if (def->legacyFileId2 >= 0 && fileMapId == def->legacyFileId2)
			{
				return true;
			}
		}
		return false;
	}

	inline const char* GetCustomMapName(int worldActive)
	{
		const CustomMapDef* def = FindCustomMap(worldActive);
		return def != nullptr ? def->name : nullptr;
	}

	inline bool GetCustomMapExitPortal(int worldActive, float* outX, float* outY)
	{
		const CustomMapDef* def = FindCustomMap(worldActive);
		if (def == nullptr)
		{
			return false;
		}
		if (outX != nullptr)
		{
			*outX = def->exitPortalX;
		}
		if (outY != nullptr)
		{
			*outY = def->exitPortalY;
		}
		return true;
	}

	inline bool IsManagedCustomGateMap(unsigned char map)
	{
		return FindCustomMap(static_cast<int>(map)) != nullptr;
	}

	inline const CustomGateDef* GetCustomMapGates(std::size_t* outCount)
	{
		// Keep strictly synchronized with server-openmu/.../VersionSeasonSix/Gates.cs (Maps 75,76,82,83,84,85,87,92 / Lorencia 17)
		static const CustomGateDef kGates[] = {
			// Swamp of Darkness (Map 83)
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

			// Phase 1 Staging Custom Maps (75, 76, 82, 84, 85, 87, 92)
			{355, 2, 75, 173, 149, 175, 151, 0,   0, 200, 1000}, // Uruk Coast spawn
			{356, 1, 75, 173, 144, 175, 146, 17,  0, 0,   1000}, // Uruk Coast exit -> Lorencia
			{357, 2, 76, 126, 148, 128, 150, 0,   0, 200, 1000}, // Acheron Sanctuary spawn
			{358, 1, 76, 126, 143, 128, 145, 17,  0, 0,   1000}, // Acheron Sanctuary exit -> Lorencia
			{359, 2, 82, 123, 142, 125, 144, 0,   0, 100, 1000}, // Event Square spawn
			{360, 1, 82, 123, 137, 125, 139, 17,  0, 0,   1000}, // Event Square exit -> Lorencia
			{361, 2, 84, 124, 25,  126, 27,  0,   0, 250, 1000}, // Acheron spawn
			{362, 1, 84, 124, 20,  126, 22,  17,  0, 0,   1000}, // Acheron exit -> Lorencia
			{363, 2, 85, 232, 158, 234, 160, 0,   0, 260, 1000}, // Debenter spawn
			{364, 1, 85, 237, 158, 239, 160, 17,  0, 0,   1000}, // Debenter exit -> Lorencia
			{365, 2, 87, 31,  126, 33,  128, 0,   0, 300, 1000}, // Ferea spawn
			{366, 1, 87, 26,  126, 28,  128, 17,  0, 0,   1000}, // Ferea exit -> Lorencia
			{367, 2, 92, 65,  64,  67,  66,  0,   0, 50,  1000}, // Custom Arena spawn
			{368, 1, 92, 65,  59,  67,  61,  17,  0, 0,   1000}, // Custom Arena exit -> Lorencia

			// Debenter (Map 85) official internal portals
			{387, 1, 85, 198, 173, 199, 175, 393, 0, 0,   1000},
			{388, 1, 85, 80,  233, 81,  235, 394, 0, 0,   1000},
			{389, 1, 85, 199, 137, 200, 138, 395, 0, 0,   1000},
			{390, 1, 85, 100, 66,  101, 68,  396, 0, 0,   1000},
			{393, 2, 85, 107, 67,  108, 68,  0,   0, 0,   1000},
			{394, 2, 85, 201, 155, 202, 156, 0,   0, 0,   1000},
			{395, 2, 85, 82,  226, 83,  227, 0,   0, 0,   1000},
			{396, 2, 85, 201, 155, 202, 156, 0,   0, 0,   1000},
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
			{44, "Loren_Market",      "Loren Market",      200, 1000, 18000, 333},
			{kSwampOfDarknessWarpIndex, "Swamp_of_Darkness", "Swamp of Darkness", 300, 1000, 15000, kSwampOfDarknessSpawnGate},
			{64, "Uruk_Coast",        "Uruk Coast",        200, 1000, 10000, 355},
			{65, "Acheron_Sanctuary", "Acheron Sanctuary", 200, 1000, 10000, 357},
			{66, "Event_Square",      "Event Square",      100, 1000, 5000,  359},
			{67, "Acheron",           "Acheron",           250, 1000, 15000, 361},
			{68, "Debenter",          "Debenter",          260, 1000, 15000, 363},
			{69, "Ferea",             "Ferea",             300, 1000, 20000, 365},
			{70, "Custom_Arena",      "Custom Arena",      50,  1000, 2000,  367},
		};
		if (outCount != nullptr)
		{
			*outCount = sizeof(kWarps) / sizeof(kWarps[0]);
		}
		return kWarps;
	}
}
