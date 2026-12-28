#include <cmath>
#include <cstdio>
#include "../../source/Platform/Enhanced/EnhancedAtmosphere.h"

namespace
{
	int g_checks = 0;
	int g_failures = 0;

	void ExpectTrue(bool cond, const char* msg)
	{
		++g_checks;
		if (!cond)
		{
			++g_failures;
			std::printf("FAIL: %s\n", msg);
		}
	}

	void ExpectEqInt(int actual, int expected, const char* msg)
	{
		++g_checks;
		if (actual != expected)
		{
			++g_failures;
			std::printf("FAIL: %s (expected=%d actual=%d)\n", msg, expected, actual);
		}
	}
} // namespace

int main()
{
	using namespace platform::enhanced;

	// Fog off disables even on Lorencia
	{
		const EnhancedFogProfile p = ResolveMapFogProfile(map_ids::kLorencia, EnhancedFogMode::Off);
		ExpectTrue(!p.enabled, "Fog Off disables Lorencia fog");
	}

	// Lorencia Simple vs Enhanced
	{
		const EnhancedFogProfile simple = ResolveMapFogProfile(map_ids::kLorencia, EnhancedFogMode::Simple);
		const EnhancedFogProfile enh = ResolveMapFogProfile(map_ids::kLorencia, EnhancedFogMode::Enhanced);
		ExpectTrue(simple.enabled && enh.enabled, "Lorencia fog enabled in Simple and Enhanced");
		ExpectTrue(simple.start_dist < simple.end_dist, "Simple start < end");
		ExpectTrue(enh.start_dist < enh.end_dist, "Enhanced start < end");
		ExpectTrue(enh.start_dist < simple.start_dist, "Enhanced fog starts closer than Simple");
		ExpectTrue(enh.end_dist < simple.end_dist, "Enhanced fog ends closer than Simple");
	}

	// Other biomes & disabled scenes
	{
		ExpectTrue(ResolveMapFogProfile(map_ids::kDungeon, EnhancedFogMode::Simple).enabled, "Dungeon fog enabled");
		ExpectTrue(ResolveMapFogProfile(map_ids::kDevias, EnhancedFogMode::Simple).enabled, "Devias fog enabled");
		ExpectTrue(ResolveMapFogProfile(map_ids::kNoria, EnhancedFogMode::Simple).enabled, "Noria fog enabled");
		ExpectTrue(!ResolveMapFogProfile(map_ids::kHeaven, EnhancedFogMode::Enhanced).enabled, "Heaven fog disabled");
		ExpectTrue(!ResolveMapFogProfile(map_ids::kLoginScene, EnhancedFogMode::Enhanced).enabled, "LoginScene fog disabled");
		ExpectTrue(!ResolveMapFogProfile(-1, EnhancedFogMode::Enhanced).enabled, "Invalid map fog disabled");
	}

	// Smoke caps (Android <= PC, Off == 0)
	{
		ExpectEqInt(ComputeSmokeParticleCap(EnhancedParticlesQuality::Off, false), 0, "Smoke Off PC == 0");
		ExpectEqInt(ComputeSmokeParticleCap(EnhancedParticlesQuality::Off, true), 0, "Smoke Off Android == 0");
		ExpectEqInt(ComputeSmokeParticleCap(EnhancedParticlesQuality::Low, false), 8, "Smoke Low PC == 8");
		ExpectEqInt(ComputeSmokeParticleCap(EnhancedParticlesQuality::Medium, false), 16, "Smoke Medium PC == 16");
		ExpectEqInt(ComputeSmokeParticleCap(EnhancedParticlesQuality::High, false), 24, "Smoke High PC == 24");
		ExpectTrue(ComputeSmokeParticleCap(EnhancedParticlesQuality::Medium, true) <= ComputeSmokeParticleCap(EnhancedParticlesQuality::Medium, false), "Smoke Android Med <= PC Med");
		ExpectTrue(ComputeSmokeParticleCap(EnhancedParticlesQuality::High, true) <= ComputeSmokeParticleCap(EnhancedParticlesQuality::High, false), "Smoke Android High <= PC High");
	}

	// Dust caps (Android <= PC, Off == 0)
	{
		ExpectEqInt(ComputeAmbientDustCap(EnhancedParticlesQuality::Off, false), 0, "Dust Off PC == 0");
		ExpectEqInt(ComputeAmbientDustCap(EnhancedParticlesQuality::Off, true), 0, "Dust Off Android == 0");
		ExpectEqInt(ComputeAmbientDustCap(EnhancedParticlesQuality::Low, false), 20, "Dust Low PC == 20");
		ExpectEqInt(ComputeAmbientDustCap(EnhancedParticlesQuality::Medium, false), 45, "Dust Medium PC == 45");
		ExpectEqInt(ComputeAmbientDustCap(EnhancedParticlesQuality::High, false), 80, "Dust High PC == 80");
		ExpectTrue(ComputeAmbientDustCap(EnhancedParticlesQuality::Medium, true) <= ComputeAmbientDustCap(EnhancedParticlesQuality::Medium, false), "Dust Android Med <= PC Med");
		ExpectTrue(ComputeAmbientDustCap(EnhancedParticlesQuality::High, true) <= ComputeAmbientDustCap(EnhancedParticlesQuality::High, false), "Dust Android High <= PC High");
	}

	// Pool yield threshold (80%)
	{
		ExpectTrue(!ShouldYieldParticlePool(0, 1000), "0/1000 does not yield");
		ExpectTrue(!ShouldYieldParticlePool(799, 1000), "799/1000 does not yield");
		ExpectTrue(ShouldYieldParticlePool(800, 1000), "800/1000 yields");
		ExpectTrue(ShouldYieldParticlePool(1000, 1000), "1000/1000 yields");
		ExpectTrue(ShouldYieldParticlePool(0, 0), "max=0 yields");
	}

	// Static emitters table sanity
	{
		const int count = static_cast<int>(sizeof(kLorenciaSmokeEmitters) / sizeof(kLorenciaSmokeEmitters[0]));
		ExpectTrue(count >= 4, "At least 4 Lorencia emitters defined");
	}

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}
