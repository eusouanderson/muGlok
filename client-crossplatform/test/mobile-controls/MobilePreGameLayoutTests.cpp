#include "Platform/AndroidImeTextFilter.h"
#include "Platform/MobileControls/MobilePreGameLayout.h"

#include <cstdio>
#include <string>

namespace
{
	int g_checks = 0;
	int g_failures = 0;

	void Check(bool cond, const char* msg)
	{
		++g_checks;
		if (!cond)
		{
			++g_failures;
			std::printf("FAIL: %s\n", msg);
		}
	}

	bool InsideScreen(const platform::mobile::UiRect& r, float sw, float sh = 480.0f)
	{
		return r.x >= -0.01f && r.y >= -0.01f &&
			(r.x + r.w) <= (sw + 0.01f) && (r.y + r.h) <= (sh + 0.01f) &&
			r.w > 0.0f && r.h > 0.0f;
	}

	bool Overlaps(const platform::mobile::UiRect& a, const platform::mobile::UiRect& b)
	{
		if (a.w <= 0.0f || a.h <= 0.0f || b.w <= 0.0f || b.h <= 0.0f)
			return false;
		return a.x < (b.x + b.w - 0.1f) && (a.x + a.w - 0.1f) > b.x &&
			a.y < (b.y + b.h - 0.1f) && (a.y + a.h - 0.1f) > b.y;
	}

	void TestImeFilter()
	{
		using platform::SanitizeAndroidImeText;

		Check(SanitizeAndroidImeText("HeroUser123", 10, false, false) == "HeroUser12", "letters+digits clamped to 10");
		Check(SanitizeAndroidImeText("test0Full", 16, false, false) == "test0Full", "mixed case preserved");
		Check(SanitizeAndroidImeText("abcDEF!@#_09", 16, false, false) == "abcDEF!@#_09", "symbols preserved for password");
		Check(SanitizeAndroidImeText("ab12cd34", 10, true, false) == "1234", "number_only filters letters");
		Check(SanitizeAndroidImeText("ab-12_cd!", 10, false, true) == "AB12CD", "serial_number uppercases and strips symbols");
		Check(SanitizeAndroidImeText("hi\n\t\xc3\xa9!", 10, false, false) == "hi!", "control and non-ASCII bytes stripped");
		Check(SanitizeAndroidImeText("", 10, false, false) == "", "empty string stays empty");
		Check(SanitizeAndroidImeText(nullptr, 10, false, false) == "", "null pointer handled");
		Check(SanitizeAndroidImeText("abcdef", 3, false, false) == "abc", "shrink/max_len honored");
		Check(SanitizeAndroidImeText("abcdef", 0, false, false) == "", "zero max_len returns empty");
	}

	void TestAspect(float sw)
	{
		using namespace platform::mobile;

		// Login dialog: above keyboard (y+h <= 290), >=36pt touch targets, no overlap
		{
			const LoginDialogLayout l = ComputeLoginDialogLayout(sw);
			Check(InsideScreen(l.card, sw), "login card inside screen");
			Check((l.card.y + l.card.h) <= 290.0f, "login card bottom above soft keyboard");
			Check(l.account_input.h >= 36.0f && l.password_input.h >= 36.0f, "login inputs >= 36pt");
			Check(l.connect_btn.h >= 36.0f && l.cancel_btn.h >= 36.0f, "login buttons >= 36pt");
			Check(!Overlaps(l.account_input, l.password_input), "login inputs do not overlap");
			Check(!Overlaps(l.password_input, l.connect_btn), "login password/connect do not overlap");
			Check(!Overlaps(l.connect_btn, l.cancel_btn), "login connect/cancel do not overlap");
		}

		// Login bottom bar
		{
			const LoginBottomBarLayout b = ComputeLoginBottomBarLayout(sw);
			Check(InsideScreen(b.menu_btn, sw), "login menu btn inside screen");
			Check(InsideScreen(b.credit_btn, sw), "login credit btn inside screen");
			Check(b.menu_btn.h >= 36.0f && b.credit_btn.h >= 36.0f, "login bottom btns >= 36pt");
			Check(!Overlaps(b.menu_btn, b.credit_btn), "login bottom btns do not overlap");
		}

		// Server select (1 group / 1 room and 5 groups / 4 rooms)
		for (int g : { 1, 3, 5 })
		{
			const ServerSelectLayout s = ComputeServerSelectLayout(sw, g, g == 1 ? 1 : 4);
			Check(InsideScreen(s.card, sw), "server select card inside screen");
			Check(s.group_tab_count == g, "server select shows all tabs");
			for (int i = 0; i < s.group_tab_count; ++i)
			{
				Check(InsideScreen(s.group_tabs[i], sw), "group tab inside screen");
				Check(s.group_tabs[i].h >= 36.0f, "group tab >= 36pt");
				for (int j = i + 1; j < s.group_tab_count; ++j)
				{
					Check(!Overlaps(s.group_tabs[i], s.group_tabs[j]), "group tabs do not overlap");
				}
			}
			for (int r = 0; r < s.room_card_count; ++r)
			{
				Check(InsideScreen(s.room_cards[r], sw), "room card inside screen");
				Check(s.room_cards[r].h >= 40.0f, "room card >= 40pt");
				Check(!Overlaps(s.room_cards[r], s.desc_panel), "room card above desc panel");
				for (int r2 = r + 1; r2 < s.room_card_count; ++r2)
				{
					Check(!Overlaps(s.room_cards[r], s.room_cards[r2]), "room cards do not overlap");
				}
			}
			Check(InsideScreen(s.desc_panel, sw), "server desc panel inside screen");
			const LoginBottomBarLayout b = ComputeLoginBottomBarLayout(sw);
			Check(!Overlaps(s.card, b.menu_btn), "server card clears bottom menu btn");
			Check(!Overlaps(s.card, b.credit_btn), "server card clears bottom credit btn");
		}

		// Character select bar
		{
			const CharSelBarLayout c = ComputeCharSelBarLayout(sw);
			const UiRect btns[4] = { c.create_btn, c.menu_btn, c.connect_btn, c.delete_btn };
			for (int i = 0; i < 4; ++i)
			{
				Check(InsideScreen(btns[i], sw), "charsel btn inside screen");
				Check(btns[i].h >= 36.0f, "charsel btn >= 36pt");
				for (int j = i + 1; j < 4; ++j)
				{
					Check(!Overlaps(btns[i], btns[j]), "charsel btns do not overlap");
				}
			}
		}

		// Character make (7 classic and 16 extended)
		for (int cc : { 7, 16 })
		{
			const CharMakeLayout m = ComputeCharMakeLayout(sw, cc);
			Check(m.class_btn_count == cc, "charmake class count");
			for (int i = 0; i < cc; ++i)
			{
				Check(InsideScreen(m.class_btns[i], sw), "charmake class btn inside screen");
				Check(m.class_btns[i].h >= 36.0f, "charmake class btn >= 36pt");
				Check(!Overlaps(m.class_btns[i], m.desc_panel), "class btn clears desc panel");
				Check(!Overlaps(m.class_btns[i], m.name_input), "class btn clears name input");
				for (int j = i + 1; j < cc; ++j)
				{
					Check(!Overlaps(m.class_btns[i], m.class_btns[j]), "class btns do not overlap");
				}
			}
			Check(InsideScreen(m.name_input, sw), "charmake name input inside screen");
			Check(m.name_input.h >= 36.0f, "charmake name input >= 36pt");
			Check(InsideScreen(m.ok_btn, sw) && m.ok_btn.h >= 36.0f, "charmake ok btn valid");
			Check(InsideScreen(m.cancel_btn, sw) && m.cancel_btn.h >= 36.0f, "charmake cancel btn valid");
			Check(!Overlaps(m.name_input, m.ok_btn), "charmake input/ok do not overlap");
			Check(!Overlaps(m.ok_btn, m.cancel_btn), "charmake ok/cancel do not overlap");
		}

		// System menu modal
		{
			const SysMenuLayout sm = ComputeSysMenuLayout(sw);
			Check(InsideScreen(sm.card, sw), "sysmenu card inside screen");
			for (int i = 0; i < 4; ++i)
			{
				Check(InsideScreen(sm.buttons[i], sw) && sm.buttons[i].h >= 36.0f, "sysmenu btn valid");
				for (int j = i + 1; j < 4; ++j)
				{
					Check(!Overlaps(sm.buttons[i], sm.buttons[j]), "sysmenu btns do not overlap");
				}
			}
		}

		// MsgWin modal (all variants)
		{
			const MsgWinLayout m1 = ComputeMsgWinLayout(sw, false, 1);
			Check(InsideScreen(m1.card, sw) && m1.ok_btn.h >= 36.0f, "msgwin 1-btn valid");
			const MsgWinLayout m2 = ComputeMsgWinLayout(sw, false, 2);
			Check(InsideScreen(m2.card, sw) && !Overlaps(m2.ok_btn, m2.cancel_btn), "msgwin 2-btn valid");
			const MsgWinLayout m3 = ComputeMsgWinLayout(sw, true, 2);
			Check(InsideScreen(m3.card, sw) && (m3.card.y + m3.card.h) <= 310.0f, "msgwin input above keyboard");
			Check(!Overlaps(m3.input_field, m3.ok_btn), "msgwin input/ok do not overlap");
		}
	}
} // namespace

int main()
{
	TestImeFilter();
	TestAspect(640.0f);  // 4:3
	TestAspect(853.3f);  // 16:9
	TestAspect(1040.0f); // 19.5:9
	TestAspect(1120.0f); // 21:9

	if (g_failures == 0)
	{
		std::printf("ALL PASSED (checks=%d, failures=0)\n", g_checks);
		return 0;
	}
	std::printf("FAILED (checks=%d, failures=%d)\n", g_checks, g_failures);
	return 1;
}
