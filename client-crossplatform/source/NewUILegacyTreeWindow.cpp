#include "stdafx.h"
#include "NewUILegacyTreeWindow.h"
#include "NewUISystem.h"
#include "UIControls.h"
#include "ZzzOpenglUtil.h"
#include "DSPlaySound.h"
#include "Widescreen.h"
#include "wsclientinline.h"
#include "Platform/Enhanced/EnhancedConfig.h"
#include "Platform/Enhanced/EnhancedUiStyle.h"
#include "Platform/RenderBackend.h"
#include "Platform/RenderColorCompat.h"
#if defined(__ANDROID__)
#include "Platform/MobileControls/MobileHudOverlay.h"
#endif

#include <cmath>
#include <cstdio>
#include <cstdint>

extern float g_fScreenRate_x;
extern float g_fScreenRate_y;
extern double WorldTime;

namespace
{
	uint64_t GetNowMs()
	{
		return (WorldTime > 0.0) ? static_cast<uint64_t>(WorldTime) : 0ULL;
	}

	bool PointInRect(float px, float py, float x, float y, float w, float h)
	{
		return px >= x && px <= (x + w) && py >= y && py <= (y + h);
	}

	void DrawSegment(float x1, float y1, float x2, float y2, float thickness, const platform::enhanced::EnhancedRgba& color)
	{
		// Lightweight axis-aligned / stepped mini-quads using RenderColor (safe on GL 1.1 & GLES 2.0).
		const int steps = 8;
		platform::GetRenderBackend().SetCurrentColor(color.r, color.g, color.b, color.a);
		for (int i = 0; i <= steps; ++i)
		{
			const float t = static_cast<float>(i) / static_cast<float>(steps);
			const float cx = x1 + (x2 - x1) * t;
			const float cy = y1 + (y2 - y1) * t;
			RenderColor(cx - thickness * 0.5f, cy - thickness * 0.5f, thickness, thickness, 0.0f, 0);
		}
	}

	void FormatNodeEffect(const platform::legacy_tree::LegacyNodeDef& def, int rank, char* out, size_t out_sz)
	{
		const float val = def.value_per_rank * static_cast<float>(rank);
		std::snprintf(out, out_sz, def.effect_fmt, val);
	}
} // namespace

using namespace SEASON3B;

CNewUILegacyTreeWindow::CNewUILegacyTreeWindow()
	: m_pNewUIMng(NULL)
	, m_iActiveTab(0)
	, m_iBranchFilter(-1)
	, m_wSelectedNodeId(101)
	, m_bResetConfirmArmed(false)
	, m_ullResetArmMs(0)
	, m_uLastFxSeq(0)
	, m_ullLastUpdateMs(0)
{
	m_Pos.x = 0;
	m_Pos.y = 0;
}

CNewUILegacyTreeWindow::~CNewUILegacyTreeWindow()
{
	Release();
}

bool CNewUILegacyTreeWindow::Create(CNewUIManager* pNewUIMng, int x, int y)
{
	if (NULL == pNewUIMng)
	{
		return false;
	}
	m_pNewUIMng = pNewUIMng;
	m_pNewUIMng->AddUIObj(SEASON3B::INTERFACE_LEGACY_TREE, this);
	SetPos(x, y);
	Show(false);
	return true;
}

void CNewUILegacyTreeWindow::Release()
{
	m_fx.Clear();
	if (m_pNewUIMng)
	{
		m_pNewUIMng->RemoveUIObj(this);
		m_pNewUIMng = NULL;
	}
}

void CNewUILegacyTreeWindow::SetPos(int x, int y)
{
	m_Pos.x = x;
	m_Pos.y = y;
}

void CNewUILegacyTreeWindow::ComputeWindowRect(float& out_x, float& out_y, float& out_w, float& out_h) const
{
	const float sw = static_cast<float>((GWidescreen.JCWinWidth > 0) ? GWidescreen.JCWinWidth : GetWindowsX);
	const float sh = static_cast<float>((GetWindowsY > 100.0f) ? GetWindowsY : 480.0f);
	out_w = (sw - 24.0f < 540.0f) ? (sw - 24.0f) : 540.0f;
	out_h = (sh - 32.0f < 386.0f) ? (sh - 32.0f) : 386.0f;
	out_x = (sw - out_w) * 0.5f;
	out_y = (sh - out_h) * 0.5f;
}

void CNewUILegacyTreeWindow::ComputeNodePos(int node_idx, float canvas_x, float canvas_y, float canvas_w, float canvas_h, float& out_x, float& out_y) const
{
	using namespace platform::legacy_tree;
	const LegacyNodeDef& def = kNodeCatalog[node_idx];
	const int branch = static_cast<int>(def.branch);
	const int slotInBranch = node_idx % 5; // 0,1 = T1; 2,3 = T2; 4 = T3

	if (m_iBranchFilter >= 0 && m_iBranchFilter == branch)
	{
		// Focused single-branch layout: large easy-to-tap nodes
		const float cx = canvas_x + canvas_w * 0.5f;
		const float dx = canvas_w * 0.24f;
		const float y1 = canvas_y + canvas_h * 0.72f;
		const float y2 = canvas_y + canvas_h * 0.45f;
		const float y3 = canvas_y + canvas_h * 0.20f;
		switch (slotInBranch)
		{
		case 0: out_x = cx - dx; out_y = y1; return;
		case 1: out_x = cx + dx; out_y = y1; return;
		case 2: out_x = cx - dx; out_y = y2; return;
		case 3: out_x = cx + dx; out_y = y2; return;
		default: out_x = cx; out_y = y3; return;
		}
	}

	// Radial 6-branch layout around central core
	const float cx = canvas_x + canvas_w * 0.5f;
	const float cy = canvas_y + canvas_h * 0.52f;
	const float baseDeg = -90.0f + static_cast<float>(branch) * 60.0f;
	const float degToRad = 3.14159265f / 180.0f;
	const float minDim = (canvas_w < canvas_h) ? canvas_w : canvas_h;

	float radius = minDim * 0.19f;
	float angleOffset = 0.0f;
	if (slotInBranch == 0) { radius = minDim * 0.19f; angleOffset = -12.0f; }
	else if (slotInBranch == 1) { radius = minDim * 0.19f; angleOffset = 12.0f; }
	else if (slotInBranch == 2) { radius = minDim * 0.32f; angleOffset = -14.0f; }
	else if (slotInBranch == 3) { radius = minDim * 0.32f; angleOffset = 14.0f; }
	else { radius = minDim * 0.43f; angleOffset = 0.0f; }

	const float rad = (baseDeg + angleOffset) * degToRad;
	out_x = cx + std::cos(rad) * radius * 1.08f;
	out_y = cy + std::sin(rad) * radius * 0.96f;
}

float CNewUILegacyTreeWindow::GetLayerDepth()
{
	return 10.6f;
}

float CNewUILegacyTreeWindow::GetKeyEventOrder()
{
	return 10.1f;
}

void CNewUILegacyTreeWindow::OpenningProcess()
{
	m_bResetConfirmArmed = false;
	m_uLastFxSeq = platform::legacy_tree::GetLegacyTreeStore().GetUnlockFxSeq();
	if (!platform::legacy_tree::GetLegacyTreeStore().IsSynced())
	{
		SendRequestLegacyTreeSync();
	}
}

void CNewUILegacyTreeWindow::ClosingProcess()
{
	m_bResetConfirmArmed = false;
	m_fx.Clear();
}

bool CNewUILegacyTreeWindow::UpdateKeyEvent()
{
	if (g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_LEGACY_TREE))
	{
		if (SEASON3B::IsPress(VK_ESCAPE) == true)
		{
			g_pNewUISystem->Hide(SEASON3B::INTERFACE_LEGACY_TREE);
			PlayBuffer(SOUND_CLICK01);
			return false;
		}
	}
	return true;
}

bool CNewUILegacyTreeWindow::Update()
{
	if (!IsVisible())
	{
		return true;
	}

	const uint64_t nowMs = GetNowMs();
	float dt = 0.016f;
	if (m_ullLastUpdateMs > 0 && nowMs >= m_ullLastUpdateMs)
	{
		dt = static_cast<float>(nowMs - m_ullLastUpdateMs) * 0.001f;
	}
	m_ullLastUpdateMs = nowMs;

	if (m_bResetConfirmArmed && nowMs >= m_ullResetArmMs && (nowMs - m_ullResetArmMs) > 4000ULL)
	{
		m_bResetConfirmArmed = false;
	}

	platform::legacy_tree::LegacyTreeStore& store = platform::legacy_tree::GetLegacyTreeStore();
	if (store.GetUnlockFxSeq() != m_uLastFxSeq)
	{
		m_uLastFxSeq = store.GetUnlockFxSeq();
		const uint16_t unlockedId = store.GetLastUnlockedNodeId();
		const int idx = platform::legacy_tree::FindNodeIndex(unlockedId);
		if (idx >= 0)
		{
			float wx, wy, ww, wh;
			ComputeWindowRect(wx, wy, ww, wh);
			const float canvasX = wx + 10.0f;
			const float canvasY = wy + 66.0f;
			const float canvasW = ww * 0.62f;
			const float canvasH = wh - 76.0f;
			float nx, ny;
			ComputeNodePos(idx, canvasX, canvasY, canvasW, canvasH, nx, ny);
			const platform::legacy_tree::LegacyBranchStyle& bs =
				platform::legacy_tree::kBranchStyles[static_cast<int>(platform::legacy_tree::kNodeCatalog[idx].branch)];
			const int q = static_cast<int>(platform::enhanced::GetEnhancedSettings().particles_quality);
			m_fx.EmitUnlockBurst(nx, ny, bs.r, bs.g, bs.b, q);
			PlayBuffer(SOUND_JEWEL01);
		}
	}

	m_fx.Update(dt);
	return true;
}

bool CNewUILegacyTreeWindow::UpdateMouseEvent()
{
	if (!IsVisible())
	{
		return true;
	}

	float wx, wy, ww, wh;
	ComputeWindowRect(wx, wy, ww, wh);
	const float mx = static_cast<float>(MouseX);
	const float my = static_cast<float>(MouseY);

#if defined(__ANDROID__)
	const bool clicked = SEASON3B::IsPress(VK_LBUTTON) || MouseLButtonPush;
#else
	const bool clicked = SEASON3B::IsPress(VK_LBUTTON);
#endif

	if (clicked)
	{
		// Close X button
		if (PointInRect(mx, my, wx + ww - 32.0f, wy + 6.0f, 24.0f, 22.0f))
		{
			MouseLButtonPush = false;
			PlayBuffer(SOUND_CLICK01);
			g_pNewUISystem->Hide(SEASON3B::INTERFACE_LEGACY_TREE);
			return false;
		}

		// Tabs: [ARVORE] | [CHEFES]
		if (PointInRect(mx, my, wx + ww - 184.0f, wy + 34.0f, 82.0f, 22.0f))
		{
			MouseLButtonPush = false;
			PlayBuffer(SOUND_CLICK01);
			m_iActiveTab = 0;
			return false;
		}
		if (PointInRect(mx, my, wx + ww - 96.0f, wy + 34.0f, 82.0f, 22.0f))
		{
			MouseLButtonPush = false;
			PlayBuffer(SOUND_CLICK01);
			m_iActiveTab = 1;
			return false;
		}

		if (m_iActiveTab == 0)
		{
			const float canvasX = wx + 10.0f;
			const float canvasY = wy + 66.0f;
			const float canvasW = ww * 0.62f;
			const float canvasH = wh - 76.0f;

			// Branch filter pills (TODOS + 6 branches)
			const float pillW = (canvasW - 12.0f) / 7.0f;
			for (int b = -1; b < platform::legacy_tree::kBranchCount; ++b)
			{
				const float px = canvasX + static_cast<float>(b + 1) * (pillW + 2.0f);
				if (PointInRect(mx, my, px, canvasY + 2.0f, pillW, 18.0f))
				{
					MouseLButtonPush = false;
					PlayBuffer(SOUND_CLICK01);
					m_iBranchFilter = b;
					if (b >= 0)
					{
						m_wSelectedNodeId = platform::legacy_tree::kNodeCatalog[b * 5].node_id;
					}
					return false;
				}
			}

			// Nodes click test
			const float nodeSize = (m_iBranchFilter >= 0) ? 34.0f : 22.0f;
			const float half = nodeSize * 0.5f;
			for (int i = 0; i < platform::legacy_tree::kNodeCount; ++i)
			{
				if (m_iBranchFilter >= 0 && static_cast<int>(platform::legacy_tree::kNodeCatalog[i].branch) != m_iBranchFilter)
				{
					continue;
				}
				float nx, ny;
				ComputeNodePos(i, canvasX, canvasY + 20.0f, canvasW, canvasH - 20.0f, nx, ny);
				if (PointInRect(mx, my, nx - half, ny - half, nodeSize, nodeSize))
				{
					MouseLButtonPush = false;
					PlayBuffer(SOUND_CLICK01);
					m_wSelectedNodeId = platform::legacy_tree::kNodeCatalog[i].node_id;
					m_bResetConfirmArmed = false;
					return false;
				}
			}

			// Detail panel actions
			const float dx = canvasX + canvasW + 8.0f;
			const float dw = ww - canvasW - 28.0f;
			const float upgradeY = wy + wh - 84.0f;
			const float resetY = wy + wh - 50.0f;

			platform::legacy_tree::LegacyTreeStore& store = platform::legacy_tree::GetLegacyTreeStore();
			const uint64_t nowMs = GetNowMs();

			if (PointInRect(mx, my, dx + 8.0f, upgradeY, dw - 16.0f, 26.0f))
			{
				MouseLButtonPush = false;
				if (!store.HasPendingRequest(nowMs) && store.CanUpgradeNode(m_wSelectedNodeId))
				{
					const uint8_t curRank = store.GetNodeRank(m_wSelectedNodeId);
					store.MarkUpgradePending(m_wSelectedNodeId, nowMs);
					SendRequestLegacyTreeUpgrade(m_wSelectedNodeId, curRank);
					PlayBuffer(SOUND_CLICK01);
				}
				return false;
			}

			if (PointInRect(mx, my, dx + 8.0f, resetY, dw - 16.0f, 24.0f))
			{
				MouseLButtonPush = false;
				if (store.GetSpentPoints() > 0 && !store.HasPendingRequest(nowMs))
				{
					if (!m_bResetConfirmArmed)
					{
						m_bResetConfirmArmed = true;
						m_ullResetArmMs = nowMs;
						PlayBuffer(SOUND_CLICK01);
					}
					else
					{
						m_bResetConfirmArmed = false;
						SendRequestLegacyTreeReset();
						PlayBuffer(SOUND_CLICK01);
					}
				}
				return false;
			}
		}

		// Tap outside modal closes it cleanly
		if (!PointInRect(mx, my, wx, wy, ww, wh))
		{
			MouseLButtonPush = false;
			PlayBuffer(SOUND_CLICK01);
			g_pNewUISystem->Hide(SEASON3B::INTERFACE_LEGACY_TREE);
			return false;
		}
	}

	return !PointInRect(mx, my, wx, wy, ww, wh);
}

bool CNewUILegacyTreeWindow::Render()
{
	if (!IsVisible())
	{
		return true;
	}

	using namespace platform::legacy_tree;
	using namespace platform::enhanced;

	LegacyTreeStore& store = GetLegacyTreeStore();
	float wx, wy, ww, wh;
	ComputeWindowRect(wx, wy, ww, wh);

	const float sw = static_cast<float>((GWidescreen.JCWinWidth > 0) ? GWidescreen.JCWinWidth : GetWindowsX);
	const float sh = static_cast<float>((GetWindowsY > 100.0f) ? GetWindowsY : 480.0f);

	EnableAlphaTest();
	// Backdrop dim
	platform::GetRenderBackend().SetCurrentColor(0.0f, 0.0f, 0.0f, 0.52f);
	RenderColor(0.0f, 0.0f, sw, sh, 0.0f, 0);

	// Outer Obsidian & Antique Gold Grimorio card
	DrawObsidianCard(wx, wy, ww, wh, 8.0f);
	DrawGoldDivider(wx + 8.0f, wy + 30.0f, ww - 16.0f);

	// Close button X
	DrawObsidianBox(wx + ww - 32.0f, wy + 6.0f, 24.0f, 22.0f, tokens::kDangerFill, tokens::kBorderGoldBright, 4.0f, 1.0f);

	// Tabs [ARVORE] | [CHEFES]
	DrawObsidianBox(wx + ww - 184.0f, wy + 34.0f, 82.0f, 22.0f,
		m_iActiveTab == 0 ? tokens::kSurfaceRowActive : tokens::kSurfaceRow,
		m_iActiveTab == 0 ? tokens::kBorderGoldBright : tokens::kBorderGoldMuted, 3.0f, 1.0f);
	DrawObsidianBox(wx + ww - 96.0f, wy + 34.0f, 82.0f, 22.0f,
		m_iActiveTab == 1 ? tokens::kSurfaceRowActive : tokens::kSurfaceRow,
		m_iActiveTab == 1 ? tokens::kBorderGoldBright : tokens::kBorderGoldMuted, 3.0f, 1.0f);

	// Boss progress bar
	const float bossRatio = ClampRatio01(static_cast<float>(store.GetDefeatedBossCount()), static_cast<float>(kBossCount));
	DrawObsidianBar(wx + 14.0f, wy + 40.0f, 160.0f, 11.0f, bossRatio, tokens::kXpFill);

	const float canvasX = wx + 10.0f;
	const float canvasY = wy + 66.0f;
	const float canvasW = ww * 0.62f;
	const float canvasH = wh - 76.0f;
	const float dx = canvasX + canvasW + 8.0f;
	const float dw = ww - canvasW - 28.0f;

	if (m_iActiveTab == 0)
	{
		// Left tree canvas
		DrawObsidianBox(canvasX, canvasY, canvasW, canvasH, tokens::kSurfaceWell, tokens::kBorderGoldMuted, 5.0f, 1.0f);

		// Branch filter pills
		const float pillW = (canvasW - 12.0f) / 7.0f;
		for (int b = -1; b < kBranchCount; ++b)
		{
			const float px = canvasX + static_cast<float>(b + 1) * (pillW + 2.0f);
			const bool active = (m_iBranchFilter == b);
			EnhancedRgba border = active ? tokens::kBorderGoldBright : tokens::kBorderIron;
			if (b >= 0 && active)
			{
				border = EnhancedRgba{ kBranchStyles[b].r, kBranchStyles[b].g, kBranchStyles[b].b, 0.98f };
			}
			DrawObsidianBox(px, canvasY + 2.0f, pillW, 18.0f, active ? tokens::kSurfaceRowActive : tokens::kSurfaceRow, border, 2.5f, 0.8f);
		}

		// Central Core
		const float treeY = canvasY + 20.0f;
		const float treeH = canvasH - 20.0f;
		const float coreX = canvasX + canvasW * 0.5f;
		const float coreY = treeY + treeH * 0.52f;

		// Connecting lines
		for (int i = 0; i < kNodeCount; ++i)
		{
			const LegacyNodeDef& def = kNodeCatalog[i];
			if (m_iBranchFilter >= 0 && static_cast<int>(def.branch) != m_iBranchFilter)
			{
				continue;
			}
			float nx, ny;
			ComputeNodePos(i, canvasX, treeY, canvasW, treeH, nx, ny);
			const LegacyNodeVisualState st = store.GetNodeVisualState(def.node_id);
			const LegacyBranchStyle& bs = kBranchStyles[static_cast<int>(def.branch)];
			const EnhancedRgba lineCol = (st == LegacyNodeVisualState::Locked)
				? EnhancedRgba{ 0.28f, 0.30f, 0.36f, 0.45f }
				: EnhancedRgba{ bs.r, bs.g, bs.b, (st == LegacyNodeVisualState::Maxed) ? 0.92f : 0.62f };

			if (def.prereq_a == 0 && m_iBranchFilter < 0)
			{
				DrawSegment(coreX, coreY, nx, ny, 2.0f, lineCol);
			}
			if (def.prereq_a != 0)
			{
				const int pIdx = FindNodeIndex(def.prereq_a);
				if (pIdx >= 0)
				{
					float px, py;
					ComputeNodePos(pIdx, canvasX, treeY, canvasW, treeH, px, py);
					DrawSegment(px, py, nx, ny, 2.0f, lineCol);
				}
			}
			if (def.prereq_b != 0)
			{
				const int pIdx = FindNodeIndex(def.prereq_b);
				if (pIdx >= 0)
				{
					float px, py;
					ComputeNodePos(pIdx, canvasX, treeY, canvasW, treeH, px, py);
					DrawSegment(px, py, nx, ny, 2.0f, lineCol);
				}
			}
		}

		if (m_iBranchFilter < 0)
		{
			DrawObsidianBox(coreX - 16.0f, coreY - 16.0f, 32.0f, 32.0f, tokens::kSurfaceRowActive, tokens::kBorderGoldBright, 16.0f, 1.5f);
		}

		// Nodes
		const float nodeSize = (m_iBranchFilter >= 0) ? 34.0f : 22.0f;
		const float half = nodeSize * 0.5f;
		const float pulse = 0.72f + 0.28f * std::sin(static_cast<float>(WorldTime) * 0.004f);

		for (int i = 0; i < kNodeCount; ++i)
		{
			const LegacyNodeDef& def = kNodeCatalog[i];
			if (m_iBranchFilter >= 0 && static_cast<int>(def.branch) != m_iBranchFilter)
			{
				continue;
			}
			float nx, ny;
			ComputeNodePos(i, canvasX, treeY, canvasW, treeH, nx, ny);
			const LegacyNodeVisualState st = store.GetNodeVisualState(def.node_id);
			const LegacyBranchStyle& bs = kBranchStyles[static_cast<int>(def.branch)];
			const bool selected = (def.node_id == m_wSelectedNodeId);

			EnhancedRgba fill = tokens::kSurfaceWell;
			EnhancedRgba border = tokens::kBorderIron;
			if (st == LegacyNodeVisualState::Available)
			{
				fill = tokens::kSurfaceRow;
				border = EnhancedRgba{ tokens::kBorderGoldPrimary.r * pulse, tokens::kBorderGoldPrimary.g * pulse, tokens::kBorderGoldPrimary.b * pulse, 0.96f };
			}
			else if (st == LegacyNodeVisualState::Invested)
			{
				fill = EnhancedRgba{ bs.r * 0.30f, bs.g * 0.30f, bs.b * 0.30f, 0.95f };
				border = EnhancedRgba{ bs.r, bs.g, bs.b, 0.95f };
			}
			else if (st == LegacyNodeVisualState::Maxed)
			{
				fill = EnhancedRgba{ bs.r * 0.45f, bs.g * 0.45f, bs.b * 0.45f, 0.98f };
				border = tokens::kBorderGoldBright;
			}
			if (selected)
			{
				DrawObsidianBox(nx - half - 2.5f, ny - half - 2.5f, nodeSize + 5.0f, nodeSize + 5.0f,
					EnhancedRgba{ 0.0f, 0.0f, 0.0f, 0.0f }, tokens::kBorderGoldBright, 5.0f, 1.3f);
			}
			DrawObsidianBox(nx - half, ny - half, nodeSize, nodeSize, fill, border, 4.0f, 1.1f);
		}

		// FX burst particles
		for (int p = 0; p < LegacyTreeVisualFx::kMaxParticles; ++p)
		{
			const LegacyUiParticle& pt = m_fx.GetParticle(p);
			if (!pt.active) continue;
			const float a = (pt.max_life > 0.0f) ? (pt.life / pt.max_life) : 0.0f;
			platform::GetRenderBackend().SetCurrentColor(pt.r, pt.g, pt.b, a);
			RenderColor(pt.x - pt.size * 0.5f, pt.y - pt.size * 0.5f, pt.size, pt.size, 0.0f, 0);
		}

		// Right detail panel
		DrawObsidianBox(dx, canvasY, dw, canvasH, tokens::kSurfacePanelSoft, tokens::kBorderGoldMuted, 5.0f, 1.0f);
		const bool canUpg = store.CanUpgradeNode(m_wSelectedNodeId) && !store.HasPendingRequest(GetNowMs());
		DrawObsidianBox(dx + 8.0f, wy + wh - 84.0f, dw - 16.0f, 26.0f,
			canUpg ? tokens::kSuccessFill : tokens::kSurfaceWell,
			canUpg ? tokens::kBorderGoldBright : tokens::kBorderIron, 4.0f, 1.0f);
		const bool canReset = (store.GetSpentPoints() > 0);
		DrawObsidianBox(dx + 8.0f, wy + wh - 50.0f, dw - 16.0f, 24.0f,
			m_bResetConfirmArmed ? tokens::kDangerFill : (canReset ? tokens::kSurfaceRow : tokens::kSurfaceWell),
			m_bResetConfirmArmed ? tokens::kBorderGoldBright : tokens::kBorderIron, 4.0f, 1.0f);
	}
	else
	{
		// CHEFES tab: 2-column list of all 14 real bosses
		const float listW = ww - 20.0f;
		DrawObsidianBox(canvasX, canvasY, listW, canvasH, tokens::kSurfaceWell, tokens::kBorderGoldMuted, 5.0f, 1.0f);
		const float colW = (listW - 22.0f) * 0.5f;
		const float rowH = 38.0f;
		for (int i = 0; i < kBossCount; ++i)
		{
			const int col = i % 2;
			const int row = i / 2;
			const float bx = canvasX + 8.0f + static_cast<float>(col) * (colW + 6.0f);
			const float by = canvasY + 10.0f + static_cast<float>(row) * (rowH + 5.0f);
			const bool def = store.IsBossDefeated(kBossCatalog[i].boss_key);
			DrawObsidianBox(bx, by, colW, rowH,
				def ? EnhancedRgba{ 0.10f, 0.24f, 0.14f, 0.94f } : tokens::kSurfaceRow,
				def ? tokens::kBorderGoldBright : tokens::kBorderIron, 4.0f, 0.9f);
		}
	}

	EndRenderColor();

	// Text pass
	if (g_pRenderText != NULL)
	{
		g_pRenderText->SetBgColor(0);
		g_pRenderText->SetFont(g_hFontBold);
		g_pRenderText->SetTextColor(246, 206, 110, 255);
		g_pRenderText->RenderText(static_cast<int>(wx + 14.0f), static_cast<int>(wy + 9.0f), "ARVORE DO LEGADO — GRIMORIO DE PODER", 320, 0, RT3_SORT_LEFT);
		g_pRenderText->SetTextColor(255, 245, 230, 255);
		g_pRenderText->RenderText(static_cast<int>(wx + ww - 32.0f), static_cast<int>(wy + 10.0f), "X", 24, 0, RT3_SORT_CENTER);

		char ptsBuf[96];
		std::snprintf(ptsBuf, sizeof(ptsBuf), "Chefes: %d/%d  |  Disp: %d  |  Gastos: %d",
			static_cast<int>(store.GetDefeatedBossCount()), kBossCount,
			static_cast<int>(store.GetAvailablePoints()), static_cast<int>(store.GetSpentPoints()));
		g_pRenderText->SetFont(g_hFont);
		g_pRenderText->SetTextColor(238, 224, 180, 255);
		g_pRenderText->RenderText(static_cast<int>(wx + 182.0f), static_cast<int>(wy + 39.0f), ptsBuf, 200, 0, RT3_SORT_LEFT);

		g_pRenderText->SetFont(g_hFontBold);
		g_pRenderText->SetTextColor(m_iActiveTab == 0 ? 255 : 190, m_iActiveTab == 0 ? 232 : 196, m_iActiveTab == 0 ? 148 : 210, 255);
		g_pRenderText->RenderText(static_cast<int>(wx + ww - 184.0f), static_cast<int>(wy + 39.0f), "ARVORE", 82, 0, RT3_SORT_CENTER);
		g_pRenderText->SetTextColor(m_iActiveTab == 1 ? 255 : 190, m_iActiveTab == 1 ? 232 : 196, m_iActiveTab == 1 ? 148 : 210, 255);
		g_pRenderText->RenderText(static_cast<int>(wx + ww - 96.0f), static_cast<int>(wy + 39.0f), "CHEFES", 82, 0, RT3_SORT_CENTER);

		if (m_iActiveTab == 0)
		{
			const float pillW = (canvasW - 12.0f) / 7.0f;
			g_pRenderText->SetFont(g_hFixFont);
			for (int b = -1; b < kBranchCount; ++b)
			{
				const float px = canvasX + static_cast<float>(b + 1) * (pillW + 2.0f);
				const char* lbl = (b < 0) ? "TODOS" : kBranchStyles[b].name;
				g_pRenderText->SetTextColor(m_iBranchFilter == b ? 255 : 195, m_iBranchFilter == b ? 234 : 200, m_iBranchFilter == b ? 150 : 212, 255);
				g_pRenderText->RenderText(static_cast<int>(px), static_cast<int>(canvasY + 6.0f), lbl, static_cast<int>(pillW), 0, RT3_SORT_CENTER);
			}

			const float treeY = canvasY + 20.0f;
			const float treeH = canvasH - 20.0f;
			const float nodeSize = (m_iBranchFilter >= 0) ? 34.0f : 22.0f;
			const float half = nodeSize * 0.5f;
			for (int i = 0; i < kNodeCount; ++i)
			{
				const LegacyNodeDef& def = kNodeCatalog[i];
				if (m_iBranchFilter >= 0 && static_cast<int>(def.branch) != m_iBranchFilter)
				{
					continue;
				}
				float nx, ny;
				ComputeNodePos(i, canvasX, treeY, canvasW, treeH, nx, ny);
				const uint8_t rk = store.GetNodeRank(def.node_id);
				char rankBuf[16];
				std::snprintf(rankBuf, sizeof(rankBuf), "%d/%d", rk, def.max_rank);
				g_pRenderText->SetTextColor(255, 248, 232, 255);
				g_pRenderText->RenderText(static_cast<int>(nx - half), static_cast<int>(ny - 4.0f), rankBuf, static_cast<int>(nodeSize), 0, RT3_SORT_CENTER);
			}

			// Detail panel text
			const int selIdx = FindNodeIndex(m_wSelectedNodeId);
			if (selIdx >= 0)
			{
				const LegacyNodeDef& def = kNodeCatalog[selIdx];
				const LegacyBranchStyle& bs = kBranchStyles[static_cast<int>(def.branch)];
				const uint8_t curRank = store.GetNodeRank(def.node_id);
				char tmp[96];

				g_pRenderText->SetFont(g_hFontBold);
				g_pRenderText->SetTextColor(255, 226, 138, 255);
				g_pRenderText->RenderText(static_cast<int>(dx + 10.0f), static_cast<int>(canvasY + 12.0f), def.name, static_cast<int>(dw - 20.0f), 0, RT3_SORT_LEFT);

				g_pRenderText->SetFont(g_hFont);
				std::snprintf(tmp, sizeof(tmp), "Ramo: %s  |  Tier %d", bs.name, def.tier);
				g_pRenderText->SetTextColor(210, 218, 230, 255);
				g_pRenderText->RenderText(static_cast<int>(dx + 10.0f), static_cast<int>(canvasY + 34.0f), tmp, static_cast<int>(dw - 20.0f), 0, RT3_SORT_LEFT);

				std::snprintf(tmp, sizeof(tmp), "Nivel: %d / %d  (Custo: %d pt)", curRank, def.max_rank, def.cost_per_rank);
				g_pRenderText->SetTextColor(246, 206, 110, 255);
				g_pRenderText->RenderText(static_cast<int>(dx + 10.0f), static_cast<int>(canvasY + 54.0f), tmp, static_cast<int>(dw - 20.0f), 0, RT3_SORT_LEFT);

				g_pRenderText->SetTextColor(175, 238, 185, 255);
				FormatNodeEffect(def, (curRank > 0) ? curRank : 1, tmp, sizeof(tmp));
				g_pRenderText->RenderText(static_cast<int>(dx + 10.0f), static_cast<int>(canvasY + 80.0f),
					curRank > 0 ? "Efeito atual:" : "Efeito (Lv 1):", static_cast<int>(dw - 20.0f), 0, RT3_SORT_LEFT);
				g_pRenderText->RenderText(static_cast<int>(dx + 10.0f), static_cast<int>(canvasY + 96.0f), tmp, static_cast<int>(dw - 20.0f), 0, RT3_SORT_LEFT);

				if (curRank > 0 && curRank < def.max_rank)
				{
					g_pRenderText->SetTextColor(255, 224, 140, 255);
					g_pRenderText->RenderText(static_cast<int>(dx + 10.0f), static_cast<int>(canvasY + 120.0f), "Proximo nivel:", static_cast<int>(dw - 20.0f), 0, RT3_SORT_LEFT);
					FormatNodeEffect(def, curRank + 1, tmp, sizeof(tmp));
					g_pRenderText->RenderText(static_cast<int>(dx + 10.0f), static_cast<int>(canvasY + 136.0f), tmp, static_cast<int>(dw - 20.0f), 0, RT3_SORT_LEFT);
				}

				const bool preOk = store.ArePrereqsMet(def.node_id);
				g_pRenderText->SetTextColor(preOk ? 130 : 255, preOk ? 240 : 120, preOk ? 150 : 120, 255);
				if (def.prereq_a == 0)
				{
					g_pRenderText->RenderText(static_cast<int>(dx + 10.0f), static_cast<int>(canvasY + 168.0f), "[OK] Requisito: Nucleo Central", static_cast<int>(dw - 20.0f), 0, RT3_SORT_LEFT);
				}
				else if (def.prereq_b == 0)
				{
					std::snprintf(tmp, sizeof(tmp), "%s Req: No %d Lv %d", preOk ? "[OK]" : "[!]", def.prereq_a, def.prereq_rank_a);
					g_pRenderText->RenderText(static_cast<int>(dx + 10.0f), static_cast<int>(canvasY + 168.0f), tmp, static_cast<int>(dw - 20.0f), 0, RT3_SORT_LEFT);
				}
				else
				{
					std::snprintf(tmp, sizeof(tmp), "%s Req: %d Lv%d + %d Lv%d", preOk ? "[OK]" : "[!]", def.prereq_a, def.prereq_rank_a, def.prereq_b, def.prereq_rank_b);
					g_pRenderText->RenderText(static_cast<int>(dx + 10.0f), static_cast<int>(canvasY + 168.0f), tmp, static_cast<int>(dw - 20.0f), 0, RT3_SORT_LEFT);
				}

				if (!store.IsSynced())
				{
					g_pRenderText->SetTextColor(255, 200, 120, 255);
					g_pRenderText->RenderText(static_cast<int>(dx + 10.0f), static_cast<int>(canvasY + 196.0f), "Sincronizando com servidor...", static_cast<int>(dw - 20.0f), 0, RT3_SORT_LEFT);
				}
				else if (store.GetLastResult() != LegacyUpgradeResult::Ok)
				{
					g_pRenderText->SetTextColor(255, 165, 120, 255);
					g_pRenderText->RenderText(static_cast<int>(dx + 10.0f), static_cast<int>(canvasY + 196.0f), UpgradeResultToLabel(store.GetLastResult()), static_cast<int>(dw - 20.0f), 0, RT3_SORT_LEFT);
				}

				g_pRenderText->SetFont(g_hFontBold);
				g_pRenderText->SetTextColor(255, 248, 226, 255);
				const char* upgLabel = (curRank >= def.max_rank) ? "NIVEL MAXIMO" : "DESPERTAR NIVEL";
				g_pRenderText->RenderText(static_cast<int>(dx + 8.0f), static_cast<int>(wy + wh - 77.0f), upgLabel, static_cast<int>(dw - 16.0f), 0, RT3_SORT_CENTER);

				char rstBuf[48];
				const int zenCostM = CalculateResetZenCost(store.GetResetCount()) / 1000000;
				std::snprintf(rstBuf, sizeof(rstBuf), m_bResetConfirmArmed ? "CONFIRMAR (%dM Zen)" : "RESETAR (%dM Zen)", zenCostM);
				g_pRenderText->SetFont(g_hFont);
				g_pRenderText->SetTextColor(240, 224, 210, 255);
				g_pRenderText->RenderText(static_cast<int>(dx + 8.0f), static_cast<int>(wy + wh - 43.0f), rstBuf, static_cast<int>(dw - 16.0f), 0, RT3_SORT_CENTER);
			}
		}
		else
		{
			const float listW = ww - 20.0f;
			const float colW = (listW - 22.0f) * 0.5f;
			const float rowH = 38.0f;
			for (int i = 0; i < kBossCount; ++i)
			{
				const int col = i % 2;
				const int row = i / 2;
				const float bx = canvasX + 8.0f + static_cast<float>(col) * (colW + 6.0f);
				const float by = canvasY + 10.0f + static_cast<float>(row) * (rowH + 5.0f);
				const bool def = store.IsBossDefeated(kBossCatalog[i].boss_key);

				g_pRenderText->SetFont(g_hFontBold);
				g_pRenderText->SetTextColor(def ? 255 : 220, def ? 228 : 226, def ? 136 : 235, 255);
				g_pRenderText->RenderText(static_cast<int>(bx + 8.0f), static_cast<int>(by + 6.0f), kBossCatalog[i].name, static_cast<int>(colW - 86.0f), 0, RT3_SORT_LEFT);

				char sub[64];
				std::snprintf(sub, sizeof(sub), "%s (T%d • +%d pt)", kBossCatalog[i].map_name, kBossCatalog[i].tier, kBossCatalog[i].reward_points);
				g_pRenderText->SetFont(g_hFixFont);
				g_pRenderText->SetTextColor(180, 192, 208, 255);
				g_pRenderText->RenderText(static_cast<int>(bx + 8.0f), static_cast<int>(by + 21.0f), sub, static_cast<int>(colW - 16.0f), 0, RT3_SORT_LEFT);

				g_pRenderText->SetFont(g_hFixFont);
				g_pRenderText->SetTextColor(def ? 130 : 165, def ? 245 : 165, def ? 155 : 178, 255);
				g_pRenderText->RenderText(static_cast<int>(bx + colW - 76.0f), static_cast<int>(by + 7.0f), def ? "DERROTADO" : "PENDENTE", 68, 0, RT3_SORT_RIGHT);
			}
		}

		g_pRenderText->SetFont(g_hFont);
	}

	DisableAlphaBlend();
	return true;
}

void CNewUILegacyTreeWindow::RenderToastOverlay()
{
	using namespace platform::legacy_tree;
	using namespace platform::enhanced;

	LegacyTreeStore& store = GetLegacyTreeStore();
	const uint64_t nowMs = GetNowMs();
	store.ClearExpiredToast(nowMs, 4500ULL);
	const LegacyToastEvent& toast = store.GetToast();
	if (!toast.active)
	{
		return;
	}

	const float sw = static_cast<float>((GWidescreen.JCWinWidth > 0) ? GWidescreen.JCWinWidth : GetWindowsX);
	const float tw = 310.0f;
	const float th = 38.0f;
	const float tx = (sw - tw) * 0.5f;
	const float ty = 32.0f;

	EnableAlphaTest();
	DrawObsidianCard(tx, ty, tw, th, 6.0f);
	EndRenderColor();

	if (g_pRenderText != NULL)
	{
		const int bIdx = FindBossIndex(toast.boss_key);
		const char* bossName = (bIdx >= 0) ? kBossCatalog[bIdx].name : "Chefe";
		char line1[96], line2[96];
		std::snprintf(line1, sizeof(line1), "LEGADO DESPERTADO! +%d Ponto(s)", toast.points_gained);
		std::snprintf(line2, sizeof(line2), "%s (%d/%d) — Pressione [T]", bossName, toast.defeated_count, toast.total_bosses);
		g_pRenderText->SetBgColor(0);
		g_pRenderText->SetFont(g_hFontBold);
		g_pRenderText->SetTextColor(255, 224, 128, 255);
		g_pRenderText->RenderText(static_cast<int>(tx), static_cast<int>(ty + 6.0f), line1, static_cast<int>(tw), 0, RT3_SORT_CENTER);
		g_pRenderText->SetFont(g_hFixFont);
		g_pRenderText->SetTextColor(225, 232, 240, 255);
		g_pRenderText->RenderText(static_cast<int>(tx), static_cast<int>(ty + 21.0f), line2, static_cast<int>(tw), 0, RT3_SORT_CENTER);
		g_pRenderText->SetFont(g_hFont);
	}
	DisableAlphaBlend();
}
