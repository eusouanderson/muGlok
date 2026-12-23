#include "Platform/Automation/AutoBuffController.h"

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

	using platform::automation::AutoBuffConfig;
	using platform::automation::AutoBuffController;
	using platform::automation::AutoBuffDecision;
	using platform::automation::AutoBuffEntry;
	using platform::combat::HeroCombatSnapshot;
	using platform::combat::SkillCastStatus;
	using platform::combat::SkillSpecSnapshot;

	struct MockBuffCtx
	{
		bool buff1_active = false;
		bool buff2_active = false;
		int32_t skill1_mana = 20;
		int32_t skill2_mana = 20;
		int32_t skill1_cd = 0;
	};

	bool LookupBuff(void* ctx, int32_t buff_id)
	{
		auto* m = static_cast<MockBuffCtx*>(ctx);
		if (buff_id == 101) return m->buff1_active;
		if (buff_id == 102) return m->buff2_active;
		return false;
	}

	bool LookupSkill(void* ctx, int32_t skill_id, SkillSpecSnapshot* out_spec)
	{
		auto* m = static_cast<MockBuffCtx*>(ctx);
		if (skill_id == 27)
		{
			SkillSpecSnapshot s;
			s.skill_id = 27;
			s.mana_cost = m->skill1_mana;
			s.delay_remaining_ms = m->skill1_cd;
			s.allow_in_safe_zone = true;
			s.requires_target = true; // AutoBuffController evaluates as self-cast
			*out_spec = s;
			return true;
		}
		if (skill_id == 28)
		{
			SkillSpecSnapshot s;
			s.skill_id = 28;
			s.mana_cost = m->skill2_mana;
			s.allow_in_safe_zone = true;
			s.requires_target = false;
			*out_spec = s;
			return true;
		}
		return false;
	}

	HeroCombatSnapshot MakeHero()
	{
		HeroCombatSnapshot h;
		h.live = true;
		h.mana = 100;
		h.stamina = 100;
		return h;
	}

	void TestBuffPresenceBackoffAndInterval()
	{
		AutoBuffConfig cfg;
		cfg.enabled = true;
		cfg.retry_backoff_ms = 2000;
		cfg.min_cast_interval_ms = 600;
		AutoBuffController ctrl(cfg);

		const AutoBuffEntry entries[2] = {
			{ 27, 101, true },
			{ 28, 102, true }
		};
		ctrl.SetBuffEntries(entries, 2);
		Check(ctrl.GetEntryCount() == 2, "2 buff entries configured");

		MockBuffCtx ctx;
		HeroCombatSnapshot hero = MakeHero();

		// Both missing -> casts first buff (27)
		const AutoBuffDecision d1 = ctrl.Evaluate(1000, hero, LookupBuff, LookupSkill, &ctx);
		Check(d1.should_cast && d1.skill_id == 27 && d1.buff_id == 101, "casts first missing buff");

		// Global interval blocks second buff at +200ms
		const AutoBuffDecision d2 = ctrl.Evaluate(1200, hero, LookupBuff, LookupSkill, &ctx);
		Check(!d2.should_cast, "global cast interval blocks immediate second buff");

		// After global interval (+700ms), first is in backoff (2000ms), so second casts
		const AutoBuffDecision d3 = ctrl.Evaluate(1700, hero, LookupBuff, LookupSkill, &ctx);
		Check(d3.should_cast && d3.skill_id == 28 && d3.buff_id == 102, "skips slot 0 backoff and casts slot 1");

		// Both still in backoff -> no spam
		const AutoBuffDecision d4 = ctrl.Evaluate(2500, hero, LookupBuff, LookupSkill, &ctx);
		Check(!d4.should_cast, "both slots in backoff prevent spam");

		// Buff 101 becomes active -> cleared, so when it drops again at 2600 it casts immediately
		ctx.buff1_active = true;
		Check(!ctrl.Evaluate(2550, hero, LookupBuff, LookupSkill, &ctx).should_cast, "active buff clears backoff and skips cast");
		ctx.buff1_active = false;
		const AutoBuffDecision d5 = ctrl.Evaluate(2600, hero, LookupBuff, LookupSkill, &ctx);
		Check(d5.should_cast && d5.skill_id == 27, "re-casts buff immediately once it drops after being active");

		// Low mana blocks via SkillController
		ctx.buff1_active = false;
		ctx.buff2_active = true;
		ctrl.OnMapChanged();
		hero.mana = 5;
		const AutoBuffDecision no_mp = ctrl.Evaluate(3000, hero, LookupBuff, LookupSkill, &ctx);
		Check(!no_mp.should_cast && no_mp.cast_status == SkillCastStatus::NoMana, "NoMana blocks buff cast");
	}
} // namespace

int main()
{
	TestBuffPresenceBackoffAndInterval();

	if (g_failures == 0)
	{
		std::printf("AutoBuffControllerTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("AutoBuffControllerTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}
