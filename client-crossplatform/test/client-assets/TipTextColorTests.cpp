#include "Platform/TipTextColor.h"

#include <cstdio>
#include <cstdlib>

namespace
{
	int g_failures = 0;

	void ExpectStyle(
		int colorCode,
		unsigned char expTextR,
		unsigned char expTextG,
		unsigned char expTextB,
		unsigned char expTextA,
		unsigned char expBgR,
		unsigned char expBgG,
		unsigned char expBgB,
		unsigned char expBgA,
		const char* label)
	{
		const platform::TipTextColorStyle actual = platform::ResolveTipTextColorStyle(colorCode);
		if (actual.textR != expTextR || actual.textG != expTextG || actual.textB != expTextB || actual.textA != expTextA ||
			actual.bgR != expBgR || actual.bgG != expBgG || actual.bgB != expBgB || actual.bgA != expBgA)
		{
			std::fprintf(
				stderr,
				"FAIL [%s] code=%d got text=(%u,%u,%u,%u) bg=(%u,%u,%u,%u)\n",
				label,
				colorCode,
				actual.textR,
				actual.textG,
				actual.textB,
				actual.textA,
				actual.bgR,
				actual.bgG,
				actual.bgB,
				actual.bgA);
			++g_failures;
		}
	}
}

int main()
{
	ExpectStyle(0, 255, 255, 255, 255, 0, 0, 0, 0, "TEXT_COLOR_WHITE");
	ExpectStyle(1, 128, 178, 255, 255, 0, 0, 0, 0, "TEXT_COLOR_BLUE");
	ExpectStyle(2, 255, 51, 25, 255, 0, 0, 0, 0, "TEXT_COLOR_RED");
	ExpectStyle(3, 255, 204, 25, 255, 0, 0, 0, 0, "TEXT_COLOR_YELLOW");
	ExpectStyle(4, 25, 255, 128, 255, 0, 0, 0, 0, "TEXT_COLOR_GREEN");
	ExpectStyle(5, 255, 255, 255, 255, 160, 0, 0, 255, "TEXT_COLOR_DARKRED");
	ExpectStyle(6, 255, 25, 255, 255, 0, 0, 0, 0, "TEXT_COLOR_PURPLE");
	ExpectStyle(7, 255, 255, 255, 255, 0, 0, 160, 255, "TEXT_COLOR_DARKBLUE");
	ExpectStyle(8, 255, 255, 255, 255, 160, 102, 0, 255, "TEXT_COLOR_DARKYELLOW");
	ExpectStyle(9, 0, 255, 0, 255, 60, 60, 200, 255, "TEXT_COLOR_GREEN_BLUE");
	ExpectStyle(10, 102, 102, 102, 255, 0, 0, 0, 0, "TEXT_COLOR_GRAY");
	ExpectStyle(11, 204, 128, 204, 255, 0, 0, 0, 0, "TEXT_COLOR_REDPURPLE");
	ExpectStyle(12, 178, 102, 255, 255, 0, 0, 0, 0, "TEXT_COLOR_VIOLET");
	ExpectStyle(13, 230, 107, 10, 255, 0, 0, 0, 0, "TEXT_COLOR_ORANGE");

	ExpectStyle(114, 255, 255, 255, 255, 0, 0, 0, 0, "UNKNOWN_114_FALLBACK");
	ExpectStyle(-1, 255, 255, 255, 255, 0, 0, 0, 0, "UNKNOWN_NEG1_FALLBACK");
	ExpectStyle(999, 255, 255, 255, 255, 0, 0, 0, 0, "UNKNOWN_999_FALLBACK");

	if (g_failures != 0)
	{
		return 1;
	}

	std::printf("ALL PASSED (checks=17, failures=0)\n");
	return 0;
}
