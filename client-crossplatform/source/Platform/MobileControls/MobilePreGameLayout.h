#pragma once

namespace platform
{
namespace mobile
{
	struct UiRect
	{
		float x = 0.0f;
		float y = 0.0f;
		float w = 0.0f;
		float h = 0.0f;

		bool Contains(float px, float py) const
		{
			return px >= x && px <= (x + w) && py >= y && py <= (y + h);
		}
	};

	static constexpr int kPreGameMaxGroups = 21;
	static constexpr int kPreGameMaxRooms = 16;
	static constexpr int kPreGameMaxClasses = 16;
	static constexpr float kPreGameVirtualHeight = 480.0f;

	struct ServerSelectLayout
	{
		UiRect card;
		UiRect divider;
		UiRect group_tabs[kPreGameMaxGroups];
		int group_tab_count = 0;
		UiRect room_cards[kPreGameMaxRooms];
		UiRect room_load_bars[kPreGameMaxRooms];
		int room_card_count = 0;
		UiRect desc_panel;
	};

	struct LoginDialogLayout
	{
		UiRect card;
		UiRect header_area;
		UiRect divider;
		UiRect account_label;
		UiRect account_input;
		UiRect password_label;
		UiRect password_input;
		UiRect remember_toggle;
		UiRect create_account_btn;
		UiRect status_area;
		UiRect connect_btn;
		UiRect cancel_btn;
	};

	struct RegisterDialogLayout
	{
		UiRect card;
		UiRect header_area;
		UiRect divider;
		UiRect account_label;
		UiRect account_input;
		UiRect password_label;
		UiRect password_input;
		UiRect confirm_label;
		UiRect confirm_input;
		UiRect status_area;
		UiRect submit_btn;
		UiRect back_btn;
	};

	struct LoginBottomBarLayout
	{
		UiRect menu_btn;
		UiRect credit_btn;
	};

	struct CharSelBarLayout
	{
		UiRect create_btn;
		UiRect menu_btn;
		UiRect connect_btn;
		UiRect delete_btn;
		UiRect info_badge;
	};

	struct CharMakeLayout
	{
		UiRect class_btns[kPreGameMaxClasses];
		int class_btn_count = 0;
		UiRect stat_panel;
		UiRect desc_panel;
		UiRect name_label;
		UiRect name_input;
		UiRect ok_btn;
		UiRect cancel_btn;
		UiRect preview_area;
	};

	struct SysMenuLayout
	{
		UiRect card;
		UiRect divider;
		UiRect buttons[4];
	};

	struct MsgWinLayout
	{
		UiRect card;
		UiRect divider;
		UiRect text_area;
		UiRect input_field;
		UiRect ok_btn;
		UiRect cancel_btn;
		bool has_input = false;
		int button_count = 0;
	};

	ServerSelectLayout ComputeServerSelectLayout(float screen_w, int group_count, int room_count);
	LoginDialogLayout ComputeLoginDialogLayout(float screen_w);
	RegisterDialogLayout ComputeRegisterDialogLayout(float screen_w);
	LoginBottomBarLayout ComputeLoginBottomBarLayout(float screen_w);
	CharSelBarLayout ComputeCharSelBarLayout(float screen_w);
	CharMakeLayout ComputeCharMakeLayout(float screen_w, int class_count);
	SysMenuLayout ComputeSysMenuLayout(float screen_w);
	MsgWinLayout ComputeMsgWinLayout(float screen_w, bool has_input, int button_count);
} // namespace mobile
} // namespace platform
