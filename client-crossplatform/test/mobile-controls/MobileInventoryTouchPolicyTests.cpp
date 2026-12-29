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

		auto drag = BaseItemInput(3, 66, 50); // 16px >= 6px slop
		drag.left_repeat = true;
		drag.is_currently_hovered = true;
		Check(policy.Evaluate(drag) == InventoryTouchAction::DragPick && policy.GetLastPickSquare() == 3, "drag beyond slop picks immediately");

		// Cross-square drag onto an EMPTY neighbor slot (common on 20x20 virtual slots)
		MobileInventoryTouchPolicy crossPolicy;
		auto cp1 = BaseItemInput(0, 55, 210);
		cp1.left_press = true;
		cp1.is_currently_hovered = false;
		Check(crossPolicy.Evaluate(cp1) == InventoryTouchAction::PreviewTooltip, "cross-drag press previews slot 0");
		crossPolicy.OnPointedSquareChanged(1); // must NOT wipe press_active_
		InventoryTouchInput cp2;
		cp2.pointed_square = 1;
		cp2.has_item_at_square = false; // empty neighbor cell!
		cp2.left_repeat = true;
		cp2.mouse_x = 67;
		cp2.mouse_y = 210;
		Check(crossPolicy.Evaluate(cp2) == InventoryTouchAction::DragPick && crossPolicy.GetLastPickSquare() == 0, "cross-drag onto empty cell picks origin square 0");

		// Cross-square drag completely outside grid (-1)
		MobileInventoryTouchPolicy outPolicy;
		auto op1 = BaseItemInput(7, 180, 210);
		op1.left_press = true;
		(void)outPolicy.Evaluate(op1);
		outPolicy.OnPointedSquareChanged(-1);
		InventoryTouchInput op2;
		op2.pointed_square = -1;
		op2.has_item_at_square = false;
		op2.left_repeat = true;
		op2.mouse_x = 205;
		op2.mouse_y = 210;
		Check(outPolicy.Evaluate(op2) == InventoryTouchAction::DragPick && outPolicy.GetLastPickSquare() == 7, "drag leaving grid picks origin square 7");

		// Fast flick (press on slot 2, release 1 frame later on empty slot 3)
		MobileInventoryTouchPolicy flickPolicy;
		auto fp1 = BaseItemInput(2, 50, 210);
		fp1.left_press = true;
		(void)flickPolicy.Evaluate(fp1);
		flickPolicy.OnPointedSquareChanged(3);
		InventoryTouchInput fp2;
		fp2.pointed_square = 3;
		fp2.has_item_at_square = false;
		fp2.left_release = true;
		fp2.mouse_x = 72;
		fp2.mouse_y = 210;
		Check(flickPolicy.Evaluate(fp2) == InventoryTouchAction::DragPick && flickPolicy.GetLastPickSquare() == 2, "fast flick across slots picks origin square 2");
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
	void TestHoldToPickTriggersAfterThreshold()
	{
		MobileInventoryTouchPolicy policy(6, 250);
		auto press = BaseItemInput(12, 100, 200);
		press.left_press = true;
		press.now_ms = 1000;
		Check(policy.Evaluate(press) == InventoryTouchAction::PreviewTooltip, "initial press previews");

		auto shortHold = BaseItemInput(12, 100, 200);
		shortHold.is_currently_hovered = true;
		shortHold.left_repeat = true;
		shortHold.now_ms = 1200;
		Check(policy.Evaluate(shortHold) == InventoryTouchAction::None, "short hold (<250ms) does not drag-pick");

		auto longHold = BaseItemInput(12, 100, 200);
		longHold.is_currently_hovered = true;
		longHold.left_repeat = true;
		longHold.now_ms = 1250;
		Check(policy.Evaluate(longHold) == InventoryTouchAction::DragPick, "stationary hold (>=250ms) triggers DragPick");
		Check(policy.GetLastPickSquare() == 12, "hold pick square preserved");
	}
} // namespace

int main()
{
	TestFirstTapPreviewsWithoutPicking();
	TestSecondTapPicksItem();
	TestDragPickOnFirstTouch();
	TestLongPressAndDoubleTapGuards();
	TestSquareChangeAndDisabledStates();
	TestHoldToPickTriggersAfterThreshold();

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}
