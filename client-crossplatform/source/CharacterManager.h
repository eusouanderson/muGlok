// CharacterManager.h: interface for the CCharacterManager class.
//////////////////////////////////////////////////////////////////////
#pragma once


#include "Platform/Class16Codec.h"

class CCharacterManager
{
public:
	CCharacterManager();
	virtual ~CCharacterManager();
	BYTE ChangeServerClassTypeToClientClassType(const BYTE byServerClassType, const BYTE byExtendedPreviewByte = 0);
	int GetCharacterIndex(CHARACTER* pChar);
	BYTE GetCharacterClass(const BYTE byClass);
	bool IsSecondClass(const BYTE byClass);
	bool IsThirdClass(const BYTE byClass);
	bool IsMasterLevel(const BYTE byClass);
	bool IsMasterLevelExpCheck(const BYTE byClass);
	const char* GetCharacterClassText(const BYTE byClass);
#ifdef MUGLOK_EXTENDED_CLASSES_16
	int GetBaseClass( int iClass)	{ return muglok::classes16::GetBaseClass16(iClass); }
	int IsFemale(int iClass) {
		const int base = this->GetBaseClass(iClass);
		return (base == CLASS_ELF || base == CLASS_SUMMONER || base == CLASS_GROWLANCER || base == CLASS_RUNEWIZARD || base == CLASS_SLAYER || base == CLASS_MAGE_LEMURIA || base == CLASS_ALCHEMIST);
	}
#else
	int GetBaseClass( int iClass)	{ return ( 0x7 & iClass); }
	int IsFemale(int iClass) { return (this->GetBaseClass(iClass) == CLASS_ELF || this->GetBaseClass(iClass) == CLASS_SUMMONER); }
#endif
	BYTE GetSkinModelIndex(const BYTE byClass);
	BYTE GetStepClass(const BYTE byClass);
	int GetEquipedBowType(CHARACTER *pChar);
	int GetEquipedBowType();
	int GetEquipedBowType(ITEM* pItem);
	int GetEquipedBowType_Skill( );
	bool IsEquipedWing();
	void GetMagicSkillDamage( int iType, int *piMinDamage, int *piMaxDamage);
	void GetCurseSkillDamage(int iType, int *piMinDamage, int *piMaxDamage);
    void GetSkillDamage( int iType, int *piMinDamage, int *piMaxDamage);
public:

};

extern CCharacterManager gCharacterManager;
