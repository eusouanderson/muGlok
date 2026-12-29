#include "Platform/MobileControls/MobilePreGameLayout.h"

#include <algorithm>

namespace platform
{
namespace mobile
{
	namespace
	{
		float SafeScreenW(float screen_w)
		{
			return screen_w < 640.0f ? 640.0f : screen_w;
		}
	} // namespace

	ServerSelectLayout ComputeServerSelectLayout(float screen_w, int group_count, int room_count)
	{
		ServerSelectLayout out;
		const float sw = SafeScreenW(screen_w);
		const float card_w = (std::min)(448.0f, sw - 40.0f);
		const float card_h = 344.0f;
		const float card_x = (sw - card_w) * 0.5f;
		const float card_y = 38.0f;

		out.card = UiRect{ card_x, card_y, card_w, card_h };
		out.divider = UiRect{ card_x + 28.0f, card_y + 58.0f, card_w - 56.0f, 1.5f };

		const int clamped_groups = (std::max)(0, (std::min)(group_count, kPreGameMaxGroups));
		const float inner_x = card_x + 22.0f;
		const float inner_w = card_w - 44.0f;
		const float tabs_y = card_y + 70.0f;
		const float tab_h = 38.0f;
		const float tab_gap = 6.0f;

		if (clamped_groups > 0)
		{
			const int per_row = (clamped_groups <= 3) ? clamped_groups : ((clamped_groups <= 6) ? 3 : 4);
			const int max_rows = 2;
			const int visible = (std::min)(clamped_groups, per_row * max_rows);
			const float tab_w = (inner_w - tab_gap * static_cast<float>(per_row - 1)) / static_cast<float>(per_row);
			out.group_tab_count = visible;
			for (int i = 0; i < visible; ++i)
			{
				const int row = i / per_row;
				const int col = i % per_row;
				out.group_tabs[i] = UiRect{
					inner_x + static_cast<float>(col) * (tab_w + tab_gap),
					tabs_y + static_cast<float>(row) * (tab_h + tab_gap),
					tab_w,
					tab_h
				};
			}
		}

		const int tab_rows = (out.group_tab_count > 3 && out.group_tab_count > 4) ? 2 :
			(out.group_tab_count > 0 ? 1 : 0);
		const float rooms_y = tabs_y + (tab_rows > 0 ? (static_cast<float>(tab_rows) * (tab_h + tab_gap) + 8.0f) : 0.0f);
		const float desc_h = 40.0f;
		const float desc_y = card_y + card_h - desc_h - 14.0f;
		out.desc_panel = UiRect{ inner_x, desc_y, inner_w, desc_h };

		const float avail_h = desc_y - 10.0f - rooms_y;
		const int clamped_rooms = (std::max)(0, (std::min)(room_count, kPreGameMaxRooms));
		const float room_h = 46.0f;
		const float room_gap = 6.0f;
		int shown = 0;
		for (int i = 0; i < clamped_rooms; ++i)
		{
			const float ry = rooms_y + static_cast<float>(i) * (room_h + room_gap);
			if (ry + room_h > rooms_y + avail_h + 0.5f)
			{
				break;
			}
			out.room_cards[i] = UiRect{ inner_x, ry, inner_w, room_h };
			out.room_load_bars[i] = UiRect{ inner_x + 14.0f, ry + room_h - 12.0f, inner_w - 28.0f, 5.0f };
			++shown;
		}
		out.room_card_count = shown;
		return out;
	}

	LoginDialogLayout ComputeLoginDialogLayout(float screen_w)
	{
		LoginDialogLayout out;
		const float sw = SafeScreenW(screen_w);
		const float card_w = (std::min)(360.0f, sw - 40.0f);
		const float card_h = 280.0f;
		const float card_x = (sw - card_w) * 0.5f;
		const float card_y = 4.0f; // Bottom at 284 keeps fields & buttons above soft keyboard

		const float pad_x = 22.0f;
		const float inner_x = card_x + pad_x;
		const float inner_w = card_w - pad_x * 2.0f;
		const float btn_gap = 12.0f;
		const float btn_w = (inner_w - btn_gap) * 0.5f;
		const float btn_h = 36.0f;
		const float rem_w = inner_w * 0.56f;
		const float reg_gap = 8.0f;
		const float reg_w = inner_w - rem_w - reg_gap;

		out.card = UiRect{ card_x, card_y, card_w, card_h };
		out.header_area = UiRect{ card_x, card_y + 4.0f, card_w, 36.0f };
		out.divider = UiRect{ card_x + 26.0f, card_y + 44.0f, card_w - 52.0f, 1.5f };
		out.account_label = UiRect{ inner_x, card_y + 50.0f, inner_w, 14.0f };
		out.account_input = UiRect{ inner_x, card_y + 65.0f, inner_w, 36.0f };
		out.password_label = UiRect{ inner_x, card_y + 106.0f, inner_w, 14.0f };
		out.password_input = UiRect{ inner_x, card_y + 121.0f, inner_w, 36.0f };
		out.remember_toggle = UiRect{ inner_x, card_y + 166.0f, rem_w, 28.0f };
		out.create_account_btn = UiRect{ inner_x + rem_w + reg_gap, card_y + 166.0f, reg_w, 28.0f };
		out.status_area = UiRect{ inner_x, card_y + 200.0f, inner_w, 18.0f };
		out.connect_btn = UiRect{ inner_x, card_y + 224.0f, btn_w, btn_h };
		out.cancel_btn = UiRect{ inner_x + btn_w + btn_gap, card_y + 224.0f, btn_w, btn_h };
		return out;
	}

	RegisterDialogLayout ComputeRegisterDialogLayout(float screen_w)
	{
		RegisterDialogLayout out;
		const float sw = SafeScreenW(screen_w);
		const float card_w = (std::min)(364.0f, sw - 40.0f);
		const float card_h = 278.0f;
		const float card_x = (sw - card_w) * 0.5f;
		const float card_y = 4.0f; // Bottom at 282 keeps inputs above soft keyboard

		const float pad_x = 22.0f;
		const float inner_x = card_x + pad_x;
		const float inner_w = card_w - pad_x * 2.0f;
		const float btn_gap = 12.0f;
		const float btn_w = (inner_w - btn_gap) * 0.5f;

		out.card = UiRect{ card_x, card_y, card_w, card_h };
		out.header_area = UiRect{ card_x, card_y + 4.0f, card_w, 36.0f };
		out.divider = UiRect{ card_x + 26.0f, card_y + 42.0f, card_w - 52.0f, 1.5f };
		out.account_label = UiRect{ inner_x, card_y + 48.0f, inner_w, 13.0f };
		out.account_input = UiRect{ inner_x, card_y + 62.0f, inner_w, 31.0f };
		out.password_label = UiRect{ inner_x, card_y + 98.0f, inner_w, 13.0f };
		out.password_input = UiRect{ inner_x, card_y + 112.0f, inner_w, 31.0f };
		out.confirm_label = UiRect{ inner_x, card_y + 148.0f, inner_w, 13.0f };
		out.confirm_input = UiRect{ inner_x, card_y + 162.0f, inner_w, 31.0f };
		out.status_area = UiRect{ inner_x, card_y + 199.0f, inner_w, 20.0f };
		out.submit_btn = UiRect{ inner_x, card_y + 226.0f, btn_w, 36.0f };
		out.back_btn = UiRect{ inner_x + btn_w + btn_gap, card_y + 226.0f, btn_w, 36.0f };
		return out;
	}

	LoginBottomBarLayout ComputeLoginBottomBarLayout(float screen_w)
	{
		LoginBottomBarLayout out;
		const float sw = SafeScreenW(screen_w);
		const float btn_w = 112.0f;
		const float btn_h = 40.0f;
		const float margin_x = 18.0f;
		const float y = kPreGameVirtualHeight - btn_h - 16.0f;
		out.menu_btn = UiRect{ margin_x, y, btn_w, btn_h };
		out.credit_btn = UiRect{ sw - margin_x - btn_w, y, btn_w, btn_h };
		return out;
	}

	CharSelBarLayout ComputeCharSelBarLayout(float screen_w)
	{
		CharSelBarLayout out;
		const float sw = SafeScreenW(screen_w);
		const float btn_w = 108.0f;
		const float btn_h = 42.0f;
		const float gap = 10.0f;
		const float margin_x = 16.0f;
		const float y = kPreGameVirtualHeight - btn_h - 16.0f;

		out.create_btn = UiRect{ margin_x, y, btn_w, btn_h };
		out.menu_btn = UiRect{ margin_x + btn_w + gap, y, btn_w, btn_h };
		out.delete_btn = UiRect{ sw - margin_x - btn_w, y, btn_w, btn_h };
		out.connect_btn = UiRect{ sw - margin_x - btn_w * 2.0f - gap, y, btn_w, btn_h };

		const float info_x = out.menu_btn.x + out.menu_btn.w + gap;
		const float info_w = out.connect_btn.x - gap - info_x;
		out.info_badge = UiRect{ info_x, y + 6.0f, info_w > 0.0f ? info_w : 0.0f, 30.0f };
		return out;
	}

	CharMakeLayout ComputeCharMakeLayout(float screen_w, int class_count)
	{
		CharMakeLayout out;
		const float sw = SafeScreenW(screen_w);
		const int clamped = (std::max)(0, (std::min)(class_count, kPreGameMaxClasses));
		out.class_btn_count = clamped;

		const float col_w = 124.0f;
		const float margin_x = 14.0f;
		const float top_y = 18.0f;
		const float btn_h = 36.0f;
		const float btn_gap = 4.0f;

		// Left column: classes 0..7; Right column: classes 8..15 (keeps center 3D preview clear)
		for (int i = 0; i < clamped; ++i)
		{
			if (i < 8)
			{
				out.class_btns[i] = UiRect{
					margin_x,
					top_y + static_cast<float>(i) * (btn_h + btn_gap),
					col_w,
					btn_h
				};
			}
			else
			{
				out.class_btns[i] = UiRect{
					sw - margin_x - col_w,
					top_y + static_cast<float>(i - 8) * (btn_h + btn_gap),
					col_w,
					btn_h
				};
			}
		}

		// Bottom strip: description + name input + OK/Cancel buttons
		const float bottom_pad = 14.0f;
		const float btn_w = 112.0f;
		const float action_h = 40.0f;
		const float row_y = kPreGameVirtualHeight - action_h - bottom_pad;
		const float action_gap = 10.0f;

		const float right_group_w = btn_w * 2.0f + action_gap;
		const float cancel_x = sw - margin_x - btn_w;
		const float ok_x = cancel_x - action_gap - btn_w;
		out.ok_btn = UiRect{ ok_x, row_y, btn_w, action_h };
		out.cancel_btn = UiRect{ cancel_x, row_y, btn_w, action_h };

		const float avail_input_w = sw - margin_x * 2.0f - right_group_w - 16.0f;
		const float input_w = (std::min)(260.0f, (std::max)(180.0f, avail_input_w));
		out.name_label = UiRect{ margin_x, row_y - 16.0f, input_w, 15.0f };
		out.name_input = UiRect{ margin_x, row_y + 1.0f, input_w, 38.0f };

		const float desc_y = row_y - 60.0f;
		out.desc_panel = UiRect{ margin_x, desc_y, sw - margin_x * 2.0f, 40.0f };

		// Compact stats panel positioned beside center preview on right (or bottom of right col)
		const float stats_w = 124.0f;
		const float stats_h = 98.0f;
		const float stats_y = clamped > 8 ? (top_y + 8.0f * (btn_h + btn_gap) + 6.0f) : top_y;
		out.stat_panel = UiRect{
			sw - margin_x - stats_w,
			(std::min)(stats_y, desc_y - stats_h - 6.0f),
			stats_w,
			stats_h
		};

		const float preview_x = margin_x + col_w + 12.0f;
		const float preview_w = sw - preview_x - (margin_x + stats_w + 12.0f);
		out.preview_area = UiRect{
			preview_x,
			top_y,
			preview_w > 120.0f ? preview_w : 120.0f,
			desc_y - top_y - 10.0f
		};
		return out;
	}

	SysMenuLayout ComputeSysMenuLayout(float screen_w)
	{
		SysMenuLayout out;
		const float sw = SafeScreenW(screen_w);
		const float card_w = 276.0f;
		const float card_h = 272.0f;
		const float card_x = (sw - card_w) * 0.5f;
		const float card_y = (kPreGameVirtualHeight - card_h) * 0.5f;

		out.card = UiRect{ card_x, card_y, card_w, card_h };
		out.divider = UiRect{ card_x + 26.0f, card_y + 46.0f, card_w - 52.0f, 1.5f };

		const float btn_w = 224.0f;
		const float btn_h = 42.0f;
		const float btn_gap = 10.0f;
		const float btn_x = card_x + (card_w - btn_w) * 0.5f;
		const float start_y = card_y + 60.0f;

		for (int i = 0; i < 4; ++i)
		{
			out.buttons[i] = UiRect{
				btn_x,
				start_y + static_cast<float>(i) * (btn_h + btn_gap),
				btn_w,
				btn_h
			};
		}
		return out;
	}

	MsgWinLayout ComputeMsgWinLayout(float screen_w, bool has_input, int button_count)
	{
		MsgWinLayout out;
		const float sw = SafeScreenW(screen_w);
		const float card_w = (std::min)(372.0f, sw - 40.0f);
		const float card_h = has_input ? 204.0f : 182.0f;
		const float card_x = (sw - card_w) * 0.5f;
		const float card_y = (kPreGameVirtualHeight - card_h) * 0.5f - (has_input ? 42.0f : 0.0f);

		out.card = UiRect{ card_x, card_y, card_w, card_h };
		out.divider = UiRect{ card_x + 28.0f, card_y + 42.0f, card_w - 56.0f, 1.5f };
		out.text_area = UiRect{ card_x + 24.0f, card_y + 52.0f, card_w - 48.0f, 58.0f };
		out.has_input = has_input;
		out.button_count = (std::max)(0, (std::min)(button_count, 2));

		if (has_input)
		{
			const float iw = (std::min)(240.0f, card_w - 56.0f);
			out.input_field = UiRect{ card_x + (card_w - iw) * 0.5f, card_y + 106.0f, iw, 34.0f };
		}

		const float btn_w = 128.0f;
		const float btn_h = 40.0f;
		const float btn_y = card_y + card_h - btn_h - 16.0f;
		const float gap = 14.0f;

		if (out.button_count == 1)
		{
			const float bx = card_x + (card_w - btn_w) * 0.5f;
			out.ok_btn = UiRect{ bx, btn_y, btn_w, btn_h };
			out.cancel_btn = out.ok_btn;
		}
		else if (out.button_count == 2)
		{
			const float total_w = btn_w * 2.0f + gap;
			const float bx = card_x + (card_w - total_w) * 0.5f;
			out.ok_btn = UiRect{ bx, btn_y, btn_w, btn_h };
			out.cancel_btn = UiRect{ bx + btn_w + gap, btn_y, btn_w, btn_h };
		}
		return out;
	}
} // namespace mobile
} // namespace platform
