#pragma once

#include "Platform/Combat/CombatTypes.h"
#include "Platform/Combat/ComboAssistant.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace platform
{
namespace combat
{
	constexpr size_t kCombatModeCount = 6;
	constexpr size_t kProfileQuickSkillCount = 4;

	struct CombatProfile
	{
		CombatMode mode = CombatMode::PvE;
		int32_t quick_skill_ids[kProfileQuickSkillCount] = { -1, -1, -1, -1 };
		bool auto_target_enabled = true;
		bool lock_manual_target = true;
		float scan_range_tiles = 12.0f;
		float hud_scale = 1.0f;
		float hud_opacity = 0.72f;
		ComboSequenceConfig combo;
	};

	class CombatProfileStore
	{
	public:
		CombatProfileStore();

		void ResetDefaults();

		const CombatProfile& GetProfile(CombatMode mode) const;
		void SetProfile(const CombatProfile& profile);

		void SetActiveMode(CombatMode mode);
		CombatMode GetActiveMode() const;

		void SetCharacterKey(const char* key);
		const char* GetCharacterKey() const;

		static const char* ModeToString(CombatMode mode);
		static bool ModeFromString(const char* name, CombatMode* out_mode);
		static bool IsProtectedPath(const char* path);

		std::string SerializeToString() const;
		bool DeserializeFromString(const char* data, size_t len);

		bool SaveToFile(const char* path) const;
		bool LoadFromFile(const char* path);

	private:
		static size_t ModeIndex(CombatMode mode);
		static CombatProfile SanitizeProfile(const CombatProfile& profile);

		std::array<CombatProfile, kCombatModeCount> profiles_{};
		CombatMode active_mode_ = CombatMode::PvE;
		char character_key_[64] = {};
	};
} // namespace combat
} // namespace platform
