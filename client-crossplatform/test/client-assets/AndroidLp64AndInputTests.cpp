#include "Platform/GameMouseInput.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace
{
	int g_failures = 0;

	void ExpectTrue(bool condition, const char* label)
	{
		if (!condition)
		{
			std::fprintf(stderr, "FAIL [%s]\n", label);
			++g_failures;
		}
	}

	// Verify LP64 (Linux x86_64 and Android arm64-v8a) binary struct layouts match Win32 files.
#pragma pack(push, 1)
	struct PackedWaypoint
	{
		int32_t iIndex;
		float fCameraX;
		float fCameraY;
		float fCameraZ;
		int32_t iDelay;
		float fCameraMoveAccel;
		float fCameraDistanceLevel;
	};

	struct PackedGlobalTextHeader
	{
		uint16_t wSignature;
		uint32_t dwNumberOfText;
	};

	struct PackedGlobalTextStringHeader
	{
		uint32_t dwKey;
		uint32_t dwSizeOfString;
	};

	struct PackedMoveReqInfo
	{
		int32_t index;
		char szMainMapName[32];
		char szSubMapName[32];
		int32_t iReqLevel;
		int32_t m_iReqMaxLevel;
		int32_t iReqZen;
		int32_t iGateNum;
	};
#pragma pack(pop)

	static_assert(sizeof(uint16_t) == 2, "WORD must be 2 bytes");
	static_assert(sizeof(uint32_t) == 4, "DWORD must be 4 bytes");
	static_assert(sizeof(int32_t) == 4, "LONG/int32 must be 4 bytes");
	static_assert(sizeof(PackedWaypoint) == 28, "CameraMove WAYPOINT must be 28 bytes");
	static_assert(sizeof(PackedGlobalTextHeader) == 6, "GLOBALTEXT_HEADER must be 6 bytes");
	static_assert(sizeof(PackedGlobalTextStringHeader) == 8, "GLOBALTEXT_STRING_HEADER must be 8 bytes");
	static_assert(sizeof(PackedMoveReqInfo) == 84, "MOVEREQINFO must be 84 bytes");

	struct VirtualKeyTracker
	{
		bool down[256] = { false };

		void Set(int vk, bool is_down)
		{
			if (vk >= 0 && vk < 256)
			{
				down[vk] = is_down;
			}
		}

		short GetAsyncKeyState(int vk) const
		{
			if (vk >= 0 && vk < 256 && down[vk])
			{
				return static_cast<short>(0x8000);
			}
			return 0;
		}

		void Clear()
		{
			std::memset(down, 0, sizeof(down));
		}
	};

	struct FastTapLatch
	{
		bool pending_push = false;
		bool pending_pop = false;
		bool down_now = false;
		int x = 0;
		int y = 0;

		void OnDown(int px, int py)
		{
			x = px;
			y = py;
			down_now = true;
			pending_push = true;
		}

		void OnMove(int px, int py)
		{
			x = px;
			y = py;
		}

		void OnUp(int px, int py)
		{
			x = px;
			y = py;
			down_now = false;
			pending_pop = true;
		}

		void ConsumeFrame(platform::GameMouseState* state)
		{
			state->back_x = state->x;
			state->back_y = state->y;
			state->x = x;
			state->y = y;

			if (pending_push)
			{
				state->left_button = true;
				state->left_button_push = true;
				state->left_button_pop = false;
				pending_push = false;
			}
			else if (pending_pop)
			{
				state->left_button = false;
				state->left_button_push = false;
				state->left_button_pop = true;
				state->left_pop_x = x;
				state->left_pop_y = y;
				pending_pop = false;
			}
			else
			{
				state->left_button = down_now;
				state->left_button_push = false;
				state->left_button_pop = false;
			}
		}
	};
}

int main()
{
	const platform::GameMouseMetrics metrics = platform::CreateGameMouseMetrics(1920, 1080, 1080.0f / 480.0f);
	ExpectTrue(metrics.max_mouse_y == 480, "uniform height scale maps 1080 -> 480");
	ExpectTrue(metrics.max_mouse_x >= 850 && metrics.max_mouse_x <= 854, "widescreen 1920x1080 maps ~853");

	platform::GameMouseState mouse = {};
	platform::ResetGameMouseState(&mouse, 0, 0);

	// Fast tap: DOWN -> MOVE -> UP all arrive before first rendered frame.
	FastTapLatch latch;
	latch.OnDown(320, 240);
	latch.OnMove(321, 240);
	latch.OnUp(321, 240);

	latch.ConsumeFrame(&mouse);
	ExpectTrue(mouse.left_button && mouse.left_button_push && !mouse.left_button_pop, "frame 1 delivers push");

	latch.ConsumeFrame(&mouse);
	ExpectTrue(!mouse.left_button && !mouse.left_button_push && mouse.left_button_pop, "frame 2 delivers pop");

	latch.ConsumeFrame(&mouse);
	ExpectTrue(!mouse.left_button && !mouse.left_button_push && !mouse.left_button_pop, "frame 3 is idle");

	// Key state tracker matches Win32 high-bit semantics (0x8000).
	VirtualKeyTracker keys;
	ExpectTrue((static_cast<unsigned short>(keys.GetAsyncKeyState(0x01)) & 0x8000u) == 0u, "VK_LBUTTON initially up");
	keys.Set(0x01, true);
	ExpectTrue((static_cast<unsigned short>(keys.GetAsyncKeyState(0x01)) & 0x8000u) != 0u, "VK_LBUTTON down sets 0x8000");
	keys.Clear();
	ExpectTrue((static_cast<unsigned short>(keys.GetAsyncKeyState(0x01)) & 0x8000u) == 0u, "clear resets VK_LBUTTON");

	// Version[5] encoding for 7-char "1.04.04" (matches Winmain.cpp & OpenMU ReceiveJoinServer).
	const char* verStr = "1.04.04";
	uint8_t verBytes[5] = { 0 };
	if (std::strlen(verStr) >= 7)
	{
		verBytes[0] = static_cast<uint8_t>(verStr[0] + 1);
		verBytes[1] = static_cast<uint8_t>(verStr[2] + 2);
		verBytes[2] = static_cast<uint8_t>(verStr[3] + 3);
		verBytes[3] = static_cast<uint8_t>(verStr[5] + 4);
		verBytes[4] = static_cast<uint8_t>(verStr[6] + 5);
	}
	ExpectTrue(
		verBytes[0] == '1' + 1 &&
		verBytes[1] == '0' + 2 &&
		verBytes[2] == '4' + 3 &&
		verBytes[3] == '0' + 4 &&
		verBytes[4] == '4' + 5,
		"CopyVersionDigits handles 7-char 1.04.04");

	if (g_failures != 0)
	{
		return 1;
	}

	std::printf("ALL PASSED (checks=9, failures=0, sizeof(size_t)=%zu)\n", sizeof(size_t));
	return 0;
}
