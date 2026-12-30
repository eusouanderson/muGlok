// <copyright file="AncientTestShopBuilder.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Web.AdminPanel.Auth;

using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.DataModel.Configuration.Items;
using MUnique.OpenMU.DataModel.Entities;
using MUnique.OpenMU.GameLogic.PlugIns;
using MUnique.OpenMU.Persistence;

/// <summary>
/// Builds and packs all Season 6 Ancient item sets (full +max level, Luck, Skill, max Option,
/// all Excellent options, and max Ancient Bonus) into 1-Zen test merchant NPCs.
/// </summary>
public static class AncientTestShopBuilder
{
    /// <summary>Number of horizontal cells per NPC merchant store.</summary>
    public const int StoreColumns = 8;

    /// <summary>Number of vertical rows per NPC merchant store.</summary>
    public const int StoreRows = 15;

    /// <summary>Total cell capacity per NPC merchant store (<c>8 * 15 = 120</c>).</summary>
    public const int StoreCapacityCells = StoreColumns * StoreRows;

    /// <summary>Reliable client-side merchant model IDs with zero special-case UI conflicts.</summary>
    private static readonly short[] DefaultMerchantModels = [250, 251, 254, 255, 253, 246];

    /// <summary>Default safezone row coordinates in Lorencia starting at the user-requested tiles.</summary>
    private static readonly SpawnCoord[] DefaultCoordinates =
    [
        new(141, 135),
        new(143, 135),
        new(145, 135),
        new(147, 135),
        new(149, 135),
        new(151, 135),
    ];

    /// <summary>
    /// Packs whole Ancient sets into <c>8 x 15</c> merchant store grids without splitting any set across two shops.
    /// </summary>
    /// <typeparam name="T">The item payload type.</typeparam>
    /// <param name="sets">The ordered sets and their items.</param>
    /// <returns>The list of packed shop plans.</returns>
    public static IReadOnlyList<PackedShopPlan<T>> PackSetsIntoShops<T>(IReadOnlyList<SetPackInput<T>> sets)
    {
        var shops = new List<PackedShopPlan<T>>();
        var currentGrid = new bool[StoreRows, StoreColumns];
        var currentItems = new List<PackedSlot<T>>();
        var currentSetNames = new List<string>();

        foreach (var set in sets)
        {
            if (set.Items.Count == 0)
            {
                continue;
            }

            if (TryPlaceSet(currentGrid, set.Items, out var placements))
            {
                currentItems.AddRange(placements);
                currentSetNames.Add(set.SetName);
                continue;
            }

            if (currentItems.Count > 0)
            {
                shops.Add(new PackedShopPlan<T>(currentSetNames.ToArray(), currentItems.ToArray()));
            }

            currentGrid = new bool[StoreRows, StoreColumns];
            currentItems = new List<PackedSlot<T>>();
            currentSetNames = new List<string>();

            if (!TryPlaceSet(currentGrid, set.Items, out var freshPlacements))
            {
                throw new InvalidOperationException($"O set Ancient '{set.SetName}' nao cabe em uma loja vazia ({StoreColumns}x{StoreRows}).");
            }

            currentItems.AddRange(freshPlacements);
            currentSetNames.Add(set.SetName);
        }

        if (currentItems.Count > 0)
        {
            shops.Add(new PackedShopPlan<T>(currentSetNames.ToArray(), currentItems.ToArray()));
        }

        return shops;
    }

    /// <summary>
    /// Resolves <paramref name="requiredCount"/> spawn coordinates by using any provided base coordinates
    /// and automatically extending in <c>X + 2</c> along the last coordinate's row when more shops are needed.
    /// </summary>
    /// <param name="provided">Optional coordinates supplied by the caller.</param>
    /// <param name="requiredCount">The total number of merchant shops to place.</param>
    /// <returns>The resolved coordinate list of length <paramref name="requiredCount"/>.</returns>
    public static IReadOnlyList<SpawnCoord> ResolveCoordinates(IReadOnlyList<SpawnCoord>? provided, int requiredCount)
    {
        var baseCoords = provided is { Count: > 0 } ? provided.ToList() : DefaultCoordinates.ToList();
        var result = new List<SpawnCoord>(requiredCount);

        for (var i = 0; i < requiredCount; i++)
        {
            if (i < baseCoords.Count)
            {
                result.Add(baseCoords[i]);
                continue;
            }

            var prev = result[i - 1];
            var nextX = Math.Clamp(prev.X + 2, 0, 255);
            result.Add(new SpawnCoord(nextX, prev.Y));
        }

        return result;
    }

    /// <summary>
    /// Removes all existing Ancient Full test merchant spawns, definitions, and their stores from the configuration.
    /// </summary>
    /// <param name="context">The active configuration edit context.</param>
    /// <param name="config">The tracked <see cref="GameConfiguration"/>.</param>
    /// <returns>The number of removed test merchant definitions.</returns>
    public static async ValueTask<int> RemoveExistingTestMerchantsAsync(IContext context, GameConfiguration config)
    {
        var targets = config.Monsters
            .Where(m => m.Designation.ToString()?.StartsWith(AncientTestShopPricePlugIn.MerchantDesignationPrefix, StringComparison.OrdinalIgnoreCase) == true)
            .ToList();

        if (targets.Count == 0)
        {
            return 0;
        }

        var targetIds = targets.Select(t => t.GetId()).ToHashSet();

        foreach (var map in config.Maps)
        {
            var spawnsToRemove = map.MonsterSpawns
                .Where(s => s.MonsterDefinition is not null && targetIds.Contains(s.MonsterDefinition.GetId()))
                .ToList();
            foreach (var spawn in spawnsToRemove)
            {
                map.MonsterSpawns.Remove(spawn);
                await context.DeleteAsync(spawn).ConfigureAwait(false);
            }
        }

        foreach (var merchantDef in targets)
        {
            var store = merchantDef.MerchantStore;
            merchantDef.MerchantStore = null;
            config.Monsters.Remove(merchantDef);
            await context.DeleteAsync(merchantDef).ConfigureAwait(false);
            if (store is not null)
            {
                foreach (var item in store.Items.ToList())
                {
                    store.Items.Remove(item);
                    await context.DeleteAsync(item).ConfigureAwait(false);
                }

                await context.DeleteAsync(store).ConfigureAwait(false);
            }
        }

        return targets.Count;
    }

    /// <summary>
    /// Builds and attaches all Ancient Full 1-Zen test merchant NPCs to the given map.
    /// </summary>
    /// <param name="context">The active configuration edit context.</param>
    /// <param name="config">The tracked <see cref="GameConfiguration"/>.</param>
    /// <param name="targetMap">The destination map (typically Lorencia).</param>
    /// <param name="providedCoords">Optional base coordinates; extended automatically when more shops are needed.</param>
    /// <param name="direction">The facing direction for spawned merchants.</param>
    /// <returns>The created merchant descriptors and count of removed previous merchants.</returns>
    public static async ValueTask<AncientTestShopCreationResult> CreateAncientTestShopsAsync(
        IContext context,
        GameConfiguration config,
        GameMapDefinition targetMap,
        IReadOnlyList<SpawnCoord>? providedCoords,
        Direction direction)
    {
        var removedCount = await RemoveExistingTestMerchantsAsync(context, config).ConfigureAwait(false);

        var setGroups = config.ItemSetGroups
            .Where(sg => !sg.AlwaysApplies || sg.Items.Any(i => i.AncientSetDiscriminator > 0))
            .OrderBy(sg => LocalNpcBuilderEndpoints.CleanLocalizedName(sg.Name), StringComparer.OrdinalIgnoreCase)
            .Select(sg =>
            {
                var setName = LocalNpcBuilderEndpoints.CleanLocalizedName(sg.Name);
                var items = sg.Items
                    .Where(ios => ios.ItemDefinition is not null && (!sg.AlwaysApplies || ios.AncientSetDiscriminator > 0))
                    .OrderBy(ios => ios.ItemDefinition!.Group)
                    .ThenBy(ios => ios.ItemDefinition!.Number)
                    .Select(ios => new PackableItem<ItemOfItemSet>(
                        ios,
                        Math.Max(1, (int)ios.ItemDefinition!.Width),
                        Math.Max(1, (int)ios.ItemDefinition!.Height)))
                    .ToList();
                return new SetPackInput<ItemOfItemSet>(setName, items);
            })
            .Where(s => s.Items.Count > 0)
            .ToList();

        var packedShops = PackSetsIntoShops(setGroups);
        var coords = ResolveCoordinates(providedCoords, packedShops.Count);
        var created = new List<CreatedAncientMerchantDto>(packedShops.Count);

        for (var i = 0; i < packedShops.Count; i++)
        {
            var shop = packedShops[i];
            var coord = coords[i];
            var modelNumber = DefaultMerchantModels[i % DefaultMerchantModels.Length];
            var firstSet = shop.SetNames[0];
            var lastSet = shop.SetNames[^1];
            var designation = shop.SetNames.Count == 1
                ? $"{AncientTestShopPricePlugIn.MerchantDesignationPrefix}{i + 1} ({firstSet})"
                : $"{AncientTestShopPricePlugIn.MerchantDesignationPrefix}{i + 1} ({firstSet}-{lastSet})";

            var store = context.CreateNew<ItemStorage>();
            foreach (var packed in shop.Items)
            {
                var item = CreateFullAncientItem(context, packed.Payload, packed.Slot);
                store.Items.Add(item);
            }

            var merchantDef = context.CreateNew<MonsterDefinition>();
            merchantDef.Number = modelNumber;
            merchantDef.Designation = designation;
            merchantDef.MoveRange = 0;
            merchantDef.AttackRange = 0;
            merchantDef.ViewRange = 0;
            merchantDef.MoveDelay = TimeSpan.Zero;
            merchantDef.AttackDelay = TimeSpan.Zero;
            merchantDef.RespawnDelay = TimeSpan.Zero;
            merchantDef.Attribute = 0;
            merchantDef.NumberOfMaximumItemDrops = 0;
            merchantDef.NpcWindow = NpcWindow.Merchant;
            merchantDef.ObjectKind = NpcObjectKind.PassiveNpc;
            merchantDef.IsActive = true;
            merchantDef.MerchantStore = store;
            config.Monsters.Add(merchantDef);

            var spawn = context.CreateNew<MonsterSpawnArea>();
            spawn.GameMap = targetMap;
            spawn.MonsterDefinition = merchantDef;
            spawn.X1 = (byte)coord.X;
            spawn.Y1 = (byte)coord.Y;
            spawn.X2 = (byte)coord.X;
            spawn.Y2 = (byte)coord.Y;
            spawn.Direction = direction;
            spawn.Quantity = 1;
            spawn.SpawnTrigger = SpawnTrigger.Automatic;
            targetMap.MonsterSpawns.Add(spawn);

            created.Add(new CreatedAncientMerchantDto(
                spawn.GetId(),
                merchantDef.GetId(),
                merchantDef.Number,
                designation,
                coord.X,
                coord.Y,
                direction.ToString(),
                shop.Items.Count,
                shop.SetNames));
        }

        return new AncientTestShopCreationResult(
            removedCount,
            setGroups.Count,
            packedShops.Sum(s => s.Items.Count),
            created);
    }

    private static Item CreateFullAncientItem(IContext context, ItemOfItemSet itemOfSet, byte slot)
    {
        var itemDef = itemOfSet.ItemDefinition!;
        var item = context.CreateNew<Item>();
        item.ItemSlot = slot;
        item.Definition = itemDef;
        item.Level = itemDef.MaximumItemLevel;
        item.Durability = itemDef.Durability;
        item.HasSkill = itemDef.Skill is not null;
        item.ItemSetGroups.Add(itemOfSet);

        if (itemOfSet.BonusOption is { } bonusOpt)
        {
            var bonusLevel = bonusOpt.LevelDependentOptions.Count > 0
                ? bonusOpt.LevelDependentOptions.Max(l => l.Level)
                : 2;
            var bonusLink = context.CreateNew<ItemOptionLink>();
            bonusLink.ItemOption = bonusOpt;
            bonusLink.Level = bonusLevel;
            item.ItemOptions.Add(bonusLink);
        }

        var possibleOptions = itemDef.PossibleItemOptions
            .SelectMany(def => def.PossibleOptions)
            .Distinct()
            .ToList();

        var luckOption = possibleOptions.FirstOrDefault(o => o.OptionType?.Id == ItemOptionTypes.Luck.Id);
        if (luckOption is not null)
        {
            var luckLink = context.CreateNew<ItemOptionLink>();
            luckLink.ItemOption = luckOption;
            luckLink.Level = 1;
            item.ItemOptions.Add(luckLink);
        }

        var normalOption = possibleOptions.FirstOrDefault(o => o.OptionType?.Id == ItemOptionTypes.Option.Id);
        if (normalOption is not null)
        {
            var maxOptLevel = normalOption.LevelDependentOptions.Count > 0
                ? normalOption.LevelDependentOptions.Max(l => l.Level)
                : 4;
            var optLink = context.CreateNew<ItemOptionLink>();
            optLink.ItemOption = normalOption;
            optLink.Level = maxOptLevel;
            item.ItemOptions.Add(optLink);
        }

        var excellentOptions = possibleOptions
            .Where(o => o.OptionType?.Id == ItemOptionTypes.Excellent.Id)
            .ToList();
        foreach (var excOpt in excellentOptions)
        {
            var excLink = context.CreateNew<ItemOptionLink>();
            excLink.ItemOption = excOpt;
            excLink.Level = 1;
            item.ItemOptions.Add(excLink);
        }

        return item;
    }

    private static bool TryPlaceSet<T>(
        bool[,] grid,
        IReadOnlyList<PackableItem<T>> items,
        out List<PackedSlot<T>> placements)
    {
        var trial = (bool[,])grid.Clone();
        placements = new List<PackedSlot<T>>(items.Count);

        foreach (var item in items)
        {
            if (item.Width > StoreColumns || item.Height > StoreRows)
            {
                return false;
            }

            var placed = false;
            for (var r = 0; r <= StoreRows - item.Height && !placed; r++)
            {
                for (var c = 0; c <= StoreColumns - item.Width && !placed; c++)
                {
                    if (!CanFit(trial, r, c, item.Width, item.Height))
                    {
                        continue;
                    }

                    Occupy(trial, r, c, item.Width, item.Height);
                    placements.Add(new PackedSlot<T>((byte)((r * StoreColumns) + c), item.Payload, item.Width, item.Height));
                    placed = true;
                }
            }

            if (!placed)
            {
                placements.Clear();
                return false;
            }
        }

        Array.Copy(trial, grid, grid.Length);
        return true;
    }

    private static bool CanFit(bool[,] grid, int row, int col, int width, int height)
    {
        for (var dr = 0; dr < height; dr++)
        {
            for (var dc = 0; dc < width; dc++)
            {
                if (grid[row + dr, col + dc])
                {
                    return false;
                }
            }
        }

        return true;
    }

    private static void Occupy(bool[,] grid, int row, int col, int width, int height)
    {
        for (var dr = 0; dr < height; dr++)
        {
            for (var dc = 0; dc < width; dc++)
            {
                grid[row + dr, col + dc] = true;
            }
        }
    }

    /// <summary>An X/Y tile coordinate on a game map.</summary>
    /// <param name="X">Horizontal tile coordinate (<c>0..255</c>).</param>
    /// <param name="Y">Vertical tile coordinate (<c>0..255</c>).</param>
    public sealed record SpawnCoord(int X, int Y);

    /// <summary>Represents one item with its inventory grid dimensions.</summary>
    /// <typeparam name="T">The item payload type.</typeparam>
    /// <param name="Payload">The item payload.</param>
    /// <param name="Width">Width in cells.</param>
    /// <param name="Height">Height in cells.</param>
    public sealed record PackableItem<T>(T Payload, int Width, int Height);

    /// <summary>Represents one complete Ancient set ready for 2D bin packing.</summary>
    /// <typeparam name="T">The item payload type.</typeparam>
    /// <param name="SetName">Display name of the Ancient set.</param>
    /// <param name="Items">All items belonging to the set.</param>
    public sealed record SetPackInput<T>(string SetName, IReadOnlyList<PackableItem<T>> Items);

    /// <summary>Represents an item assigned to a specific merchant store slot.</summary>
    /// <typeparam name="T">The item payload type.</typeparam>
    /// <param name="Slot">The slot index (<c>row * 8 + col</c>, <c>0..119</c>).</param>
    /// <param name="Payload">The item payload.</param>
    /// <param name="Width">Width in cells.</param>
    /// <param name="Height">Height in cells.</param>
    public sealed record PackedSlot<T>(byte Slot, T Payload, int Width, int Height);

    /// <summary>Represents one packed merchant shop containing whole Ancient sets.</summary>
    /// <typeparam name="T">The item payload type.</typeparam>
    /// <param name="SetNames">Names of the sets contained in this shop.</param>
    /// <param name="Items">Slotted items contained in this shop.</param>
    public sealed record PackedShopPlan<T>(IReadOnlyList<string> SetNames, IReadOnlyList<PackedSlot<T>> Items);

    /// <summary>Descriptor returned for each created Ancient Full test merchant NPC.</summary>
    /// <param name="SpawnId">Spawn area UUID.</param>
    /// <param name="MonsterDefinitionId">Created merchant definition UUID.</param>
    /// <param name="NpcNumber">Client visual model NPC number.</param>
    /// <param name="Designation">Merchant designation name.</param>
    /// <param name="X">Horizontal tile coordinate.</param>
    /// <param name="Y">Vertical tile coordinate.</param>
    /// <param name="Direction">Facing direction name.</param>
    /// <param name="ItemCount">Number of Ancient Full items in this merchant store.</param>
    /// <param name="Sets">Ancient set names sold by this merchant.</param>
    public sealed record CreatedAncientMerchantDto(
        Guid SpawnId,
        Guid MonsterDefinitionId,
        short NpcNumber,
        string Designation,
        int X,
        int Y,
        string Direction,
        int ItemCount,
        IReadOnlyList<string> Sets);

    /// <summary>Summary returned after creating Ancient Full test shops.</summary>
    /// <param name="RemovedPrevious">Count of previously existing test merchants removed.</param>
    /// <param name="TotalSets">Total Ancient sets packed.</param>
    /// <param name="TotalItems">Total Ancient Full items packed.</param>
    /// <param name="Merchants">Details for each created merchant NPC.</param>
    public sealed record AncientTestShopCreationResult(
        int RemovedPrevious,
        int TotalSets,
        int TotalItems,
        IReadOnlyList<CreatedAncientMerchantDto> Merchants);
}
