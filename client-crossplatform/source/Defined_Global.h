
#ifdef _DEBUG
	#define KWAK_FIX_ALT_KEYDOWN_MENU_BLOCK
#endif // _DEBUG

// Rage Fighter (monk) base class enabled on the Windows client so it appears
// on the character creation screen (MAX_CLASS=7). Android stays at 6 classes
// until its creation UI is ported and tested. The ITEM/SKILL companion defines
// provide the monk model/action/skill enum blocks MonkSystem.cpp needs.
#if defined(_WIN32)
	#define PBG_ADD_NEWCHAR_MONK
	#define PBG_ADD_NEWCHAR_MONK_ITEM
	#define PBG_ADD_NEWCHAR_MONK_SKILL
	#define MUGLOK_ADD_GROWLANCER
	#define MUGLOK_EXTENDED_CLASSES_16
	#define MUGLOK_ACTIVE_CLASS_COUNT 16
#endif

//#define NEW_PROTOCOL_SYSTEM

#define PJH_NEW_SERVER_SELECT_MAP
//#define NEW_MUHELPER_ON
#if !defined(__ANDROID__)
#define CONSOLE
#endif

#define ASG_ADD_GENS_SYSTEM
#ifdef ASG_ADD_GENS_SYSTEM
	#define ASG_ADD_INFLUENCE_GROUND_EFFECT
	#define ASG_ADD_GENS_MARK
	#define PBG_MOD_STRIFE_GENSMARKRENDER
	#define PBG_ADD_GENSRANKING
#endif	// ASG_ADD_GENS_SYSTEM

#define KJH_PBG_ADD_INGAMESHOP_SYSTEM
#ifdef KJH_PBG_ADD_INGAMESHOP_SYSTEM
	#define PBG_ADD_INGAMESHOP_UI_MAINFRAME
	#define PBG_ADD_INGAMESHOP_UI_ITEMSHOP
	#define PBG_ADD_NAMETOPMSGBOX
	#define KJH_ADD_INGAMESHOP_UI_SYSTEM
	#define KJH_ADD_PERIOD_ITEM_SYSTEM
	#define PBG_ADD_INGAMESHOPMSGBOX
	#define PBG_ADD_ITEMRESIZE
	#define KJH_MOD_SHOP_SCRIPT_DOWNLOAD
	//^#define PBG_ADD_CHARACTERSLOT
	#define PBG_ADD_CHARACTERCARD
	//^#define LDK_ADD_INGAMESHOP_LIMIT_MOVE_WINDOW
#endif //KJH_PBG_ADD_INGAMESHOP_SYSTEM

#define PJH_ADD_PANDA_PET
#define PJH_ADD_PANDA_CHANGERING

#define ENABLE_FULLSCREEN





