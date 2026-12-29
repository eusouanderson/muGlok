// <copyright file="PublicAccountRegistrationTests.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Web.Tests.Api;

using MUnique.OpenMU.Web.AdminPanel.Auth;

/// <summary>
/// Unit tests for <see cref="PublicRegistrationEndpoints"/> validation, port isolation, and rate limiting.
/// </summary>
[TestFixture]
public class PublicAccountRegistrationTests
{
    /// <summary>
    /// Verifies that only registration routes are permitted on the isolated public port.
    /// </summary>
    [TestCase("POST", "/api/public/register", true)]
    [TestCase("GET", "/api/public/register/health", true)]
    [TestCase("GET", "/api/public/register", false)]
    [TestCase("GET", "/login", false)]
    [TestCase("GET", "/accounts", false)]
    [TestCase("POST", "/api/accounts", false)]
    [TestCase("GET", "/logs/server.log", false)]
    [TestCase("GET", "/", false)]
    public void PortIsolationAllowsOnlyPublicRegistrationRoutes(string method, string path, bool expected)
    {
        Assert.That(PublicRegistrationEndpoints.IsAllowedOnPublicRegisterPort(method, path), Is.EqualTo(expected));
    }

    /// <summary>
    /// Verifies input validation rules matching MU Season 6 protocol constraints.
    /// </summary>
    [TestCase("Hero99", "Str0ng!Pw", null, true)]
    [TestCase("ab", "1234", null, false)]
    [TestCase("abcdefghijk", "1234", null, false)]
    [TestCase("bad user", "1234", null, false)]
    [TestCase("user_1", "1234", null, false)]
    [TestCase("user1", "12", null, false)]
    [TestCase("user1", "pass space", null, false)]
    [TestCase("user1", "1234", "invalidemail", false)]
    [TestCase("user1", "1234", "player@example.com", true)]
    public void InputValidationEnforcesProtocolConstraints(string login, string password, string? email, bool expectedValid)
    {
        var valid = PublicRegistrationEndpoints.TryValidateInput(login, password, email, out _, out var error);
        Assert.That(valid, Is.EqualTo(expectedValid));
        if (!expectedValid)
        {
            Assert.That(error, Is.Not.Empty);
        }
    }

    /// <summary>
    /// Verifies per-IP sliding window rate limiter blocks excessive requests and recovers after the window elapses.
    /// </summary>
    [Test]
    public void RateLimiterBlocksAfterMaxRequestsAndRecovers()
    {
        var now = new DateTimeOffset(2026, 12, 29, 12, 0, 0, TimeSpan.Zero);
        var limiter = new PublicRegistrationEndpoints.IpSlidingWindowRateLimiter(3, TimeSpan.FromMinutes(1), () => now);

        Assert.That(limiter.TryAcquire("192.0.2.10"), Is.True);
        Assert.That(limiter.TryAcquire("192.0.2.10"), Is.True);
        Assert.That(limiter.TryAcquire("192.0.2.10"), Is.True);
        Assert.That(limiter.TryAcquire("192.0.2.10"), Is.False);

        // Different IP is unaffected.
        Assert.That(limiter.TryAcquire("192.0.2.11"), Is.True);

        // After 61 seconds the bucket resets.
        now = now.AddSeconds(61);
        Assert.That(limiter.TryAcquire("192.0.2.10"), Is.True);
    }
}
