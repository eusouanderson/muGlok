#pragma once

#if defined(__ANDROID__)

#include "Platform/GameClientConfig.h"
#include "Platform/GameClientRuntimeConfig.h"
#include "Platform/GameConfigBootstrap.h"
#include "Platform/GameMouseInput.h"

namespace platform
{
	void InitializeLegacyClientRuntime();
	void ApplyLegacyClientRuntimeConfig(const ClientRuntimeConfigState* config);
	void ApplyLegacyClientIniConfig(const ClientIniConfigState* config);
	void ApplyLegacyClientCoreBootstrap(const CoreGameBootstrapState* state);
	void SyncLegacyClientMouseState(const GameMouseState* mouse_state);
	void AdvanceLegacyClientMouseState(GameMouseState* mouse_state);
	void SetLegacyClientSceneFlag(int scene_flag);

	// Mirrors ::g_fScreenRate_x/y into the SEASON3B:: copies (Clang treats the
	// namespace-scope variables as separate symbols from the globals, unlike
	// MSVC; NewUI code inside namespace SEASON3B reads the namespaced copies).
	// Call after every write to the global screen rates.
	void SyncSeason3BScreenRates();
}

#endif
