// <copyright file="LocalCharacterEditorEndpoints.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Web.AdminPanel.Auth;

using System.Threading;
using Microsoft.AspNetCore.Builder;
using Microsoft.AspNetCore.Http;
using Microsoft.AspNetCore.Routing;
using Microsoft.Extensions.Logging;
using MUnique.OpenMU.AttributeSystem;
using MUnique.OpenMU.DataModel;
using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.DataModel.Configuration.Items;
using MUnique.OpenMU.DataModel.Entities;
using MUnique.OpenMU.GameLogic;
using MUnique.OpenMU.GameLogic.Attributes;
using MUnique.OpenMU.GameLogic.LegacyTree;
using MUnique.OpenMU.Interfaces;
using MUnique.OpenMU.Persistence;

/// <summary>
/// Loopback-only REST endpoints used by the local <c>tools/muglok-character-mcp</c> MCP server
/// to inspect accounts/characters and safely edit offline characters (or disconnect online sessions)
/// under an exclusive <see cref="ILoginServer"/> account reservation.
/// </summary>
public static class LocalCharacterEditorEndpoints
{
    /// <summary>Base path for all local character editor endpoints.</summary>
    public const string BasePath = "/api/local/characters";

    private const int MaxStatValue = 65535;
    private const int MaxPointsValue = 10_000_000;
    private const int MaxResetsValue = 1_000_000;
    private const int MaxPkCount = 1000;

    /// <summary>
    /// Parses an enum from either its name (case-insensitive) or valid underlying integer value.
    /// </summary>
    /// <typeparam name="TEnum">The target enum type.</typeparam>
    /// <param name="raw">The raw string value.</param>
    /// <param name="value">The parsed enum value.</param>
    /// <returns><c>true</c> if parsing succeeded and the value is defined.</returns>
    public static bool TryParseEnum<TEnum>(string? raw, out TEnum value)
        where TEnum : struct, Enum
    {
        if (string.IsNullOrWhiteSpace(raw))
        {
            value = default;
            return false;
        }

        var trimmed = raw.Trim();
        if (int.TryParse(trimmed, out var num))
        {
            var converted = (TEnum)Enum.ToObject(typeof(TEnum), num);
            if (Enum.IsDefined(converted))
            {
                value = converted;
                return true;
            }

            value = default;
            return false;
        }

        if (Enum.TryParse<TEnum>(trimmed, ignoreCase: true, out var parsed) && Enum.IsDefined(parsed))
        {
            value = parsed;
            return true;
        }

        value = default;
        return false;
    }

    /// <summary>
    /// Validates all optional fields in an <see cref="EditCharacterRequest"/> against the server configuration.
    /// </summary>
    /// <param name="request">The edit request payload.</param>
    /// <param name="config">The active game configuration.</param>
    /// <param name="error">A PT-BR error message when validation fails.</param>
    /// <returns><c>true</c> when every provided field is within valid bounds.</returns>
    public static bool TryValidateCharacterPatch(EditCharacterRequest request, GameConfiguration config, out string error)
    {
        var maxLevel = config.MaximumLevel >= InfiniteLevelCurve.ClassicMaxLevel
            ? InfiniteLevelCurve.MaxSafeLevel
            : Math.Max(1, (int)config.MaximumLevel);

        if (request.Level is { } level && (level < 1 || level > maxLevel))
        {
            error = $"Level deve estar entre 1 e {maxLevel}.";
            return false;
        }

        if (request.MasterLevel is { } masterLevel && (masterLevel < 0 || masterLevel > config.MaximumMasterLevel))
        {
            error = $"MasterLevel deve estar entre 0 e {config.MaximumMasterLevel}.";
            return false;
        }

        if (request.Resets is { } resets && resets is < 0 or > MaxResetsValue)
        {
            error = $"Resets deve estar entre 0 e {MaxResetsValue}.";
            return false;
        }

        if (request.LevelUpPoints is { } lup && lup is < 0 or > MaxPointsValue)
        {
            error = $"LevelUpPoints deve estar entre 0 e {MaxPointsValue}.";
            return false;
        }

        if (request.MasterLevelUpPoints is { } mlup && mlup is < 0 or > MaxPointsValue)
        {
            error = $"MasterLevelUpPoints deve estar entre 0 e {MaxPointsValue}.";
            return false;
        }

        if (request.Experience is < 0 || request.MasterExperience is < 0)
        {
            error = "Experience e MasterExperience nao podem ser negativos.";
            return false;
        }

        if (request.Strength is < 0 or > MaxStatValue
            || request.Agility is < 0 or > MaxStatValue
            || request.Vitality is < 0 or > MaxStatValue
            || request.Energy is < 0 or > MaxStatValue
            || request.Leadership is < 0 or > MaxStatValue)
        {
            error = $"Atributos base devem estar entre 0 e {MaxStatValue}.";
            return false;
        }

        if (request.Money is { } money && (money < 0 || money > config.MaximumInventoryMoney))
        {
            error = $"Money deve estar entre 0 e {config.MaximumInventoryMoney}.";
            return false;
        }

        if (request.VaultMoney is { } vaultMoney && (vaultMoney < 0 || vaultMoney > config.MaximumVaultMoney))
        {
            error = $"VaultMoney deve estar entre 0 e {config.MaximumVaultMoney}.";
            return false;
        }

        if (request.X is < 0 or > byte.MaxValue || request.Y is < 0 or > byte.MaxValue)
        {
            error = "Coordenadas X e Y devem estar entre 0 e 255.";
            return false;
        }

        if (request.PlayerKillCount is < 0 or > MaxPkCount)
        {
            error = $"PlayerKillCount deve estar entre 0 e {MaxPkCount}.";
            return false;
        }

        if (request.LegacyAvailablePoints is < 0 or > ushort.MaxValue)
        {
            error = $"LegacyAvailablePoints deve estar entre 0 e {ushort.MaxValue}.";
            return false;
        }

        if (request.RenameTo is not null)
        {
            var trimmedName = request.RenameTo.Trim();
            if (trimmedName.Length is < 1 or > 10 || trimmedName.Any(c => c is < '!' or > '~'))
            {
                error = "RenameTo deve ter entre 1 e 10 caracteres ASCII sem espacos.";
                return false;
            }
        }

        if (!string.IsNullOrWhiteSpace(request.CharacterStatus)
            && !TryParseEnum<CharacterStatus>(request.CharacterStatus, out _))
        {
            error = $"CharacterStatus invalido: '{request.CharacterStatus}'. Use Normal, Banned ou GameMaster.";
            return false;
        }

        if (!string.IsNullOrWhiteSpace(request.State)
            && !TryParseEnum<HeroState>(request.State, out _))
        {
            error = $"HeroState invalido: '{request.State}'.";
            return false;
        }

        if (!string.IsNullOrWhiteSpace(request.CharacterClass)
            && ResolveCharacterClass(config, request.CharacterClass) is null)
        {
            error = $"Classe '{request.CharacterClass}' nao encontrada.";
            return false;
        }

        if (!string.IsNullOrWhiteSpace(request.Map)
            && ResolveMap(config, request.Map) is null)
        {
            error = $"Mapa '{request.Map}' nao encontrado.";
            return false;
        }

        error = string.Empty;
        return true;
    }

    /// <summary>
    /// Resolves a <see cref="CharacterClass"/> by numeric ID or localized display name.
    /// </summary>
    /// <param name="config">The game configuration.</param>
    /// <param name="key">Class number or name fragment.</param>
    /// <returns>The matched <see cref="CharacterClass"/>, or <c>null</c>.</returns>
    public static CharacterClass? ResolveCharacterClass(GameConfiguration config, string? key)
    {
        if (string.IsNullOrWhiteSpace(key))
        {
            return null;
        }

        var trimmed = key.Trim();
        if (byte.TryParse(trimmed, out var number))
        {
            return config.CharacterClasses.FirstOrDefault(c => c.Number == number);
        }

        return config.CharacterClasses.FirstOrDefault(c =>
                string.Equals(LocalNpcBuilderEndpoints.CleanLocalizedName(c.Name), trimmed, StringComparison.OrdinalIgnoreCase))
            ?? config.CharacterClasses.FirstOrDefault(c =>
                LocalNpcBuilderEndpoints.CleanLocalizedName(c.Name).Contains(trimmed, StringComparison.OrdinalIgnoreCase));
    }

    /// <summary>
    /// Resolves a <see cref="GameMapDefinition"/> by numeric map ID or name.
    /// </summary>
    /// <param name="config">The game configuration.</param>
    /// <param name="key">Map number or name fragment.</param>
    /// <returns>The matched <see cref="GameMapDefinition"/>, or <c>null</c>.</returns>
    public static GameMapDefinition? ResolveMap(GameConfiguration config, string? key)
    {
        if (string.IsNullOrWhiteSpace(key))
        {
            return null;
        }

        var trimmed = key.Trim();
        if (short.TryParse(trimmed, out var number))
        {
            return config.Maps.FirstOrDefault(m => m.Number == number);
        }

        return config.Maps.FirstOrDefault(m =>
                string.Equals(LocalNpcBuilderEndpoints.CleanLocalizedName(m.Name), trimmed, StringComparison.OrdinalIgnoreCase))
            ?? config.Maps.FirstOrDefault(m =>
                LocalNpcBuilderEndpoints.CleanLocalizedName(m.Name).Contains(trimmed, StringComparison.OrdinalIgnoreCase));
    }

    /// <summary>
    /// Resolves an <see cref="ItemDefinition"/> by explicit <c>(group, number)</c> pair or name search.
    /// </summary>
    /// <param name="config">The game configuration.</param>
    /// <param name="group">Optional item group (<c>0..15</c>).</param>
    /// <param name="number">Optional item number.</param>
    /// <param name="search">Optional item name search.</param>
    /// <returns>The matched <see cref="ItemDefinition"/>, or <c>null</c>.</returns>
    public static ItemDefinition? ResolveItemDefinition(GameConfiguration config, byte? group, short? number, string? search)
    {
        if (group is { } g && number is { } n)
        {
            return config.Items.FirstOrDefault(i => i.Group == g && i.Number == n);
        }

        if (string.IsNullOrWhiteSpace(search))
        {
            return null;
        }

        var trimmed = search.Trim();
        var pool = group is { } gFilter ? config.Items.Where(i => i.Group == gFilter) : config.Items;
        return pool.FirstOrDefault(i =>
                string.Equals(LocalNpcBuilderEndpoints.CleanLocalizedName(i.Name), trimmed, StringComparison.OrdinalIgnoreCase))
            ?? pool.FirstOrDefault(i =>
                LocalNpcBuilderEndpoints.CleanLocalizedName(i.Name).Contains(trimmed, StringComparison.OrdinalIgnoreCase));
    }

    /// <summary>
    /// Computes the baseline cumulative experience matching Season 6 + infinite leveling for the given <paramref name="level"/>.
    /// </summary>
    /// <param name="level">Target character level.</param>
    /// <returns>Cumulative experience threshold.</returns>
    public static long CalculateBaseExperience(int level)
    {
        var table = new long[InfiniteLevelCurve.ClassicMaxLevel + 2];
        for (var lv = 1; lv < table.Length; lv++)
        {
            long lvl = lv;
            table[lv] = lv < 256
                ? 10L * (lvl + 8) * (lvl - 1) * (lvl - 1)
                : (10L * (lvl + 8) * (lvl - 1) * (lvl - 1)) + (1000L * (lvl - 247) * (lvl - 256) * (lvl - 256));
        }

        return InfiniteLevelCurve.GetExperienceForLevel(table, level);
    }

    /// <summary>
    /// Maps all loopback-only <c>/api/local/characters/*</c> endpoints.
    /// </summary>
    /// <param name="endpoints">The endpoint route builder.</param>
    /// <returns>The configured <see cref="IEndpointRouteBuilder"/>.</returns>
    public static IEndpointRouteBuilder MapLocalCharacterEditorEndpoints(this IEndpointRouteBuilder endpoints)
    {
        var group = endpoints.MapGroup(BasePath)
            .AllowAnonymous()
            .DisableAntiforgery()
            .AddEndpointFilter(async (invocationContext, next) =>
            {
                var http = invocationContext.HttpContext;
                if (!LocalNpcBuilderEndpoints.IsLocalAllowed(
                    http.Connection.RemoteIpAddress,
                    http.Connection.LocalPort,
                    PublicRegistrationEndpoints.GetConfiguredPublicPort()))
                {
                    return Results.NotFound();
                }

                return await next(invocationContext).ConfigureAwait(false);
            });

        group.MapGet("/classes", async (
            IDataSource<GameConfiguration> configurations,
            CancellationToken cancellationToken) =>
        {
            var config = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            var classes = config.CharacterClasses
                .OrderBy(c => c.Number)
                .Select(c => new
                {
                    number = c.Number,
                    name = LocalNpcBuilderEndpoints.CleanLocalizedName(c.Name),
                    canGetCreated = c.CanGetCreated,
                    isMasterClass = c.IsMasterClass,
                })
                .ToArray();
            return Results.Ok(new { classes });
        });

        group.MapGet("/items", async (
            string? search,
            byte? itemGroup,
            int? limit,
            IDataSource<GameConfiguration> configurations,
            CancellationToken cancellationToken) =>
        {
            var config = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            var query = config.Items.AsEnumerable();
            if (itemGroup is { } g)
            {
                query = query.Where(i => i.Group == g);
            }

            if (!string.IsNullOrWhiteSpace(search))
            {
                var needle = search.Trim();
                if (short.TryParse(needle, out var num))
                {
                    query = query.Where(i => i.Number == num || LocalNpcBuilderEndpoints.CleanLocalizedName(i.Name).Contains(needle, StringComparison.OrdinalIgnoreCase));
                }
                else
                {
                    query = query.Where(i => LocalNpcBuilderEndpoints.CleanLocalizedName(i.Name).Contains(needle, StringComparison.OrdinalIgnoreCase));
                }
            }

            var items = query
                .OrderBy(i => i.Group)
                .ThenBy(i => i.Number)
                .Take(Math.Clamp(limit ?? 50, 1, 200))
                .Select(i => new
                {
                    group = i.Group,
                    number = i.Number,
                    name = LocalNpcBuilderEndpoints.CleanLocalizedName(i.Name),
                    width = i.Width,
                    height = i.Height,
                    maxLevel = i.MaximumItemLevel,
                    hasSkill = i.Skill is not null,
                })
                .ToArray();
            return Results.Ok(new { items });
        });

        group.MapGet("/accounts", async (
            string? search,
            int? limit,
            IPersistenceContextProvider persistence,
            IDataSource<GameConfiguration> configurations,
            ILoginServer loginServer,
            CancellationToken cancellationToken) =>
        {
            var config = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            var online = await loginServer.GetSnapshotAsync().ConfigureAwait(false);
            using var context = persistence.CreateNewPlayerContext(config);
            var (accounts, total) = await context.SearchAccountPageAsync(
                search ?? string.Empty,
                null,
                0,
                Math.Clamp(limit ?? 50, 1, 100),
                cancellationToken).ConfigureAwait(false);

            var list = accounts.Select(a => new
            {
                id = a.GetId(),
                loginName = a.LoginName,
                email = a.EMail,
                state = a.State.ToString(),
                online = online.ContainsKey(a.LoginName),
                serverId = online.TryGetValue(a.LoginName, out var sid) ? (int?)sid : null,
                wCoinC = a.WCoinC,
                wCoinP = a.WCoinP,
                goblinPoints = a.GoblinPoints,
                characterCount = a.Characters.Count,
                characters = a.Characters.OrderBy(c => c.CharacterSlot).Select(c => c.Name).ToArray(),
            }).ToArray();

            return Results.Ok(new { total, accounts = list });
        });

        group.MapGet("/accounts/{loginName}", async (
            string loginName,
            IPersistenceContextProvider persistence,
            IDataSource<GameConfiguration> configurations,
            ILoginServer loginServer,
            CancellationToken cancellationToken) =>
        {
            var config = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            using var context = persistence.CreateNewPlayerContext(config);
            var account = await context.GetAccountByLoginNameAsync(loginName, cancellationToken).ConfigureAwait(false);
            if (account is null)
            {
                return Results.NotFound(new { error = $"Conta '{loginName}' nao encontrada." });
            }

            var online = await loginServer.GetSnapshotAsync().ConfigureAwait(false);
            return Results.Ok(new
            {
                id = account.GetId(),
                loginName = account.LoginName,
                email = account.EMail,
                state = account.State.ToString(),
                online = online.ContainsKey(account.LoginName),
                serverId = online.TryGetValue(account.LoginName, out var sid) ? (int?)sid : null,
                vaultMoney = account.Vault?.Money ?? 0,
                isVaultExtended = account.IsVaultExtended,
                wCoinC = account.WCoinC,
                wCoinP = account.WCoinP,
                goblinPoints = account.GoblinPoints,
                characters = account.Characters.OrderBy(c => c.CharacterSlot).Select(BuildCharacterSummary).ToArray(),
            });
        });

        group.MapGet("/{characterName}", async (
            string characterName,
            IPersistenceContextProvider persistence,
            IDataSource<GameConfiguration> configurations,
            ILoginServer loginServer,
            CancellationToken cancellationToken) =>
        {
            var config = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            using var context = persistence.CreateNewPlayerContext(config);
            var account = await context.GetAccountByCharacterNameAsync(characterName, cancellationToken).ConfigureAwait(false);
            var character = account?.Characters.FirstOrDefault(c => string.Equals(c.Name, characterName, StringComparison.OrdinalIgnoreCase));
            if (account is null || character is null)
            {
                return Results.NotFound(new { error = $"Personagem '{characterName}' nao encontrado." });
            }

            var online = (await loginServer.GetSnapshotAsync().ConfigureAwait(false)).ContainsKey(account.LoginName);
            return Results.Ok(BuildCharacterDetail(account, character, online));
        });

        group.MapPost("/accounts/{loginName}/disconnect", async (
            string loginName,
            IServerProvider servers,
            ILoginServer loginServer) =>
        {
            var disconnected = await TryDisconnectAccountAsync(servers, loginServer, loginName).ConfigureAwait(false);
            return Results.Ok(new { loginName, disconnected });
        });

        group.MapPut("/{characterName}", async (
            string characterName,
            EditCharacterRequest request,
            IPersistenceContextProvider persistence,
            IDataSource<GameConfiguration> configurations,
            ILoginServer loginServer,
            IServerProvider servers,
            ILoggerFactory loggerFactory,
            CancellationToken cancellationToken) =>
        {
            var config = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            if (!TryValidateCharacterPatch(request, config, out var validationError))
            {
                return Results.BadRequest(new { error = validationError });
            }

            var lookupAccount = await FindAccountByCharacterAsync(persistence, config, characterName, cancellationToken).ConfigureAwait(false);
            if (lookupAccount is null)
            {
                return Results.NotFound(new { error = $"Personagem '{characterName}' nao encontrado." });
            }

            var reservation = await AcquireOfflineReservationAsync(loginServer, servers, lookupAccount.LoginName, request.KickIfOnline, cancellationToken).ConfigureAwait(false);
            if (!reservation.Success)
            {
                return Results.Conflict(new { error = reservation.Error, online = true });
            }

            try
            {
                using var edit = persistence.CreateNewPlayerContext(config);
                var account = await edit.GetAccountByCharacterNameAsync(characterName, cancellationToken).ConfigureAwait(false);
                var character = account?.Characters.FirstOrDefault(c => string.Equals(c.Name, characterName, StringComparison.OrdinalIgnoreCase));
                if (account is null || character is null)
                {
                    return Results.NotFound(new { error = $"Personagem '{characterName}' nao encontrado." });
                }

                if (request.RenameTo is not null)
                {
                    var newName = request.RenameTo.Trim();
                    if (!string.Equals(newName, character.Name, StringComparison.OrdinalIgnoreCase))
                    {
                        var existing = await edit.GetAccountByCharacterNameAsync(newName, cancellationToken).ConfigureAwait(false);
                        if (existing is not null)
                        {
                            return Results.Conflict(new { error = $"Ja existe um personagem chamado '{newName}'." });
                        }

                        character.Name = newName;
                    }
                }

                if (request.Level is { } level)
                {
                    SetOrCreateStat(edit, config, character, Stats.Level, level);
                    if (request.Experience is null)
                    {
                        character.Experience = CalculateBaseExperience(level);
                    }
                }

                if (request.Experience is { } exp)
                {
                    character.Experience = exp;
                }

                if (request.MasterLevel is { } masterLevel)
                {
                    SetOrCreateStat(edit, config, character, Stats.MasterLevel, masterLevel);
                }

                if (request.MasterExperience is { } mexp)
                {
                    character.MasterExperience = mexp;
                }

                if (request.Resets is { } resets)
                {
                    SetOrCreateStat(edit, config, character, Stats.Resets, resets);
                }

                if (request.LevelUpPoints is { } lup)
                {
                    character.LevelUpPoints = lup;
                }

                if (request.MasterLevelUpPoints is { } mlup)
                {
                    character.MasterLevelUpPoints = mlup;
                }

                if (request.Strength is { } str)
                {
                    SetOrCreateStat(edit, config, character, Stats.BaseStrength, str);
                }

                if (request.Agility is { } agi)
                {
                    SetOrCreateStat(edit, config, character, Stats.BaseAgility, agi);
                }

                if (request.Vitality is { } vit)
                {
                    SetOrCreateStat(edit, config, character, Stats.BaseVitality, vit);
                }

                if (request.Energy is { } ene)
                {
                    SetOrCreateStat(edit, config, character, Stats.BaseEnergy, ene);
                }

                if (request.Leadership is { } cmd)
                {
                    SetOrCreateStat(edit, config, character, Stats.BaseLeadership, cmd);
                }

                if (request.Money is { } money)
                {
                    character.Inventory ??= edit.CreateNew<ItemStorage>();
                    character.Inventory.Money = money;
                }

                if (request.VaultMoney is { } vaultMoney)
                {
                    account.Vault ??= edit.CreateNew<ItemStorage>();
                    account.Vault.Money = vaultMoney;
                }

                if (!string.IsNullOrWhiteSpace(request.Map))
                {
                    var targetMap = ResolveMap(config, request.Map)!;
                    character.CurrentMap = targetMap;
                }

                if (request.X is { } x)
                {
                    character.PositionX = (byte)x;
                }

                if (request.Y is { } y)
                {
                    character.PositionY = (byte)y;
                }

                if (!string.IsNullOrWhiteSpace(request.CharacterClass))
                {
                    character.CharacterClass = ResolveCharacterClass(config, request.CharacterClass)!;
                }

                if (!string.IsNullOrWhiteSpace(request.CharacterStatus) && TryParseEnum<CharacterStatus>(request.CharacterStatus, out var status))
                {
                    character.CharacterStatus = status;
                }

                if (!string.IsNullOrWhiteSpace(request.State) && TryParseEnum<HeroState>(request.State, out var heroState))
                {
                    character.State = heroState;
                }

                if (request.PlayerKillCount is { } pkCount)
                {
                    character.PlayerKillCount = pkCount;
                }

                if (request.LegacyAvailablePoints is { } legacyPts)
                {
                    var state = LegacyTreeStateCodec.Decode(character.LegacyTreeState);
                    state.AvailablePoints = (ushort)legacyPts;
                    character.LegacyTreeState = LegacyTreeStateCodec.Encode(state);
                }

                if (!await edit.SaveChangesAsync(cancellationToken).ConfigureAwait(false))
                {
                    return Results.Problem("Falha ao salvar alteracoes do personagem no banco.");
                }

                loggerFactory.CreateLogger(typeof(LocalCharacterEditorEndpoints))
                    .LogInformation("MCP edited character '{Name}' (account '{Account}', kicked={Kicked}).", character.Name, account.LoginName, reservation.Kicked);

                return Results.Ok(new
                {
                    updated = true,
                    kicked = reservation.Kicked,
                    character = BuildCharacterDetail(account, character, false),
                });
            }
            finally
            {
                await loginServer.ReleaseAccountReservationAsync(lookupAccount.LoginName, reservation.ReservationId).ConfigureAwait(false);
            }
        });

        group.MapPost("/{characterName}/items", async (
            string characterName,
            AddCharacterItemRequest request,
            IPersistenceContextProvider persistence,
            IDataSource<GameConfiguration> configurations,
            ILoginServer loginServer,
            IServerProvider servers,
            ILoggerFactory loggerFactory,
            CancellationToken cancellationToken) =>
        {
            var config = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            var itemDef = ResolveItemDefinition(config, request.Group, request.Number, request.ItemSearch);
            if (itemDef is null)
            {
                return Results.NotFound(new { error = "Item nao encontrado. Informe group+number ou itemSearch." });
            }

            if (request.Level < 0 || request.Level > itemDef.MaximumItemLevel)
            {
                return Results.BadRequest(new { error = $"Level do item deve estar entre 0 e {itemDef.MaximumItemLevel}." });
            }

            var lookupAccount = await FindAccountByCharacterAsync(persistence, config, characterName, cancellationToken).ConfigureAwait(false);
            if (lookupAccount is null)
            {
                return Results.NotFound(new { error = $"Personagem '{characterName}' nao encontrado." });
            }

            var reservation = await AcquireOfflineReservationAsync(loginServer, servers, lookupAccount.LoginName, request.KickIfOnline, cancellationToken).ConfigureAwait(false);
            if (!reservation.Success)
            {
                return Results.Conflict(new { error = reservation.Error, online = true });
            }

            try
            {
                using var edit = persistence.CreateNewPlayerContext(config);
                var account = await edit.GetAccountByCharacterNameAsync(characterName, cancellationToken).ConfigureAwait(false);
                var character = account?.Characters.FirstOrDefault(c => string.Equals(c.Name, characterName, StringComparison.OrdinalIgnoreCase));
                if (account is null || character is null)
                {
                    return Results.NotFound(new { error = $"Personagem '{characterName}' nao encontrado." });
                }

                ItemStorage storage;
                if (request.ToVault)
                {
                    account.Vault ??= edit.CreateNew<ItemStorage>();
                    storage = account.Vault;
                }
                else
                {
                    character.Inventory ??= edit.CreateNew<ItemStorage>();
                    storage = character.Inventory;
                }

                var detached = new PreviewStorage(storage);
                Func<Item, bool> ignoreWithoutPlace = _ => false;
                var grid = request.ToVault
                    ? new Storage(account.IsVaultExtended ? InventoryConstants.WarehouseSize * 2 : InventoryConstants.WarehouseSize, 0, 0, detached, ignoreWithoutPlace)
                    : new Storage(
                        InventoryConstants.GetInventorySize(character.InventoryExtensions),
                        InventoryConstants.EquippableSlotsCount,
                        0,
                        new ItemStorageAdapter(detached, 0, InventoryConstants.GetInventorySize(character.InventoryExtensions)),
                        ignoreWithoutPlace);

                var freeSlot = grid.CheckInvSpace(new Item { Definition = itemDef, Level = (byte)request.Level });
                if (freeSlot is null)
                {
                    return Results.Conflict(new { error = request.ToVault ? "Sem espaco no bau para este item." : "Sem espaco no inventario para este item." });
                }

                var newItem = BuildConfiguredItem(edit, config, itemDef, freeSlot.Value, request);
                storage.Items.Add(newItem);

                if (!await edit.SaveChangesAsync(cancellationToken).ConfigureAwait(false))
                {
                    return Results.Problem("Falha ao adicionar item no banco.");
                }

                loggerFactory.CreateLogger(typeof(LocalCharacterEditorEndpoints))
                    .LogInformation("MCP added item {Group}/{Number} +{Level} to '{Name}' (slot={Slot}, vault={Vault}).", itemDef.Group, itemDef.Number, request.Level, character.Name, freeSlot.Value, request.ToVault);

                return Results.Ok(new
                {
                    added = true,
                    characterName = character.Name,
                    toVault = request.ToVault,
                    slot = freeSlot.Value,
                    item = SummarizeItem(newItem),
                });
            }
            finally
            {
                await loginServer.ReleaseAccountReservationAsync(lookupAccount.LoginName, reservation.ReservationId).ConfigureAwait(false);
            }
        });

        group.MapDelete("/{characterName}/items/{slot:int}", async (
            string characterName,
            int slot,
            bool? fromVault,
            bool? kickIfOnline,
            IPersistenceContextProvider persistence,
            IDataSource<GameConfiguration> configurations,
            ILoginServer loginServer,
            IServerProvider servers,
            ILoggerFactory loggerFactory,
            CancellationToken cancellationToken) =>
        {
            if (slot is < 0 or > byte.MaxValue)
            {
                return Results.BadRequest(new { error = "Slot deve estar entre 0 e 255." });
            }

            var config = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            var lookupAccount = await FindAccountByCharacterAsync(persistence, config, characterName, cancellationToken).ConfigureAwait(false);
            if (lookupAccount is null)
            {
                return Results.NotFound(new { error = $"Personagem '{characterName}' nao encontrado." });
            }

            var reservation = await AcquireOfflineReservationAsync(loginServer, servers, lookupAccount.LoginName, kickIfOnline ?? false, cancellationToken).ConfigureAwait(false);
            if (!reservation.Success)
            {
                return Results.Conflict(new { error = reservation.Error, online = true });
            }

            try
            {
                using var edit = persistence.CreateNewPlayerContext(config);
                var account = await edit.GetAccountByCharacterNameAsync(characterName, cancellationToken).ConfigureAwait(false);
                var character = account?.Characters.FirstOrDefault(c => string.Equals(c.Name, characterName, StringComparison.OrdinalIgnoreCase));
                if (account is null || character is null)
                {
                    return Results.NotFound(new { error = $"Personagem '{characterName}' nao encontrado." });
                }

                var storage = (fromVault ?? false) ? account.Vault : character.Inventory;
                var item = storage?.Items.FirstOrDefault(i => i.ItemSlot == (byte)slot);
                if (storage is null || item is null)
                {
                    return Results.NotFound(new { error = $"Nenhum item encontrado no slot {slot}." });
                }

                var removedInfo = SummarizeItem(item);
                storage.Items.Remove(item);
                await edit.DeleteAsync(item).ConfigureAwait(false);

                if (!await edit.SaveChangesAsync(cancellationToken).ConfigureAwait(false))
                {
                    return Results.Problem("Falha ao remover item do banco.");
                }

                loggerFactory.CreateLogger(typeof(LocalCharacterEditorEndpoints))
                    .LogInformation("MCP removed item from slot {Slot} of '{Name}' (vault={Vault}).", slot, character.Name, fromVault ?? false);

                return Results.Ok(new
                {
                    deleted = true,
                    characterName = character.Name,
                    fromVault = fromVault ?? false,
                    slot,
                    item = removedInfo,
                });
            }
            finally
            {
                await loginServer.ReleaseAccountReservationAsync(lookupAccount.LoginName, reservation.ReservationId).ConfigureAwait(false);
            }
        });

        return endpoints;
    }

    private static Item BuildConfiguredItem(
        IContext context,
        GameConfiguration config,
        ItemDefinition itemDef,
        byte slot,
        AddCharacterItemRequest request)
    {
        var item = context.CreateNew<Item>();
        item.Definition = itemDef;
        item.ItemSlot = slot;
        item.Level = (byte)request.Level;
        item.Durability = itemDef.Durability;
        item.HasSkill = request.Skill && itemDef.Skill is not null;

        var possibleOptions = itemDef.PossibleItemOptions
            .SelectMany(d => d.PossibleOptions)
            .Distinct()
            .ToList();

        if (request.Luck)
        {
            var luckOpt = possibleOptions.FirstOrDefault(o => o.OptionType?.Id == ItemOptionTypes.Luck.Id);
            if (luckOpt is not null)
            {
                var link = context.CreateNew<ItemOptionLink>();
                link.ItemOption = luckOpt;
                link.Level = 1;
                item.ItemOptions.Add(link);
            }
        }

        if (request.OptionLevel > 0)
        {
            var normalOpt = possibleOptions.FirstOrDefault(o => o.OptionType?.Id == ItemOptionTypes.Option.Id);
            if (normalOpt is not null)
            {
                var maxOptLvl = normalOpt.LevelDependentOptions.Count > 0
                    ? normalOpt.LevelDependentOptions.Max(l => l.Level)
                    : 4;
                var link = context.CreateNew<ItemOptionLink>();
                link.ItemOption = normalOpt;
                link.Level = Math.Clamp(request.OptionLevel, 1, maxOptLvl);
                item.ItemOptions.Add(link);
            }
        }

        if (request.FullExcellent)
        {
            foreach (var excOpt in possibleOptions.Where(o => o.OptionType?.Id == ItemOptionTypes.Excellent.Id))
            {
                var link = context.CreateNew<ItemOptionLink>();
                link.ItemOption = excOpt;
                link.Level = 1;
                item.ItemOptions.Add(link);
            }
        }

        if (request.Ancient)
        {
            var ancientEntry = config.ItemSetGroups
                .Where(sg => !sg.AlwaysApplies || sg.Items.Any(i => i.AncientSetDiscriminator > 0))
                .SelectMany(sg => sg.Items)
                .FirstOrDefault(ios => ios.ItemDefinition?.GetId() == itemDef.GetId() && ios.AncientSetDiscriminator > 0);
            if (ancientEntry is not null)
            {
                item.ItemSetGroups.Add(ancientEntry);
                if (ancientEntry.BonusOption is { } bonusOpt)
                {
                    var bonusLvl = bonusOpt.LevelDependentOptions.Count > 0
                        ? bonusOpt.LevelDependentOptions.Max(l => l.Level)
                        : 2;
                    var link = context.CreateNew<ItemOptionLink>();
                    link.ItemOption = bonusOpt;
                    link.Level = bonusLvl;
                    item.ItemOptions.Add(link);
                }
            }
        }

        return item;
    }

    private static void SetOrCreateStat(IContext context, GameConfiguration config, Character character, AttributeDefinition statDef, float value)
    {
        var existing = character.Attributes.FirstOrDefault(a => a.Definition.Id == statDef.Id);
        if (existing is not null)
        {
            existing.Value = value;
            return;
        }

        var trackedDef = config.Attributes.FirstOrDefault(a => a.Id == statDef.Id) ?? statDef;
        var created = context.CreateNew<StatAttribute>(trackedDef, value);
        character.Attributes.Add(created);
    }

    private static float GetStatValue(Character character, AttributeDefinition statDef)
        => character.Attributes.FirstOrDefault(a => a.Definition.Id == statDef.Id)?.Value ?? 0f;

    private static async ValueTask<Account?> FindAccountByCharacterAsync(
        IPersistenceContextProvider persistence,
        GameConfiguration config,
        string characterName,
        CancellationToken cancellationToken)
    {
        using var context = persistence.CreateNewPlayerContext(config);
        return await context.GetAccountByCharacterNameAsync(characterName, cancellationToken).ConfigureAwait(false);
    }

    private static async ValueTask<bool> TryDisconnectAccountAsync(
        IServerProvider servers,
        ILoginServer loginServer,
        string loginName)
    {
        var snapshot = await loginServer.GetSnapshotAsync().ConfigureAwait(false);
        var entry = snapshot.FirstOrDefault(e => string.Equals(e.Key, loginName, StringComparison.OrdinalIgnoreCase));
        if (entry.Key is null)
        {
            return false;
        }

        var server = servers.Servers.OfType<IGameServer>().FirstOrDefault(s => s.Id == entry.Value);
        if (server is null)
        {
            return false;
        }

        return await server.DisconnectAccountAsync(entry.Key).ConfigureAwait(false);
    }

    private static async ValueTask<ReservationResult> AcquireOfflineReservationAsync(
        ILoginServer loginServer,
        IServerProvider servers,
        string loginName,
        bool kickIfOnline,
        CancellationToken cancellationToken)
    {
        var reservationId = System.Security.Cryptography.RandomNumberGenerator.GetInt32(byte.MaxValue + 1, int.MaxValue);
        if (await loginServer.TryReserveAccountAsync(loginName, reservationId).ConfigureAwait(false))
        {
            return new ReservationResult(true, reservationId, false, string.Empty);
        }

        if (!kickIfOnline)
        {
            return new ReservationResult(
                false,
                reservationId,
                false,
                $"A conta '{loginName}' esta online. Desconecte-a primeiro ou informe kick_if_online=true.");
        }

        var kicked = await TryDisconnectAccountAsync(servers, loginServer, loginName).ConfigureAwait(false);
        for (var attempt = 0; attempt < 15; attempt++)
        {
            await Task.Delay(200, cancellationToken).ConfigureAwait(false);
            if (await loginServer.TryReserveAccountAsync(loginName, reservationId).ConfigureAwait(false))
            {
                return new ReservationResult(true, reservationId, kicked, string.Empty);
            }
        }

        return new ReservationResult(
            false,
            reservationId,
            kicked,
            $"Nao foi possivel obter reserva offline para '{loginName}' apos tentativa de desconexao.");
    }

    private static object BuildCharacterSummary(Character c) => new
    {
        id = c.GetId(),
        slot = c.CharacterSlot,
        name = c.Name,
        classNumber = c.CharacterClass?.Number,
        className = LocalNpcBuilderEndpoints.CleanLocalizedName(c.CharacterClass?.Name),
        level = (int)GetStatValue(c, Stats.Level),
        masterLevel = (int)GetStatValue(c, Stats.MasterLevel),
        resets = (int)GetStatValue(c, Stats.Resets),
        levelUpPoints = c.LevelUpPoints,
        strength = (int)GetStatValue(c, Stats.BaseStrength),
        agility = (int)GetStatValue(c, Stats.BaseAgility),
        vitality = (int)GetStatValue(c, Stats.BaseVitality),
        energy = (int)GetStatValue(c, Stats.BaseEnergy),
        leadership = (int)GetStatValue(c, Stats.BaseLeadership),
        money = c.Inventory?.Money ?? 0,
        mapNumber = c.CurrentMap?.Number,
        mapName = LocalNpcBuilderEndpoints.CleanLocalizedName(c.CurrentMap?.Name),
        x = c.PositionX,
        y = c.PositionY,
        characterStatus = c.CharacterStatus.ToString(),
        heroState = c.State.ToString(),
    };

    private static object BuildCharacterDetail(Account account, Character c, bool online)
    {
        var legacy = LegacyTreeStateCodec.Decode(c.LegacyTreeState);
        return new
        {
            accountLogin = account.LoginName,
            online,
            id = c.GetId(),
            slot = c.CharacterSlot,
            name = c.Name,
            classNumber = c.CharacterClass?.Number,
            className = LocalNpcBuilderEndpoints.CleanLocalizedName(c.CharacterClass?.Name),
            level = (int)GetStatValue(c, Stats.Level),
            masterLevel = (int)GetStatValue(c, Stats.MasterLevel),
            resets = (int)GetStatValue(c, Stats.Resets),
            experience = c.Experience,
            masterExperience = c.MasterExperience,
            levelUpPoints = c.LevelUpPoints,
            masterLevelUpPoints = c.MasterLevelUpPoints,
            strength = (int)GetStatValue(c, Stats.BaseStrength),
            agility = (int)GetStatValue(c, Stats.BaseAgility),
            vitality = (int)GetStatValue(c, Stats.BaseVitality),
            energy = (int)GetStatValue(c, Stats.BaseEnergy),
            leadership = (int)GetStatValue(c, Stats.BaseLeadership),
            money = c.Inventory?.Money ?? 0,
            vaultMoney = account.Vault?.Money ?? 0,
            mapNumber = c.CurrentMap?.Number,
            mapName = LocalNpcBuilderEndpoints.CleanLocalizedName(c.CurrentMap?.Name),
            x = c.PositionX,
            y = c.PositionY,
            characterStatus = c.CharacterStatus.ToString(),
            heroState = c.State.ToString(),
            playerKillCount = c.PlayerKillCount,
            legacyTree = new
            {
                availablePoints = legacy.AvailablePoints,
                resetCount = legacy.ResetCount,
                defeatedBossCount = legacy.DefeatedBosses.Count,
                unlockedNodeCount = legacy.NodeRanks.Count,
            },
            skills = c.LearnedSkills.OrderBy(s => s.Skill?.Number).Select(s => new
            {
                number = s.Skill?.Number,
                name = LocalNpcBuilderEndpoints.CleanLocalizedName(s.Skill?.Name),
                level = s.Level,
            }).ToArray(),
            inventory = (c.Inventory?.Items ?? Array.Empty<Item>()).OrderBy(i => i.ItemSlot).Select(SummarizeItem).ToArray(),
            vault = (account.Vault?.Items ?? Array.Empty<Item>()).OrderBy(i => i.ItemSlot).Select(SummarizeItem).ToArray(),
        };
    }

    private static object SummarizeItem(Item i) => new
    {
        slot = i.ItemSlot,
        equipped = i.ItemSlot < InventoryConstants.EquippableSlotsCount,
        group = i.Definition?.Group,
        number = i.Definition?.Number,
        name = LocalNpcBuilderEndpoints.CleanLocalizedName(i.Definition?.Name),
        level = i.Level,
        durability = i.Durability,
        hasSkill = i.HasSkill,
        hasLuck = i.ItemOptions.Any(o => o.ItemOption?.OptionType?.Id == ItemOptionTypes.Luck.Id),
        excellentCount = i.ItemOptions.Count(o => o.ItemOption?.OptionType?.Id == ItemOptionTypes.Excellent.Id),
        isAncient = i.ItemSetGroups.Any(s => s.AncientSetDiscriminator > 0),
    };

    private sealed record ReservationResult(bool Success, int ReservationId, bool Kicked, string Error);

    private sealed class PreviewStorage : ItemStorage
    {
        internal PreviewStorage(ItemStorage source)
        {
            this.Items = source.Items.Select(i => new Item
            {
                Definition = i.Definition,
                ItemSlot = i.ItemSlot,
                Level = i.Level,
            }).ToList();
        }
    }

    /// <summary>Optional field patch applied to an offline character.</summary>
    /// <param name="Level">New character level (1..MaxSafeLevel).</param>
    /// <param name="MasterLevel">New master level.</param>
    /// <param name="Resets">New reset count.</param>
    /// <param name="Experience">Explicit cumulative experience (auto-aligned if omitted while changing Level).</param>
    /// <param name="MasterExperience">Explicit master experience.</param>
    /// <param name="LevelUpPoints">Remaining normal stat points.</param>
    /// <param name="MasterLevelUpPoints">Remaining master skill points.</param>
    /// <param name="Strength">Base strength (0..65535).</param>
    /// <param name="Agility">Base agility (0..65535).</param>
    /// <param name="Vitality">Base vitality (0..65535).</param>
    /// <param name="Energy">Base energy (0..65535).</param>
    /// <param name="Leadership">Base leadership/command (0..65535).</param>
    /// <param name="Money">Character inventory Zen.</param>
    /// <param name="VaultMoney">Account vault Zen.</param>
    /// <param name="Map">Target map number or name.</param>
    /// <param name="X">Target X coordinate (0..255).</param>
    /// <param name="Y">Target Y coordinate (0..255).</param>
    /// <param name="CharacterClass">Target class number or name.</param>
    /// <param name="CharacterStatus">Target status: Normal, Banned, or GameMaster.</param>
    /// <param name="State">Target HeroState.</param>
    /// <param name="PlayerKillCount">Target PK kill count.</param>
    /// <param name="LegacyAvailablePoints">Available points on the Legacy Tree.</param>
    /// <param name="RenameTo">New unique character name (1..10 printable ASCII chars without spaces).</param>
    /// <param name="KickIfOnline">Disconnect the online account before editing if true.</param>
    public sealed record EditCharacterRequest(
        int? Level = null,
        int? MasterLevel = null,
        int? Resets = null,
        long? Experience = null,
        long? MasterExperience = null,
        int? LevelUpPoints = null,
        int? MasterLevelUpPoints = null,
        int? Strength = null,
        int? Agility = null,
        int? Vitality = null,
        int? Energy = null,
        int? Leadership = null,
        int? Money = null,
        int? VaultMoney = null,
        string? Map = null,
        int? X = null,
        int? Y = null,
        string? CharacterClass = null,
        string? CharacterStatus = null,
        string? State = null,
        int? PlayerKillCount = null,
        int? LegacyAvailablePoints = null,
        string? RenameTo = null,
        bool KickIfOnline = false);

    /// <summary>Request payload to add a configured item into a character's inventory or vault.</summary>
    /// <param name="Group">Optional item group (0..15).</param>
    /// <param name="Number">Optional item number.</param>
    /// <param name="ItemSearch">Optional item name search when group+number are omitted.</param>
    /// <param name="Level">Item level (default 0).</param>
    /// <param name="Luck">Add Luck option if supported.</param>
    /// <param name="Skill">Add item skill if supported.</param>
    /// <param name="OptionLevel">Normal option level (0..4).</param>
    /// <param name="FullExcellent">Add all Excellent options supported by the item.</param>
    /// <param name="Ancient">Attach Ancient set + max Ancient Bonus if the item belongs to an Ancient set.</param>
    /// <param name="ToVault">Place into the account vault instead of character inventory.</param>
    /// <param name="KickIfOnline">Disconnect the online account before editing if true.</param>
    public sealed record AddCharacterItemRequest(
        byte? Group = null,
        short? Number = null,
        string? ItemSearch = null,
        int Level = 0,
        bool Luck = false,
        bool Skill = false,
        int OptionLevel = 0,
        bool FullExcellent = false,
        bool Ancient = false,
        bool ToVault = false,
        bool KickIfOnline = false);
}
