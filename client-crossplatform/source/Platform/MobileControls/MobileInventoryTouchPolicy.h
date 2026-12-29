#pragma once

#include <cstdint>
#include <cstdlib>

namespace platform
{
namespace mobile
{
	enum class InventoryTouchAction : uint8_t
	{
		None = 0,
		PreviewTooltip,
		DragPick,
		TapPick
	};

	struct InventoryTouchInput
	{
		int pointed_square = -1;
		bool has_item_at_square = false;
		bool has_picked_item = false;
		bool locked = false;
		bool repair_mode = false;
		bool is_currently_hovered = false;
		bool left_press = false;
		bool left_repeat = false;
		bool left_release = false;
		bool left_none = false;
		bool left_double_click = false;
		bool right_active = false;
		int mouse_x = 0;
		int mouse_y = 0;
		int64_t now_ms = 0;
	};

	class MobileInventoryTouchPolicy
	{
	public:
		static constexpr int kDefaultDragSlopPx = 6;
		static constexpr int64_t kDefaultHoldPickMs = 250;

		explicit MobileInventoryTouchPolicy(int drag_slop_px = kDefaultDragSlopPx, int64_t hold_pick_ms = kDefaultHoldPickMs)
			: drag_slop_px_(drag_slop_px > 0 ? drag_slop_px : kDefaultDragSlopPx),
			  hold_pick_ms_(hold_pick_ms > 0 ? hold_pick_ms : kDefaultHoldPickMs)
		{
		}

		void SetHoldPickMs(int64_t hold_pick_ms)
		{
			hold_pick_ms_ = hold_pick_ms > 0 ? hold_pick_ms : kDefaultHoldPickMs;
		}

		int64_t GetHoldPickMs() const
		{
			return hold_pick_ms_;
		}

		void SetDragSlopPx(int drag_slop_px)
		{
			drag_slop_px_ = drag_slop_px > 0 ? drag_slop_px : kDefaultDragSlopPx;
		}

		int GetDragSlopPx() const
		{
			return drag_slop_px_;
		}

		bool IsPressActive() const
		{
			return press_active_;
		}

		int GetLastPickSquare() const
		{
			return last_pick_square_;
		}

		void Reset()
		{
			just_hovered_ = false;
			press_active_ = false;
			press_square_ = -1;
			last_pick_square_ = -1;
			press_x_ = 0;
			press_y_ = 0;
			press_start_ms_ = 0;
		}

		void OnPointedSquareChanged(int new_square)
		{
			if (press_active_)
			{
				// Keep press tracking alive while finger is held down so dragging across
				// narrow 20x20 virtual slots or onto empty cells triggers DragPick cleanly.
				return;
			}
			if (new_square < 0)
			{
				Reset();
				return;
			}
			if (new_square != press_square_)
			{
				just_hovered_ = false;
			}
		}

		InventoryTouchAction Evaluate(const InventoryTouchInput& in)
		{
			// Handle an already-active drag gesture FIRST, even if the finger has slid
			// onto an empty square or outside the inventory grid.
			if (press_active_)
			{
				if (in.has_picked_item || in.locked || in.repair_mode || in.right_active || in.left_double_click)
				{
					press_active_ = false;
					just_hovered_ = false;
					return InventoryTouchAction::None;
				}

				const int dx = std::abs(in.mouse_x - press_x_);
				const int dy = std::abs(in.mouse_y - press_y_);
				const bool moved_beyond_slop = (dx * dx + dy * dy) >= (drag_slop_px_ * drag_slop_px_);
				const bool left_start_square = (in.pointed_square != press_square_);

				if (in.left_repeat)
				{
					const bool held_long_enough = (in.now_ms > 0 && press_start_ms_ > 0 && (in.now_ms - press_start_ms_) >= hold_pick_ms_);
					if (moved_beyond_slop || left_start_square || held_long_enough)
					{
						last_pick_square_ = press_square_;
						press_active_ = false;
						just_hovered_ = false;
						press_start_ms_ = 0;
						return InventoryTouchAction::DragPick;
					}
					return InventoryTouchAction::None;
				}

				if (in.left_release)
				{
					const int start_square = press_square_;
					const bool was_just_hovered = just_hovered_;
					press_active_ = false;
					just_hovered_ = false;
					if (!left_start_square && in.has_item_at_square)
					{
						if (was_just_hovered)
						{
							return InventoryTouchAction::PreviewTooltip;
						}
						if (in.is_currently_hovered)
						{
							last_pick_square_ = start_square;
							return InventoryTouchAction::TapPick;
						}
						return InventoryTouchAction::None;
					}
					if (moved_beyond_slop || left_start_square)
					{
						last_pick_square_ = start_square;
						return InventoryTouchAction::DragPick;
					}
					return InventoryTouchAction::None;
				}

				if (in.left_none)
				{
					press_active_ = false;
				}
			}

			if (in.pointed_square < 0 || !in.has_item_at_square)
			{
				Reset();
				return InventoryTouchAction::None;
			}

			if (in.has_picked_item || in.locked || in.repair_mode)
			{
				press_active_ = false;
				return InventoryTouchAction::None;
			}

			// Guard against picking an item when long-press promotes VK_LBUTTON to VK_RBUTTON.
			if (in.right_active)
			{
				press_active_ = false;
				just_hovered_ = false;
				return InventoryTouchAction::None;
			}

			// Guard against picking an item when double-tap equips/uses it in CNewUIMyInventory.
			if (in.left_double_click)
			{
				press_active_ = false;
				just_hovered_ = false;
				return InventoryTouchAction::None;
			}

			if (in.left_press)
			{
				if (in.left_release && in.is_currently_hovered)
				{
					last_pick_square_ = in.pointed_square;
					press_active_ = false;
					just_hovered_ = false;
					return InventoryTouchAction::TapPick;
				}
				press_active_ = true;
				press_square_ = in.pointed_square;
				press_x_ = in.mouse_x;
				press_y_ = in.mouse_y;
				press_start_ms_ = in.now_ms;
				if (!in.is_currently_hovered)
				{
					just_hovered_ = true;
					return InventoryTouchAction::PreviewTooltip;
				}
				return InventoryTouchAction::None;
			}

			if (in.left_none && !in.is_currently_hovered)
			{
				return InventoryTouchAction::PreviewTooltip;
			}

			return InventoryTouchAction::None;
		}

	private:
		int drag_slop_px_ = kDefaultDragSlopPx;
		int64_t hold_pick_ms_ = kDefaultHoldPickMs;
		bool just_hovered_ = false;
		bool press_active_ = false;
		int press_square_ = -1;
		int last_pick_square_ = -1;
		int press_x_ = 0;
		int press_y_ = 0;
		int64_t press_start_ms_ = 0;
	};
} // namespace mobile
} // namespace platform
