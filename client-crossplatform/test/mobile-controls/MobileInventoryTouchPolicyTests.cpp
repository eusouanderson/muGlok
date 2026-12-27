#include "Platform/MobileControls/MobileInventoryTouchPolicy.h"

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

	using platform::mobile::InventoryTouchAction;
	using platform::mobile::InventoryTouchInput;
	using platform::mobile::MobileInventoryTouchPolicy;

	InventoryTouchInput BaseItemInput(int square = 5, int x = 100, int y = 100)
	{
		InventoryTouchInput in;
		in.pointed_square = square;
		in.has_item_at_square = true;
		in.mouse_x = x;
		in.mouse_y = y;
		return in;
	}

	void TestFirstTapPreviewsWithoutPicking()
	{
		MobileInventoryTouchPolicy policy;
		auto press = BaseItemInput(5, 100, 100);
		press.left_press = true;
		press.is_currently_hovered = false;
		Check(policy.Evaluate(press) == InventoryTouchAction::PreviewTooltip, "first tap press shows tooltip");

		auto hold = BaseItemInput(5, 102, 101);
		hold.left_repeat = true;
		hold.is_currently_hovered = true;
		Check(policy.Evaluate(hold) == InventoryTouchAction::None, "tiny jitter during press does not drag-pick");

		auto rel = BaseItemInput(5, 102, 101);
		rel.left_release = true;
		rel.is_currently_hovered = true;
		Check(policy.Evaluate(rel) == InventoryTouchAction::PreviewTooltip, "first tap release keeps tooltip, no pick");

		// Fast 1-frame tap on already hovered square picks immediately
		MobileInventoryTouchPolicy fastPolicy;
		auto fast = BaseItemInput(5, 100, 100);
		fast.left_press = true;
		fast.left_release = true;
		fast.is_currently_hovered = true;
		Check(fastPolicy.Evaluate(fast) == InventoryTouchAction::TapPick, "same-frame tap on hovered square picks immediately");
	}

	void TestSecondTapPicksItem()
	{
		MobileInventoryTouchPolicy policy;
		// First tap previews
		auto p1 = BaseItemInput(5, 100, 100);
		p1.left_press = true;
		(void)policy.Evaluate(p1);
		auto r1 = BaseItemInput(5, 100, 100);
		r1.left_release = true;
		r1.is_currently_hovered = true;
		(void)policy.Evaluate(r1);

		// Second deliberate tap picks
		auto p2 = BaseItemInput(5, 100, 100);
		p2.left_press = true;
		p2.is_currently_hovered = true;
		Check(policy.Evaluate(p2) == InventoryTouchAction::None, "second tap press waits for drag or release");
		auto r2 = BaseItemInput(5, 100, 100);
		r2.left_release = true;
		r2.is_currently_hovered = true;
		Check(policy.Evaluate(r2) == InventoryTouchAction::TapPick, "second tap release picks item");
	}

	void TestDragPickOnFirstTouch()
	{
		MobileInventoryTouchPolicy policy;
		auto press = BaseItemInput(3, 50, 50);
		press.left_press = true;
		Check(policy.Evaluate(press) == InventoryTouchAction::PreviewTooltip, "drag start previews");

		auto drag = BaseItemInput(3, 66, 50); // 16px >= 12px slop
		drag.left_repeat = true;
		drag.is_currently_hovered = true;
		Check(policy.Evaluate(drag) == InventoryTouchAction::DragPick, "drag beyond slop picks immediately");
	}

	void TestLongPressAndDoubleTapGuards()
	{
		MobileInventoryTouchPolicy policy;
		// Long-press promotes to right_active on the same frame VK_LBUTTON releases
		auto p1 = BaseItemInput(4, 100, 100);
		p1.left_press = true;
		p1.is_currently_hovered = true;
		(void)policy.Evaluate(p1);

		auto r_lp = BaseItemInput(4, 100, 100);
		r_lp.left_release = true;
		r_lp.right_active = true;
		r_lp.is_currently_hovered = true;
		Check(policy.Evaluate(r_lp) == InventoryTouchAction::None, "right_active blocks pick on long-press");

		// Double-tap equips/uses without picking item
		auto dt = BaseItemInput(4, 100, 100);
		dt.left_release = true;
		dt.left_double_click = true;
		dt.is_currently_hovered = true;
		Check(policy.Evaluate(dt) == InventoryTouchAction::None, "double-tap blocks pick");
	}

	void TestSquareChangeAndDisabledStates()
	{
		MobileInventoryTouchPolicy policy;
		auto p1 = BaseItemInput(1, 20, 20);
		p1.left_press = true;
		Check(policy.Evaluate(p1) == InventoryTouchAction::PreviewTooltip, "slot 1 press previews");
		auto r1 = BaseItemInput(1, 20, 20);
		r1.left_release = true;
		r1.is_currently_hovered = true;
		Check(policy.Evaluate(r1) == InventoryTouchAction::PreviewTooltip, "slot 1 release stays preview");

		// Switch to another item -> should preview again, not pick
		policy.OnPointedSquareChanged(2);
		auto p2 = BaseItemInput(2, 60, 20);
		p2.left_press = true;
		p2.is_currently_hovered = false;
		Check(policy.Evaluate(p2) == InventoryTouchAction::PreviewTooltip, "slot 2 previews first");

		// Locked / repair / picked / empty
		auto locked = BaseItemInput(2, 60, 20);
		locked.left_release = true;
		locked.locked = true;
		locked.is_currently_hovered = true;
		Check(policy.Evaluate(locked) == InventoryTouchAction::None, "locked ignores touch");

		auto repair = BaseItemInput(2, 60, 20);
		repair.left_release = true;
		repair.repair_mode = true;
		repair.is_currently_hovered = true;
		Check(policy.Evaluate(repair) == InventoryTouchAction::None, "repair mode ignores touch");

		auto picked = BaseItemInput(2, 60, 20);
		picked.left_release = true;
		picked.has_picked_item = true;
		picked.is_currently_hovered = true;
		Check(policy.Evaluate(picked) == InventoryTouchAction::None, "picked item ignores touch");

		auto empty = BaseItemInput(-1, 0, 0);
		empty.has_item_at_square = false;
		empty.left_press = true;
		Check(policy.Evaluate(empty) == InventoryTouchAction::None, "empty square ignored");
	}
} // namespace

int main()
{
	TestFirstTapPreviewsWithoutPicking();
	TestSecondTapPicksItem();
	TestDragPickOnFirstTouch();
	TestLongPressAndDoubleTapGuards();
	TestSquareChangeAndDisabledStates();

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}
