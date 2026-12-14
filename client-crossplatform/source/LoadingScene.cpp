//*****************************************************************************
// File: LoadingScene.cpp
//*****************************************************************************

#include "stdafx.h"
#include "LoadingScene.h"

#include "Input.h"

CLoadingScene::CLoadingScene()
{

}

CLoadingScene::~CLoadingScene()
{

}

void CLoadingScene::Create()
{
	CInput rInput = CInput::Instance();
	float fScaleX = (float)rInput.GetScreenWidth() / 800.0f;
	float fScaleY = (float)rInput.GetScreenHeight() / 600.0f;

	// Single full-screen All Seasons artwork (TASK-026) instead of the legacy
	// 4-quadrant composition; loaded as BITMAP_TITLE+20 in WebzenScene().
	m_asprBack[0].Create(800, 600, BITMAP_TITLE+20, 0, NULL, 0, 0, false,
		SPR_SIZING_DATUMS_LT, fScaleX, fScaleY);
	m_asprBack[0].Show(true);
	for (int i = 1; i < LDS_BACK_MAX; ++i)
	{
		m_asprBack[i].Show(false);
	}
}

void CLoadingScene::Release()
{
	for (int i = 0; i < LDS_BACK_MAX; ++i)
		m_asprBack[i].Release();
}

void CLoadingScene::Render()
{
	m_asprBack[0].Render();
}