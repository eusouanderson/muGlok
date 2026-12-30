// <copyright file="AncientTestShopPricePlugIn.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameLogic.PlugIns;

using System.Runtime.InteropServices;
using MUnique.OpenMU.GameLogic.NPC;
using MUnique.OpenMU.PlugIns;

/// <summary>
/// Overrides the purchase price to <c>1</c> Zen for Ancient Full test merchant NPCs.
/// </summary>
[PlugIn]
[Display(Name = "Ancient Full 1-Zen Test Shop Price", Description = "Overrides purchase price to 1 Zen for Ancient Full test merchant NPCs.")]
[Guid("B7E1D944-5A23-4C81-9F60-2E31C8A41D90")]
public class AncientTestShopPricePlugIn : INpcItemPurchasePlugIn
{
    /// <summary>
    /// The designation prefix that identifies Ancient Full 1-Zen test merchant NPCs.
    /// </summary>
    public const string MerchantDesignationPrefix = "Ancient Full #";

    /// <summary>
    /// The fixed Zen price charged by Ancient Full test merchants.
    /// </summary>
    public const long TestItemPriceZen = 1;

    /// <summary>
    /// Determines whether the given NPC is an Ancient Full 1-Zen test merchant.
    /// </summary>
    /// <param name="merchant">The merchant NPC.</param>
    /// <returns><c>true</c> if the NPC's designation starts with <see cref="MerchantDesignationPrefix"/>.</returns>
    public static bool IsAncientTestMerchant(NonPlayerCharacter? merchant)
    {
        var designation = merchant?.Definition?.Designation.ToString();
        if (string.IsNullOrWhiteSpace(designation))
        {
            return false;
        }

        return designation.StartsWith(MerchantDesignationPrefix, StringComparison.OrdinalIgnoreCase);
    }

    /// <inheritdoc />
    public ValueTask BeforePurchaseAsync(Player player, NonPlayerCharacter merchant, NpcItemPurchaseArgs eventArgs)
    {
        if (IsAncientTestMerchant(merchant))
        {
            eventArgs.Price = TestItemPriceZen;
        }

        return ValueTask.CompletedTask;
    }

    /// <inheritdoc />
    public ValueTask AfterPurchaseAsync(Player player, NonPlayerCharacter merchant, NpcItemPurchaseArgs eventArgs, Item boughtItem)
    {
        return ValueTask.CompletedTask;
    }
}
