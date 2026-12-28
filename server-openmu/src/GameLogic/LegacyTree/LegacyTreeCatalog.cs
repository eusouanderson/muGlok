// <copyright file="LegacyTreeCatalog.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameLogic.LegacyTree;

using System.Collections.Frozen;
using MUnique.OpenMU.AttributeSystem;
using MUnique.OpenMU.GameLogic.Attributes;

/// <summary>
/// Canonical catalog of the 6 branches and 30 passive nodes of the Legacy of Power tree (V1).
/// </summary>
public static class LegacyTreeCatalog
{
    /// <summary>Gets the catalog schema version synced with the client.</summary>
    public const byte CatalogVersion = 1;

    /// <summary>Bitmask allowing all 16 character classes.</summary>
    public const ushort AllClassesMask = 0xFFFF;

    /// <summary>Gets all 30 Legacy Tree node definitions.</summary>
    public static readonly IReadOnlyList<LegacyNodeDefinition> All =
    [
        // 0: STRENGTH (Forca)
        new(101, LegacyBranch.Strength, 1, "Lamina do Legado", 0, 0, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.PhysicalBaseDmg, AggregateType.AddFinal, 12f)]),
        new(102, LegacyBranch.Strength, 1, "Vigor Bruto", 0, 0, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.TotalStrength, AggregateType.AddRaw, 15f)]),
        new(103, LegacyBranch.Strength, 2, "Impacto Implacavel", 101, 2, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.CriticalDamageBonus, AggregateType.AddRaw, 18f)]),
        new(104, LegacyBranch.Strength, 2, "Ruptura de Armadura", 102, 2, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.DefenseIgnoreChance, AggregateType.AddRaw, 0.008f)]),
        new(105, LegacyBranch.Strength, 3, "Soberania Belica", 103, 2, 104, 2, 2, 2, AllClassesMask,
            [new(Stats.AttackDamageIncrease, AggregateType.AddRaw, 0.025f)]),

        // 1: PROTECTION (Protecao)
        new(201, LegacyBranch.Protection, 1, "Couraca Antiga", 0, 0, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.DefenseFinal, AggregateType.AddRaw, 16f)]),
        new(202, LegacyBranch.Protection, 1, "Postura Firme", 0, 0, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.DefenseRatePvm, AggregateType.AddRaw, 40f)]),
        new(203, LegacyBranch.Protection, 2, "Bastiao de Obsidiana", 201, 2, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.ArmorDamageDecrease, AggregateType.AddRaw, 0.010f)]),
        new(204, LegacyBranch.Protection, 2, "Egide Eterea", 202, 2, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.MaximumShield, AggregateType.AddRaw, 150f)]),
        new(205, LegacyBranch.Protection, 3, "Inabalavel", 203, 2, 204, 2, 2, 2, AllClassesMask,
            [new(Stats.DamageReceiveDecrement, AggregateType.Multiplicate, 0.985f)]),

        // 2: ENERGY (Energia)
        new(301, LegacyBranch.Energy, 1, "Foco Arcano", 0, 0, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.WizardryBaseDmg, AggregateType.AddFinal, 12f), new(Stats.CurseBaseDmg, AggregateType.AddFinal, 12f)]),
        new(302, LegacyBranch.Energy, 1, "Fonte de Mana", 0, 0, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.MaximumMana, AggregateType.AddRaw, 120f), new(Stats.TotalEnergy, AggregateType.AddRaw, 15f)]),
        new(303, LegacyBranch.Energy, 2, "Canalizacao Eficiente", 301, 2, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.ManaUsageReduction, AggregateType.AddRaw, 0.030f)]),
        new(304, LegacyBranch.Energy, 2, "Fluxo Perpetuo", 302, 2, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.ManaRecoveryMultiplier, AggregateType.AddRaw, 0.020f)]),
        new(305, LegacyBranch.Energy, 3, "Ressoador Supremo", 303, 2, 304, 2, 2, 2, AllClassesMask,
            [new(Stats.WizardryAttackDamageIncrease, AggregateType.AddRaw, 0.025f), new(Stats.CurseAttackDamageIncrease, AggregateType.AddRaw, 0.025f)]),

        // 3: AGILITY (Agilidade)
        new(401, LegacyBranch.Agility, 1, "Reflexos Afiados", 0, 0, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.AttackSpeedAny, AggregateType.AddRaw, 4f)]),
        new(402, LegacyBranch.Agility, 1, "Mira Precisa", 0, 0, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.AttackRatePvm, AggregateType.AddRaw, 45f)]),
        new(403, LegacyBranch.Agility, 2, "Passo Leve", 401, 2, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.TotalAgility, AggregateType.AddRaw, 15f)]),
        new(404, LegacyBranch.Agility, 2, "Golpe Oportuno", 402, 2, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.CriticalDamageChance, AggregateType.AddRaw, 0.012f)]),
        new(405, LegacyBranch.Agility, 3, "Eco Duplo", 403, 2, 404, 2, 2, 2, AllClassesMask,
            [new(Stats.DoubleDamageChance, AggregateType.AddRaw, 0.012f)]),

        // 4: VITALITY (Vitalidade)
        new(501, LegacyBranch.Vitality, 1, "Sangue Ancestral", 0, 0, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.MaximumHealth, AggregateType.AddRaw, 140f)]),
        new(502, LegacyBranch.Vitality, 1, "Constituicao Rija", 0, 0, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.TotalVitality, AggregateType.AddRaw, 15f)]),
        new(503, LegacyBranch.Vitality, 2, "Regeneracao Natural", 501, 2, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.HealthRecoveryMultiplier, AggregateType.AddRaw, 0.015f)]),
        new(504, LegacyBranch.Vitality, 2, "Vigor de Combate", 502, 2, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.HealthAfterMonsterKillAbsolute, AggregateType.AddRaw, 25f)]),
        new(505, LegacyBranch.Vitality, 3, "Sopro Imortal", 503, 2, 504, 2, 2, 2, AllClassesMask,
            [new(Stats.MaximumHealth, AggregateType.Multiplicate, 1.030f)]),

        // 5: MASTERY (Maestria)
        new(601, LegacyBranch.Mastery, 1, "Poder de Tecnica", 0, 0, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.SkillDamageBonus, AggregateType.AddRaw, 15f)]),
        new(602, LegacyBranch.Mastery, 1, "Sabedoria de Caca", 0, 0, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.BonusExperienceRate, AggregateType.AddRaw, 0.040f)]),
        new(603, LegacyBranch.Mastery, 2, "Golpe Excelente", 601, 2, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.ExcellentDamageChance, AggregateType.AddRaw, 0.010f)]),
        new(604, LegacyBranch.Mastery, 2, "Olhar do Cacador", 602, 2, 0, 0, 3, 1, AllClassesMask,
            [new(Stats.BonusItemDropRate, AggregateType.AddRaw, 0.025f), new(Stats.MoneyAmountRate, AggregateType.AddRaw, 0.050f)]),
        new(605, LegacyBranch.Mastery, 3, "Legado Transcendente", 603, 2, 604, 2, 2, 2, AllClassesMask,
            [new(Stats.FinalDamageBonus, AggregateType.AddRaw, 25f)]),
    ];

    private static readonly FrozenDictionary<ushort, LegacyNodeDefinition> ById =
        All.ToFrozenDictionary(n => n.NodeId);

    /// <summary>Looks up a node definition by its stable ID.</summary>
    public static bool TryGetNode(ushort nodeId, out LegacyNodeDefinition? node) =>
        ById.TryGetValue(nodeId, out node);
}
