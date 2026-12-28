#include "stdafx.h"
#include "EnhancedAtmosphere.h"
#include "EnhancedConfig.h"
#include "Platform/RenderBackend.h"
#include "ZzzOpenglUtil.h"
#include "ZzzTexture.h"
#include "ZzzEffect.h"
#include "ZzzLodTerrain.h"
#include "MapManager.h"

#include <cstdlib>
#include <cmath>

extern bool FogEnable;
extern GLfloat FogColor[4];

namespace platform
{
namespace enhanced
{
	namespace
	{
		static constexpr float kEmitterMaxDistSq = 1200.0f * 1200.0f;
		static constexpr float kSpawnIntervalMs = 120.0f;
		float g_last_atmosphere_tick_ms = -1000.0f;

		int CountLiveParticles()
		{
			int live = 0;
			for (int i = 0; i < MAX_PARTICLES; ++i)
			{
				if (Particles[i].Live)
				{
					++live;
				}
			}
			return live;
		}
	} // namespace

	void ApplyEnhancedSceneFog(int world_active, bool in_battle_castle)
	{
		if (!IsEnhancedFogActive() || in_battle_castle)
		{
			return;
		}

		const EnhancedFogProfile profile = ResolveMapFogProfile(world_active, GetEnhancedSettings().fog_mode);
		if (!profile.enabled)
		{
			return;
		}

		FogEnable = true;
		FogColor[0] = profile.color[0];
		FogColor[1] = profile.color[1];
		FogColor[2] = profile.color[2];
		FogColor[3] = profile.color[3];

		RenderBackend& backend = GetRenderBackend();
		backend.SetFogEnabled(true);
		backend.ConfigureLinearFogRange(profile.start_dist, profile.end_dist, profile.color);
	}

	void ClearEnhancedSceneFog()
	{
		if (FogEnable)
		{
			FogEnable = false;
			GetRenderBackend().SetFogEnabled(false);
		}
	}

	void UpdateEnhancedAtmosphere(int world_active, const float hero_pos[3])
	{
		const bool wantSmoke = IsEnhancedSmokeActive();
		const bool wantDust = IsEnhancedParticlesActive();
		if ((!wantSmoke && !wantDust) || hero_pos == nullptr)
		{
			return;
		}

		if (world_active != map_ids::kLorencia
			&& world_active != map_ids::kNoria
			&& world_active != map_ids::kDevias)
		{
			return;
		}

		// Handle WorldTime reset (map change / reconnect).
		const float nowMs = static_cast<float>(WorldTime);
		if (nowMs < g_last_atmosphere_tick_ms)
		{
			g_last_atmosphere_tick_ms = nowMs;
		}
		if ((nowMs - g_last_atmosphere_tick_ms) < kSpawnIntervalMs)
		{
			return;
		}
		g_last_atmosphere_tick_ms = nowMs;

		const int live = CountLiveParticles();
		if (ShouldYieldParticlePool(live, MAX_PARTICLES))
		{
			return;
		}

#if defined(__ANDROID__)
		const bool isAndroid = true;
#else
		const bool isAndroid = false;
#endif
		const EnhancedParticlesQuality quality = GetEnhancedSettings().particles_quality;

		// ENH-015: Soft billboard smoke around Lorencia campfires/braziers/chimneys.
		if (wantSmoke && world_active == map_ids::kLorencia)
		{
			const EnhancedParticlesQuality smokeQ =
				(quality == EnhancedParticlesQuality::Off) ? EnhancedParticlesQuality::Low : quality;
			const int smokeCap = ComputeSmokeParticleCap(smokeQ, isAndroid);
			const int emitterCount = static_cast<int>(sizeof(kLorenciaSmokeEmitters) / sizeof(kLorenciaSmokeEmitters[0]));
			int spawned = 0;

			for (int i = 0; i < emitterCount && spawned < (smokeCap / 4 + 1); ++i)
			{
				const LorenciaEmitterPoint& e = kLorenciaSmokeEmitters[i];
				const float dx = e.x - hero_pos[0];
				const float dy = e.y - hero_pos[1];
				if ((dx * dx + dy * dy) > kEmitterMaxDistSq)
				{
					continue;
				}
				if ((std::rand() % 3) != 0)
				{
					continue;
				}

				vec3_t pos;
				pos[0] = e.x + static_cast<float>((std::rand() % 36) - 18);
				pos[1] = e.y + static_cast<float>((std::rand() % 36) - 18);
				pos[2] = RequestTerrainHeight(e.x, e.y) + e.z;
				vec3_t angle = { 0.0f, 0.0f, static_cast<float>(std::rand() % 360) };
				vec3_t light = { 0.36f, 0.34f, 0.30f };
				const float scale = 0.90f + static_cast<float>(std::rand() % 50) * 0.01f;
				CreateParticle(BITMAP_SMOKE, pos, angle, light, 2, scale);
				++spawned;
			}
		}

		// ENH-016: Ambient golden dust & subtle floating light motes.
		if (wantDust)
		{
			const int dustCap = ComputeAmbientDustCap(quality, isAndroid);
			const int perTickBudget = (dustCap >= 40) ? 2 : 1;
			for (int i = 0; i < perTickBudget; ++i)
			{
				if ((std::rand() % 100) >= 65)
				{
					continue;
				}
				vec3_t pos;
				pos[0] = hero_pos[0] + static_cast<float>((std::rand() % 1300) - 650);
				pos[1] = hero_pos[1] + static_cast<float>((std::rand() % 1300) - 650);
				pos[2] = RequestTerrainHeight(pos[0], pos[1]) + 35.0f + static_cast<float>(std::rand() % 205);
				vec3_t angle = { 0.0f, 0.0f, static_cast<float>(std::rand() % 360) };
				vec3_t light;
				if (world_active == map_ids::kNoria)
				{
					light[0] = 0.28f; light[1] = 0.44f; light[2] = 0.26f;
				}
				else if (world_active == map_ids::kDevias)
				{
					light[0] = 0.34f; light[1] = 0.40f; light[2] = 0.48f;
				}
				else
				{
					// Warm sunlit dust motes in Lorencia.
					light[0] = 0.44f; light[1] = 0.37f; light[2] = 0.22f;
				}
				const float scale = 0.20f + static_cast<float>(std::rand() % 18) * 0.01f;
				CreateParticle((std::rand() % 2 == 0) ? BITMAP_SHINY : (BITMAP_SPARK + 1), pos, angle, light, 0, scale);
			}
		}
	}
} // namespace enhanced
} // namespace platform
