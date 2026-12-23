#include "Platform/Combat/SkillQueue.h"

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

	using platform::combat::CombatEntitySnapshot;
	using platform::combat::CombatMode;
	using platform::combat::EntityKind;
	using platform::combat::HeroCombatSnapshot;
	using platform::combat::QueuedSkillCommand;
	using platform::combat::SkillCastDecision;
	using platform::combat::SkillCastStatus;
	using platform::combat::SkillQueue;
	using platform::combat::SkillQueueConfig;
	using platform::combat::SkillSpecSnapshot;

	struct MockWorld
	{
		SkillSpecSnapshot skills[4];
		int skill_count = 0;
		CombatEntitySnapshot targets[4];
		int target_count = 0;
	};

	bool LookupSkill(void* ctx, int32_t skill_id, SkillSpecSnapshot* out_spec)
	{
		auto* w = static_cast<MockWorld*>(ctx);
		for (int i = 0; i < w->skill_count; ++i)
		{
			if (w->skills[i].skill_id == skill_id)
			{
				*out_spec = w->skills[i];
				return true;
			}
		}
		return false;
	}

	bool LookupTarget(void* ctx, int32_t target_index, CombatEntitySnapshot* out_target)
	{
		auto* w = static_cast<MockWorld*>(ctx);
		for (int i = 0; i < w->target_count; ++i)
		{
			if (w->targets[i].index == target_index)
			{
				*out_target = w->targets[i];
				return true;
			}
		}
		return false;
	}

	HeroCombatSnapshot MakeHero()
	{
		HeroCombatSnapshot h;
		h.index = 0;
		h.world_x = 10000.0f;
		h.world_y = 10000.0f;
		h.live = true;
		h.mana = 500;
		h.stamina = 200;
		return h;
	}

	MockWorld MakeWorld()
	{
		MockWorld w;
		w.skill_count = 3;
		for (int i = 0; i < 3; ++i)
		{
			SkillSpecSnapshot s;
			s.skill_id = 10 + i;
			s.base_range_tiles = 4.0f;
			s.mana_cost = 10;
			s.requires_target = true;
			s.is_hostile = true;
			w.skills[i] = s;
		}
		w.target_count = 2;
		for (int i = 0; i < 2; ++i)
		{
			CombatEntitySnapshot t;
			t.index = 100 + i;
			t.kind = EntityKind::Monster;
			t.world_x = 10200.0f;
			t.world_y = 10000.0f;
			t.live = true;
			t.visible = true;
			w.targets[i] = t;
		}
		return w;
	}

	void TestCapacityAndDedupAndTtl()
	{
		SkillQueueConfig cfg;
		cfg.max_pending = 99; // clamped to kMaxSkillQueueCapacity (3)
		cfg.command_ttl_ms = 600;
		cfg.min_dispatch_interval_ms = 120;
		SkillQueue q(cfg);

		Check(q.GetConfig().max_pending == platform::combat::kMaxSkillQueueCapacity, "capacity clamped to 3");
		Check(q.Enqueue(10, 100, 1000), "enqueue 1");
		Check(q.Enqueue(10, 100, 1050), "dedup tail refreshes timestamp");
		Check(q.GetCount() == 1, "count stays 1 after tail dedup");
		Check(q.Enqueue(11, 100, 1100), "enqueue 2");
		Check(q.Enqueue(12, 101, 1200), "enqueue 3");
		Check(!q.Enqueue(10, 101, 1250), "enqueue 4 rejected at cap");
		Check(q.GetCount() == 3, "count capped at 3");

		// Expire first (1050 + 600 = 1650) and second (1100 + 600 = 1700), keep third (1200 + 600 = 1800)
		q.PurgeExpired(1750);
		Check(q.GetCount() == 1, "TTL purged expired commands only");
		q.PurgeExpired(1850);
		Check(q.IsEmpty(), "TTL purged remaining command");
	}

	void TestDequeueAntiSpamCooldownAndHardFailureDrop()
	{
		SkillQueueConfig cfg;
		cfg.max_pending = 3;
		cfg.command_ttl_ms = 700;
		cfg.min_dispatch_interval_ms = 120;
		SkillQueue q(cfg);
		MockWorld world = MakeWorld();
		const HeroCombatSnapshot hero = MakeHero();

		Check(q.Enqueue(10, 100, 1000), "enqueue skill 10");
		Check(q.Enqueue(11, 100, 1010), "enqueue skill 11");
		Check(q.Enqueue(12, 100, 1020), "enqueue skill 12");

		QueuedSkillCommand out;
		SkillCastDecision dec;
		Check(q.TryDequeueReady(1020, hero, CombatMode::PvE, LookupSkill, LookupTarget, &world, &out, &dec), "first command dequeued");
		Check(out.skill_id == 10 && dec.CanCast(), "first command is skill 10 ready");

		// Anti-spam interval blocks immediate second dispatch
		Check(!q.TryDequeueReady(1080, hero, CombatMode::PvE, LookupSkill, LookupTarget, &world, &out, &dec), "anti-spam blocks at +60ms");
		Check(q.GetCount() == 2, "remaining commands kept during anti-spam");

		// Put skill 11 on cooldown -> waits in FIFO order without dropping
		world.skills[1].delay_remaining_ms = 200;
		Check(!q.TryDequeueReady(1150, hero, CombatMode::PvE, LookupSkill, LookupTarget, &world, &out, &dec), "cooldown waits");
		Check(dec.status == SkillCastStatus::OnCooldown, "reported OnCooldown");
		Check(q.GetCount() == 2, "cooldown keeps FIFO queue intact");

		// Make skill 11 hard-fail (out of mana) -> dropped, skill 12 dequeued immediately
		world.skills[1].delay_remaining_ms = 0;
		world.skills[1].mana_cost = 9999;
		Check(q.TryDequeueReady(1160, hero, CombatMode::PvE, LookupSkill, LookupTarget, &world, &out, &dec), "drops hard-fail skill 11 and dequeues skill 12");
		Check(out.skill_id == 12 && q.IsEmpty(), "skill 12 dispatched and queue empty");
	}

	void TestCleanupHooks()
	{
		SkillQueue q;
		MockWorld world = MakeWorld();
		HeroCombatSnapshot hero = MakeHero();

		Check(q.Enqueue(10, 100, 2000), "enqueue for target 100");
		Check(q.Enqueue(11, 101, 2010), "enqueue for target 101");
		q.OnTargetDied(100);
		Check(q.GetCount() == 1, "OnTargetDied removed only target 100 command");

		QueuedSkillCommand out;
		Check(q.TryDequeueReady(2020, hero, CombatMode::PvE, LookupSkill, LookupTarget, &world, &out), "remaining target 101 still valid");
		Check(out.target_index == 101, "target 101 dequeued");

		Check(q.Enqueue(10, 101, 2100), "enqueue before map change");
		q.OnMapChanged();
		Check(q.IsEmpty(), "OnMapChanged clears queue");

		Check(q.Enqueue(10, 101, 2200), "enqueue before hero death");
		hero.live = false;
		SkillCastDecision dec;
		Check(!q.TryDequeueReady(2210, hero, CombatMode::PvE, LookupSkill, LookupTarget, &world, &out, &dec), "dead hero cannot dequeue");
		Check(dec.status == SkillCastStatus::HeroDead && q.IsEmpty(), "HeroDead clears queue");
	}
} // namespace

int main()
{
	TestCapacityAndDedupAndTtl();
	TestDequeueAntiSpamCooldownAndHardFailureDrop();
	TestCleanupHooks();

	if (g_failures == 0)
	{
		std::printf("SkillQueueTests: ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("SkillQueueTests: FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}
