#pragma once

#include "NewUIBase.h"
#include "NewUIManager.h"
#include "Platform/LegacyTree/LegacyTreeStore.h"
#include "Platform/LegacyTree/LegacyTreeVisualFx.h"

namespace SEASON3B
{
	class CNewUILegacyTreeWindow : public CNewUIObj
	{
	public:
		CNewUILegacyTreeWindow();
		virtual ~CNewUILegacyTreeWindow();

		bool Create(CNewUIManager* pNewUIMng, int x, int y);
		void Release();

		void SetPos(int x, int y);

		bool UpdateMouseEvent() override;
		bool UpdateKeyEvent() override;
		bool Update() override;
		bool Render() override;

		float GetLayerDepth() override;
		float GetKeyEventOrder() override;

		void OpenningProcess();
		void ClosingProcess();

		// Lightweight top-center Obsidian & Antique Gold toast drawn during gameplay when 0xF3 0xE5 arrives.
		static void RenderToastOverlay();

	private:
		void ComputeWindowRect(float& out_x, float& out_y, float& out_w, float& out_h) const;
		void ComputeNodePos(int node_idx, float canvas_x, float canvas_y, float canvas_w, float canvas_h, float& out_x, float& out_y) const;

		CNewUIManager* m_pNewUIMng;
		POINT m_Pos;
		int m_iActiveTab; // 0 = ARVORE, 1 = CHEFES
		int m_iBranchFilter; // -1 = ALL, 0..5 = specific branch
		uint16_t m_wSelectedNodeId;
		bool m_bResetConfirmArmed;
		uint64_t m_ullResetArmMs;
		uint32_t m_uLastFxSeq;
		uint64_t m_ullLastUpdateMs;
		platform::legacy_tree::LegacyTreeVisualFx m_fx;
	};
} // namespace SEASON3B
