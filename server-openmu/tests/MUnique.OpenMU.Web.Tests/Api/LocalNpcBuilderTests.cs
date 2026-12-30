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
}
