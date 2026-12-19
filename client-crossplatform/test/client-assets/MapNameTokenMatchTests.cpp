#include "Platform/MapNameTokenMatch.h"

#include <cstdio>

namespace
{
	int g_failures = 0;

	void ExpectMatch(const char* chatTextUpper, const char* mapNameUpper, bool expected, const char* label)
	{
		const bool actual = platform::IsMapNameTokenInChatText(chatTextUpper, mapNameUpper);
		if (actual != expected)
		{
			std::fprintf(
				stderr,
				"FAIL [%s] text=\"%s\" name=\"%s\" got=%s expected=%s\n",
				label,
				chatTextUpper ? chatTextUpper : "(null)",
				mapNameUpper ? mapNameUpper : "(null)",
				actual ? "true" : "false",
				expected ? "true" : "false");
			++g_failures;
		}
	}
}

int main()
{
	ExpectMatch("/MOVE ATLANS", "ATLANS", true, "exact end of text");
	ExpectMatch("/MOVE ATLANS ", "ATLANS", true, "trailing space");
	ExpectMatch("/MOVE  ATLANS", "ATLANS", true, "extra leading space");
	ExpectMatch("/MOVE ATLANS2", "ATLANS", false, "prefix false positive Atlans2");
	ExpectMatch("/MOVE ATLANS2", "ATLANS2", true, "exact Atlans2");
	ExpectMatch("/MOVE ATLANS3", "ATLANS", false, "prefix false positive Atlans3");
	ExpectMatch("/MOVE ATLANS3", "ATLANS3", true, "exact Atlans3");
	ExpectMatch("/MOVE ICARUS", "ICARUS", true, "exact Icarus");
	ExpectMatch("/MOVE LORENMARKET", "LORENMARKET", true, "exact LorenMarket");
	ExpectMatch("/MOVE LORENMARKET", "LOREN", false, "partial name not matched");
	ExpectMatch("/MOVE SWAMP_OF_DARKNESS", "SWAMP_OF_DARKNESS", true, "underscore name exact");
	ExpectMatch("/MOVE SWAMP_OF_DARKNESS2", "SWAMP_OF_DARKNESS", false, "underscore prefix rejected");
	ExpectMatch("ATLANS", "ATLANS", true, "name at start of text");
	ExpectMatch("/MOVE ATLANSX", "ATLANS", false, "suffix rejected");
	ExpectMatch("/MOVE XATLANS", "ATLANS", false, "prefix rejected");
	ExpectMatch("/MOVE", "ATLANS", false, "no map in command");
	ExpectMatch(NULL, "ATLANS", false, "null text");
	ExpectMatch("/MOVE ATLANS", NULL, false, "null name");
	ExpectMatch("/MOVE ATLANS", "", false, "empty name");

	if (g_failures != 0)
	{
		return 1;
	}

	std::printf("ALL PASSED (checks=19, failures=0)\n");
	return 0;
}
