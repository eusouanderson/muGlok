#pragma once

#include "EnhancedConfig.h"

namespace platform
{
namespace enhanced
{
	struct EnhancedFogProfile
	{
		bool enabled = false;
		float start_dist = 1450.0f;
		float end_dist = 3400.0f;
		float color[4] = { 0.085f, 0.115f, 0.105f, 1.0f };
	};

	struct LorenciaEmitterPoint
	{
		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
	};

	// Canonical map IDs matching MapManager.h (WD_*) without pulling engine headers into unit tests.
	namespace map_ids
	{
		static constexpr int kLorencia = 0;
		static constexpr int kDungeon = 1;
		static constexpr int kDevias = 2;
		static constexpr int kNoria = 3;
		static constexpr int kLostTower = 4;
		static constexpr int kAtlans = 7;
		static constexpr int kTarkan = 8;
		static constexpr int kHeaven = 10;
		static constexpr int kLoginScene = 55;
	} // namespace map_ids

	// Lorencia safezone campfires/braziers/tavern chimney coordinates (world units = tile * 100).
	static constexpr LorenciaEmitterPoint kLorenciaSmokeEmitters[] = {
		{ 13000.0f, 12700.0f, 120.0f }, // Center fountain area
		{ 14100.0f, 13400.0f, 130.0f }, // East plaza brazier
		{ 11900.0f, 13400.0f, 130.0f }, // West plaza brazier
		{ 12200.0f, 11400.0f, 160.0f }, // Tavern hearth / chimney
		{ 13600.0f, 15000.0f, 120.0f }, // North gate torches
		{ 13200.0f, 10800.0f, 120.0f }  // South gate torches
	};

	inline EnhancedFogProfile ResolveMapFogProfile(int world_active, EnhancedFogMode mode)
	{
		EnhancedFogProfile out;
		if (mode == EnhancedFogMode::Off || world_active < 0)
		{
			out.enabled = false;
			return out;
		}
		if (world_active == map_ids::kHeaven || world_active == map_ids::kLoginScene)
		{
			out.enabled = false;
			return out;
		}

		const bool stronger = (mode == EnhancedFogMode::Enhanced);
		out.enabled = true;

		switch (world_active)
		{
		case map_ids::kLorencia:
			// Morning slate-mist tuned for Lorencia pilot (M5).
			out.start_dist = stronger ? 1150.0f : 1450.0f;
			out.end_dist = stronger ? 2850.0f : 3400.0f;
			out.color[0] = 0.085f;
			out.color[1] = 0.115f;
			out.color[2] = 0.105f;
			out.color[3] = 1.0f;
			break;
		case map_ids::kDungeon:
			out.start_dist = stronger ? 850.0f : 1000.0f;
			out.end_dist = stronger ? 2200.0f : 2600.0f;
			out.color[0] = 0.050f;
			out.color[1] = 0.055f;
			out.color[2] = 0.070f;
			out.color[3] = 1.0f;
			break;
		case map_ids::kDevias:
			out.start_dist = stronger ? 1050.0f : 1350.0f;
			out.end_dist = stronger ? 2700.0f : 3200.0f;
			out.color[0] = 0.140f;
			out.color[1] = 0.180f;
			out.color[2] = 0.240f;
			out.color[3] = 1.0f;
			break;
		case map_ids::kNoria:
			out.start_dist = stronger ? 1100.0f : 1400.0f;
			out.end_dist = stronger ? 2800.0f : 3300.0f;
			out.color[0] = 0.070f;
			out.color[1] = 0.130f;
			out.color[2] = 0.090f;
			out.color[3] = 1.0f;
			break;
		case map_ids::kLostTower:
			out.start_dist = stronger ? 950.0f : 1200.0f;
			out.end_dist = stronger ? 2450.0f : 2950.0f;
			out.color[0] = 0.080f;
			out.color[1] = 0.065f;
			out.color[2] = 0.095f;
			out.color[3] = 1.0f;
			break;
		case map_ids::kAtlans:
			out.start_dist = stronger ? 950.0f : 1250.0f;
			out.end_dist = stronger ? 2400.0f : 2900.0f;
			out.color[0] = 0.045f;
			out.color[1] = 0.110f;
			out.color[2] = 0.175f;
			out.color[3] = 1.0f;
			break;
		case map_ids::kTarkan:
			out.start_dist = stronger ? 1200.0f : 1500.0f;
			out.end_dist = stronger ? 3000.0f : 3550.0f;
			out.color[0] = 0.140f;
			out.color[1] = 0.105f;
			out.color[2] = 0.070f;
			out.color[3] = 1.0f;
			break;
		default:
			out.start_dist = stronger ? 1300.0f : 1600.0f;
			out.end_dist = stronger ? 3200.0f : 3800.0f;
			out.color[0] = 0.075f;
			out.color[1] = 0.080f;
			out.color[2] = 0.095f;
			out.color[3] = 1.0f;
			break;
		}

		return out;
	}

	inline int ComputeSmokeParticleCap(EnhancedParticlesQuality q, bool is_android)
	{
		switch (q)
		{
		case EnhancedParticlesQuality::Low:    return 8;
		case EnhancedParticlesQuality::Medium: return is_android ? 10 : 16;
		case EnhancedParticlesQuality::High:   return is_android ? 14 : 24;
		case EnhancedParticlesQuality::Off:
		default:                               return 0;
		}
	}

	inline int ComputeAmbientDustCap(EnhancedParticlesQuality q, bool is_android)
	{
		switch (q)
		{
		case EnhancedParticlesQuality::Low:    return 20;
		case EnhancedParticlesQuality::Medium: return is_android ? 24 : 45;
		case EnhancedParticlesQuality::High:   return is_android ? 40 : 80;
		case EnhancedParticlesQuality::Off:
		default:                               return 0;
		}
	}

	inline bool ShouldYieldParticlePool(int live_particles, int max_particles)
	{
		if (max_particles <= 0)
		{
			return true;
		}
		if (live_particles < 0)
		{
			return false;
		}
		return (live_particles * 100) >= (max_particles * 80);
	}

	// Runtime engine integration (implemented in EnhancedAtmosphere.cpp).
	void ApplyEnhancedSceneFog(int world_active, bool in_battle_castle);
	void ClearEnhancedSceneFog();
	void UpdateEnhancedAtmosphere(int world_active, const float hero_pos[3]);
} // namespace enhanced
} // namespace platform
