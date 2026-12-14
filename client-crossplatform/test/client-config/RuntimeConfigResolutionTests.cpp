// Offline unit tests for the client-config domain (resolution presets).
// Not compiled into production binaries.
#include "Platform/GameClientRuntimeConfig.h"

#include <cmath>
#include <cstdio>
#include <string>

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

	bool WriteIni(const char* path, const std::string& body)
	{
		FILE* file = std::fopen(path, "wb");
		if (file == NULL)
		{
			return false;
		}
		std::fwrite(body.data(), 1, body.size(), file);
		std::fclose(file);
		return true;
	}

	platform::ClientRuntimeConfigState LoadWithResolution(const char* path, const std::string& resolutionLine)
	{
		WriteIni(path, std::string("[Runtime]\nWindowMode=1\n") + resolutionLine + "\n");
		platform::ClientRuntimeConfigState state;
		platform::InitializeClientRuntimeConfig(path, &state);
		return state;
	}

	bool NearlyEqual(float a, float b)
	{
		return std::fabs(a - b) < 0.0001f;
	}

	struct ExpectedPreset
	{
		int index;
		unsigned int width;
		unsigned int height;
	};

	// Must match launcher-pc/client-settings/src/domain/ResolutionPresets.ts
	const ExpectedPreset kExpected[] = {
		{ 0, 640, 480 },   { 1, 800, 600 },   { 2, 1024, 768 },  { 3, 1280, 960 },
		{ 4, 1360, 768 },  { 5, 1440, 900 },  { 6, 1600, 900 },  { 7, 1680, 1050 },
		{ 8, 1920, 1080 }, { 9, 1280, 720 },  { 10, 1366, 768 }, { 11, 1280, 1024 },
		{ 12, 1600, 1200 }, { 13, 1920, 1200 }, { 14, 2560, 1440 },
		{ 15, 3440, 1440 }, { 16, 3840, 2160 }, { 17, 2560, 1080 },
	};
}

int main()
{
	const char* path = "client_config_test_runtime.ini";

	bool allPresetsMatch = true;
	bool allRatesFromHeight = true;
	for (const ExpectedPreset& preset : kExpected)
	{
		char line[64];
		std::snprintf(line, sizeof(line), "Resolution=%d", preset.index);
		const platform::ClientRuntimeConfigState state = LoadWithResolution(path, line);
		if (state.resolution != preset.index || state.window_width != preset.width || state.window_height != preset.height)
		{
			allPresetsMatch = false;
			std::printf("  mismatch idx=%d got %ux%u\n", preset.index, state.window_width, state.window_height);
		}
		const float expectedRate = static_cast<float>(preset.height) / 480.0f;
		if (!NearlyEqual(state.screen_rate_x, expectedRate) || !NearlyEqual(state.screen_rate_y, expectedRate))
		{
			allRatesFromHeight = false;
		}
	}
	Check(allPresetsMatch, "Resolution presets 0..17 map to the canonical width/height table");
	Check(allRatesFromHeight, "Screen rate always equals height/480 (virtual canvas stays 480px tall)");

	const platform::ClientRuntimeConfigState fullHd = LoadWithResolution(path, "Resolution=8");
	const float virtualWidth = static_cast<float>(fullHd.window_width) / fullHd.screen_rate_x;
	const float virtualHeight = static_cast<float>(fullHd.window_height) / fullHd.screen_rate_y;
	Check(NearlyEqual(virtualHeight, 480.0f) && virtualWidth > 850.0f && virtualWidth < 856.0f,
		"1920x1080 yields a 853x480 widescreen virtual canvas");

	const platform::ClientRuntimeConfigState ultrawide = LoadWithResolution(path, "Resolution=15");
	const float uwVirtualWidth = static_cast<float>(ultrawide.window_width) / ultrawide.screen_rate_x;
	Check(ultrawide.window_width == 3440 && ultrawide.window_height == 1440 && NearlyEqual(ultrawide.screen_rate_x, 3.0f) &&
			uwVirtualWidth > 1146.0f && uwVirtualWidth < 1148.0f,
		"3440x1440 ultrawide yields a ~1147x480 virtual canvas (rate 3.0)");

	const platform::ClientRuntimeConfigState outOfRange = LoadWithResolution(path, "Resolution=99");
	Check(outOfRange.resolution == 1 && outOfRange.window_width == 800 && outOfRange.window_height == 600,
		"Out-of-range resolution index falls back to 800x600");

	const platform::ClientRuntimeConfigState negative = LoadWithResolution(path, "Resolution=-3");
	Check(negative.resolution == 1 && negative.window_width == 800, "Negative resolution index falls back to 800x600");

	const platform::ClientRuntimeConfigState missing = LoadWithResolution(path, "");
	Check(missing.resolution == 1 && missing.window_width == 800 && missing.window_mode,
		"Missing Resolution key keeps default 800x600 and still reads WindowMode");

	std::remove(path);
	std::printf("\nTotal: %d, Passed: %d, Failed: %d\n", g_passed + g_failed, g_passed, g_failed);
	return g_failed == 0 ? 0 : 1;
}
