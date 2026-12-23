#include "Platform/Combat/CombatProfileStore.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace
{
	int g_checks = 0;
	int g_failures = 0;

	void Check(bool cond, const char* label)
	{
		++g_checks;
		if (!cond)
		{
			++g_failures;
			std::fprintf(stderr, "FAIL: %s\n", label);
		}
	}

	bool Near(float a, float b, float eps = 1e-2f)
	{
		return std::fabs(a - b) <= eps;
	}

	using platform::combat::CombatMode;
	using platform::combat::CombatProfile;
	using platform::combat::CombatProfileStore;

	void TestDefaultsClampsAndModeStrings()
	{
		CombatProfileStore store;
		Check(store.GetActiveMode() == CombatMode::PvE, "default active mode is PvE");

		CombatProfile extreme;
		extreme.mode = CombatMode::BossHunt;
		extreme.hud_scale = 9.0f;
		extreme.hud_opacity = 0.01f;
		extreme.scan_range_tiles = 999.0f;
		extreme.combo.length = 12;
		extreme.combo.step_timeout_ms = -50;
		store.SetProfile(extreme);

		const CombatProfile& got = store.GetProfile(CombatMode::BossHunt);
		Check(Near(got.hud_scale, 1.35f), "hud_scale clamped max");
		Check(Near(got.hud_opacity, 0.25f), "hud_opacity clamped min");
		Check(Near(got.scan_range_tiles, 30.0f), "scan_range_tiles clamped max");
		Check(got.combo.length == 3, "combo length clamped to 3");
		Check(got.combo.step_timeout_ms == 0, "combo timeout clamped non-negative");

		CombatMode parsed = CombatMode::PvE;
		Check(CombatProfileStore::ModeFromString("CastleSiege", &parsed) && parsed == CombatMode::CastleSiege, "ModeFromString CastleSiege");
		Check(CombatProfileStore::ModeFromString("bosshunt", &parsed) && parsed == CombatMode::BossHunt, "ModeFromString case-insensitive");
		Check(!CombatProfileStore::ModeFromString("InvalidMode", &parsed), "ModeFromString rejects invalid");
	}

	void TestRoundTripAndMalformedInput()
	{
		CombatProfileStore src;
		src.SetActiveMode(CombatMode::GuildWar);
		src.SetCharacterKey("TestHero_DK");

		CombatProfile pvp;
		pvp.mode = CombatMode::PvP;
		pvp.quick_skill_ids[0] = 19;
		pvp.quick_skill_ids[1] = 41;
		pvp.quick_skill_ids[2] = 43;
		pvp.quick_skill_ids[3] = 48;
		pvp.auto_target_enabled = false;
		pvp.lock_manual_target = true;
		pvp.scan_range_tiles = 8.5f;
		pvp.hud_scale = 1.15f;
		pvp.hud_opacity = 0.85f;
		pvp.combo.skill_ids[0] = 19;
		pvp.combo.skill_ids[1] = 41;
		pvp.combo.skill_ids[2] = 43;
		pvp.combo.length = 3;
		pvp.combo.step_timeout_ms = 1800;
		pvp.combo.enabled_in_pve = false;
		pvp.combo.enabled_in_pvp = true;
		pvp.combo.repeat_while_held = true;
		src.SetProfile(pvp);

		const std::string text = src.SerializeToString();
		CombatProfileStore dst;
		Check(dst.DeserializeFromString(text.data(), text.size()), "deserialize round-trip ok");
		Check(dst.GetActiveMode() == CombatMode::GuildWar, "active mode preserved");
		Check(std::strcmp(dst.GetCharacterKey(), "TestHero_DK") == 0, "character key preserved");

		const CombatProfile& dp = dst.GetProfile(CombatMode::PvP);
		Check(dp.quick_skill_ids[0] == 19 && dp.quick_skill_ids[3] == 48, "quick skills preserved");
		Check(!dp.auto_target_enabled && dp.lock_manual_target, "target flags preserved");
		Check(Near(dp.scan_range_tiles, 8.5f) && Near(dp.hud_scale, 1.15f) && Near(dp.hud_opacity, 0.85f), "floats preserved");
		Check(dp.combo.length == 3 && dp.combo.step_timeout_ms == 1800 && dp.combo.repeat_while_held, "combo preserved");
		Check(!dp.combo.enabled_in_pve && dp.combo.enabled_in_pvp, "combo mode flags preserved");

		// Malformed garbage keeps defaults safely
		CombatProfileStore bad;
		const char* junk = "not an ini file\n[Unknown]\nFoo=Bar\n";
		Check(!bad.DeserializeFromString(junk, std::strlen(junk)), "garbage returns false");
		Check(bad.GetActiveMode() == CombatMode::PvE, "garbage leaves defaults intact");

		// Partially corrupted file loads valid lines and ignores bad values
		CombatProfileStore partial;
		const char* mix = "[Profile.Arena]\nScanRange=NOT_A_NUM\nHudScale=1.20\nComboLength=-5\n";
		Check(partial.DeserializeFromString(mix, std::strlen(mix)), "partial valid accepted");
		Check(Near(partial.GetProfile(CombatMode::Arena).hud_scale, 1.20f), "valid key loaded");
		Check(Near(partial.GetProfile(CombatMode::Arena).scan_range_tiles, 12.0f), "invalid float kept default");
		Check(partial.GetProfile(CombatMode::Arena).combo.length == 0, "negative combo length kept default");
	}

	void TestAtomicFileSaveLoadAndProtection()
	{
		Check(CombatProfileStore::IsProtectedPath("client_runtime.ini"), "blocks bare client_runtime.ini");
		Check(CombatProfileStore::IsProtectedPath("I:\\MuGlok-Dev\\run-pc-test\\CLIENT_RUNTIME.INI"), "blocks windows path case-insensitive");
		Check(CombatProfileStore::IsProtectedPath("/tmp/client_runtime.ini"), "blocks unix path");
		Check(!CombatProfileStore::IsProtectedPath("/tmp/combat_profiles.ini"), "allows combat_profiles.ini");

		CombatProfileStore store;
		Check(!store.SaveToFile("/tmp/client_runtime.ini"), "refuses to overwrite client_runtime.ini");

		const char* path = "/tmp/muglok-profile-test.ini";
		const char* tmp_path = "/tmp/muglok-profile-test.ini.tmp";
		std::remove(path);
		std::remove(tmp_path);

		store.SetActiveMode(CombatMode::Arena);
		store.SetCharacterKey("AtomicTest");
		Check(store.SaveToFile(path), "atomic save succeeded");

		std::FILE* tmp_check = std::fopen(tmp_path, "rb");
		Check(tmp_check == nullptr, "no orphan .tmp file left behind");
		if (tmp_check != nullptr) std::fclose(tmp_check);

		CombatProfileStore loaded;
		Check(loaded.LoadFromFile(path), "load saved file succeeded");
		Check(loaded.GetActiveMode() == CombatMode::Arena, "loaded active mode matches");
		Check(std::strcmp(loaded.GetCharacterKey(), "AtomicTest") == 0, "loaded character key matches");

		Check(!loaded.LoadFromFile("/tmp/muglok-nonexistent-xyz.ini"), "missing file returns false");
		std::remove(path);
	}
} // namespace

int main()
{
	TestDefaultsClampsAndModeStrings();
	TestRoundTripAndMalformedInput();
	TestAtomicFileSaveLoadAndProtection();

	if (g_failures == 0)
	{
		std::printf("CombatProfileStoreTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("CombatProfileStoreTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}
