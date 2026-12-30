// <copyright file="LocalNpcBuilderTests.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Web.Tests.Api;

using System.Net;
using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.Web.AdminPanel.Auth;

/// <summary>
/// Unit tests for <see cref="LocalNpcBuilderEndpoints"/> security guards, label cleanup, direction parsing, and bounds validation.
/// </summary>
[TestFixture]
public class LocalNpcBuilderTests
{
    /// <summary>
    /// Verifies that only loopback requests on non-public ports are allowed.
    /// </summary>
    [TestCase("127.0.0.1", 5080, 5081, true)]
    [TestCase("::1", 5080, 5081, true)]
    [TestCase("127.0.0.1", 5081, 5081, false)]
    [TestCase("192.0.2.25", 5080, 5081, false)]
    [TestCase(null, 5080, 5081, false)]
    public void LocalOnlyGuardRestrictsAccess(string? ip, int localPort, int publicPort, bool expected)
    {
        var parsed = ip is null ? null : IPAddress.Parse(ip);
        Assert.That(LocalNpcBuilderEndpoints.IsLocalAllowed(parsed, localPort, publicPort), Is.EqualTo(expected));
    }

    /// <summary>
    /// Verifies OpenMU localization suffix stripping.
    /// </summary>
    [TestCase("Hanzo the Blacksmith||de=Hanzo||@src=MerchantNames/Hanzo", "Hanzo the Blacksmith")]
    [TestCase("Lorencia", "Lorencia")]
    [TestCase("", "")]
    public void CleanLocalizedNameStripsMetadata(string raw, string expected)
    {
        Assert.That(LocalNpcBuilderEndpoints.CleanLocalizedName(raw), Is.EqualTo(expected));
    }

    /// <summary>
    /// Verifies direction parsing by name and integer enum value.
    /// </summary>
    [TestCase("South", true, Direction.South)]
    [TestCase("south", true, Direction.South)]
    [TestCase("3", true, Direction.South)]
    [TestCase("1", true, Direction.West)]
    [TestCase("", true, Direction.South)]
    [TestCase("invalid_dir", false, Direction.Undefined)]
    [TestCase("99", false, Direction.Undefined)]
    public void TryParseDirectionHandlesNamesAndNumbers(string raw, bool expectedOk, Direction expectedDir)
    {
        var ok = LocalNpcBuilderEndpoints.TryParseDirection(raw, out var actual);
        Assert.That(ok, Is.EqualTo(expectedOk));
        Assert.That(actual, Is.EqualTo(expectedDir));
    }

    /// <summary>
    /// Verifies spawn coordinate and quantity bounds checks.
    /// </summary>
    [TestCase(135, 128, 1, true)]
    [TestCase(0, 255, 50, true)]
    [TestCase(-1, 100, 1, false)]
    [TestCase(256, 100, 1, false)]
    [TestCase(100, 100, 0, false)]
    [TestCase(100, 100, 51, false)]
    public void TryValidateSpawnBoundsChecksRanges(int x, int y, int qty, bool expected)
    {
        var ok = LocalNpcBuilderEndpoints.TryValidateSpawnBounds(x, y, qty, out var error);
        Assert.That(ok, Is.EqualTo(expected));
        if (!expected)
        {
            Assert.That(error, Is.Not.Empty);
        }
    }

    /// <summary>
    /// Verifies that <see cref="AncientTestShopBuilder.PackSetsIntoShops{T}"/> keeps every set intact,
    /// prevents overlapping cells, and keeps every slot strictly within the <c>8 x 15</c> grid.
    /// </summary>
    [Test]
    public void PackSetsIntoShopsKeepsSetsWholeAndAvoidsOverlaps()
    {
        var sets = new List<AncientTestShopBuilder.SetPackInput<string>>();
        for (var s = 0; s < 10; s++)
        {
            var setName = $"Set{s:00}";
            var items = new List<AncientTestShopBuilder.PackableItem<string>>
            {
                new($"{setName}-Helm", 2, 2),
                new($"{setName}-Armor", 2, 3),
                new($"{setName}-Pants", 2, 2),
                new($"{setName}-Gloves", 2, 2),
                new($"{setName}-Boots", 2, 2),
                new($"{setName}-Ring", 1, 1),
            };
            sets.Add(new AncientTestShopBuilder.SetPackInput<string>(setName, items));
        }

        var shops = AncientTestShopBuilder.PackSetsIntoShops(sets);
        Assert.That(shops.Count, Is.GreaterThanOrEqualTo(2));

        var seenSets = new HashSet<string>();
        var totalItems = 0;
        foreach (var shop in shops)
        {
            var occupied = new bool[AncientTestShopBuilder.StoreRows, AncientTestShopBuilder.StoreColumns];
            foreach (var setName in shop.SetNames)
            {
                Assert.That(seenSets.Add(setName), Is.True, $"Set {setName} was split across multiple shops.");
            }

            foreach (var slotItem in shop.Items)
            {
                Assert.That(slotItem.Slot, Is.InRange(0, AncientTestShopBuilder.StoreCapacityCells - 1));
                var row = slotItem.Slot / AncientTestShopBuilder.StoreColumns;
                var col = slotItem.Slot % AncientTestShopBuilder.StoreColumns;
                Assert.That(col + slotItem.Width, Is.LessThanOrEqualTo(AncientTestShopBuilder.StoreColumns));
                Assert.That(row + slotItem.Height, Is.LessThanOrEqualTo(AncientTestShopBuilder.StoreRows));

                for (var dr = 0; dr < slotItem.Height; dr++)
                {
                    for (var dc = 0; dc < slotItem.Width; dc++)
                    {
                        Assert.That(occupied[row + dr, col + dc], Is.False, $"Cell ({col + dc},{row + dr}) overlapped.");
                        occupied[row + dr, col + dc] = true;
                    }
                }

                totalItems++;
            }
        }

        Assert.That(seenSets.Count, Is.EqualTo(sets.Count));
        Assert.That(totalItems, Is.EqualTo(sets.Sum(s => s.Items.Count)));
    }

    /// <summary>
    /// Verifies that <see cref="AncientTestShopBuilder.ResolveCoordinates"/> preserves user coordinates
    /// and extends in <c>X + 2</c> along the same row when additional merchants are required.
    /// </summary>
    [Test]
    public void ResolveCoordinatesExtendsUserRowByTwo()
    {
        var baseCoords = new List<AncientTestShopBuilder.SpawnCoord>
        {
            new(141, 135),
            new(143, 135),
            new(145, 135),
            new(147, 135),
        };

        var resolved = AncientTestShopBuilder.ResolveCoordinates(baseCoords, 6);

        Assert.That(resolved.Select(c => (c.X, c.Y)), Is.EqualTo(new[]
        {
            (141, 135),
            (143, 135),
            (145, 135),
            (147, 135),
            (149, 135),
            (151, 135),
        }));
    }
}
