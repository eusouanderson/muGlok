// CharacterManager.cpp: implementation of the CCharacterManager class.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "CharacterManager.h"
#include "CSItemOption.h"
#include "GlobalText.h"
#include "SkillManager.h"
//#include "CameraMove.h"
//#include "CDirection.h"
//#include "GMBattleCastle.h"
//#include "GMHellas.h"
//#include "GM_Kanturu_3rd.h"
//#include "DSPlaySound.h"
//#include "GlobalBitmap.h"
//#include "GM_Kanturu_2nd.h"
//#include "GM3rdChangeUp.h"
//#include "GMCryWolf1st.h"
//#include "GMDoppelGanger2.h"
//#include "LoadData.h"
//#include "NewUISystem.h"
//#include "PersonalShopTitleImp.h"
//#include "ZzzBMD.h"
#include "ZzzInfomation.h"
//#include "ZzzEffect.h"
//#include "ZzzLodTerrain.h"
//#include "ZzzObject.h"
//#include "ZzzOpenData.h"
//#include "ZzzTexture.h"
//#include "w_CursedTemple.h"
//#include "WSclient.h"
#include "./Utilities/Log/ErrorReport.h"
#include "CustomBow.h"
#include "CustomWing.h"
#include "ZzzCharacter.h"

CCharacterManager gCharacterManager;

CCharacterManager::CCharacterManager() // OK
{
}

CCharacterManager::~CCharacterManager() // OK
{
}

int CCharacterManager::GetCharacterIndex(CHARACTER* pChar)
{
	return (int)(((intptr_t)pChar - (intptr_t)&CharactersClient[0]) / sizeof(CHARACTER));
}

BYTE CCharacterManager::ChangeServerClassTypeToClientClassType(const BYTE byServerClassType, const BYTE byExtendedPreviewByte)
{
#ifdef MUGLOK_EXTENDED_CLASSES_16
	return muglok::classes16::DecodeServerClassTypeToClient16(byServerClassType, byExtendedPreviewByte);
#else
	(void)byExtendedPreviewByte;
	BYTE byClass = (((byServerClassType >> 4) & 0x01) << 3) | (byServerClassType >> 5) | (((byServerClassType >> 3 ) & 0x01) << 4);	
	return byClass;
#endif
}

BYTE CCharacterManager::GetCharacterClass(const BYTE byClass)
{
	BYTE byCharacterClass = 0;
#ifdef MUGLOK_EXTENDED_CLASSES_16
	BYTE byFirstClass = static_cast<BYTE>(muglok::classes16::GetBaseClass16(byClass));
	BYTE bySecondClass = muglok::classes16::IsSecondClass16(byClass) ? 1 : 0;
	BYTE byThirdClass = muglok::classes16::IsThirdClass16(byClass) ? 1 : 0;
#else
	BYTE byFirstClass = byClass & 0x7;
	BYTE bySecondClass = (byClass >> 3) & 0x01;
	BYTE byThirdClass = (byClass >> 4) & 0x01;
#endif

	switch(byFirstClass)
	{
	case 0:
		{
			if(byThirdClass)
			{
				byCharacterClass = CLASS_GRANDMASTER;
			}
			else if(bySecondClass)
			{
				byCharacterClass = CLASS_SOULMASTER;
			}
			else
			{
				byCharacterClass = CLASS_WIZARD;
			}
		}
		
		break;
	case 1:
		{
			if(byThirdClass)
			{
				byCharacterClass = CLASS_BLADEMASTER;
			}
			else if(bySecondClass)
			{
				byCharacterClass = CLASS_BLADEKNIGHT;
			}
			else
			{
				byCharacterClass = CLASS_KNIGHT;
			}
		}
		break;
	case 2:	
		{
			if(byThirdClass)
			{
				byCharacterClass = CLASS_HIGHELF;
			}
			else if(bySecondClass)
			{
				byCharacterClass = CLASS_MUSEELF;
			}
			else
			{
				byCharacterClass = CLASS_ELF;
			}
		}
		break;
	case 3:	
		{
			if(byThirdClass)
			{
				byCharacterClass = CLASS_DUELMASTER;
			}
			else
			{
				byCharacterClass = CLASS_DARK;
			}
		}
		break;
	case 4:	
		{
			if(byThirdClass)
			{
				byCharacterClass = CLASS_LORDEMPEROR;
			}
			else
			{
				byCharacterClass = CLASS_DARK_LORD;
			}
		}
		break;
	case 5:	
		{
			if (byThirdClass)
				byCharacterClass = CLASS_DIMENSIONMASTER;
			else if (bySecondClass)
				byCharacterClass = CLASS_BLOODYSUMMONER;
			else
				byCharacterClass = CLASS_SUMMONER;
		}
		break;
#ifdef PBG_ADD_NEWCHAR_MONK
	case 6:
		{
			if(byThirdClass)
			{
				byCharacterClass = CLASS_TEMPLENIGHT;
			}
			else
			{
				byCharacterClass = CLASS_RAGEFIGHTER;
			}
		}
		break;
#endif //PBG_ADD_NEWCHAR_MONK
#ifdef MUGLOK_ADD_GROWLANCER
	case 7:
		{
			if(byThirdClass)
			{
				byCharacterClass = CLASS_MIRAGELANCER;
			}
			else
			{
				byCharacterClass = CLASS_GROWLANCER;
			}
		}
		break;
#endif //MUGLOK_ADD_GROWLANCER
#ifdef MUGLOK_EXTENDED_CLASSES_16
	case 8:
		{
			byCharacterClass = byThirdClass ? CLASS_GRANDRUNEMASTER : CLASS_RUNEWIZARD;
		}
		break;
	default:
		{
			byCharacterClass = byThirdClass ? static_cast<BYTE>(0x20 | byFirstClass) : byFirstClass;
		}
		break;
#endif //MUGLOK_EXTENDED_CLASSES_16
	}

	return byCharacterClass;
}

bool CCharacterManager::IsSecondClass(const BYTE byClass)
{
#ifdef MUGLOK_EXTENDED_CLASSES_16
	return muglok::classes16::IsSecondClass16(byClass);
#else
	return (((signed int)byClass >> 3) & 1) != 0;;
#endif
}

bool CCharacterManager::IsThirdClass(const BYTE byClass)
{
#ifdef MUGLOK_EXTENDED_CLASSES_16
	return muglok::classes16::IsThirdClass16(byClass);
#else
	return (((signed int)byClass >> 4) & 1) != 0;;
#endif
}

bool CCharacterManager::IsMasterLevel(const BYTE byClass)
{
	if (CharacterAttribute->Level >= 401 && this->IsThirdClass(byClass) == true)
	{
		return true;
	}
	else
	{
		return false;
	}
}

bool CCharacterManager::IsMasterLevelExpCheck(const BYTE byClass)
{
	if (CharacterAttribute->Level >= 401 && this->IsThirdClass(byClass) == true)
	{
		return true;
	}
	else
	{
		return false;
	}
}

const char* CCharacterManager::GetCharacterClassText(const BYTE byClass)
{
	BYTE byCharacterClass = this->GetCharacterClass(byClass);

	if(byCharacterClass == CLASS_WIZARD)
	{
		return GlobalText[20];
	}
	else if(byCharacterClass == CLASS_SOULMASTER)
	{
		return GlobalText[25];
	}
	else if(byCharacterClass == CLASS_GRANDMASTER)
	{
		return GlobalText[1669];
	}
	else if(byCharacterClass == CLASS_KNIGHT)
	{
		return GlobalText[21];
	}
	else if(byCharacterClass == CLASS_BLADEKNIGHT)
	{
		return GlobalText[26];
	}
	else if(byCharacterClass == CLASS_BLADEMASTER)
	{
		return GlobalText[1668];
	}
	else if(byCharacterClass == CLASS_ELF)
	{
		return GlobalText[22];
	}
	else if(byCharacterClass == CLASS_MUSEELF)
	{
		return GlobalText[27];
	}
	else if(byCharacterClass == CLASS_HIGHELF)
	{
		return GlobalText[1670];
	}
	else if(byCharacterClass == CLASS_DARK)
	{
		return GlobalText[23];
	}
	else if(byCharacterClass == CLASS_DUELMASTER)
	{
		return GlobalText[1671];
	}
	else if(byCharacterClass == CLASS_DARK_LORD)
	{
		return GlobalText[24];
	}
	else if(byCharacterClass == CLASS_LORDEMPEROR)
	{
		return GlobalText[1672];
	}
	else if (byCharacterClass == CLASS_SUMMONER)
		return GlobalText[1687];
	else if (byCharacterClass == CLASS_BLOODYSUMMONER)
		return GlobalText[1688];
	else if (byCharacterClass == CLASS_DIMENSIONMASTER)
		return GlobalText[1689];
#ifdef PBG_ADD_NEWCHAR_MONK
	else if(byCharacterClass == CLASS_RAGEFIGHTER)
		return GlobalText[3150];	// 3150 "������������"
	else if(byCharacterClass == CLASS_TEMPLENIGHT)
		return GlobalText[3151];	// 3151 "���ó���Ʈ"
#endif //PBG_ADD_NEWCHAR_MONK
#ifdef MUGLOK_ADD_GROWLANCER
	else if(byCharacterClass == CLASS_GROWLANCER)
		return "Grow Lancer";
	else if(byCharacterClass == CLASS_MIRAGELANCER)
		return "Mirage Lancer";
#endif //MUGLOK_ADD_GROWLANCER
#ifdef MUGLOK_EXTENDED_CLASSES_16
	else if(byCharacterClass == CLASS_RUNEWIZARD)
		return "Rune Wizard";
	else if(byCharacterClass == CLASS_GRANDRUNEMASTER)
		return "Grand Rune Master";
	else if(byCharacterClass == CLASS_SLAYER)
		return "Slayer";
	else if(byCharacterClass == CLASS_MASTERSLAYER)
		return "Master Slayer";
	else if(byCharacterClass == CLASS_GUNCRUSHER)
		return "Gun Crusher";
	else if(byCharacterClass == CLASS_MASTERGUNCRUSHER)
		return "Master Gun Crusher";
	else if(byCharacterClass == CLASS_WHITEWIZARD)
		return "White Wizard";
	else if(byCharacterClass == CLASS_MASTERWHITEWIZARD)
		return "Master White Wizard";
	else if(byCharacterClass == CLASS_MAGE_LEMURIA)
		return "Mage";
	else if(byCharacterClass == CLASS_MASTERMAGE)
		return "Master Mage";
	else if(byCharacterClass == CLASS_ILLUSIONKNIGHT)
		return "Illusion Knight";
	else if(byCharacterClass == CLASS_MASTERILLUSIONKNIGHT)
		return "Master Illusion Knight";
	else if(byCharacterClass == CLASS_ALCHEMIST)
		return "Alchemist";
	else if(byCharacterClass == CLASS_MASTERALCHEMIST)
		return "Master Alchemist";
	else if(byCharacterClass == CLASS_CRUSADER)
		return "Crusader";
	else if(byCharacterClass == CLASS_MASTERCRUSADER)
		return "Master Crusader";
#endif //MUGLOK_EXTENDED_CLASSES_16
	return GlobalText[2305];
}

BYTE CCharacterManager::GetSkinModelIndex(const BYTE byClass)
{
#ifdef MUGLOK_EXTENDED_CLASSES_16
	return muglok::classes16::GetSkinModelIndex16(byClass, MAX_CLASS);
#else
	BYTE bySkinIndex = 0;
	BYTE byFirstClass = byClass & 0x7;
	BYTE bySecondClass = (byClass >> 3) & 0x01;
	BYTE byThirdClass = (byClass >> 4) & 0x01;

	if (byFirstClass == CLASS_WIZARD || byFirstClass == CLASS_KNIGHT || byFirstClass == CLASS_ELF || byFirstClass == CLASS_SUMMONER)
	{
		bySkinIndex = byFirstClass + (bySecondClass + byThirdClass) * MAX_CLASS;
	}
	else
	{
		bySkinIndex = byFirstClass + (byThirdClass * 2) * MAX_CLASS;
	}

	return bySkinIndex;
#endif
}

BYTE CCharacterManager::GetStepClass(const BYTE byClass)
{
	if(IsThirdClass(byClass))
	{
		return 3;
	}
	else if(this->IsSecondClass(byClass) == true && this->IsThirdClass(byClass) == false)
	{
		return 2;
	}
	else
	{
		return 1;
	}
}

int CCharacterManager::GetEquipedBowType(CHARACTER *pChar)
{
	if ((pChar->Weapon[1].Type != MODEL_BOW + 7) && ((pChar->Weapon[1].Type >= MODEL_BOW) && (pChar->Weapon[1].Type < MODEL_BOW + MAX_ITEM_INDEX)) || gCustomBow.CheckIsBow(pChar->Weapon[1].Type) == 1)
	{
		return BOWTYPE_BOW;
	}
	else if ((pChar->Weapon[0].Type != MODEL_BOW + 15) && ((pChar->Weapon[0].Type >= MODEL_BOW + 8) && (pChar->Weapon[0].Type < MODEL_BOW + MAX_ITEM_INDEX)) || gCustomBow.CheckIsCrossBow(pChar->Weapon[0].Type) == 1)
	{
		return BOWTYPE_CROSSBOW;
	}
	return BOWTYPE_NONE;
}

int CCharacterManager::GetEquipedBowType( )
{
	if ((CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT].Type != ITEM_BOW + 7) && ((CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT].Type >= ITEM_BOW) && (CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT].Type < ITEM_BOW + MAX_ITEM_INDEX)) || gCustomBow.CheckIsBow(CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT].Type) == 1)
	{
		return BOWTYPE_BOW;
	}
	else if ((CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT].Type != ITEM_BOW + 15) && ((CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT].Type >= ITEM_BOW + 8) && (CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT].Type < ITEM_BOW + MAX_ITEM_INDEX)) || gCustomBow.CheckIsCrossBow(CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT].Type) == 1)
	{
		return BOWTYPE_CROSSBOW;
	}
	return BOWTYPE_NONE;
}

int CCharacterManager::GetEquipedBowType(ITEM* pItem)
{	
	if (((pItem->Type >= ITEM_BOW) && (pItem->Type <= ITEM_BOW + 6)) || (pItem->Type == ITEM_BOW + 17) || ((pItem->Type >= ITEM_BOW + 20) && (pItem->Type <= ITEM_BOW + 23)) || (pItem->Type == ITEM_BOW + 24) || gCustomBow.CheckIsBow(pItem->Type) == 1)
	{
		return BOWTYPE_BOW;
	}

	else if (((pItem->Type >= ITEM_BOW + 8) && (pItem->Type <= ITEM_BOW + 14)) || (pItem->Type == ITEM_BOW + 16) || ((pItem->Type >= ITEM_BOW + 18) && (pItem->Type <= ITEM_BOW + 19)) || gCustomBow.CheckIsCrossBow(pItem->Type) == 1)
	{
		return BOWTYPE_CROSSBOW;
	}
	return BOWTYPE_NONE;
}

int CCharacterManager::GetEquipedBowType_Skill()
{
#ifdef MUGLOK_EXTENDED_CLASSES_16
	if (GetBaseClass(CharacterMachine->Character.Class) == CLASS_GUNCRUSHER)
	{
		return GetEquipedBowType();
	}
#endif // MUGLOK_EXTENDED_CLASSES_16
	if( (CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT].Type != ITEM_BOW+7) && ((CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT].Type >= ITEM_BOW) && (CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT].Type < ITEM_BOW+MAX_ITEM_INDEX)))
	{
		if(CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT].Type == ITEM_BOW+15)
			return BOWTYPE_BOW;
	}
	else if( (CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT].Type != ITEM_BOW+15) && ((CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT].Type >= ITEM_BOW+8) && (CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT].Type < ITEM_BOW+MAX_ITEM_INDEX)))
	{
		if(CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT].Type == ITEM_BOW+7)
			return BOWTYPE_CROSSBOW;
	}
	return BOWTYPE_NONE;
}

bool CCharacterManager::IsEquipedWing()
{
	ITEM* pEquippedItem = &CharacterMachine->Equipment[EQUIPMENT_WING];

	if( (pEquippedItem->Type >= ITEM_WING && pEquippedItem->Type <= ITEM_WING+6) 
		|| (pEquippedItem->Type >= ITEM_WING+36 && pEquippedItem->Type <= ITEM_WING+43)
		|| (pEquippedItem->Type == ITEM_HELPER+30)
		|| ( ITEM_WING+130 <= pEquippedItem->Type && pEquippedItem->Type <= ITEM_WING+134 )
		|| (gCustomWing.CheckCustomWingByItem(pEquippedItem->Type)))
	{
		return true;
	}

	return false;
}

void CCharacterManager::GetMagicSkillDamage( int iType, int *piMinDamage, int *piMaxDamage)
{
	if (AT_SKILL_SUMMON_EXPLOSION <= iType && iType <= AT_SKILL_SUMMON_REQUIEM)
	{
		*piMinDamage = CharacterMachine->Character.MagicDamageMin;
		*piMaxDamage = CharacterMachine->Character.MagicDamageMax;
		return;
	}

	SKILL_ATTRIBUTE *p = &SkillAttribute[iType];
	
    int Damage = p->Damage;

	*piMinDamage = CharacterMachine->Character.MagicDamageMin+Damage;
	*piMaxDamage = CharacterMachine->Character.MagicDamageMax+Damage+Damage/2;

	Damage = 0;
	g_csItemOption.PlusSpecial ( (DWORD*)&Damage,  AT_SET_OPTION_IMPROVE_MAGIC_POWER );
	if(Damage != 0)
	{
		float fratio = 1.f + (float)Damage/100.f;
		*piMinDamage *= fratio;
		*piMaxDamage *= fratio;
	}

    Damage = 0;
    g_csItemOption.ClearListOnOff();
    g_csItemOption.PlusMastery ( &Damage, p->MasteryType );
    g_csItemOption.PlusSpecial ( (DWORD*)&Damage,  AT_SET_OPTION_IMPROVE_SKILL_ATTACK );
    *piMinDamage += Damage;
    *piMaxDamage += Damage;
}

void CCharacterManager::GetCurseSkillDamage(int iType, int *piMinDamage, int *piMaxDamage)
{
	BYTE baseClass = gCharacterManager.GetBaseClass(CharacterMachine->Character.Class);
	if (CLASS_SUMMONER != baseClass
#ifdef MUGLOK_EXTENDED_CLASSES_16
		&& CLASS_ALCHEMIST != baseClass
#endif // MUGLOK_EXTENDED_CLASSES_16
		)
		return;

	if (AT_SKILL_SUMMON_EXPLOSION <= iType && iType <= AT_SKILL_SUMMON_REQUIEM)
	{
		SKILL_ATTRIBUTE *p = &SkillAttribute[iType];
		*piMinDamage = CharacterMachine->Character.CurseDamageMin+p->Damage;
		*piMaxDamage = CharacterMachine->Character.CurseDamageMax+p->Damage+p->Damage/2;
	}
	else
	{
		*piMinDamage = CharacterMachine->Character.CurseDamageMin;
		*piMaxDamage = CharacterMachine->Character.CurseDamageMax;
	}
}

void CCharacterManager::GetSkillDamage( int iType, int *piMinDamage, int *piMaxDamage)
{

	SKILL_ATTRIBUTE *p = &SkillAttribute[iType];
	
    int Damage = p->Damage;

	*piMinDamage = Damage;
	*piMaxDamage = Damage+Damage/2;

    Damage = 0;
    g_csItemOption.ClearListOnOff();
    g_csItemOption.PlusMastery ( &Damage, p->MasteryType );
    g_csItemOption.PlusSpecial ( (DWORD*)&Damage,  AT_SET_OPTION_IMPROVE_SKILL_ATTACK );
    *piMinDamage += Damage;
    *piMaxDamage += Damage;
}

