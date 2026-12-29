// <copyright file="PublicRegistrationEndpoints.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Web.AdminPanel.Auth;

using System.Collections.Concurrent;
using System.Net;
using System.Threading;
using Microsoft.AspNetCore.Builder;
using Microsoft.AspNetCore.Http;
using Microsoft.AspNetCore.Routing;
using Microsoft.Extensions.Logging;
using MUnique.OpenMU.Web.AdminPanel.Operations;

/// <summary>
/// Public account registration API exposed on a dedicated isolated port (default <c>5081</c>).
/// </summary>
/// <remarks>
/// Keeping registration on a separate port with strict path-isolation middleware lets PC and Android
/// clients create accounts over LAN without exposing the Admin Panel (kept strictly on localhost:5080).
/// </remarks>
public static class PublicRegistrationEndpoints
{
    /// <summary>Route path for creating a player account.</summary>
    public const string RegisterPath = "/api/public/register";

    /// <summary>Route path for checking availability of the registration endpoint.</summary>
    public const string HealthPath = "/api/public/register/health";

    /// <summary>Default isolated port for public registration.</summary>
    public const int DefaultPublicPort = 5081;

    private static readonly IpSlidingWindowRateLimiter RateLimiter = new(maxRequests: 5, window: TimeSpan.FromMinutes(1));

    /// <summary>
    /// Gets the configured public registration port from <c>OPENMU_PUBLIC_REGISTER_PORT</c> (default <c>5081</c>).
    /// </summary>
    /// <returns>The port number.</returns>
    public static int GetConfiguredPublicPort()
    {
        var raw = Environment.GetEnvironmentVariable("OPENMU_PUBLIC_REGISTER_PORT");
        return int.TryParse(raw, out var port) && port is > 0 and <= 65535 ? port : DefaultPublicPort;
    }

    /// <summary>
    /// Determines whether a request path is permitted on the isolated public registration port.
    /// </summary>
    /// <param name="method">The HTTP method.</param>
    /// <param name="path">The request path.</param>
    /// <returns><c>true</c> only for <c>POST /api/public/register</c> and <c>GET /api/public/register/health</c>.</returns>
    public static bool IsAllowedOnPublicRegisterPort(string method, string? path)
    {
        if (string.IsNullOrEmpty(path))
        {
            return false;
        }

        if (HttpMethods.IsPost(method) && string.Equals(path, RegisterPath, StringComparison.OrdinalIgnoreCase))
        {
            return true;
        }

        if (HttpMethods.IsGet(method) && string.Equals(path, HealthPath, StringComparison.OrdinalIgnoreCase))
        {
            return true;
        }

        return false;
    }

    /// <summary>
    /// Validates public registration fields and returns a user-facing PT-BR error message if invalid.
    /// </summary>
    /// <param name="loginName">The requested login name.</param>
    /// <param name="password">The requested password.</param>
    /// <param name="email">Optional email address.</param>
    /// <param name="normalizedLogin">The trimmed login name on success.</param>
    /// <param name="errorMessage">The error message on failure.</param>
    /// <returns><c>true</c> when valid.</returns>
    public static bool TryValidateInput(string? loginName, string? password, string? email, out string normalizedLogin, out string errorMessage)
    {
        normalizedLogin = (loginName ?? string.Empty).Trim();
        if (normalizedLogin.Length is < 3 or > 10)
        {
            errorMessage = "O usuario deve ter entre 3 e 10 caracteres.";
            return false;
        }

        foreach (var ch in normalizedLogin)
        {
            var isAlphaNum = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9');
            if (!isAlphaNum)
            {
                errorMessage = "O usuario deve conter apenas letras e numeros (ASCII).";
                return false;
            }
        }

        if (string.IsNullOrEmpty(password) || password.Length is < 3 or > 20)
        {
            errorMessage = "A senha deve ter entre 3 e 20 caracteres.";
            return false;
        }

        foreach (var ch in password)
        {
            if (ch < 0x21 || ch > 0x7E)
            {
                errorMessage = "A senha deve conter apenas caracteres ASCII sem espacos.";
                return false;
            }
        }

        if (!string.IsNullOrWhiteSpace(email))
        {
            var trimmedEmail = email.Trim();
            if (trimmedEmail.Length > 100 || !trimmedEmail.Contains('@') || !trimmedEmail.Contains('.'))
            {
                errorMessage = "O e-mail informado nao parece valido.";
                return false;
            }
        }

        errorMessage = string.Empty;
        return true;
    }

    /// <summary>
    /// Registers middleware that blocks every non-registration route arriving on the isolated public port.
    /// </summary>
    /// <param name="app">The web application.</param>
    /// <param name="publicPort">Optional override for the public registration port.</param>
    /// <returns>The configured <see cref="IApplicationBuilder"/>.</returns>
    public static IApplicationBuilder UsePublicRegistrationPortIsolation(this IApplicationBuilder app, int? publicPort = null)
    {
        var port = publicPort ?? GetConfiguredPublicPort();
        return app.Use(async (context, next) =>
        {
            if (context.Connection.LocalPort == port
                && !IsAllowedOnPublicRegisterPort(context.Request.Method, context.Request.Path.Value))
            {
                context.Response.StatusCode = StatusCodes.Status404NotFound;
                return;
            }

            await next().ConfigureAwait(false);
        });
    }

    /// <summary>
    /// Maps <c>POST /api/public/register</c> and <c>GET /api/public/register/health</c>.
    /// </summary>
    /// <param name="endpoints">The endpoint route builder.</param>
    /// <returns>The configured <see cref="IEndpointRouteBuilder"/>.</returns>
    public static IEndpointRouteBuilder MapPublicRegistrationEndpoints(this IEndpointRouteBuilder endpoints)
    {
        endpoints.MapGet(HealthPath, () => Results.Ok(new { status = "ok" }))
            .AllowAnonymous();

        endpoints.MapPost(
                RegisterPath,
                async (
                    PublicRegisterRequest request,
                    HttpContext httpContext,
                    AccountWriteOperations operations,
                    ILoggerFactory loggerFactory,
                    CancellationToken cancellationToken) =>
                {
                    var logger = loggerFactory.CreateLogger(typeof(PublicRegistrationEndpoints));
                    var ip = httpContext.Connection.RemoteIpAddress?.ToString() ?? "unknown";

                    if (!RateLimiter.TryAcquire(ip))
                    {
                        logger.LogWarning("Public registration rate limit exceeded for {RemoteIp}.", ip);
                        return Results.Json(
                            new { status = "rate_limited", message = "Muitas tentativas. Aguarde 1 minuto." },
                            statusCode: StatusCodes.Status429TooManyRequests);
                    }

                    if (!TryValidateInput(request.LoginName, request.Password, request.Email, out var normalizedLogin, out var errorMessage))
                    {
                        return Results.BadRequest(new { status = "invalid_input", message = errorMessage });
                    }

                    try
                    {
                        var normalizedEmail = string.IsNullOrWhiteSpace(request.Email) ? null : request.Email.Trim();
                        var result = await operations.RegisterPublicAsync(normalizedLogin, request.Password!, normalizedEmail, cancellationToken).ConfigureAwait(false);
                        var status = result["status"]?.GetValue<string>();
                        if (string.Equals(status, "created", StringComparison.OrdinalIgnoreCase))
                        {
                            logger.LogInformation("Public account created: {LoginName} from {RemoteIp}.", normalizedLogin, ip);
                            return Results.Json(
                                new { status = "created", loginName = normalizedLogin, message = "Conta criada com sucesso!" },
                                statusCode: StatusCodes.Status201Created);
                        }

                        return Results.Conflict(new { status = "already_exists", message = "Este usuario ja existe." });
                    }
                    catch (AdminOperationException ex) when (ex.Kind == AdminOperationErrorKind.InvalidInput)
                    {
                        return Results.BadRequest(new { status = "invalid_input", message = ex.Message });
                    }
                    catch (Exception ex)
                    {
                        logger.LogError(ex, "Unexpected error while registering account {LoginName} from {RemoteIp}.", normalizedLogin, ip);
                        return Results.Json(
                            new { status = "error", message = "Erro interno ao criar conta. Tente novamente." },
                            statusCode: StatusCodes.Status500InternalServerError);
                    }
                })
            .AllowAnonymous()
            .DisableAntiforgery();

        return endpoints;
    }

    /// <summary>Request payload for public account registration.</summary>
    /// <param name="LoginName">The account login name (3-10 ASCII alphanumeric chars).</param>
    /// <param name="Password">The account password (3-20 printable ASCII chars, no spaces).</param>
    /// <param name="Email">Optional email address.</param>
    public sealed record PublicRegisterRequest(string? LoginName, string? Password, string? Email = null);

    /// <summary>
    /// Bounded in-memory sliding-window rate limiter keyed by client IP.
    /// </summary>
    public sealed class IpSlidingWindowRateLimiter
    {
        private const int MaxTrackedKeys = 4096;
        private readonly int _maxRequests;
        private readonly TimeSpan _window;
        private readonly Func<DateTimeOffset> _clock;
        private readonly ConcurrentDictionary<string, Queue<DateTimeOffset>> _buckets = new(StringComparer.Ordinal);
        private DateTimeOffset _lastCleanupUtc;

        /// <summary>Initializes a new instance of the <see cref="IpSlidingWindowRateLimiter"/> class.</summary>
        /// <param name="maxRequests">Maximum allowed requests per window per IP.</param>
        /// <param name="window">The sliding window duration.</param>
        /// <param name="clock">Optional clock override for tests.</param>
        public IpSlidingWindowRateLimiter(int maxRequests, TimeSpan window, Func<DateTimeOffset>? clock = null)
        {
            this._maxRequests = Math.Max(1, maxRequests);
            this._window = window;
            this._clock = clock ?? (() => DateTimeOffset.UtcNow);
            this._lastCleanupUtc = this._clock();
        }

        /// <summary>Tries to consume one request token for the given IP address.</summary>
        /// <param name="key">The IP address string.</param>
        /// <returns><c>true</c> if allowed; <c>false</c> if rate limited.</returns>
        public bool TryAcquire(string key)
        {
            var now = this._clock();
            this.CleanupIfNeeded(now);

            var normalizedKey = string.IsNullOrEmpty(key) ? IPAddress.None.ToString() : key;
            var queue = this._buckets.GetOrAdd(normalizedKey, _ => new Queue<DateTimeOffset>());
            lock (queue)
            {
                while (queue.Count > 0 && now - queue.Peek() >= this._window)
                {
                    queue.Dequeue();
                }

                if (queue.Count >= this._maxRequests)
                {
                    return false;
                }

                queue.Enqueue(now);
                return true;
            }
        }

        private void CleanupIfNeeded(DateTimeOffset now)
        {
            if (this._buckets.Count < MaxTrackedKeys && now - this._lastCleanupUtc < this._window)
            {
                return;
            }

            this._lastCleanupUtc = now;
            foreach (var pair in this._buckets)
            {
                var remove = false;
                lock (pair.Value)
                {
                    while (pair.Value.Count > 0 && now - pair.Value.Peek() >= this._window)
                    {
                        pair.Value.Dequeue();
                    }

                    remove = pair.Value.Count == 0;
                }

                if (remove)
                {
                    this._buckets.TryRemove(pair.Key, out _);
                }
            }
        }
    }
}
