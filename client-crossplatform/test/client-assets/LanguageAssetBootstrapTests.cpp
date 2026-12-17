#include "Platform/GameAssetPath.h"
#include "Platform/GameLanguageAssetBootstrap.h"

#include <cstdio>
#include <iostream>
#include <string>

namespace
{
	int g_failures = 0;

	void Check(bool condition, const char* label)
	{
		if (condition)
		{
			std::cout << "PASS: " << label << '\n';
		}
		else
		{
			std::cout << "FAIL: " << label << '\n';
			++g_failures;
		}
	}

	bool FileExists(const std::string& path)
	{
		FILE* f = std::fopen(path.c_str(), "rb");
		if (f != NULL)
		{
			std::fclose(f);
			return true;
		}
		return false;
	}
}

int main()
{
	const char* stagingData = "/mnt/i/MuGlok-Dev/run-pc-test/Data";
	platform::SetGameAssetRootOverride(stagingData);

	platform::LanguageAssetBootstrapState engState;
	const bool engOk = platform::InitializeLanguageAssetBootstrap("Eng", &engState);
	Check(engOk && engState.found, "Load Eng language assets from Season 6 Data/Local/Eng");
	Check(engState.resolved_language == "Eng", "Resolved language is Eng");
	Check(!engState.npc_name_path.empty() && FileExists(engState.npc_name_path), "Resolved Season 6 Npcname(eng).txt exists");

	platform::LanguageAssetBootstrapState porState;
	const bool porOk = platform::InitializeLanguageAssetBootstrap("POR", &porState);
	Check(porOk && porState.found, "Load POR language assets from Season 6 Data/Local/Por");
	Check(porState.resolved_language == "Por", "Resolved language is Por");
	Check(!porState.npc_name_path.empty() && FileExists(porState.npc_name_path), "Resolved Season 6 Npcname(por).txt exists");

	platform::LanguageAssetBootstrapState unknownState;
	const bool unknownOk = platform::InitializeLanguageAssetBootstrap("XYZ", &unknownState);
	Check(unknownOk && unknownState.found && unknownState.used_fallback, "Unknown language falls back to Eng");
	Check(unknownState.resolved_language == "Eng", "Fallback resolved language is Eng");

	platform::ClearGameAssetRootOverride();

	std::cout << "\nSummary: " << (g_failures == 0 ? "ALL PASSED" : "FAILED") << " (failures=" << g_failures << ")\n";
	return g_failures == 0 ? 0 : 1;
}
