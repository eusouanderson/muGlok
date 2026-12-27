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
	};

	class MobileInventoryTouchPolicy
	{
	public:
		static constexpr int kDefaultDragSlopPx = 8;

		explicit MobileInventoryTouchPolicy(int drag_slop_px = kDefaultDragSlopPx)
			: drag_slop_px_(drag_slop_px > 0 ? drag_slop_px : kDefaultDragSlopPx)
		{
		}

		void SetDragSlopPx(int drag_slop_px)
		{
			drag_slop_px_ = drag_slop_px > 0 ? drag_slop_px : kDefaultDragSlopPx;
		}

		int GetDragSlopPx() const
		{
			return drag_slop_px_;
		}

		void Reset()
		{
			just_hovered_ = false;
			press_active_ = false;
			press_square_ = -1;
			press_x_ = 0;
			press_y_ = 0;
		}

		void OnPointedSquareChanged(int new_square)
		{
			if (new_square < 0)
			{
				Reset();
				return;
			}
			if (!press_active_ && new_square != press_square_)
			{
				just_hovered_ = false;
			}
		}

		InventoryTouchAction Evaluate(const InventoryTouchInput& in)
		{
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
					press_active_ = false;
					just_hovered_ = false;
					return InventoryTouchAction::TapPick;
				}
				press_active_ = true;
				press_square_ = in.pointed_square;
				press_x_ = in.mouse_x;
				press_y_ = in.mouse_y;
				if (!in.is_currently_hovered)
				{
					just_hovered_ = true;
					return InventoryTouchAction::PreviewTooltip;
				}
				return InventoryTouchAction::None;
			}

			if (in.left_repeat && press_active_)
			{
				const int dx = std::abs(in.mouse_x - press_x_);
				const int dy = std::abs(in.mouse_y - press_y_);
				if ((dx * dx + dy * dy) >= (drag_slop_px_ * drag_slop_px_))
				{
					press_active_ = false;
					just_hovered_ = false;
					return InventoryTouchAction::DragPick;
				}
				return InventoryTouchAction::None;
			}

			if (in.left_release)
			{
				const bool was_just_hovered = just_hovered_;
				press_active_ = false;
				just_hovered_ = false;
				if (was_just_hovered)
				{
					return InventoryTouchAction::PreviewTooltip;
				}
				if (in.is_currently_hovered)
				{
					return InventoryTouchAction::TapPick;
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
		bool just_hovered_ = false;
		bool press_active_ = false;
		int press_square_ = -1;
		int press_x_ = 0;
		int press_y_ = 0;
	};
} // namespace mobile
} // namespace platform
