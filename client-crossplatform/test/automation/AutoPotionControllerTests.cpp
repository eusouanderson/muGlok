#include "Platform/Automation/AutoPotionController.h"

#include <cstdio>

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

	using platform::automation::AutoPotionConfig;
	using platform::automation::AutoPotionController;
	using platform::automation::AutoPotionDecision;
	using platform::automation::AutoPotionSnapshot;
	using platform::automation::PotionDecisionReason;
	using platform::automation::PotionKind;

	AutoPotionSnapshot MakeSnap()
	{
		AutoPotionSnapshot s;
		s.hero_live = true;
		s.hp = 1000;
		s.max_hp = 1000;
		s.mp = 500;
		s.max_mp = 500;
		s.hp_potion_stock = 10;
		s.mp_potion_stock = 10;
		s.hp_slot_index = 0;
		s.mp_slot_index = 1;
		return s;
	}

	void TestThresholdsPriorityCooldownAndStock()
	{
		AutoPotionConfig cfg;
		cfg.hp_threshold_percent = 65;
		cfg.mp_threshold_percent = 30;
		cfg.min_interval_ms = 100; // clamped to 250
		AutoPotionController ctrl(cfg);
		Check(ctrl.GetConfig().min_interval_ms == 250, "min_interval_ms clamped to 250");

		// Full HP/MP never consumes
		AutoPotionSnapshot s = MakeSnap();
		const AutoPotionDecision full = ctrl.Evaluate(s, 1000);
		Check(!full.should_use && full.reason == PotionDecisionReason::NotNeeded, "never drinks at 100% HP/MP");

		// Both low -> HP strictly wins priority over MP
		s.hp = 500; // 50% < 65%
		s.mp = 100; // 20% < 30%
		const AutoPotionDecision hp = ctrl.Evaluate(s, 1000);
		Check(hp.should_use && hp.kind == PotionKind::Health && hp.slot_index == 0, "HP prioritized over MP");
		Check(ctrl.GetUsedCount() == 1, "used count incremented");

		// Cooldown blocks immediate retry
		const AutoPotionDecision cd = ctrl.Evaluate(s, 1100);
		Check(!cd.should_use && cd.reason == PotionDecisionReason::OnCooldown, "cooldown blocks at +100ms");

		// MP triggers when HP is safe and cooldown elapsed
		s.hp = 900;
		const AutoPotionDecision mp = ctrl.Evaluate(s, 1300);
		Check(mp.should_use && mp.kind == PotionKind::Mana && mp.slot_index == 1, "MP triggered after HP recovered");

		// Zero stock reports OutOfHealthPotions with no spam
		s.hp = 400;
		s.hp_potion_stock = 0;
		const AutoPotionDecision oos_hp = ctrl.Evaluate(s, 1600);
		Check(!oos_hp.should_use && AutoPotionController::IsOutOfPotions(oos_hp) && oos_hp.reason == PotionDecisionReason::OutOfHealthPotions,
			"zero HP stock reported cleanly");

		// Zero MP stock
		s.hp = 900;
		s.mp_potion_stock = 0;
		const AutoPotionDecision oos_mp = ctrl.Evaluate(s, 1900);
		Check(!oos_mp.should_use && oos_mp.reason == PotionDecisionReason::OutOfManaPotions,
			"zero MP stock reported cleanly");
	}

	void TestSecretPotionAndHeroDead()
	{
		AutoPotionConfig cfg;
		cfg.block_secret_potion_overlap = true;
		AutoPotionController ctrl(cfg);

		AutoPotionSnapshot s = MakeSnap();
		s.hp = 300;
		s.hp_slot_is_secret_potion = true;
		s.secret_potion_buff_active = true;
		const AutoPotionDecision blocked = ctrl.Evaluate(s, 1000);
		Check(!blocked.should_use && blocked.reason == PotionDecisionReason::SecretPotionConflict,
			"secret potion overlap blocked");

		s.secret_potion_buff_active = false;
		const AutoPotionDecision ok = ctrl.Evaluate(s, 1000);
		Check(ok.should_use && ok.kind == PotionKind::Health, "secret potion allowed when no buff active");

		s.hero_live = false;
		const AutoPotionDecision dead = ctrl.Evaluate(s, 2000);
		Check(!dead.should_use && dead.reason == PotionDecisionReason::HeroDead, "dead hero never consumes");
	}
} // namespace

int main()
{
	TestThresholdsPriorityCooldownAndStock();
	TestSecretPotionAndHeroDead();

	if (g_failures == 0)
	{
		std::printf("AutoPotionControllerTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("AutoPotionControllerTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}
