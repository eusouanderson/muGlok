//*****************************************************************************
// File: NewUIStorageInventory.cpp
//*****************************************************************************

#include "stdafx.h"
#include "NewUIStorageInventory.h"
#include "NewUISystem.h"
#include "NewUICustomMessageBox.h"
#include "ZzzInventory.h"
#include "wsclientinline.h"
#include "Platform/RenderColorCompat.h"
#include "Platform/Enhanced/EnhancedConfig.h"
#include "Platform/Enhanced/EnhancedUiStyle.h"
#if defined(__ANDROID__)
#include "Platform/RenderBackend.h"
#include "ZzzOpenglUtil.h"
#include "CharacterManager.h"
extern float g_fScreenRate_x;
extern float g_fScreenRate_y;
namespace
{
	void DrawVaultActionRect(float x, float y, float w, float h, float r, float g, float b, float a, float vr)
	{
		const float rx = (g_fScreenRate_x > 0.01f) ? g_fScreenRate_x : 1.0f;
		const float ry = (g_fScreenRate_y > 0.01f) ? g_fScreenRate_y : 1.0f;
		const float rmin = (rx < ry) ? rx : ry;
		const float max_r = (((w * rx) < (h * ry)) ? (w * rx) : (h * ry)) * 0.5f;
		float px_r = vr * rmin;
		if (px_r > max_r) px_r = max_r;
		if (px_r < 0.0f) px_r = 0.0f;
		platform::GetRenderBackend().SetCurrentColor(r, g, b, a);
		RenderColorRadius(x, y, w, h, 0.0f, 0, px_r);
	}

	void DrawVaultActionButton(int x, int y, int w, int h, const char* label, float fr, float fg, float fb, float br, float bg, float bb)
	{
		DrawVaultActionRect(x - 1.3f, y - 1.3f, w + 2.6f, h + 2.6f, br, bg, bb, 0.96f, 7.0f);
		DrawVaultActionRect(static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h), fr, fg, fb, 0.95f, 6.0f);
		EndRenderColor();
		if (g_pRenderText != NULL)
		{
			g_pRenderText->SetFont(g_hFontBold);
			g_pRenderText->SetBgColor(0);
			g_pRenderText->SetTextColor(255, 248, 232, 255);
			g_pRenderText->RenderText(x, y + (h - 10) / 2, label, w, 0, RT3_SORT_CENTER);
			g_pRenderText->SetFont(g_hFont);
		}
	}

	int FindFreeEquipSlotForVaultItem(ITEM* pItem)
	{
		if (pItem == NULL || pItem->Type < 0 || g_pMyInventory == NULL)
		{
			return -1;
		}
		ITEM_ATTRIBUTE* pAttr = &ItemAttribute[pItem->Type];
		int dst = pAttr->m_byItemSlot;
		if (dst < 0 || dst >= 12)
		{
			return -1;
		}
		if (CharacterMachine->Equipment[dst].Type != -1)
		{
			if (dst == EQUIPMENT_WEAPON_RIGHT && !pAttr->TwoHand)
			{
				const int baseCls = gCharacterManager.GetBaseClass(Hero->Class);
				if ((baseCls == CLASS_KNIGHT || baseCls == CLASS_DARK
#ifdef PBG_ADD_NEWCHAR_MONK
					|| baseCls == CLASS_RAGEFIGHTER
#endif
					) && !ItemAttribute[CharacterMachine->Equipment[dst].Type].TwoHand
					&& CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT].Type == -1)
				{
					dst = EQUIPMENT_WEAPON_LEFT;
				}
				else
				{
					return -1;
				}
			}
			else if (dst == EQUIPMENT_RING_RIGHT && CharacterMachine->Equipment[EQUIPMENT_RING_LEFT].Type == -1)
			{
				dst = EQUIPMENT_RING_LEFT;
			}
			else
			{
				return -1;
			}
		}
		return g_pMyInventory->IsEquipable(dst, pItem) ? dst : -1;
	}

	void ResetVaultAndroidLeftClick()
	{
		MouseLButton = false;
		MouseLButtonPush = false;
		MouseLButtonPop = false;
		if (SEASON3B::CNewKeyInput::GetInstance() != NULL)
		{
			SEASON3B::CNewKeyInput::GetInstance()->SetKeyState(VK_LBUTTON, SEASON3B::CNewKeyInput::KEY_NONE);
		}
	}
} // namespace
#endif
#ifdef KJH_PBG_ADD_INGAMESHOP_SYSTEM
#include "GameShop/MsgBoxIGSCommon.h"
#endif // KJH_PBG_ADD_INGAMESHOP_SYSTEM

using namespace SEASON3B;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
CNewUIStorageInventory::CNewUIStorageInventory() 
{
	m_pNewUIMng = NULL;
	m_pNewInventoryCtrl = NULL;
	m_Pos.x = m_Pos.y = 0;
}

CNewUIStorageInventory::~CNewUIStorageInventory()
{
	Release();
}

bool CNewUIStorageInventory::Create(CNewUIManager* pNewUIMng, int x, int y)
{
	if (NULL == pNewUIMng || NULL == g_pNewUI3DRenderMng
		|| NULL == g_pNewItemMng)
		return false;

	m_pNewUIMng = pNewUIMng;
	m_pNewUIMng->AddUIObj(SEASON3B::INTERFACE_STORAGE, this);

	m_pNewInventoryCtrl = new CNewUIInventoryCtrl;
	if (false == m_pNewInventoryCtrl->Create(
		g_pNewUI3DRenderMng, g_pNewItemMng, this, x + 15, y + 40, 8, 15))
	{
		SAFE_DELETE(m_pNewInventoryCtrl);
		return false;
	}

	SetPos(x, y);

	LoadImages();

	int anBtnPosX[MAX_BTN] = { 83, 113, 143 };
	int anToolTipText[MAX_BTN] = { 235, 236, 242 };
	for (int i = BTN_INSERT_ZEN; i < BTN_LEFT; ++i)
	{
		m_abtn[i].ChangeButtonImgState(true, IMAGE_STORAGE_BTN_INSERT_ZEN + i);
		m_abtn[i].ChangeButtonInfo(x + anBtnPosX[i], y + 390, 36, 29);
		m_abtn[i].ChangeToolTipText(GlobalText[anToolTipText[i]], true);
	}

	m_abtn[BTN_LEFT].ChangeButtonImgState(true, IMAGE_STORAGE_BTN_LEFT);
	m_abtn[BTN_LEFT].ChangeButtonInfo(x + 20, y + 10, 36, 29);
	m_abtn[BTN_LEFT].ChangeToolTipText(GlobalText[3163], true);

	m_abtn[BTN_RIGHT].ChangeButtonImgState(true, IMAGE_STORAGE_BTN_RIGHT);
	m_abtn[BTN_RIGHT].ChangeButtonInfo(x + 145, y + 10, 36, 29);
	m_abtn[BTN_RIGHT].ChangeToolTipText(GlobalText[3164], true);

	m_abtn[BTN_CHANGE].ChangeButtonImgState(true, IMAGE_STORAGE_BTN_CHANGE);
	m_abtn[BTN_CHANGE].ChangeButtonInfo(x + 23, y + 390, 36, 29);
	m_abtn[BTN_CHANGE].ChangeToolTipText(GlobalText[3165], true);

	m_abtn[BTN_BUY].ChangeButtonImgState(true, IMAGE_STORAGE_BTN_BUY);
	m_abtn[BTN_BUY].ChangeButtonInfo(x + 53, y + 390, 36, 29);
	m_abtn[BTN_BUY].ChangeToolTipText(GlobalText[3166], true);
	

	m_bLock = false;
	SetItemAutoMove(false);
	InitBackupItemInfo();

	Show(false);	

	return true;
}

const POINT& SEASON3B::CNewUIStorageInventory::GetPos() const
{
	return m_Pos;
}

void CNewUIStorageInventory::Release()
{
	UnloadImages();

	SAFE_DELETE(m_pNewInventoryCtrl);

	if(m_pNewUIMng)
	{
		m_pNewUIMng->RemoveUIObj(this);
		m_pNewUIMng = NULL;
	}
}

void CNewUIStorageInventory::SetPos(int x, int y)
{
	m_Pos.x = x;
	m_Pos.y = y;

	if (m_pNewInventoryCtrl)
	{
		m_pNewInventoryCtrl->SetPos(x + 15, y + 40);
	}

	int anBtnPosX[MAX_BTN] = { 83, 113, 143 };
	for (int i = BTN_INSERT_ZEN; i < BTN_LEFT; ++i)
	{
		m_abtn[i].SetPos(x + anBtnPosX[i], y + 390);
	}
	m_abtn[BTN_LEFT].SetPos(x + 20, y + 10);
	m_abtn[BTN_RIGHT].SetPos(x + 145, y + 10);
	m_abtn[BTN_CHANGE].SetPos(x + 23, y + 390);
	m_abtn[BTN_BUY].SetPos(x + 53, y + 390);
}

bool CNewUIStorageInventory::UpdateMouseEvent()
{
#if defined(__ANDROID__)
	if (m_pNewInventoryCtrl)
	{
		m_pNewInventoryCtrl->Update();
	}
	if (m_pNewInventoryCtrl && CNewUIInventoryCtrl::GetPickedItem() == NULL)
	{
		if ((MouseLButtonPush || SEASON3B::IsPress(VK_LBUTTON))
			&& CheckMouseIn(m_Pos.x, m_Pos.y, STORAGE_WIDTH, STORAGE_HEIGHT)
			&& g_pMyInventory)
		{
			g_pMyInventory->ClearAndroidSelectedEquipSlot();
			if (g_pMyInventory->GetInventoryCtrl())
			{
				g_pMyInventory->GetInventoryCtrl()->ClearAndroidSelectedItem();
			}
		}
		ITEM* pSel = m_pNewInventoryCtrl->GetAndroidSelectedItem();
		if (pSel != NULL)
		{
			const int equipSlot = FindFreeEquipSlotForVaultItem(pSel);
			const int btnX = (m_Pos.x - 102 < 6) ? 6 : (m_Pos.x - 102);
			const int btnW = 94;
			const int btnH = 34;
			const int btn1Y = m_Pos.y + 52;
			const int btn2Y = btn1Y + btnH + 8;
			const int btn3Y = (equipSlot >= 0) ? (btn2Y + btnH + 8) : btn2Y;

			if (MouseLButtonPush || SEASON3B::IsPress(VK_LBUTTON))
			{
				if (CheckMouseIn(btnX, btn1Y, btnW, btnH))
				{
					const int dstIdx = g_pMyInventory->FindEmptySlot(pSel);
					if (dstIdx != -1)
					{
						const int srcIdx = pSel->y * m_pNewInventoryCtrl->GetNumberOfColumn() + pSel->x;
						if (CNewUIInventoryCtrl::CreatePickedItem(m_pNewInventoryCtrl, pSel))
						{
							m_pNewInventoryCtrl->RemoveItem(pSel);
							CNewUIPickedItem* pPick = CNewUIInventoryCtrl::GetPickedItem();
							if (pPick) pPick->HidePickedItem();
						}
						SendRequestItemToMyInven(pSel, srcIdx, MAX_EQUIPMENT_INDEX + dstIdx);
						PlayBuffer(SOUND_GET_ITEM01);
					}
					m_pNewInventoryCtrl->ClearAndroidSelectedItem();
					ResetVaultAndroidLeftClick();
					return false;
				}
				if (equipSlot >= 0 && CheckMouseIn(btnX, btn2Y, btnW, btnH))
				{
					const int srcIdx = pSel->y * m_pNewInventoryCtrl->GetNumberOfColumn() + pSel->x;
					if (CNewUIInventoryCtrl::CreatePickedItem(m_pNewInventoryCtrl, pSel))
					{
						m_pNewInventoryCtrl->RemoveItem(pSel);
						CNewUIPickedItem* pPick = CNewUIInventoryCtrl::GetPickedItem();
						if (pPick) pPick->HidePickedItem();
					}
					SendRequestItemToMyInven(pSel, srcIdx, equipSlot);
					PlayBuffer(SOUND_GET_ITEM01);
					m_pNewInventoryCtrl->ClearAndroidSelectedItem();
					ResetVaultAndroidLeftClick();
					return false;
				}
				if (CheckMouseIn(btnX, btn3Y, btnW, btnH))
				{
					if (CNewUIInventoryCtrl::CreatePickedItem(m_pNewInventoryCtrl, pSel))
					{
						m_pNewInventoryCtrl->RemoveItem(pSel);
					}
					m_pNewInventoryCtrl->ClearAndroidSelectedItem();
					ResetVaultAndroidLeftClick();
					return false;
				}
			}
		}
	}
#endif
	if (m_pNewInventoryCtrl && false == m_pNewInventoryCtrl->UpdateMouseEvent())
		return false;

	ProcessInventoryCtrl();

	if (ProcessBtns())
		return false;

	if(CheckMouseIn(m_Pos.x, m_Pos.y, STORAGE_WIDTH, STORAGE_HEIGHT))
	{
		if(SEASON3B::IsPress(VK_RBUTTON))
		{
			MouseRButton = false;
			MouseRButtonPop = false;
			MouseRButtonPush = false;
			return false;
		}

		if(SEASON3B::IsNone(VK_LBUTTON) == false)
		{
			return false;
		}
		return false;
	}

	return true;
}

bool CNewUIStorageInventory::UpdateKeyEvent()
{
	if(g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_STORAGE) == true)
	{
		if(SEASON3B::IsPress(VK_ESCAPE) == true)
		{
			g_pNewUISystem->Hide(SEASON3B::INTERFACE_STORAGE);
			PlayBuffer(SOUND_CLICK01);
			return false;
		}
	}
	return true;
}

bool CNewUIStorageInventory::Update()
{
	if(m_pNewInventoryCtrl && false == m_pNewInventoryCtrl->Update())
		return false;

	return true;
}

bool CNewUIStorageInventory::Render()
{
	::EnableAlphaTest();

	glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

	RenderBackImage();
	RenderText();

	if (m_pNewInventoryCtrl)
		m_pNewInventoryCtrl->Render();

	const bool hasCustomMultiVault =
		Bitmaps[IMAGE_STORAGE_BTN_CHANGE].Width > 0.f &&
		Bitmaps[IMAGE_STORAGE_BTN_LEFT].Width > 0.f;

	for (int i = BTN_INSERT_ZEN; i < MAX_BTN; ++i)
	{
		if (!hasCustomMultiVault && (i == BTN_LEFT || i == BTN_RIGHT || i == BTN_CHANGE || i == BTN_BUY))
			continue;
		m_abtn[i].Render();
	}

#if defined(__ANDROID__)
	if (m_pNewInventoryCtrl && CNewUIInventoryCtrl::GetPickedItem() == NULL)
	{
		ITEM* pSel = m_pNewInventoryCtrl->GetAndroidSelectedItem();
		if (pSel != NULL)
		{
			const int equipSlot = FindFreeEquipSlotForVaultItem(pSel);
			const int btnX = (m_Pos.x - 102 < 6) ? 6 : (m_Pos.x - 102);
			const int btnW = 94;
			const int btnH = 34;
			const int btn1Y = m_Pos.y + 52;
			const int btn2Y = btn1Y + btnH + 8;
			const int btn3Y = (equipSlot >= 0) ? (btn2Y + btnH + 8) : btn2Y;
			DrawVaultActionButton(btnX, btn1Y, btnW, btnH, "PEGAR", 0.14f, 0.48f, 0.24f, 0.66f, 0.94f, 0.68f);
			if (equipSlot >= 0)
			{
				DrawVaultActionButton(btnX, btn2Y, btnW, btnH, "EQUIPAR", 0.16f, 0.34f, 0.62f, 0.62f, 0.82f, 1.00f);
			}
			DrawVaultActionButton(btnX, btn3Y, btnW, btnH, "MOVER", 0.18f, 0.15f, 0.10f, 0.88f, 0.68f, 0.28f);
		}
	}
#endif

	::DisableAlphaBlend();
	
	return true;
}

void CNewUIStorageInventory::RenderBackImage()
{
	if (platform::enhanced::IsModernHudActive())
	{
		platform::enhanced::DrawObsidianCard(
			static_cast<float>(m_Pos.x),
			static_cast<float>(m_Pos.y),
			static_cast<float>(STORAGE_WIDTH),
			static_cast<float>(STORAGE_HEIGHT),
			6.0f);
		platform::enhanced::DrawObsidianBox(
			static_cast<float>(m_Pos.x + 6),
			static_cast<float>(m_Pos.y + 6),
			static_cast<float>(STORAGE_WIDTH - 12),
			24.f,
			platform::enhanced::tokens::kSurfaceRow,
			platform::enhanced::tokens::kBorderGoldMuted,
			3.0f, 1.0f);
		platform::enhanced::DrawGoldDivider(
			static_cast<float>(m_Pos.x + 8),
			static_cast<float>(m_Pos.y + 34),
			static_cast<float>(STORAGE_WIDTH - 16));
		platform::enhanced::DrawObsidianBox(
			static_cast<float>(m_Pos.x + 15),
			static_cast<float>(m_Pos.y + 346),
			160.f, 18.f,
			platform::enhanced::tokens::kSurfaceWell,
			platform::enhanced::tokens::kBorderGoldMuted,
			2.0f, 0.8f);
		platform::enhanced::DrawObsidianBox(
			static_cast<float>(m_Pos.x + 15),
			static_cast<float>(m_Pos.y + 368),
			160.f, 18.f,
			platform::enhanced::tokens::kSurfaceWell,
			platform::enhanced::tokens::kBorderIron,
			2.0f, 0.8f);
		EndRenderColor();
		glColor4f(1.f, 1.f, 1.f, 1.f);
		return;
	}

	RenderImage(IMAGE_STORAGE_BACK, m_Pos.x, m_Pos.y, float(STORAGE_WIDTH), float(STORAGE_HEIGHT));
	RenderImage(IMAGE_STORAGE_TOP, m_Pos.x, m_Pos.y, float(STORAGE_WIDTH), 64.f);
	RenderImage(IMAGE_STORAGE_LEFT, m_Pos.x, m_Pos.y + 64, 21.f, 320.f);
	RenderImage(IMAGE_STORAGE_RIGHT, m_Pos.x + STORAGE_WIDTH - 21, m_Pos.y + 64, 21.f, 320.f);
	RenderImage(IMAGE_STORAGE_BOTTOM, m_Pos.x, m_Pos.y + STORAGE_HEIGHT - 45, float(STORAGE_WIDTH), 45.f);
	RenderImage(IMAGE_STORAGE_MONEY, m_Pos.x + 60, m_Pos.y + 342, 170.f, 46.f);
	RenderImage(IMAGE_STORAGE_MONEY, m_Pos.x + 60, m_Pos.y + 364, 170.f, 46.f);
}

void CNewUIStorageInventory::RenderText()
{
	unicode::t_char szTemp[128];
	int nTempZen;

	g_pRenderText->SetFont(g_hFont);
	g_pRenderText->SetBgColor(0);

	unicode::_sprintf(szTemp, "%s (%s)", GlobalText[234], GlobalText[m_bLock ? 241 : 240]);

	if (m_bLock)
	{
		g_pRenderText->SetTextColor(240, 32, 32, 255);
	}
	else
	{
		g_pRenderText->SetTextColor(216, 216, 216, 255);
	}

	g_pRenderText->RenderText(m_Pos.x, m_Pos.y + 11, szTemp, STORAGE_WIDTH, 0, RT3_SORT_CENTER);

	if (CharacterMachine->WarehouseCount > 0)
	{
		unicode::_sprintf(szTemp, "%d / %d", CharacterMachine->CurrentWarehouse, CharacterMachine->WarehouseCount);
		g_pRenderText->SetTextColor(240, 198, 12, 255);
		g_pRenderText->RenderText(m_Pos.x, m_Pos.y + 21, szTemp, STORAGE_WIDTH, 0, RT3_SORT_CENTER);
	}

	nTempZen = CharacterMachine->StorageGold;
    ConvertGold(nTempZen, szTemp);

	g_pRenderText->SetTextColor(getGoldColor(nTempZen));
	g_pRenderText->RenderText(m_Pos.x + 168, m_Pos.y + 342 + 8, szTemp, 0, 0, RT3_WRITE_RIGHT_TO_LEFT);
	
	g_pRenderText->SetTextColor(240, 64, 64, 255);
	g_pRenderText->RenderText(m_Pos.x + 10 + 15, m_Pos.y + 342 + 8, "Zen");
	
	g_pRenderText->SetTextColor(240, 64, 64, 255);
    g_pRenderText->RenderText(m_Pos.x+10+15, m_Pos.y+342+29, "Taxa"/*GlobalText[266]*/);

	__int64 iTotalLevel = (__int64)CharacterAttribute->Level + Master_Level_Data.nMLevel;

	nTempZen = int(double(iTotalLevel) * double(iTotalLevel) * 0.04);
	nTempZen += m_bLock ? int(CharacterAttribute->Level) * 2 : 0;
    nTempZen = max(1, nTempZen);
	
	if (nTempZen >= 1000)
	{
		nTempZen = nTempZen / 100 * 100;
	}
	else if (nTempZen >= 100)
	{
		nTempZen = nTempZen / 10 * 10;
	}

    ConvertGold(nTempZen, szTemp);
	g_pRenderText->SetTextColor(255, 220, 150, 255);
	g_pRenderText->RenderText(m_Pos.x+168, m_Pos.y+342+29, szTemp, 0, 0, RT3_WRITE_RIGHT_TO_LEFT);
}

float CNewUIStorageInventory::GetLayerDepth()
{
	return 2.2f;
}

CNewUIInventoryCtrl* CNewUIStorageInventory::GetInventoryCtrl() const
{
	return m_pNewInventoryCtrl;
}

void CNewUIStorageInventory::LoadImages()
{
	LoadBitmap("Interface\\newui_msgbox_back.jpg", IMAGE_STORAGE_BACK, GL_LINEAR);
	LoadBitmap("Interface\\newui_item_back01.tga", IMAGE_STORAGE_TOP, GL_LINEAR);
	LoadBitmap("Interface\\newui_item_back02-L.tga", IMAGE_STORAGE_LEFT, GL_LINEAR);
	LoadBitmap("Interface\\newui_item_back02-R.tga", IMAGE_STORAGE_RIGHT, GL_LINEAR);
	LoadBitmap("Interface\\newui_item_back03.tga", IMAGE_STORAGE_BOTTOM, GL_LINEAR);
	LoadBitmap("Interface\\newui_Bt_money01.tga", IMAGE_STORAGE_BTN_INSERT_ZEN, GL_LINEAR);
	LoadBitmap("Interface\\newui_Bt_money02.tga", IMAGE_STORAGE_BTN_TAKE_ZEN, GL_LINEAR);
	LoadBitmap("Interface\\newui_Bt_lock02.tga", IMAGE_STORAGE_BTN_UNLOCK, GL_LINEAR);
	LoadBitmap("Interface\\newui_Bt_lock.tga", IMAGE_STORAGE_BTN_LOCK, GL_LINEAR);
	//LoadBitmap("Interface\\newui_item_money3.tga", IMAGE_STORAGE_MONEY, GL_LINEAR);
}

void CNewUIStorageInventory::UnloadImages()
{
	//DeleteBitmap(IMAGE_STORAGE_MONEY);
	DeleteBitmap(IMAGE_STORAGE_BTN_LOCK);
	DeleteBitmap(IMAGE_STORAGE_BTN_UNLOCK);
	DeleteBitmap(IMAGE_STORAGE_BTN_TAKE_ZEN);
	DeleteBitmap(IMAGE_STORAGE_BTN_INSERT_ZEN);
	DeleteBitmap(IMAGE_STORAGE_BOTTOM);
	DeleteBitmap(IMAGE_STORAGE_RIGHT);
	DeleteBitmap(IMAGE_STORAGE_LEFT);
	DeleteBitmap(IMAGE_STORAGE_TOP);
	DeleteBitmap(IMAGE_STORAGE_BACK);
	DeleteBitmap(IMAGE_STORAGE_BTN_LEFT);
	DeleteBitmap(IMAGE_STORAGE_BTN_RIGHT);
	DeleteBitmap(IMAGE_STORAGE_BTN_CHANGE);
	DeleteBitmap(IMAGE_STORAGE_BTN_BUY);
}

void CNewUIStorageInventory::LockStorage(bool bLock)
{
	m_bLock = bLock;
	ChangeLockBtnImage();
}

void CNewUIStorageInventory::ChangeLockBtnImage()
{
	m_abtn[BTN_LOCK].UnRegisterButtonState();
	if (m_bLock)
		m_abtn[BTN_LOCK].ChangeButtonImgState(true, IMAGE_STORAGE_BTN_LOCK);
	else
		m_abtn[BTN_LOCK].ChangeButtonImgState(true, IMAGE_STORAGE_BTN_UNLOCK);
}

bool CNewUIStorageInventory::ProcessClosing()
{
	if (EquipmentItem)
		return false;

	SEASON3B::CNewUIInventoryCtrl::BackupPickedItem();
	DeleteAllItems();
	SendRequestStorageExit();
	return true;
}

bool CNewUIStorageInventory::InsertItem(int nIndex, BYTE* pbyItemPacket)
{
	if (m_pNewInventoryCtrl)
		return m_pNewInventoryCtrl->AddItem(nIndex, pbyItemPacket);
	
	return false;
}

void CNewUIStorageInventory::DeleteAllItems()
{
	if (m_pNewInventoryCtrl)
		m_pNewInventoryCtrl->RemoveAllItems();
}

void CNewUIStorageInventory::ProcessInventoryCtrl()
{
	if (NULL == m_pNewInventoryCtrl)
		return;
	CNewUIPickedItem* pPickedItem = CNewUIInventoryCtrl::GetPickedItem();

	if( pPickedItem )
	{
		ITEM* pItemObj = pPickedItem->GetItem();
		if (NULL == pItemObj)	return;
#if defined(__ANDROID__)
		if (SEASON3B::IsRelease(VK_LBUTTON) || SEASON3B::IsPress(VK_LBUTTON))
#else
		if (SEASON3B::IsPress(VK_LBUTTON))
#endif
		{
			if (pPickedItem->GetOwnerInventory() == g_pMyInventory->GetInventoryCtrl())
			{
				int nSrcIndex = pPickedItem->GetSourceLinealPos();
				int nDstIndex = pPickedItem->GetTargetLinealPos(m_pNewInventoryCtrl);
				if (nDstIndex != -1 && m_pNewInventoryCtrl->CanMove(nDstIndex, pItemObj))
				{
					SendRequestItemToStorage(pItemObj, MAX_EQUIPMENT_INDEX+nSrcIndex, nDstIndex);
#if defined(__ANDROID__)
					ResetVaultAndroidLeftClick();
#endif
				}
			}
			else if (pPickedItem->GetOwnerInventory() == m_pNewInventoryCtrl)
			{
				int nSrcIndex = pPickedItem->GetSourceLinealPos();
				int nDstIndex = pPickedItem->GetTargetLinealPos(m_pNewInventoryCtrl);
				if (nDstIndex != -1 && m_pNewInventoryCtrl->CanMove(nDstIndex, pItemObj))
				{
					SendRequestEquipmentItem(REQUEST_EQUIPMENT_STORAGE, nSrcIndex,
						pItemObj, REQUEST_EQUIPMENT_STORAGE, nDstIndex);
#if defined(__ANDROID__)
					ResetVaultAndroidLeftClick();
#endif
				}
			}
			else if (pItemObj->ex_src_type == ITEM_EX_SRC_EQUIPMENT)
			{
				int nSrcIndex = pPickedItem->GetSourceLinealPos();
				int nDstIndex = pPickedItem->GetTargetLinealPos(m_pNewInventoryCtrl);
				if (nDstIndex != -1 && m_pNewInventoryCtrl->CanMove(nDstIndex, pItemObj))
				{
					SendRequestItemToStorage(pItemObj, nSrcIndex, nDstIndex);
#if defined(__ANDROID__)
					ResetVaultAndroidLeftClick();
#endif
				}
			}
		}
		else
		{
		#ifdef LEM_ADD_LUCKYITEM
			if( ::IsStoreBan( pItemObj ) )	m_pNewInventoryCtrl->SetSquareColorNormal(1.0f, 0.0f, 0.0f );	
			else							m_pNewInventoryCtrl->SetSquareColorNormal(0.1f, 0.4f, 0.8f );
		#endif // LEM_ADD_LUCKYITEM
		}	
	}
#if defined(__ANDROID__)
	else if (SEASON3B::IsPress(VK_RBUTTON) || MouseLButtonDBClick)
	{
		MouseLButtonDBClick = false;
		ProcessStorageItemAutoMove();
	}
#else
	else if (SEASON3B::IsPress(VK_RBUTTON))
	{
		ProcessStorageItemAutoMove();
	}
#endif
}

void CNewUIStorageInventory::ProcessStorageItemAutoMove()
{
	if (g_pPickedItem)
		if (g_pPickedItem->GetItem())
			return;

	if (IsItemAutoMove())
		return;
	
	ITEM* pItemObj = m_pNewInventoryCtrl->FindItemAtPt(MouseX, MouseY);
	if (pItemObj)
	{
		int nDstIndex = g_pMyInventory->FindEmptySlot(pItemObj);
		if (-1 != nDstIndex)
		{
			SetItemAutoMove(true);
			
			int nSrcIndex
				= pItemObj->y * m_pNewInventoryCtrl->GetNumberOfColumn()
					+ pItemObj->x;
			SendRequestItemToMyInven(pItemObj, nSrcIndex, MAX_EQUIPMENT_INDEX+nDstIndex);

			::PlayBuffer(SOUND_GET_ITEM01);
		}
	}
}

void CNewUIStorageInventory::ProcessMyInvenItemAutoMove()
{
	if (g_pPickedItem)
		if (g_pPickedItem->GetItem())
			return;
		
	if (IsItemAutoMove())
		return;
		
	CNewUIInventoryCtrl* pMyInvenCtrl = g_pMyInventory->GetInventoryCtrl();
	ITEM* pItemObj = pMyInvenCtrl->FindItemAtPt(MouseX, MouseY);
	if (pItemObj)
	{
		if (pItemObj->Type == ITEM_HELPER+20)
			return;

		int nDstIndex = FindEmptySlot(pItemObj);
		if (-1 != nDstIndex)
		{
			SetItemAutoMove(true);
			
			int nSrcIndex
				= pItemObj->y * pMyInvenCtrl->GetNumberOfColumn()
				+ pItemObj->x;
			SendRequestItemToStorage(pItemObj, MAX_EQUIPMENT_INDEX+nSrcIndex, nDstIndex);
			
			::PlayBuffer(SOUND_GET_ITEM01);
		}
	}
}

void CNewUIStorageInventory::SendRequestItemToMyInven(ITEM* pItemObj, int nStorageIndex, int nInvenIndex)
{
	if (!IsStorageLocked() || IsCorrectPassword())
	{
		SendRequestEquipmentItem(REQUEST_EQUIPMENT_STORAGE, nStorageIndex,
			pItemObj, REQUEST_EQUIPMENT_INVENTORY, nInvenIndex);

	}
	else
	{
		SetBackupInvenIndex(nInvenIndex);
		if (!IsItemAutoMove())
			g_pPickedItem->HidePickedItem();

		SEASON3B::CreateMessageBox(
			MSGBOX_LAYOUT_CLASS(SEASON3B::CPasswordKeyPadMsgBoxLayout));
	}
}

void CNewUIStorageInventory::SendRequestItemToStorage(ITEM* pItemObj, int nInvenIndex, int nStorageIndex)
{
	if (::IsStoreBan(pItemObj))
	{
		#ifdef KJH_PBG_ADD_INGAMESHOP_SYSTEM
			// MessageBox
			CMsgBoxIGSCommon* pMsgBox = NULL;
			CreateMessageBox(MSGBOX_LAYOUT_CLASS(CMsgBoxIGSCommonLayout), &pMsgBox);
 			pMsgBox->Initialize(GlobalText[3028], GlobalText[667]);
		#endif // KJH_PBG_ADD_INGAMESHOP_SYSTEM

		g_pChatListBox->AddText("", GlobalText[667], SEASON3B::TYPE_ERROR_MESSAGE);
		SEASON3B::CNewUIInventoryCtrl::BackupPickedItem();

		if (IsItemAutoMove())
			SetItemAutoMove(false);
	}
	else
	{
     	SendRequestEquipmentItem(REQUEST_EQUIPMENT_INVENTORY, nInvenIndex,
			pItemObj, REQUEST_EQUIPMENT_STORAGE, nStorageIndex);
	}
}

bool CNewUIStorageInventory::ProcessBtns()
{
	const bool hasCustomMultiVault =
		Bitmaps[IMAGE_STORAGE_BTN_CHANGE].Width > 0.f &&
		Bitmaps[IMAGE_STORAGE_BTN_LEFT].Width > 0.f;

	if (m_abtn[BTN_INSERT_ZEN].UpdateMouseEvent())
	{
		SEASON3B::CreateMessageBox(
			MSGBOX_LAYOUT_CLASS(SEASON3B::CZenReceiptMsgBoxLayout));
		return true;
	}
	else if (m_abtn[BTN_TAKE_ZEN].UpdateMouseEvent())
	{
		SEASON3B::CreateMessageBox(
			MSGBOX_LAYOUT_CLASS(SEASON3B::CZenPaymentMsgBoxLayout));
		return true;
	}
	else if (hasCustomMultiVault && m_abtn[BTN_CHANGE].UpdateMouseEvent())
	{
		SEASON3B::CreateMessageBox(
			MSGBOX_LAYOUT_CLASS(SEASON3B::CChangeVaultMsgBoxLayout));
		return true;
	}
	else if (hasCustomMultiVault && m_abtn[BTN_BUY].UpdateMouseEvent())
	{
		SendRequestVaultCost();
		//SEASON3B::CNewUICommonMessageBox* pMsgBox;
		//SEASON3B::CreateMessageBox(MSGBOX_LAYOUT_CLASS(SEASON3B::CBuyVaultMsgBoxLayout), &pMsgBox);
		//pMsgBox->AddMsg("Confirma compra de 1 baú adicional?", RGBA(255, 255, 255, 255), SEASON3B::MSGBOX_FONT_NORMAL);
		return true;
	}
	else if (hasCustomMultiVault && m_abtn[BTN_LEFT].UpdateMouseEvent())
	{
		if (CharacterMachine->CurrentWarehouse > 1) {
			g_pNewUISystem->Hide(SEASON3B::INTERFACE_STORAGE);
			PlayBuffer(SOUND_CLICK01);
			SendRequestChangeWare(CharacterMachine->CurrentWarehouse - 1);
		}
		return true;
	}
	else if (hasCustomMultiVault && m_abtn[BTN_RIGHT].UpdateMouseEvent())
	{
		if (CharacterMachine->CurrentWarehouse < CharacterMachine->WarehouseCount) {
			g_pNewUISystem->Hide(SEASON3B::INTERFACE_STORAGE);
			PlayBuffer(SOUND_CLICK01);
			SendRequestChangeWare(CharacterMachine->CurrentWarehouse + 1);
		}
		return true;
	}
	else if (m_abtn[BTN_LOCK].UpdateMouseEvent())
	{
		if (m_bLock)
		{
			SEASON3B::CreateMessageBox(MSGBOX_LAYOUT_CLASS(SEASON3B::CStorageUnlockMsgBoxLayout));
		}
		else
		{
			SEASON3B::CreateMessageBox(MSGBOX_LAYOUT_CLASS(SEASON3B::CStorageLockKeyPadMsgBoxLayout));
		}
		return true;
	}
	else if (SEASON3B::IsPress(VK_LBUTTON) && CheckMouseIn(m_Pos.x+169, m_Pos.y+7, 13, 12))
	{
		g_pNewUISystem->Hide(SEASON3B::INTERFACE_STORAGE);
		return true;
	}

	return false;
}

void CNewUIStorageInventory::SetItemAutoMove(bool bItemAutoMove)
{
	m_bItemAutoMove = bItemAutoMove;

	if (bItemAutoMove)
	{
		m_nBackupMouseX = MouseX;
		m_nBackupMouseY = MouseY;
	}
	else
		m_nBackupMouseX = m_nBackupMouseY = 0;
}

void CNewUIStorageInventory::InitBackupItemInfo()
{
	m_bTakeZen = false;
	m_nBackupTakeZen = 0;
	m_nBackupInvenIndex = -1;
}

void CNewUIStorageInventory::SetBackupTakeZen(int nZen)
{
	m_bTakeZen = true;
	m_nBackupTakeZen = nZen;
}

void CNewUIStorageInventory::SetBackupInvenIndex(int nInvenIndex)
{
	m_bTakeZen = false;
	m_nBackupInvenIndex = nInvenIndex;
}

int CNewUIStorageInventory::FindEmptySlot(ITEM* pItemObj)
{
	if (pItemObj == NULL)
		return -1;

	ITEM_ATTRIBUTE* pItemAttr = &ItemAttribute[pItemObj->Type];

	if(m_pNewInventoryCtrl)
		return m_pNewInventoryCtrl->FindEmptySlot(pItemAttr->Width, pItemAttr->Height);

	return -1;
}

void CNewUIStorageInventory::ProcessToReceiveStorageStatus(BYTE byStatus)
{
	switch (byStatus)
	{
	case 0:
		LockStorage(false);
		SetCorrectPassword(false);
		break;

	case 1:
		LockStorage(true);
		SetCorrectPassword(false);
		break;

	case 10:
		SEASON3B::CreateOkMessageBox(GlobalText[440]);
		SEASON3B::CNewUIInventoryCtrl::BackupPickedItem();
		ProcessStorageItemAutoMoveFailure();
		break;

	case 11:
		SEASON3B::CreateOkMessageBox(GlobalText[441]);
		break;

	case 12:
		if (IsStorageLocked() && !IsCorrectPassword())
		{
			if (m_bTakeZen)
			{
				SendRequestStorageGold(1, GetBackupTakeZen());
				InitBackupItemInfo();
			}
			else
			{
				ITEM* pItemObj;
				int nStorageIndex;

				if (IsItemAutoMove())
				{
					pItemObj = m_pNewInventoryCtrl->FindItemAtPt(
						m_nBackupMouseX, m_nBackupMouseY);
					nStorageIndex
						= pItemObj->y * m_pNewInventoryCtrl->GetNumberOfColumn()
							+ pItemObj->x;
				}
				else
				{
					nStorageIndex = g_pPickedItem->GetSourceLinealPos();
					pItemObj = g_pPickedItem->GetItem();
				}

				SendRequestEquipmentItem(
					REQUEST_EQUIPMENT_STORAGE, nStorageIndex,
					pItemObj, REQUEST_EQUIPMENT_INVENTORY, GetBackupInvenIndex());

				InitBackupItemInfo();
			}
		}
		LockStorage(true);
		SetCorrectPassword(true);
		break;

	case 13:
		SEASON3B::CreateOkMessageBox(GlobalText[401]);
		break;
	}
}

void CNewUIStorageInventory::ProcessToReceiveStorageItems(int nIndex, BYTE* pbyItemPacket)
{
	SEASON3B::CNewUIInventoryCtrl::DeletePickedItem();

	if (nIndex >= 0 && nIndex < (m_pNewInventoryCtrl->GetNumberOfColumn()
		* m_pNewInventoryCtrl->GetNumberOfRow()))
	{
		if (IsItemAutoMove())
		{
			CNewUIInventoryCtrl* pMyInvenCtrl = g_pMyInventory->GetInventoryCtrl();
			ITEM* pItemObj = pMyInvenCtrl->FindItemAtPt(m_nBackupMouseX, m_nBackupMouseY);
			g_pMyInventory->GetInventoryCtrl()->RemoveItem(pItemObj);

			SetItemAutoMove(false);
		}

		InsertItem(nIndex, pbyItemPacket);
	}
}

void CNewUIStorageInventory::ProcessStorageItemAutoMoveSuccess()
{
	if (!IsVisible())
		return;

	if (IsItemAutoMove())
	{
		ITEM* pItemObj = m_pNewInventoryCtrl->FindItemAtPt(m_nBackupMouseX, m_nBackupMouseY);
		m_pNewInventoryCtrl->RemoveItem(pItemObj);

		SetItemAutoMove(false);
	}
}

void CNewUIStorageInventory::ProcessStorageItemAutoMoveFailure()
{
	if (!IsVisible())
		return;

	InitBackupItemInfo();
	SetItemAutoMove(false);
}

int SEASON3B::CNewUIStorageInventory::GetPointedItemIndex()
{
	return m_pNewInventoryCtrl->GetPointedSquareIndex();
}
