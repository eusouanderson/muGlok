#pragma once

#include <cstdint>
#include <cmath>

namespace platform
{
namespace enhanced
{
	enum class EquipmentCategory : uint8_t
	{
		Other = 0,
		Weapon = 1,
		Armor = 2,
		WingOrCape = 3
	};

	struct EquipmentGlowParams
	{
		bool apply = false;
		float base_light_scale = 1.0f;
		float chrome_alpha = 0.0f;
		float pulse_gain = 1.0f;
		float tint[3] = { 1.0f, 1.0f, 1.0f };
		int pass_count = 0;
	};

	inline EquipmentCategory ClassifyEquipmentModel(int model_type, int model_item_base)
	{
		const int idx = model_type - model_item_base;
		if (idx < 0)
		{
			return EquipmentCategory::Other;
		}
		const int group = idx / 512;
		const int id = idx % 512;

		if (group >= 0 && group <= 6)
		{
			return EquipmentCategory::Weapon;
		}
		if (group >= 7 && group <= 11)
		{
			return EquipmentCategory::Armor;
		}
		if (group == 12)
		{
			if ((id >= 0 && id <= 6)
				|| (id >= 36 && id <= 43)
				|| (id >= 49 && id <= 50)
				|| (id >= 130 && id <= 135))
			{
				return EquipmentCategory::WingOrCape;
			}
		}
		if (group == 13 && id == 30)
		{
			return EquipmentCategory::WingOrCape;
		}
		return EquipmentCategory::Other;
	}

	inline EquipmentGlowParams ComputeEquipmentGlowParams(
		EquipmentCategory category,
		int item_level,
		bool is_excellent,
		bool is_ancient,
		float world_time_ms,
		bool is_android)
	{
		EquipmentGlowParams out;
		if (category == EquipmentCategory::Other)
		{
			return out;
		}
		if (item_level < 7 && !is_excellent && !is_ancient && category != EquipmentCategory::WingOrCape)
		{
			return out;
		}

		out.apply = true;

		if (category == EquipmentCategory::Weapon)
		{
			const float pulse = 0.84f + 0.16f * std::sin(world_time_ms * 0.0022f);
			out.pulse_gain = pulse;
			if (item_level >= 13)
			{
				out.base_light_scale = 0.96f;
				out.chrome_alpha = (is_android ? 0.68f : 0.90f) * pulse;
				out.tint[0] = 1.00f; out.tint[1] = 0.88f; out.tint[2] = 0.56f;
				out.pass_count = is_android ? 1 : 2;
			}
			else if (item_level >= 11)
			{
				out.base_light_scale = 0.94f;
				out.chrome_alpha = (is_android ? 0.58f : 0.78f) * pulse;
				out.tint[0] = 0.96f; out.tint[1] = 0.86f; out.tint[2] = 0.68f;
				out.pass_count = is_android ? 1 : 2;
			}
			else if (item_level >= 9)
			{
				out.base_light_scale = 0.92f;
				out.chrome_alpha = (is_android ? 0.48f : 0.62f) * pulse;
				out.tint[0] = 0.90f; out.tint[1] = 0.90f; out.tint[2] = 0.96f;
				out.pass_count = 1;
			}
			else
			{
				out.base_light_scale = 0.90f;
				out.chrome_alpha = (is_android ? 0.36f : 0.48f) * pulse;
				out.tint[0] = 0.86f; out.tint[1] = 0.92f; out.tint[2] = 1.00f;
				out.pass_count = 1;
			}

			if (is_ancient)
			{
				out.tint[0] = 0.52f; out.tint[1] = 0.78f; out.tint[2] = 1.00f;
			}
			else if (is_excellent && item_level < 11)
			{
				out.tint[0] = 0.68f; out.tint[1] = 1.00f; out.tint[2] = 0.78f;
			}
			return out;
		}

		if (category == EquipmentCategory::Armor)
		{
			const float pulse = 0.90f + 0.10f * std::sin(world_time_ms * 0.0016f);
			out.pulse_gain = pulse;
			out.base_light_scale = (item_level >= 11) ? 1.04f : 0.96f;
			out.chrome_alpha = (is_android ? 0.38f : 0.52f) * pulse;
			if (is_ancient)
			{
				out.tint[0] = 0.58f; out.tint[1] = 0.80f; out.tint[2] = 1.00f;
			}
			else if (item_level >= 13)
			{
				out.tint[0] = 1.00f; out.tint[1] = 0.90f; out.tint[2] = 0.64f;
			}
			else
			{
				out.tint[0] = 0.90f; out.tint[1] = 0.92f; out.tint[2] = 0.98f;
			}
			out.pass_count = 1;
			return out;
		}

		// WingOrCape (ENH-019)
		const float pulse = 0.88f + 0.12f * std::sin(world_time_ms * 0.0018f);
		out.pulse_gain = pulse;
		out.base_light_scale = 1.02f * pulse;
		out.chrome_alpha = (is_android ? 0.28f : 0.42f) * pulse;
		out.tint[0] = 0.98f; out.tint[1] = 0.90f; out.tint[2] = 0.68f;
		out.pass_count = 1;
		return out;
	}

	inline bool ShouldSpawnWingSpark(float world_time_ms, bool is_android)
	{
		const int period = is_android ? 900 : 500;
		const int bucket = static_cast<int>(world_time_ms) % period;
		return bucket >= 0 && bucket < 32;
	}

	// Runtime engine integration (implemented in EnhancedEquipmentFx.cpp).
	void ApplyEnhancedEquipmentOverlay(
		void* bmd_ptr,
		void* object_ptr,
		int model_type,
		int item_level,
		int option1,
		int ext_option,
		float alpha,
		int render_type);
} // namespace enhanced
} // namespace platform
