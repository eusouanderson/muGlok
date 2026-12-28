// NewUIOptionWindow.cpp: implementation of the CNewUIOptionWindow class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "NewUIOptionWindow.h"
#include "NewUISystem.h"
#include "ZzzTexture.h"
#include "ZzzOpenData.h"
#include "DSPlaySound.h"
#include "Platform/Enhanced/EnhancedConfig.h"
#include "Platform/Enhanced/EnhancedUiStyle.h"
#include "Platform/RenderColorCompat.h"
#if defined(__ANDROID__)
#include "Platform/RenderBackend.h"
#include "Platform/MobileControls/MobileHudOverlay.h"
#include "ZzzOpenglUtil.h"
#include "Widescreen.h"
#include <cstdio>
#else
#include "Platform/Win32AutoHelperUi.h"
#include <cstdio>
#endif

using namespace SEASON3B;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

SEASON3B::CNewUIOptionWindow::CNewUIOptionWindow()
{
	m_pNewUIMng = NULL;
	m_Pos.x = 0;
	m_Pos.y = 0;

	m_bAutoAttack = true;
	m_bWhisperSound = false;
	m_bSlideHelp = true;
	m_iVolumeLevel = 0;
	m_iRenderLevel = 4;
	m_iOptionTab = 0;
}

SEASON3B::CNewUIOptionWindow::~CNewUIOptionWindow()
{
	Release();
}

bool SEASON3B::CNewUIOptionWindow::Create(CNewUIManager* pNewUIMng, int x, int y)
{
	if( NULL == pNewUIMng )
		return false;
	
	m_pNewUIMng = pNewUIMng;
	m_pNewUIMng->AddUIObj(SEASON3B::INTERFACE_OPTION, this);
	SetPos(x, y);
	LoadImages();
	SetButtonInfo();
	Show(false);
	return true;
}

void SEASON3B::CNewUIOptionWindow::SetButtonInfo()
{
	m_BtnClose.ChangeTextBackColor(RGBA(255,255,255,0));
	m_BtnClose.ChangeButtonImgState( true, IMAGE_OPTION_BTN_CLOSE, false );
	m_BtnClose.ChangeButtonInfo(m_Pos.x+68, m_Pos.y+209, 54, 23);
	m_BtnClose.ChangeImgColor(BUTTON_STATE_UP, RGBA(255, 255, 255, 255));
	m_BtnClose.ChangeImgColor(BUTTON_STATE_DOWN, RGBA(255, 255, 255, 255));
}

void SEASON3B::CNewUIOptionWindow::Release()
{
	UnloadImages();
	
	if(m_pNewUIMng)
	{
		m_pNewUIMng->RemoveUIObj( this );
		m_pNewUIMng = NULL;
	}
}


void SEASON3B::CNewUIOptionWindow::SetPos(int x, int y)
{
	m_Pos.x = x;
	m_Pos.y = y;
}

bool SEASON3B::CNewUIOptionWindow::UpdateMouseEvent()
{
#if defined(__ANDROID__)
	{
		const float sw = static_cast<float>((GWidescreen.JCWinWidth > 0) ? GWidescreen.JCWinWidth : GetWindowsX);
		const float sh = static_cast<float>(GetWindowsY > 100.0f ? GetWindowsY : 480.0f);
		const float mw = (sw - 40.0f < 332.0f) ? (sw - 40.0f) : 332.0f;
		const float mh = 324.0f;
		const float mx0 = (sw - mw) * 0.5f;
		const float my0 = (sh - mh) * 0.5f;
		const float tab_w = (mw - 34.0f) * 0.5f;

		const bool tapped = SEASON3B::IsPress(VK_LBUTTON) || MouseLButtonPush;
		if (tapped)
		{
			// Close X (top-right) or FECHAR button (bottom)
			if (CheckMouseIn(static_cast<int>(mx0 + mw - 38), static_cast<int>(my0 + 6), 30, 26)
				|| CheckMouseIn(static_cast<int>(mx0 + (mw - 110.0f) * 0.5f), static_cast<int>(my0 + mh - 36), 110, 28))
			{
				MouseLButtonPush = false;
				PlayBuffer(SOUND_CLICK01);
				g_pNewUISystem->Hide(SEASON3B::INTERFACE_OPTION);
				return false;
			}
			// Tabs: GERAL | VISUAL
			if (CheckMouseIn(static_cast<int>(mx0 + 14), static_cast<int>(my0 + 38), static_cast<int>(tab_w), 26))
			{
				MouseLButtonPush = false;
				PlayBuffer(SOUND_CLICK01);
				m_iOptionTab = 0;
				return false;
			}
			if (CheckMouseIn(static_cast<int>(mx0 + 20 + tab_w), static_cast<int>(my0 + 38), static_cast<int>(tab_w), 26))
			{
				MouseLButtonPush = false;
				PlayBuffer(SOUND_CLICK01);
				m_iOptionTab = 1;
				return false;
			}

			if (m_iOptionTab == 0)
			{
				// Row 0: Auto Attack
				if (CheckMouseIn(static_cast<int>(mx0 + 14), static_cast<int>(my0 + 72), static_cast<int>(mw - 28), 32))
				{
					MouseLButtonPush = false;
					PlayBuffer(SOUND_CLICK01);
					m_bAutoAttack = !m_bAutoAttack;
					SaveOptions();
					return false;
				}
				// Row 1: Whisper Sound
				if (CheckMouseIn(static_cast<int>(mx0 + 14), static_cast<int>(my0 + 110), static_cast<int>(mw - 28), 32))
				{
					MouseLButtonPush = false;
					PlayBuffer(SOUND_CLICK01);
					m_bWhisperSound = !m_bWhisperSound;
					SaveOptions();
					return false;
				}
				// Row 2: Slide Help
				if (CheckMouseIn(static_cast<int>(mx0 + 14), static_cast<int>(my0 + 148), static_cast<int>(mw - 28), 32))
				{
					MouseLButtonPush = false;
					PlayBuffer(SOUND_CLICK01);
					m_bSlideHelp = !m_bSlideHelp;
					SaveOptions();
					return false;
				}
				// Row 3: Volume (- / +)
				const int ctrl_plus_x = static_cast<int>(mx0 + mw - 16 - 34);
				const int ctrl_minus_x = ctrl_plus_x - 54 - 34;
				if (CheckMouseIn(ctrl_minus_x, static_cast<int>(my0 + 188), 34, 30))
				{
					MouseLButtonPush = false;
					PlayBuffer(SOUND_CLICK01);
					if (m_iVolumeLevel > 0) --m_iVolumeLevel;
					SetEffectVolumeLevel(m_iVolumeLevel);
					SaveOptions();
					return false;
				}
				if (CheckMouseIn(ctrl_plus_x, static_cast<int>(my0 + 188), 34, 30))
				{
					MouseLButtonPush = false;
					PlayBuffer(SOUND_CLICK01);
					if (m_iVolumeLevel < 10) ++m_iVolumeLevel;
					SetEffectVolumeLevel(m_iVolumeLevel);
					SaveOptions();
					return false;
				}
				// Row 4: Render / Graphics Quality (- / +)
				if (CheckMouseIn(ctrl_minus_x, static_cast<int>(my0 + 228), 34, 30))
				{
					MouseLButtonPush = false;
					PlayBuffer(SOUND_CLICK01);
					if (m_iRenderLevel > 0) --m_iRenderLevel;
					SaveOptions();
					return false;
				}
				if (CheckMouseIn(ctrl_plus_x, static_cast<int>(my0 + 228), 34, 30))
				{
					MouseLButtonPush = false;
					PlayBuffer(SOUND_CLICK01);
					if (m_iRenderLevel < 4) ++m_iRenderLevel;
					SaveOptions();
					return false;
				}
			}
			else
			{
				for (int i = 0; i < 7; ++i)
				{
					const int ry = static_cast<int>(my0 + 70.0f + static_cast<float>(i) * 30.0f);
					if (CheckMouseIn(static_cast<int>(mx0 + 14), ry, static_cast<int>(mw - 28), 26))
					{
						MouseLButtonPush = false;
						PlayBuffer(SOUND_CLICK01);
						platform::enhanced::EnhancedSettings next = platform::enhanced::GetEnhancedSettings();
						switch (i)
						{
						case 0: next.remaster_enabled = !next.remaster_enabled; break;
						case 1: next.hud_style = platform::enhanced::CycleHudStyle(next.hud_style); break;
						case 2: next.fog_mode = platform::enhanced::CycleFogMode(next.fog_mode); break;
						case 3: next.smoke_enabled = !next.smoke_enabled; break;
						case 4: next.particles_quality = platform::enhanced::CycleParticlesQuality(next.particles_quality); break;
						case 5: next.equipment_glow_enabled = !next.equipment_glow_enabled; break;
						case 6: next.fps_overlay_enabled = !next.fps_overlay_enabled; break;
						default: break;
						}
						platform::enhanced::SetAndSaveEnhancedSettings(next);
						return false;
					}
				}
			}
			// Tap outside card closes Options
			if (!CheckMouseIn(static_cast<int>(mx0), static_cast<int>(my0), static_cast<int>(mw), static_cast<int>(mh)))
			{
				MouseLButtonPush = false;
				PlayBuffer(SOUND_CLICK01);
				g_pNewUISystem->Hide(SEASON3B::INTERFACE_OPTION);
				return false;
			}
		}
		return false;
	}
#else
	if (SEASON3B::IsPress(VK_LBUTTON))
	{
		const int tab_x0 = m_Pos.x + 12;
		const int tab_w = 52;
		const int tab_gap = 4;
		if (CheckMouseIn(tab_x0, m_Pos.y + 20, tab_w, 18))
		{
			PlayBuffer(SOUND_CLICK01);
			m_iOptionTab = 0;
			return false;
		}
		if (CheckMouseIn(tab_x0 + tab_w + tab_gap, m_Pos.y + 20, tab_w, 18))
		{
			PlayBuffer(SOUND_CLICK01);
			m_iOptionTab = 1;
			return false;
		}
		if (CheckMouseIn(tab_x0 + 2 * (tab_w + tab_gap), m_Pos.y + 20, tab_w, 18))
		{
			PlayBuffer(SOUND_CLICK01);
			m_iOptionTab = 2;
			return false;
		}
	}

	if (m_iOptionTab == 1)
	{
		if (m_BtnClose.UpdateMouseEvent() == true)
		{
			g_pNewUISystem->Hide(SEASON3B::INTERFACE_OPTION);
			return false;
		}
		if (SEASON3B::IsPress(VK_LBUTTON))
		{
			for (int i = 0; i < 7; ++i)
			{
				const int ry = m_Pos.y + 44 + i * 24;
				if (CheckMouseIn(m_Pos.x + 16, ry, 158, 20))
				{
					PlayBuffer(SOUND_CLICK01);
					platform::enhanced::EnhancedSettings next = platform::enhanced::GetEnhancedSettings();
					switch (i)
					{
					case 0: next.remaster_enabled = !next.remaster_enabled; break;
					case 1: next.hud_style = platform::enhanced::CycleHudStyle(next.hud_style); break;
					case 2: next.fog_mode = platform::enhanced::CycleFogMode(next.fog_mode); break;
					case 3: next.smoke_enabled = !next.smoke_enabled; break;
					case 4: next.particles_quality = platform::enhanced::CycleParticlesQuality(next.particles_quality); break;
					case 5: next.equipment_glow_enabled = !next.equipment_glow_enabled; break;
					case 6: next.fps_overlay_enabled = !next.fps_overlay_enabled; break;
					default: break;
					}
					platform::enhanced::SetAndSaveEnhancedSettings(next);
					return false;
				}
			}
		}
		if (CheckMouseIn(m_Pos.x, m_Pos.y, 190, 249) == true)
		{
			return false;
		}
		return true;
	}

	if (m_iOptionTab == 2)
	{
		if (m_BtnClose.UpdateMouseEvent() == true)
		{
			g_pNewUISystem->Hide(SEASON3B::INTERFACE_OPTION);
			return false;
		}
		if (SEASON3B::IsPress(VK_LBUTTON))
		{
			platform::win32_helper::Win32AutoHelperConfig& cfg = platform::win32_helper::GetWin32AutoHelperConfig();
			for (int i = 0; i < 5; ++i)
			{
				const int ry = m_Pos.y + 44 + i * 22;
				if (CheckMouseIn(m_Pos.x + 16, ry, 158, 20))
				{
					PlayBuffer(SOUND_CLICK01);
					switch (i)
					{
					case 0:
						cfg.auto_attack_enabled = !cfg.auto_attack_enabled;
						m_bAutoAttack = cfg.auto_attack_enabled;
						SaveOptions();
						break;
					case 1:
						cfg.auto_loot_enabled = !cfg.auto_loot_enabled;
						break;
					case 2:
						cfg.pvp_attack_players = !cfg.pvp_attack_players;
						break;
					case 3:
						cfg.auto_potion_hp = !cfg.auto_potion_hp;
						break;
					case 4:
						cfg.auto_potion_mp = !cfg.auto_potion_mp;
						break;
					default:
						break;
					}
					platform::win32_helper::SaveWin32AutoHelper();
					return false;
				}
			}
			// CTA: open full Auto Attack & Auto Loot + custom item filter modal
			if (CheckMouseIn(m_Pos.x + 16, m_Pos.y + 160, 158, 24))
			{
				PlayBuffer(SOUND_CLICK01);
				g_pNewUISystem->Hide(SEASON3B::INTERFACE_OPTION);
				platform::win32_helper::OpenWin32AutoHelperModal(1);
				return false;
			}
		}
		if (CheckMouseIn(m_Pos.x, m_Pos.y, 190, 249) == true)
		{
			return false;
		}
		return true;
	}
#endif
	if(m_BtnClose.UpdateMouseEvent() == true)
	{
		g_pNewUISystem->Hide(SEASON3B::INTERFACE_OPTION);
		return false;
	}

	if(SEASON3B::IsPress(VK_LBUTTON) && CheckMouseIn(m_Pos.x+150, m_Pos.y+43, 15, 15))
	{
		m_bAutoAttack = !m_bAutoAttack;
#if !defined(__ANDROID__)
		platform::win32_helper::GetWin32AutoHelperConfig().auto_attack_enabled = m_bAutoAttack;
		platform::win32_helper::SaveWin32AutoHelper();
#endif
		SaveOptions();
	}
	if(SEASON3B::IsPress(VK_LBUTTON) && CheckMouseIn(m_Pos.x+150, m_Pos.y+65, 15, 15))
	{
		m_bWhisperSound = !m_bWhisperSound;
		SaveOptions();
	}
	if(SEASON3B::IsPress(VK_LBUTTON) && CheckMouseIn(m_Pos.x+150, m_Pos.y+127, 15, 15))
	{
		m_bSlideHelp = !m_bSlideHelp;
		SaveOptions();
	}
	
	if(CheckMouseIn(m_Pos.x+33-8, m_Pos.y+104, 124+8, 16))
	{
		int iOldValue = m_iVolumeLevel;
		if(MouseWheel > 0)
		{
			MouseWheel = 0;
			m_iVolumeLevel++;
			if(m_iVolumeLevel > 10)
			{
				m_iVolumeLevel = 10;
			}
		}
		else if(MouseWheel < 0)
		{
			MouseWheel = 0;
			m_iVolumeLevel--;
			if(m_iVolumeLevel < 0)
			{
				m_iVolumeLevel = 0;
			}
		}
		if(SEASON3B::IsRepeat(VK_LBUTTON))
		{
			int x = MouseX - (m_Pos.x + 33);
			if(x < 0)
			{
				m_iVolumeLevel = 0;
			}
			else
			{
				float fValue = (10.f * x) / 124.f;
				m_iVolumeLevel = (int)fValue + 1;
			}
		}

		if(iOldValue != m_iVolumeLevel)
		{
			SetEffectVolumeLevel(m_iVolumeLevel);
		}
	}
	if(CheckMouseIn(m_Pos.x+25, m_Pos.y+168, 141, 29))
	{
		if(SEASON3B::IsRepeat(VK_LBUTTON))
		{
			int x = MouseX - (m_Pos.x + 25);
			float fValue = (5.f * x) / 141.f;
			m_iRenderLevel = (int)fValue;
		}
	}

	if(CheckMouseIn(m_Pos.x, m_Pos.y, 190, 249) == true)
	{
		return false;
	}

	return true;
}

bool SEASON3B::CNewUIOptionWindow::UpdateKeyEvent()
{
	if(g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_OPTION) == true)
	{
		if(SEASON3B::IsPress(VK_ESCAPE) == true)
		{
			g_pNewUISystem->Hide(SEASON3B::INTERFACE_OPTION);
			PlayBuffer(SOUND_CLICK01);
			return false;
		}
	}

	return true;
}

bool SEASON3B::CNewUIOptionWindow::Update()
{
	return true;
}

bool SEASON3B::CNewUIOptionWindow::Render()
{
#if defined(__ANDROID__)
	{
		const float sw = static_cast<float>((GWidescreen.JCWinWidth > 0) ? GWidescreen.JCWinWidth : GetWindowsX);
		const float sh = static_cast<float>(GetWindowsY > 100.0f ? GetWindowsY : 480.0f);
		const float mw = (sw - 40.0f < 332.0f) ? (sw - 40.0f) : 332.0f;
		const float mh = 324.0f;
		const float mx0 = (sw - mw) * 0.5f;
		const float my0 = (sh - mh) * 0.5f;
		const float tab_w = (mw - 34.0f) * 0.5f;

		auto drawBox = [](float x, float y, float w, float h,
			float fr, float fg, float fb, float fa,
			float br, float bg, float bb, float ba, float r)
		{
			const float rx = (g_fScreenRate_x > 0.01f) ? g_fScreenRate_x : 1.0f;
			const float ry = (g_fScreenRate_y > 0.01f) ? g_fScreenRate_y : 1.0f;
			const float px_r = r * ((rx < ry) ? rx : ry);
			platform::GetRenderBackend().SetCurrentColor(br, bg, bb, ba);
			RenderColorRadius(x - 1.5f, y - 1.5f, w + 3.0f, h + 3.0f, 0.0f, 0, px_r + 1.5f);
			platform::GetRenderBackend().SetCurrentColor(fr, fg, fb, fa);
			RenderColorRadius(x, y, w, h, 0.0f, 0, px_r);
		};

		EnableAlphaTest();
		platform::GetRenderBackend().SetCurrentColor(0.0f, 0.0f, 0.0f, 0.48f);
		RenderColorRadius(0.0f, 0.0f, sw, sh, 0.0f, 0, 0.0f);

		drawBox(mx0, my0, mw, mh, 0.06f, 0.07f, 0.11f, 0.96f, 0.84f, 0.66f, 0.25f, 0.98f, 10.0f);
		// Close X
		drawBox(mx0 + mw - 38.0f, my0 + 6.0f, 30.0f, 26.0f, 0.72f, 0.15f, 0.17f, 0.96f, 1.0f, 0.86f, 0.46f, 0.96f, 6.0f);

		// Tabs: GERAL | VISUAL
		drawBox(mx0 + 14.0f, my0 + 38.0f, tab_w, 26.0f,
			m_iOptionTab == 0 ? 0.26f : 0.10f, m_iOptionTab == 0 ? 0.20f : 0.12f, m_iOptionTab == 0 ? 0.08f : 0.18f, 0.96f,
			m_iOptionTab == 0 ? 0.96f : 0.50f, m_iOptionTab == 0 ? 0.78f : 0.42f, m_iOptionTab == 0 ? 0.30f : 0.22f, 0.92f, 5.0f);
		drawBox(mx0 + 20.0f + tab_w, my0 + 38.0f, tab_w, 26.0f,
			m_iOptionTab == 1 ? 0.26f : 0.10f, m_iOptionTab == 1 ? 0.20f : 0.12f, m_iOptionTab == 1 ? 0.08f : 0.18f, 0.96f,
			m_iOptionTab == 1 ? 0.96f : 0.50f, m_iOptionTab == 1 ? 0.78f : 0.42f, m_iOptionTab == 1 ? 0.30f : 0.22f, 0.92f, 5.0f);

		const bool states[3] = { m_bAutoAttack, m_bWhisperSound, m_bSlideHelp };
		const char* labels[3] = { "Ataque Automatico", "Som de Whisper", "Ajuda na Tela" };
		const float ctrl_plus_x = mx0 + mw - 16.0f - 34.0f;
		const float ctrl_minus_x = ctrl_plus_x - 54.0f - 34.0f;
		const float row_ys[2] = { my0 + 188.0f, my0 + 228.0f };

		const platform::enhanced::EnhancedSettings& enh = platform::enhanced::GetEnhancedSettings();
		const char* enh_labels[7] = {
			"Remaster Enhanced", "Estilo HUD", "Neblina", "Fumaca",
			"Particulas", "Brilho Itens", "Contador FPS"
		};
		const char* enh_vals[7] = {
			enh.remaster_enabled ? "ON" : "OFF",
			platform::enhanced::HudStyleToLabel(enh.hud_style),
			platform::enhanced::FogModeToLabel(enh.fog_mode),
			enh.smoke_enabled ? "ON" : "OFF",
			platform::enhanced::ParticlesQualityToLabel(enh.particles_quality),
			enh.equipment_glow_enabled ? "ON" : "OFF",
			enh.fps_overlay_enabled ? "ON" : "OFF"
		};
		const bool enh_active[7] = {
			enh.remaster_enabled,
			enh.hud_style == platform::enhanced::EnhancedHudStyle::Modern,
			enh.fog_mode != platform::enhanced::EnhancedFogMode::Off,
			enh.smoke_enabled,
			enh.particles_quality != platform::enhanced::EnhancedParticlesQuality::Off,
			enh.equipment_glow_enabled,
			enh.fps_overlay_enabled
		};

		if (m_iOptionTab == 0)
		{
			for (int i = 0; i < 3; ++i)
			{
				const float ry = my0 + 72.0f + static_cast<float>(i) * 38.0f;
				drawBox(mx0 + 14.0f, ry, mw - 28.0f, 32.0f, 0.10f, 0.12f, 0.18f, 0.92f, 0.58f, 0.46f, 0.22f, 0.75f, 6.0f);
				drawBox(mx0 + mw - 86.0f, ry + 4.0f, 64.0f, 24.0f,
					states[i] ? 0.13f : 0.30f, states[i] ? 0.48f : 0.12f, states[i] ? 0.20f : 0.14f, 0.96f,
					0.90f, 0.75f, 0.36f, 0.90f, 5.0f);
			}
			for (int i = 0; i < 2; ++i)
			{
				drawBox(mx0 + 14.0f, row_ys[i], mw - 28.0f, 30.0f, 0.10f, 0.12f, 0.18f, 0.92f, 0.58f, 0.46f, 0.22f, 0.75f, 6.0f);
				drawBox(ctrl_minus_x, row_ys[i] + 2.0f, 34.0f, 26.0f, 0.16f, 0.20f, 0.28f, 0.96f, 0.84f, 0.66f, 0.25f, 0.92f, 5.0f);
				drawBox(ctrl_plus_x, row_ys[i] + 2.0f, 34.0f, 26.0f, 0.16f, 0.20f, 0.28f, 0.96f, 0.84f, 0.66f, 0.25f, 0.92f, 5.0f);
			}
		}
		else
		{
			for (int i = 0; i < 7; ++i)
			{
				const float ry = my0 + 70.0f + static_cast<float>(i) * 30.0f;
				drawBox(mx0 + 14.0f, ry, mw - 28.0f, 26.0f, 0.10f, 0.12f, 0.18f, 0.92f, 0.58f, 0.46f, 0.22f, 0.75f, 5.0f);
				drawBox(mx0 + mw - 102.0f, ry + 3.0f, 80.0f, 20.0f,
					enh_active[i] ? 0.13f : 0.28f, enh_active[i] ? 0.48f : 0.12f, enh_active[i] ? 0.20f : 0.14f, 0.96f,
					0.90f, 0.75f, 0.36f, 0.90f, 4.0f);
			}
		}

		// Bottom FECHAR button
		drawBox(mx0 + (mw - 110.0f) * 0.5f, my0 + mh - 36.0f, 110.0f, 28.0f, 0.72f, 0.15f, 0.17f, 0.96f, 1.0f, 0.86f, 0.46f, 0.96f, 6.0f);
		EndRenderColor();

		if (g_pRenderText != NULL)
		{
			float title_vh = 11.0f;
			float body_vh = 10.0f;
			HFONT title_font = platform::mobile::GetScaledMobileFont(1.05f, &title_vh);
			HFONT body_font = platform::mobile::GetScaledMobileFont(0.92f, &body_vh);
			g_pRenderText->SetBgColor(0);

			g_pRenderText->SetFont(title_font);
			g_pRenderText->SetTextColor(246, 206, 110, 255);
			g_pRenderText->RenderText(static_cast<int>(mx0 + 14), static_cast<int>(my0 + 10), "OPCOES DO JOGO", static_cast<int>(mw - 60), 0, RT3_SORT_LEFT);
			g_pRenderText->SetTextColor(255, 245, 230, 255);
			g_pRenderText->RenderText(static_cast<int>(mx0 + mw - 38), static_cast<int>(my0 + 11), "X", 30, 0, RT3_SORT_CENTER);

			g_pRenderText->SetFont(body_font);
			const int tab_ty = static_cast<int>(my0 + 38.0f + (26.0f - body_vh) * 0.5f);
			g_pRenderText->SetTextColor(m_iOptionTab == 0 ? 255 : 190, m_iOptionTab == 0 ? 232 : 196, m_iOptionTab == 0 ? 148 : 210, 255);
			g_pRenderText->RenderText(static_cast<int>(mx0 + 14), tab_ty, "GERAL", static_cast<int>(tab_w), 0, RT3_SORT_CENTER);
			g_pRenderText->SetTextColor(m_iOptionTab == 1 ? 255 : 190, m_iOptionTab == 1 ? 232 : 196, m_iOptionTab == 1 ? 148 : 210, 255);
			g_pRenderText->RenderText(static_cast<int>(mx0 + 20 + tab_w), tab_ty, "VISUAL", static_cast<int>(tab_w), 0, RT3_SORT_CENTER);

			if (m_iOptionTab == 0)
			{
				for (int i = 0; i < 3; ++i)
				{
					const int ty = static_cast<int>(my0 + 72.0f + static_cast<float>(i) * 38.0f + (32.0f - body_vh) * 0.5f);
					g_pRenderText->SetTextColor(235, 238, 245, 255);
					g_pRenderText->RenderText(static_cast<int>(mx0 + 22), ty, labels[i], static_cast<int>(mw - 116), 0, RT3_SORT_LEFT);
					g_pRenderText->SetTextColor(255, 250, 235, 255);
					g_pRenderText->RenderText(static_cast<int>(mx0 + mw - 86), ty, states[i] ? "ON" : "OFF", 64, 0, RT3_SORT_CENTER);
				}

				char vol_buf[24];
				char gfx_buf[24];
				std::snprintf(vol_buf, sizeof(vol_buf), "%d/10", m_iVolumeLevel);
				std::snprintf(gfx_buf, sizeof(gfx_buf), "%d/4", m_iRenderLevel);

				const int y_vol = static_cast<int>(row_ys[0] + (30.0f - body_vh) * 0.5f);
				g_pRenderText->SetTextColor(235, 238, 245, 255);
				g_pRenderText->RenderText(static_cast<int>(mx0 + 22), y_vol, "Volume Efeitos", 140, 0, RT3_SORT_LEFT);
				g_pRenderText->SetTextColor(255, 224, 130, 255);
				g_pRenderText->RenderText(static_cast<int>(ctrl_minus_x), y_vol, "-", 34, 0, RT3_SORT_CENTER);
				g_pRenderText->RenderText(static_cast<int>(ctrl_minus_x + 34), y_vol, vol_buf, 54, 0, RT3_SORT_CENTER);
				g_pRenderText->RenderText(static_cast<int>(ctrl_plus_x), y_vol, "+", 34, 0, RT3_SORT_CENTER);

				const int y_gfx = static_cast<int>(row_ys[1] + (30.0f - body_vh) * 0.5f);
				g_pRenderText->SetTextColor(235, 238, 245, 255);
				g_pRenderText->RenderText(static_cast<int>(mx0 + 22), y_gfx, "Graficos (Efeitos)", 140, 0, RT3_SORT_LEFT);
				g_pRenderText->SetTextColor(255, 224, 130, 255);
				g_pRenderText->RenderText(static_cast<int>(ctrl_minus_x), y_gfx, "-", 34, 0, RT3_SORT_CENTER);
				g_pRenderText->RenderText(static_cast<int>(ctrl_minus_x + 34), y_gfx, gfx_buf, 54, 0, RT3_SORT_CENTER);
				g_pRenderText->RenderText(static_cast<int>(ctrl_plus_x), y_gfx, "+", 34, 0, RT3_SORT_CENTER);
			}
			else
			{
				for (int i = 0; i < 7; ++i)
				{
					const int ty = static_cast<int>(my0 + 70.0f + static_cast<float>(i) * 30.0f + (26.0f - body_vh) * 0.5f);
					g_pRenderText->SetTextColor(235, 238, 245, 255);
					g_pRenderText->RenderText(static_cast<int>(mx0 + 22), ty, enh_labels[i], static_cast<int>(mw - 130), 0, RT3_SORT_LEFT);
					g_pRenderText->SetTextColor(255, 250, 235, 255);
					g_pRenderText->RenderText(static_cast<int>(mx0 + mw - 102), ty, enh_vals[i], 80, 0, RT3_SORT_CENTER);
				}
			}

			g_pRenderText->SetTextColor(255, 245, 230, 255);
			g_pRenderText->RenderText(static_cast<int>(mx0 + (mw - 110.0f) * 0.5f), static_cast<int>(my0 + mh - 36.0f + (28.0f - body_vh) * 0.5f), "FECHAR", 110, 0, RT3_SORT_CENTER);
			g_pRenderText->SetFont(g_hFont);
		}
		DisableAlphaBlend();
		return true;
	}
#endif
	EnableAlphaTest();
	glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	RenderFrame();
#if !defined(__ANDROID__)
	{
		const float tx0 = static_cast<float>(m_Pos.x + 12);
		const float ty0 = static_cast<float>(m_Pos.y + 20);
		const float tw = 52.0f;
		const float tgap = 4.0f;
		for (int t = 0; t < 3; ++t)
		{
			platform::enhanced::DrawObsidianBox(tx0 + static_cast<float>(t) * (tw + tgap), ty0, tw, 18.0f,
				m_iOptionTab == t ? platform::enhanced::tokens::kSurfaceRowActive : platform::enhanced::tokens::kSurfaceRow,
				m_iOptionTab == t ? platform::enhanced::tokens::kBorderGoldBright : platform::enhanced::tokens::kBorderGoldMuted,
				3.0f, 1.0f);
		}
		if (m_iOptionTab == 1)
		{
			const platform::enhanced::EnhancedSettings& enh = platform::enhanced::GetEnhancedSettings();
			const bool enh_active[7] = {
				enh.remaster_enabled,
				enh.hud_style == platform::enhanced::EnhancedHudStyle::Modern,
				enh.fog_mode != platform::enhanced::EnhancedFogMode::Off,
				enh.smoke_enabled,
				enh.particles_quality != platform::enhanced::EnhancedParticlesQuality::Off,
				enh.equipment_glow_enabled,
				enh.fps_overlay_enabled
			};
			for (int i = 0; i < 7; ++i)
			{
				const float ry = static_cast<float>(m_Pos.y + 44 + i * 24);
				platform::enhanced::DrawObsidianBox(static_cast<float>(m_Pos.x + 16), ry, 158.0f, 20.0f,
					platform::enhanced::tokens::kSurfaceRow,
					platform::enhanced::tokens::kBorderGoldMuted, 3.0f, 0.8f);
				platform::enhanced::DrawObsidianBox(static_cast<float>(m_Pos.x + 114), ry + 2.0f, 56.0f, 16.0f,
					enh_active[i] ? platform::enhanced::tokens::kSuccessFill : platform::enhanced::tokens::kDangerFill,
					platform::enhanced::tokens::kBorderGoldPrimary, 2.5f, 0.8f);
			}
			EndRenderColor();
			g_pRenderText->SetFont(g_hFontBold);
			g_pRenderText->SetBgColor(0);
			g_pRenderText->SetTextColor(195, 202, 218, 255);
			g_pRenderText->RenderText(m_Pos.x + 12, m_Pos.y + 23, "Geral", 52, 0, RT3_SORT_CENTER);
			g_pRenderText->SetTextColor(255, 232, 148, 255);
			g_pRenderText->RenderText(m_Pos.x + 68, m_Pos.y + 23, "Visual", 52, 0, RT3_SORT_CENTER);
			g_pRenderText->SetTextColor(195, 202, 218, 255);
			g_pRenderText->RenderText(m_Pos.x + 124, m_Pos.y + 23, "Auto", 52, 0, RT3_SORT_CENTER);

			g_pRenderText->SetFont(g_hFont);
			const char* enh_labels[7] = {
				"Remaster", "HUD", "Neblina", "Fumaca",
				"Particulas", "Brilho Itens", "FPS Debug"
			};
			const char* enh_vals[7] = {
				enh.remaster_enabled ? "ON" : "OFF",
				platform::enhanced::HudStyleToLabel(enh.hud_style),
				platform::enhanced::FogModeToLabel(enh.fog_mode),
				enh.smoke_enabled ? "ON" : "OFF",
				platform::enhanced::ParticlesQualityToLabel(enh.particles_quality),
				enh.equipment_glow_enabled ? "ON" : "OFF",
				enh.fps_overlay_enabled ? "ON" : "OFF"
			};
			for (int i = 0; i < 7; ++i)
			{
				const int ty = m_Pos.y + 48 + i * 24;
				g_pRenderText->SetTextColor(235, 240, 248, 255);
				g_pRenderText->RenderText(m_Pos.x + 22, ty, enh_labels[i], 88, 0, RT3_SORT_LEFT);
				g_pRenderText->SetTextColor(255, 250, 235, 255);
				g_pRenderText->RenderText(m_Pos.x + 114, ty, enh_vals[i], 56, 0, RT3_SORT_CENTER);
			}
			m_BtnClose.Render();
			DisableAlphaBlend();
			return true;
		}
		if (m_iOptionTab == 2)
		{
			const platform::win32_helper::Win32AutoHelperConfig& cfg = platform::win32_helper::GetWin32AutoHelperConfig();
			const bool auto_on[5] = {
				cfg.auto_attack_enabled,
				cfg.auto_loot_enabled,
				cfg.pvp_attack_players,
				cfg.auto_potion_hp,
				cfg.auto_potion_mp
			};
			for (int i = 0; i < 5; ++i)
			{
				const float ry = static_cast<float>(m_Pos.y + 44 + i * 22);
				platform::enhanced::DrawObsidianBox(static_cast<float>(m_Pos.x + 16), ry, 158.0f, 20.0f,
					platform::enhanced::tokens::kSurfaceRow,
					platform::enhanced::tokens::kBorderGoldMuted, 3.0f, 0.8f);
				platform::enhanced::DrawObsidianBox(static_cast<float>(m_Pos.x + 114), ry + 2.0f, 56.0f, 16.0f,
					auto_on[i] ? platform::enhanced::tokens::kSuccessFill : platform::enhanced::tokens::kDangerFill,
					platform::enhanced::tokens::kBorderGoldPrimary, 2.5f, 0.8f);
			}
			platform::enhanced::DrawObsidianBox(static_cast<float>(m_Pos.x + 16), static_cast<float>(m_Pos.y + 160), 158.0f, 24.0f,
				platform::enhanced::tokens::kSurfaceRowActive,
				platform::enhanced::tokens::kBorderGoldBright, 3.5f, 1.0f);
			EndRenderColor();

			g_pRenderText->SetFont(g_hFontBold);
			g_pRenderText->SetBgColor(0);
			g_pRenderText->SetTextColor(195, 202, 218, 255);
			g_pRenderText->RenderText(m_Pos.x + 12, m_Pos.y + 23, "Geral", 52, 0, RT3_SORT_CENTER);
			g_pRenderText->RenderText(m_Pos.x + 68, m_Pos.y + 23, "Visual", 52, 0, RT3_SORT_CENTER);
			g_pRenderText->SetTextColor(255, 232, 148, 255);
			g_pRenderText->RenderText(m_Pos.x + 124, m_Pos.y + 23, "Auto", 52, 0, RT3_SORT_CENTER);

			g_pRenderText->SetFont(g_hFont);
			char hpBuf[24], mpBuf[24];
			std::snprintf(hpBuf, sizeof(hpBuf), cfg.auto_potion_hp ? "ON %d%%" : "OFF", cfg.auto_potion_hp_pct);
			std::snprintf(mpBuf, sizeof(mpBuf), cfg.auto_potion_mp ? "ON %d%%" : "OFF", cfg.auto_potion_mp_pct);
			const char* auto_labels[5] = { "Auto Ataque", "Auto Loot", "Atacar PvP", "Auto HP", "Auto MP" };
			const char* auto_vals[5] = {
				cfg.auto_attack_enabled ? "ON" : "OFF",
				cfg.auto_loot_enabled ? "ON" : "OFF",
				cfg.pvp_attack_players ? "ON" : "OFF",
				hpBuf,
				mpBuf
			};
			for (int i = 0; i < 5; ++i)
			{
				const int ty = m_Pos.y + 48 + i * 22;
				g_pRenderText->SetTextColor(235, 240, 248, 255);
				g_pRenderText->RenderText(m_Pos.x + 22, ty, auto_labels[i], 88, 0, RT3_SORT_LEFT);
				g_pRenderText->SetTextColor(255, 250, 235, 255);
				g_pRenderText->RenderText(m_Pos.x + 114, ty, auto_vals[i], 56, 0, RT3_SORT_CENTER);
			}
			g_pRenderText->SetFont(g_hFontBold);
			g_pRenderText->SetTextColor(255, 232, 148, 255);
			g_pRenderText->RenderText(m_Pos.x + 16, m_Pos.y + 166, "Config. / Filtro Itens", 158, 0, RT3_SORT_CENTER);
			g_pRenderText->SetFont(g_hFont);

			m_BtnClose.Render();
			DisableAlphaBlend();
			return true;
		}
		EndRenderColor();
		g_pRenderText->SetFont(g_hFontBold);
		g_pRenderText->SetBgColor(0);
		g_pRenderText->SetTextColor(255, 232, 148, 255);
		g_pRenderText->RenderText(m_Pos.x + 12, m_Pos.y + 23, "Geral", 52, 0, RT3_SORT_CENTER);
		g_pRenderText->SetTextColor(195, 202, 218, 255);
		g_pRenderText->RenderText(m_Pos.x + 68, m_Pos.y + 23, "Visual", 52, 0, RT3_SORT_CENTER);
		g_pRenderText->RenderText(m_Pos.x + 124, m_Pos.y + 23, "Auto", 52, 0, RT3_SORT_CENTER);
		g_pRenderText->SetFont(g_hFont);
	}
#endif
	RenderContents();
	RenderButtons();
	DisableAlphaBlend();
	return true;
}

float SEASON3B::CNewUIOptionWindow::GetLayerDepth()	//. 10.5f
{
	return 10.5f;
}

float SEASON3B::CNewUIOptionWindow::GetKeyEventOrder()	// 10.f;
{
	return 10.0f;
}

void SEASON3B::CNewUIOptionWindow::OpenningProcess()
{
	
}

void SEASON3B::CNewUIOptionWindow::ClosingProcess()
{

}

void SEASON3B::CNewUIOptionWindow::LoadImages()
{
	LoadBitmap("Interface\\newui_button_close.tga", IMAGE_OPTION_BTN_CLOSE, GL_LINEAR);
	LoadBitmap("Interface\\newui_msgbox_back.jpg", IMAGE_OPTION_FRAME_BACK, GL_LINEAR);
	LoadBitmap("Interface\\newui_item_back03.tga", IMAGE_OPTION_FRAME_DOWN, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_top.tga", IMAGE_OPTION_FRAME_UP, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_back06(L).tga", IMAGE_OPTION_FRAME_LEFT, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_back06(R).tga", IMAGE_OPTION_FRAME_RIGHT, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_line.jpg", IMAGE_OPTION_LINE, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_point.tga", IMAGE_OPTION_POINT, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_check.tga", IMAGE_OPTION_BTN_CHECK, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_effect03.tga", IMAGE_OPTION_EFFECT_BACK, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_effect04.tga", IMAGE_OPTION_EFFECT_COLOR, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_volume01.tga", IMAGE_OPTION_VOLUME_BACK, GL_LINEAR);	
	LoadBitmap("Interface\\newui_option_volume02.tga", IMAGE_OPTION_VOLUME_COLOR, GL_LINEAR);	
	{
		FILE* fpOpt = fopen("Data\\Custom\\NewInterface\\option_effect03.ozt", "rb");
		if (fpOpt == NULL)
			fpOpt = fopen("Data\\Custom\\NewInterface\\option_effect03.tga", "rb");
		if (fpOpt != NULL)
		{
			fclose(fpOpt);
			LoadBitmap("Custom\\NewInterface\\option_effect03.tga", IMAGE_OPTION_EFFECT_BACK, GL_LINEAR);
			LoadBitmap("Custom\\NewInterface\\option_effect04.tga", IMAGE_OPTION_EFFECT_COLOR, GL_LINEAR);
		}
	}
}

void SEASON3B::CNewUIOptionWindow::UnloadImages()
{
	DeleteBitmap(IMAGE_OPTION_BTN_CLOSE);
	DeleteBitmap(IMAGE_OPTION_FRAME_BACK);
	DeleteBitmap(IMAGE_OPTION_FRAME_DOWN);
	DeleteBitmap(IMAGE_OPTION_FRAME_UP);
	DeleteBitmap(IMAGE_OPTION_FRAME_LEFT);
	DeleteBitmap(IMAGE_OPTION_FRAME_RIGHT);
	DeleteBitmap(IMAGE_OPTION_LINE);
	DeleteBitmap(IMAGE_OPTION_POINT);
	DeleteBitmap(IMAGE_OPTION_BTN_CHECK);
	DeleteBitmap(IMAGE_OPTION_EFFECT_BACK);
	DeleteBitmap(IMAGE_OPTION_EFFECT_COLOR);
	DeleteBitmap(IMAGE_OPTION_VOLUME_BACK);
	DeleteBitmap(IMAGE_OPTION_VOLUME_COLOR);
}

void SEASON3B::CNewUIOptionWindow::RenderFrame()
{
	float x, y;
	x = m_Pos.x;
	y = m_Pos.y;
	RenderImage(IMAGE_OPTION_FRAME_BACK, x, y, 190.f, 249.f);
	RenderImage(IMAGE_OPTION_FRAME_UP, x, y, 190.f, 64.f);
	y += 64.f;
	for(int i=0; i<14; ++i)
	{
		RenderImage(IMAGE_OPTION_FRAME_LEFT, x, y, 21.f, 10.f);
		RenderImage(IMAGE_OPTION_FRAME_RIGHT, x+190-21, y, 21.f, 10.f);
		y += 10.f;
	}
	RenderImage(IMAGE_OPTION_FRAME_DOWN, x, y, 190.f, 45.f);

	y = m_Pos.y + 60.f;
	RenderImage(IMAGE_OPTION_LINE, x+18, y, 154.f, 2.f);
	y += 22.f;
	RenderImage(IMAGE_OPTION_LINE, x+18, y, 154.f, 2.f);
	y += 40.f;
	RenderImage(IMAGE_OPTION_LINE, x+18, y, 154.f, 2.f);
	y += 22.f;
	RenderImage(IMAGE_OPTION_LINE, x+18, y, 154.f, 2.f);
}

void SEASON3B::CNewUIOptionWindow::RenderContents()
{
	float x, y;
	x = m_Pos.x + 20.f;
	y = m_Pos.y + 46.f;
	RenderImage(IMAGE_OPTION_POINT, x, y, 10.f, 10.f);
	y += 22.f;
	RenderImage(IMAGE_OPTION_POINT, x, y, 10.f, 10.f);
	y += 22.f;
	RenderImage(IMAGE_OPTION_POINT, x, y, 10.f, 10.f);
	y += 40.f;
	RenderImage(IMAGE_OPTION_POINT, x, y, 10.f, 10.f);
	y += 22.f;
	RenderImage(IMAGE_OPTION_POINT, x, y, 10.f, 10.f);
	
	g_pRenderText->SetFont(g_hFont);
	g_pRenderText->SetTextColor(255, 255, 255, 255);
	g_pRenderText->SetBgColor(0);
	g_pRenderText->RenderText(m_Pos.x+40, m_Pos.y+48, GlobalText[386]);
	g_pRenderText->RenderText(m_Pos.x+40, m_Pos.y+70, GlobalText[387]);
	g_pRenderText->RenderText(m_Pos.x+40, m_Pos.y+92, GlobalText[389]);
	g_pRenderText->RenderText(m_Pos.x+40, m_Pos.y+132, GlobalText[919]);
	g_pRenderText->RenderText(m_Pos.x+40, m_Pos.y+154, GlobalText[1840]);

}

void SEASON3B::CNewUIOptionWindow::RenderButtons()
{
	m_BtnClose.Render();

	if(m_bAutoAttack)
	{
		RenderImage(IMAGE_OPTION_BTN_CHECK, m_Pos.x+150, m_Pos.y+43, 15, 15, 0, 0);
	}
	else 
	{
		RenderImage(IMAGE_OPTION_BTN_CHECK, m_Pos.x+150, m_Pos.y+43, 15, 15, 0, 15.f);
	}

	if(m_bWhisperSound)
	{
		RenderImage(IMAGE_OPTION_BTN_CHECK, m_Pos.x+150, m_Pos.y+65, 15, 15, 0, 0);
	}
	else
	{
		RenderImage(IMAGE_OPTION_BTN_CHECK, m_Pos.x+150, m_Pos.y+65, 15, 15, 0, 15.f);
	}

	if(m_bSlideHelp)
	{
		RenderImage(IMAGE_OPTION_BTN_CHECK, m_Pos.x+150, m_Pos.y+127, 15, 15, 0, 0);
	}
	else
	{
		RenderImage(IMAGE_OPTION_BTN_CHECK, m_Pos.x+150, m_Pos.y+127, 15, 15, 0, 15.f);
	}

	RenderImage(IMAGE_OPTION_VOLUME_BACK, m_Pos.x+33, m_Pos.y+104, 124.f, 16.f);
	if(m_iVolumeLevel > 0)
	{
		RenderImage(IMAGE_OPTION_VOLUME_COLOR, m_Pos.x+33, m_Pos.y+104, 124.f * 0.1f * 	(m_iVolumeLevel), 16.f);
	}

	RenderImage(IMAGE_OPTION_EFFECT_BACK, m_Pos.x+25, m_Pos.y+168, 141.f, 29.f);
	if(m_iRenderLevel >= 0)
	{
		RenderImage(IMAGE_OPTION_EFFECT_COLOR, m_Pos.x+25, m_Pos.y+168, 141.f * 0.2f * 	(m_iRenderLevel+1), 29.f);
	}

}

void SEASON3B::CNewUIOptionWindow::SetAutoAttack(bool bAuto)
{
	m_bAutoAttack = bAuto;
}

bool SEASON3B::CNewUIOptionWindow::IsAutoAttack()
{
	return m_bAutoAttack;
}

void SEASON3B::CNewUIOptionWindow::SetWhisperSound(bool bSound)
{
	m_bWhisperSound = bSound;
}

bool SEASON3B::CNewUIOptionWindow::IsWhisperSound()
{
	return m_bWhisperSound;
}

void SEASON3B::CNewUIOptionWindow::SetSlideHelp(bool bHelp)
{
	m_bSlideHelp = bHelp;
}

bool SEASON3B::CNewUIOptionWindow::IsSlideHelp()
{
	return m_bSlideHelp;
}

void SEASON3B::CNewUIOptionWindow::SetVolumeLevel(int iVolume)
{
	m_iVolumeLevel = iVolume;
}

int SEASON3B::CNewUIOptionWindow::GetVolumeLevel()
{
	return m_iVolumeLevel;
}

void SEASON3B::CNewUIOptionWindow::SetRenderLevel(int iRender)
{
	m_iRenderLevel = iRender;
}

int SEASON3B::CNewUIOptionWindow::GetRenderLevel()
{
	return m_iRenderLevel;
}
