#pragma once

#include <cstdint>
#include <cstddef>

namespace platform
{
namespace legacy_tree
{
	static constexpr uint8_t kHeadCode = 0xF3;
	static constexpr uint8_t kSubCodeSync = 0xE3;
	static constexpr uint8_t kSubCodeUpgrade = 0xE4;
	static constexpr uint8_t kSubCodeBossReward = 0xE5;
	static constexpr uint8_t kSubCodeReset = 0xE6;
	static constexpr uint8_t kCatalogVersion = 1;

	static constexpr int kBranchCount = 6;
	static constexpr int kNodeCount = 30;
	static constexpr int kBossCount = 14;
	static constexpr int kBaseResetZen = 1000000;
	static constexpr int kMaxResetZen = 10000000;

	enum class LegacyBranch : uint8_t
	{
		Strength = 0,
		Protection = 1,
		Energy = 2,
		Agility = 3,
		Vitality = 4,
		Mastery = 5
	};

	enum class LegacyUpgradeResult : uint8_t
	{
		Ok = 0,
		InsufficientPoints = 1,
		MaxRankReached = 2,
		PrerequisiteNotMet = 3,
		InvalidNode = 4,
		RankMismatch = 5,
		RateLimited = 6,
		ClassRestricted = 7,
		InvalidState = 8
	};

	enum class LegacyNodeVisualState : uint8_t
	{
		Locked = 0,
		Available = 1,
		Invested = 2,
		Maxed = 3
	};

	struct LegacyBranchStyle
	{
		const char* name;
		float r;
		float g;
		float b;
	};

	static constexpr LegacyBranchStyle kBranchStyles[kBranchCount] = {
		{ "Forca",    0.88f, 0.26f, 0.26f }, // Ruby
		{ "Protecao", 0.88f, 0.66f, 0.28f }, // Amber
		{ "Energia",  0.26f, 0.58f, 0.96f }, // Sapphire
		{ "Agilid.",  0.20f, 0.82f, 0.50f }, // Emerald
		{ "Vitalid.", 0.30f, 0.86f, 0.72f }, // Jade
		{ "Maestria", 0.96f, 0.80f, 0.36f }  // Antique Gold
	};

	struct LegacyBossDef
	{
		uint16_t boss_key;
		uint16_t map_id;
		const char* name;
		const char* map_name;
		uint8_t reward_points;
		uint8_t tier;
	};

	static constexpr LegacyBossDef kBossCatalog[kBossCount] = {
		{ 101, 2,  "Ice Queen",    "Devias",         1, 1 },
		{ 102, 1,  "Gorgon",       "Dungeon",        1, 1 },
		{ 103, 0,  "Red Dragon",   "Lorencia",       1, 1 },
		{ 104, 0,  "White Wizard", "Lorencia",       1, 1 },
		{ 201, 4,  "Balrog",       "Lost Tower",     1, 2 },
		{ 202, 7,  "Hydra",        "Atlans",         1, 2 },
		{ 301, 8,  "Zaikan",       "Tarkan",         2, 3 },
		{ 302, 33, "Hell Maine",   "Aida",           2, 3 },
		{ 303, 10, "Dark Phoenix", "Icarus",         2, 3 },
		{ 401, 31, "Erohim",       "Land of Trials", 2, 4 },
		{ 402, 34, "Balgass",      "Crywolf",        2, 4 },
		{ 403, 39, "Nightmare",    "Kanturu Event",  2, 4 },
		{ 501, 58, "Selupan",      "Raklion",        3, 5 },
		{ 502, 36, "Kundun",       "Kalima 7",       3, 5 }
	};

	struct LegacyNodeDef
	{
		uint16_t node_id;
		LegacyBranch branch;
		uint8_t tier;
		const char* name;
		const char* effect_fmt; // printf format taking float value
		float value_per_rank;
		bool is_multiplicative_pct;
		uint16_t prereq_a;
		uint8_t prereq_rank_a;
		uint16_t prereq_b;
		uint8_t prereq_rank_b;
		uint8_t max_rank;
		uint8_t cost_per_rank;
	};

	static constexpr LegacyNodeDef kNodeCatalog[kNodeCount] = {
		// Strength
		{ 101, LegacyBranch::Strength, 1, "Lamina do Legado",     "+%.0f Dano Fisico Base",    12.0f, false, 0,   0, 0,   0, 3, 1 },
		{ 102, LegacyBranch::Strength, 1, "Vigor Bruto",          "+%.0f Forca Total",         15.0f, false, 0,   0, 0,   0, 3, 1 },
		{ 103, LegacyBranch::Strength, 2, "Impacto Implacavel",   "+%.0f Dano Critico",        18.0f, false, 101, 2, 0,   0, 3, 1 },
		{ 104, LegacyBranch::Strength, 2, "Ruptura de Armadura",  "+%.1f%% Ignorar Defesa",    0.8f,  false, 102, 2, 0,   0, 3, 1 },
		{ 105, LegacyBranch::Strength, 3, "Soberania Belica",     "+%.1f%% Dano de Ataque",    2.5f,  false, 103, 2, 104, 2, 2, 2 },
		// Protection
		{ 201, LegacyBranch::Protection, 1, "Couraca Antiga",       "+%.0f Defesa Final",       16.0f, false, 0,   0, 0,   0, 3, 1 },
		{ 202, LegacyBranch::Protection, 1, "Postura Firme",        "+%.0f Taxa Defesa PvM",    40.0f, false, 0,   0, 0,   0, 3, 1 },
		{ 203, LegacyBranch::Protection, 2, "Bastiao de Obsidiana", "+%.1f%% Reducao de Dano",   1.0f, false, 201, 2, 0,   0, 3, 1 },
		{ 204, LegacyBranch::Protection, 2, "Egide Eterea",         "+%.0f SD Maximo",         150.0f, false, 202, 2, 0,   0, 3, 1 },
		{ 205, LegacyBranch::Protection, 3, "Inabalavel",           "-%.1f%% Dano Recebido",     1.5f, true,  203, 2, 204, 2, 2, 2 },
		// Energy
		{ 301, LegacyBranch::Energy, 1, "Foco Arcano",            "+%.0f Dano Magico/Curse",    12.0f, false, 0,   0, 0,   0, 3, 1 },
		{ 302, LegacyBranch::Energy, 1, "Fonte de Mana",          "+%.0f Mana / Energia",      120.0f, false, 0,   0, 0,   0, 3, 1 },
		{ 303, LegacyBranch::Energy, 2, "Canalizacao Eficiente",  "-%.1f%% Custo de Mana",       3.0f, false, 301, 2, 0,   0, 3, 1 },
		{ 304, LegacyBranch::Energy, 2, "Fluxo Perpetuo",         "+%.1f%% Regen. Mana",         2.0f, false, 302, 2, 0,   0, 3, 1 },
		{ 305, LegacyBranch::Energy, 3, "Ressoador Supremo",      "+%.1f%% Dano Mag./Curse",     2.5f, false, 303, 2, 304, 2, 2, 2 },
		// Agility
		{ 401, LegacyBranch::Agility, 1, "Reflexos Afiados",      "+%.0f Vel. de Ataque",        4.0f, false, 0,   0, 0,   0, 3, 1 },
		{ 402, LegacyBranch::Agility, 1, "Mira Precisa",          "+%.0f Taxa Ataque PvM",      45.0f, false, 0,   0, 0,   0, 3, 1 },
		{ 403, LegacyBranch::Agility, 2, "Passo Leve",            "+%.0f Agilidade Total",      15.0f, false, 401, 2, 0,   0, 3, 1 },
		{ 404, LegacyBranch::Agility, 2, "Golpe Oportuno",        "+%.1f%% Chance Critico",      1.2f, false, 402, 2, 0,   0, 3, 1 },
		{ 405, LegacyBranch::Agility, 3, "Eco Duplo",             "+%.1f%% Dano Duplo",          1.2f, false, 403, 2, 404, 2, 2, 2 },
		// Vitality
		{ 501, LegacyBranch::Vitality, 1, "Sangue Ancestral",     "+%.0f HP Maximo",           140.0f, false, 0,   0, 0,   0, 3, 1 },
		{ 502, LegacyBranch::Vitality, 1, "Constituicao Rija",    "+%.0f Vitalidade Total",     15.0f, false, 0,   0, 0,   0, 3, 1 },
		{ 503, LegacyBranch::Vitality, 2, "Regeneracao Natural",  "+%.1f%% Regen. de HP",        1.5f, false, 501, 2, 0,   0, 3, 1 },
		{ 504, LegacyBranch::Vitality, 2, "Vigor de Combate",     "+%.0f HP por Abate",         25.0f, false, 502, 2, 0,   0, 3, 1 },
		{ 505, LegacyBranch::Vitality, 3, "Sopro Imortal",        "+%.1f%% HP Maximo (Mult)",    3.0f, true,  503, 2, 504, 2, 2, 2 },
		// Mastery
		{ 601, LegacyBranch::Mastery, 1, "Poder de Tecnica",      "+%.0f Dano de Skill",        15.0f, false, 0,   0, 0,   0, 3, 1 },
		{ 602, LegacyBranch::Mastery, 1, "Sabedoria de Caca",     "+%.1f%% EXP Bonus",           4.0f, false, 0,   0, 0,   0, 3, 1 },
		{ 603, LegacyBranch::Mastery, 2, "Golpe Excelente",       "+%.1f%% Chance Exc.",         1.0f, false, 601, 2, 0,   0, 3, 1 },
		{ 604, LegacyBranch::Mastery, 2, "Olhar do Cacador",      "+%.1f%% Drop / Zen",          2.5f, false, 602, 2, 0,   0, 3, 1 },
		{ 605, LegacyBranch::Mastery, 3, "Legado Transcendente",  "+%.1f Dano Final Bonus",     25.0f, false, 603, 2, 604, 2, 2, 2 }
	};

	inline int FindNodeIndex(uint16_t node_id)
	{
		for (int i = 0; i < kNodeCount; ++i)
		{
			if (kNodeCatalog[i].node_id == node_id)
			{
				return i;
			}
		}
		return -1;
	}

	inline int FindBossIndex(uint16_t boss_key)
	{
		for (int i = 0; i < kBossCount; ++i)
		{
			if (kBossCatalog[i].boss_key == boss_key)
			{
				return i;
			}
		}
		return -1;
	}

	inline int CalculateResetZenCost(uint16_t reset_count)
	{
		const int64_t cost = static_cast<int64_t>(kBaseResetZen) * (static_cast<int64_t>(reset_count) + 1);
		return (cost > kMaxResetZen) ? kMaxResetZen : static_cast<int>(cost);
	}

	inline const char* UpgradeResultToLabel(LegacyUpgradeResult r)
	{
		switch (r)
		{
		case LegacyUpgradeResult::Ok:                 return "Despertado!";
		case LegacyUpgradeResult::InsufficientPoints: return "Pontos insuficientes";
		case LegacyUpgradeResult::MaxRankReached:     return "Nivel maximo";
		case LegacyUpgradeResult::PrerequisiteNotMet: return "Requisito pendente";
		case LegacyUpgradeResult::InvalidNode:        return "No invalido";
		case LegacyUpgradeResult::RankMismatch:       return "Reabra para sincronizar";
		case LegacyUpgradeResult::RateLimited:        return "Aguarde um instante";
		case LegacyUpgradeResult::ClassRestricted:    return "Classe nao permitida";
		case LegacyUpgradeResult::InvalidState:
		default:                                      return "Indisponivel agora";
		}
	}
} // namespace legacy_tree
} // namespace platform
