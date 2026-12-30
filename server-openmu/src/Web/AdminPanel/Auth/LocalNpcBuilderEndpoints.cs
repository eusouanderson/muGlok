// <copyright file="LocalNpcBuilderEndpoints.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.Web.AdminPanel.Auth;

using System.Net;
using System.Threading;
using Microsoft.AspNetCore.Builder;
using Microsoft.AspNetCore.Http;
using Microsoft.AspNetCore.Routing;
using Microsoft.Extensions.Logging;
using MUnique.OpenMU.DataModel;
using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.Persistence;

/// <summary>
/// Loopback-only REST endpoints used by the local <c>tools/muglok-npc-mcp</c> MCP server
/// to list maps/NPCs and create, move, or remove NPC spawns live in-game and in PostgreSQL.
/// </summary>
public static class LocalNpcBuilderEndpoints
{
    /// <summary>Base path for all local NPC builder endpoints.</summary>
    public const string BasePath = "/api/local/npcs";

    /// <summary>
    /// Checks whether a request originates from loopback and is NOT arriving on the isolated public register port.
    /// </summary>
    /// <param name="remoteIp">The remote IP address.</param>
    /// <param name="localPort">The local port handling the request.</param>
    /// <param name="publicRegisterPort">The configured public registration port.</param>
    /// <returns><c>true</c> only for local non-public requests.</returns>
    public static bool IsLocalAllowed(IPAddress? remoteIp, int localPort, int publicRegisterPort)
    {
        if (localPort == publicRegisterPort)
        {
            return false;
        }

        if (remoteIp is null)
        {
            return false;
        }

        return IPAddress.IsLoopback(remoteIp);
    }

    /// <summary>
    /// Strips OpenMU's serialized localization suffix (e.g. <c>||de=...||@src=...</c>) to yield a clean display name.
    /// </summary>
    /// <param name="rawValue">The raw localized string value.</param>
    /// <returns>The primary display label.</returns>
    public static string CleanLocalizedName(string? rawValue)
    {
        if (string.IsNullOrWhiteSpace(rawValue))
        {
            return string.Empty;
        }

        var idx = rawValue.IndexOf("||", StringComparison.Ordinal);
        return (idx >= 0 ? rawValue[..idx] : rawValue).Trim();
    }

    /// <summary>
    /// Parses a <see cref="Direction"/> from either an integer (<c>0..8</c>) or name (e.g. <c>South</c>).
    /// </summary>
    /// <param name="raw">The raw direction string.</param>
    /// <param name="direction">The parsed direction.</param>
    /// <returns><c>true</c> when valid.</returns>
    public static bool TryParseDirection(string? raw, out Direction direction)
    {
        if (string.IsNullOrWhiteSpace(raw))
        {
            direction = Direction.South;
            return true;
        }

        var trimmed = raw.Trim();
        if (int.TryParse(trimmed, out var num) && Enum.IsDefined(typeof(Direction), num))
        {
            direction = (Direction)num;
            return true;
        }

        if (Enum.TryParse<Direction>(trimmed, ignoreCase: true, out var parsed) && Enum.IsDefined(parsed))
        {
            direction = parsed;
            return true;
        }

        direction = Direction.Undefined;
        return false;
    }

    /// <summary>
    /// Validates spawn coordinates and quantity bounds.
    /// </summary>
    /// <param name="x">The horizontal coordinate (<c>0..255</c>).</param>
    /// <param name="y">The vertical coordinate (<c>0..255</c>).</param>
    /// <param name="quantity">The spawn count (<c>1..50</c>).</param>
    /// <param name="error">A PT-BR error description when invalid.</param>
    /// <returns><c>true</c> when valid.</returns>
    public static bool TryValidateSpawnBounds(int x, int y, int quantity, out string error)
    {
        if (x is < 0 or > 255 || y is < 0 or > 255)
        {
            error = "Coordenadas X e Y devem estar entre 0 e 255.";
            return false;
        }

        if (quantity is < 1 or > 50)
        {
            error = "A quantidade deve estar entre 1 e 50.";
            return false;
        }

        error = string.Empty;
        return true;
    }

    /// <summary>
    /// Maps all loopback-only <c>/api/local/npcs/*</c> endpoints.
    /// </summary>
    /// <param name="endpoints">The endpoint route builder.</param>
    /// <returns>The configured <see cref="IEndpointRouteBuilder"/>.</returns>
    public static IEndpointRouteBuilder MapLocalNpcBuilderEndpoints(this IEndpointRouteBuilder endpoints)
    {
        var group = endpoints.MapGroup(BasePath)
            .AllowAnonymous()
            .DisableAntiforgery()
            .AddEndpointFilter(async (invocationContext, next) =>
            {
                var http = invocationContext.HttpContext;
                if (!IsLocalAllowed(http.Connection.RemoteIpAddress, http.Connection.LocalPort, PublicRegistrationEndpoints.GetConfiguredPublicPort()))
                {
                    return Results.NotFound();
                }

                return await next(invocationContext).ConfigureAwait(false);
            });

        group.MapGet("/maps", async (
            IDataSource<GameConfiguration> configurations,
            CancellationToken cancellationToken) =>
        {
            var config = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            var maps = config.Maps
                .OrderBy(m => m.Number)
                .Select(m => new
                {
                    id = m.GetId(),
                    number = m.Number,
                    name = CleanLocalizedName(m.Name),
                    npcSpawnCount = m.MonsterSpawns.Count(s => s.MonsterDefinition is { ObjectKind: not NpcObjectKind.Monster }),
                    totalSpawnCount = m.MonsterSpawns.Count,
                })
                .ToArray();
            return Results.Ok(new { maps });
        });

        group.MapGet("/definitions", async (
            string? search,
            bool? onlyNpcs,
            IDataSource<GameConfiguration> configurations,
            CancellationToken cancellationToken) =>
        {
            var config = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            var filterNpcs = onlyNpcs ?? true;
            var query = config.Monsters.AsEnumerable();
            if (filterNpcs)
            {
                query = query.Where(m => m.ObjectKind != NpcObjectKind.Monster);
            }

            if (!string.IsNullOrWhiteSpace(search))
            {
                var needle = search.Trim();
                query = query.Where(m =>
                    m.Number.ToString().Equals(needle, StringComparison.OrdinalIgnoreCase)
                    || CleanLocalizedName(m.Designation).Contains(needle, StringComparison.OrdinalIgnoreCase));
            }

            var definitions = query
                .OrderBy(m => m.Number)
                .Take(100)
                .Select(m => new
                {
                    id = m.GetId(),
                    number = m.Number,
                    name = CleanLocalizedName(m.Designation),
                    objectKind = m.ObjectKind.ToString(),
                    npcWindow = m.NpcWindow.ToString(),
                    hasMerchantStore = m.MerchantStore is not null,
                })
                .ToArray();
            return Results.Ok(new { definitions });
        });

        group.MapGet("/spawns", async (
            string? map,
            bool? onlyNpcs,
            IDataSource<GameConfiguration> configurations,
            CancellationToken cancellationToken) =>
        {
            var config = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            var filterNpcs = onlyNpcs ?? true;
            var selectedMap = ResolveMap(config, map);
            if (!string.IsNullOrWhiteSpace(map) && selectedMap is null)
            {
                return Results.NotFound(new { error = $"Mapa '{map}' nao encontrado." });
            }

            var maps = selectedMap is not null ? new[] { selectedMap } : config.Maps.OrderBy(m => m.Number).ToArray();
            var spawns = maps
                .SelectMany(m => m.MonsterSpawns
                    .Where(s => !filterNpcs || s.MonsterDefinition is { ObjectKind: not NpcObjectKind.Monster })
                    .Select(s => new
                    {
                        spawnId = s.GetId(),
                        mapNumber = m.Number,
                        mapName = CleanLocalizedName(m.Name),
                        npcNumber = s.MonsterDefinition?.Number ?? (short)-1,
                        npcName = CleanLocalizedName(s.MonsterDefinition?.Designation),
                        x1 = s.X1,
                        y1 = s.Y1,
                        x2 = s.X2,
                        y2 = s.Y2,
                        direction = s.Direction.ToString(),
                        directionValue = (int)s.Direction,
                        quantity = s.Quantity,
                        isNpc = s.MonsterDefinition is { ObjectKind: not NpcObjectKind.Monster },
                    }))
                .OrderBy(s => s.mapNumber)
                .ThenBy(s => s.npcNumber)
                .ThenBy(s => s.x1)
                .Take(250)
                .ToArray();
            return Results.Ok(new { spawns });
        });

        group.MapPost("/spawns", async (
            CreateNpcSpawnRequest request,
            IPersistenceContextProvider persistence,
            IDataSource<GameConfiguration> configurations,
            ILoggerFactory loggerFactory,
            CancellationToken cancellationToken) =>
        {
            var logger = loggerFactory.CreateLogger(typeof(LocalNpcBuilderEndpoints));
            var quantity = request.Quantity <= 0 ? 1 : request.Quantity;
            if (!TryValidateSpawnBounds(request.X, request.Y, quantity, out var boundsError))
            {
                return Results.BadRequest(new { error = boundsError });
            }

            if (!TryParseDirection(request.Direction, out var direction))
            {
                return Results.BadRequest(new { error = $"Direcao invalida: '{request.Direction}'." });
            }

            var ownerConfig = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            var configId = ownerConfig.GetId();

            using var context = persistence.CreateNewContext();
            if (context is IConfigurationEditContext editContext)
            {
                await editContext.BeginConfigurationEditAsync(cancellationToken).ConfigureAwait(false);
            }

            var config = await context.GetByIdAsync<GameConfiguration>(configId, cancellationToken).ConfigureAwait(false);
            if (config is null)
            {
                return Results.Problem("Configuracao ativa nao encontrada.");
            }

            var targetMap = ResolveMap(config, request.Map);
            if (targetMap is null)
            {
                return Results.NotFound(new { error = $"Mapa '{request.Map}' nao encontrado." });
            }

            var npcDef = ResolveNpcDefinition(config, request.Npc, request.AllowMonsters);
            if (npcDef is null)
            {
                return Results.NotFound(new { error = $"NPC/Monstro '{request.Npc}' nao encontrado." });
            }

            var spawn = context.CreateNew<MonsterSpawnArea>();
            spawn.GameMap = targetMap;
            spawn.MonsterDefinition = npcDef;
            spawn.X1 = (byte)request.X;
            spawn.Y1 = (byte)request.Y;
            spawn.X2 = (byte)request.X;
            spawn.Y2 = (byte)request.Y;
            spawn.Direction = direction;
            spawn.Quantity = (short)quantity;
            spawn.SpawnTrigger = SpawnTrigger.Automatic;
            targetMap.MonsterSpawns.Add(spawn);

            if (!await context.SaveChangesAsync(cancellationToken).ConfigureAwait(false))
            {
                return Results.Problem("Falha ao persistir MonsterSpawnArea no banco.");
            }

            var mapName = CleanLocalizedName(targetMap.Name);
            var npcName = CleanLocalizedName(npcDef.Designation);
            logger.LogInformation("MCP created NPC spawn {SpawnId}: {NpcName} (#{NpcNumber}) on {MapName} ({MapNumber}) at ({X},{Y}) dir={Dir}.", spawn.GetId(), npcName, npcDef.Number, mapName, targetMap.Number, request.X, request.Y, direction);

            return Results.Created(
                $"{BasePath}/spawns/{spawn.GetId()}",
                new
                {
                    spawnId = spawn.GetId(),
                    mapNumber = targetMap.Number,
                    mapName,
                    npcNumber = npcDef.Number,
                    npcName,
                    x = request.X,
                    y = request.Y,
                    direction = direction.ToString(),
                    directionValue = (int)direction,
                    quantity,
                    liveSpawned = true,
                });
        });

        group.MapPut("/spawns/{id:guid}", async (
            Guid id,
            MoveNpcSpawnRequest request,
            IPersistenceContextProvider persistence,
            IDataSource<GameConfiguration> configurations,
            ILoggerFactory loggerFactory,
            CancellationToken cancellationToken) =>
        {
            if (!TryValidateSpawnBounds(request.X, request.Y, 1, out var boundsError))
            {
                return Results.BadRequest(new { error = boundsError });
            }

            if (!TryParseDirection(request.Direction, out var direction))
            {
                return Results.BadRequest(new { error = $"Direcao invalida: '{request.Direction}'." });
            }

            var ownerConfig = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            var configId = ownerConfig.GetId();

            using var context = persistence.CreateNewContext();
            if (context is IConfigurationEditContext editContext)
            {
                await editContext.BeginConfigurationEditAsync(cancellationToken).ConfigureAwait(false);
            }

            var config = await context.GetByIdAsync<GameConfiguration>(configId, cancellationToken).ConfigureAwait(false);
            var spawn = config?.Maps.SelectMany(m => m.MonsterSpawns).FirstOrDefault(s => s.GetId() == id);
            if (spawn is null)
            {
                return Results.NotFound(new { error = $"Spawn '{id}' nao encontrado." });
            }

            spawn.X1 = (byte)request.X;
            spawn.Y1 = (byte)request.Y;
            spawn.X2 = (byte)request.X;
            spawn.Y2 = (byte)request.Y;
            spawn.Direction = direction;

            if (!await context.SaveChangesAsync(cancellationToken).ConfigureAwait(false))
            {
                return Results.Problem("Falha ao atualizar spawn no banco.");
            }

            loggerFactory.CreateLogger(typeof(LocalNpcBuilderEndpoints))
                .LogInformation("MCP moved NPC spawn {SpawnId} to ({X},{Y}) dir={Dir}.", id, request.X, request.Y, direction);

            return Results.Ok(new
            {
                spawnId = id,
                x = request.X,
                y = request.Y,
                direction = direction.ToString(),
                directionValue = (int)direction,
                liveUpdated = true,
            });
        });

        group.MapDelete("/spawns/{id:guid}", async (
            Guid id,
            IPersistenceContextProvider persistence,
            IDataSource<GameConfiguration> configurations,
            ILoggerFactory loggerFactory,
            CancellationToken cancellationToken) =>
        {
            var ownerConfig = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            var configId = ownerConfig.GetId();

            using var context = persistence.CreateNewContext();
            if (context is IConfigurationEditContext editContext)
            {
                await editContext.BeginConfigurationEditAsync(cancellationToken).ConfigureAwait(false);
            }

            var config = await context.GetByIdAsync<GameConfiguration>(configId, cancellationToken).ConfigureAwait(false);
            var ownerMap = config?.Maps.FirstOrDefault(m => m.MonsterSpawns.Any(s => s.GetId() == id));
            var spawn = ownerMap?.MonsterSpawns.FirstOrDefault(s => s.GetId() == id);
            if (ownerMap is null || spawn is null)
            {
                return Results.NotFound(new { error = $"Spawn '{id}' nao encontrado." });
            }

            ownerMap.MonsterSpawns.Remove(spawn);
            await context.DeleteAsync(spawn).ConfigureAwait(false);
            if (!await context.SaveChangesAsync(cancellationToken).ConfigureAwait(false))
            {
                return Results.Problem("Falha ao remover spawn do banco.");
            }

            loggerFactory.CreateLogger(typeof(LocalNpcBuilderEndpoints))
                .LogInformation("MCP deleted NPC spawn {SpawnId} from map {MapNumber}.", id, ownerMap.Number);

            return Results.Ok(new { deleted = true, spawnId = id });
        });

        group.MapPost("/ancient-test-shops", async (
            CreateAncientTestShopsRequest? request,
            IPersistenceContextProvider persistence,
            IDataSource<GameConfiguration> configurations,
            ILoggerFactory loggerFactory,
            CancellationToken cancellationToken) =>
        {
            var req = request ?? new CreateAncientTestShopsRequest();
            var mapKey = string.IsNullOrWhiteSpace(req.Map) ? "Lorencia" : req.Map;
            if (!TryParseDirection(req.Direction, out var direction))
            {
                return Results.BadRequest(new { error = $"Direcao invalida: '{req.Direction}'." });
            }

            if (req.Coordinates is not null)
            {
                foreach (var coord in req.Coordinates)
                {
                    if (!TryValidateSpawnBounds(coord.X, coord.Y, 1, out var boundsError))
                    {
                        return Results.BadRequest(new { error = boundsError });
                    }
                }
            }

            var ownerConfig = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            var configId = ownerConfig.GetId();

            using var context = persistence.CreateNewContext();
            if (context is IConfigurationEditContext editContext)
            {
                await editContext.BeginConfigurationEditAsync(cancellationToken).ConfigureAwait(false);
            }

            var config = await context.GetByIdAsync<GameConfiguration>(configId, cancellationToken).ConfigureAwait(false);
            if (config is null)
            {
                return Results.Problem("Configuracao ativa nao encontrada.");
            }

            var targetMap = ResolveMap(config, mapKey);
            if (targetMap is null)
            {
                return Results.NotFound(new { error = $"Mapa '{mapKey}' nao encontrado." });
            }

            var result = await AncientTestShopBuilder
                .CreateAncientTestShopsAsync(context, config, targetMap, req.Coordinates, direction)
                .ConfigureAwait(false);

            if (!await context.SaveChangesAsync(cancellationToken).ConfigureAwait(false))
            {
                return Results.Problem("Falha ao persistir lojas Ancient Full no banco.");
            }

            var mapName = CleanLocalizedName(targetMap.Name);
            loggerFactory.CreateLogger(typeof(LocalNpcBuilderEndpoints))
                .LogInformation(
                    "Created {MerchantCount} Ancient Full 1-Zen test shops ({SetCount} sets, {ItemCount} items; removed {Removed}) on {MapName}.",
                    result.Merchants.Count,
                    result.TotalSets,
                    result.TotalItems,
                    result.RemovedPrevious,
                    mapName);

            return Results.Ok(new
            {
                mapNumber = targetMap.Number,
                mapName,
                priceZen = GameLogic.PlugIns.AncientTestShopPricePlugIn.TestItemPriceZen,
                removedPrevious = result.RemovedPrevious,
                totalSets = result.TotalSets,
                totalItems = result.TotalItems,
                merchantCount = result.Merchants.Count,
                merchants = result.Merchants,
            });
        });

        group.MapDelete("/ancient-test-shops", async (
            IPersistenceContextProvider persistence,
            IDataSource<GameConfiguration> configurations,
            ILoggerFactory loggerFactory,
            CancellationToken cancellationToken) =>
        {
            var ownerConfig = await configurations.GetOwnerAsync(cancellationToken: cancellationToken).ConfigureAwait(false);
            var configId = ownerConfig.GetId();

            using var context = persistence.CreateNewContext();
            if (context is IConfigurationEditContext editContext)
            {
                await editContext.BeginConfigurationEditAsync(cancellationToken).ConfigureAwait(false);
            }

            var config = await context.GetByIdAsync<GameConfiguration>(configId, cancellationToken).ConfigureAwait(false);
            if (config is null)
            {
                return Results.Problem("Configuracao ativa nao encontrada.");
            }

            var removed = await AncientTestShopBuilder.RemoveExistingTestMerchantsAsync(context, config).ConfigureAwait(false);
            if (removed > 0 && !await context.SaveChangesAsync(cancellationToken).ConfigureAwait(false))
            {
                return Results.Problem("Falha ao remover lojas Ancient Full do banco.");
            }

            loggerFactory.CreateLogger(typeof(LocalNpcBuilderEndpoints))
                .LogInformation("Removed {Removed} Ancient Full 1-Zen test shops.", removed);

            return Results.Ok(new { deleted = true, removedCount = removed });
        });

        return endpoints;
    }

    private static GameMapDefinition? ResolveMap(GameConfiguration config, string? mapKey)
    {
        if (string.IsNullOrWhiteSpace(mapKey))
        {
            return null;
        }

        var trimmed = mapKey.Trim();
        if (short.TryParse(trimmed, out var number))
        {
            return config.Maps.FirstOrDefault(m => m.Number == number);
        }

        return config.Maps.FirstOrDefault(m =>
            string.Equals(CleanLocalizedName(m.Name), trimmed, StringComparison.OrdinalIgnoreCase))
            ?? config.Maps.FirstOrDefault(m =>
                CleanLocalizedName(m.Name).Contains(trimmed, StringComparison.OrdinalIgnoreCase));
    }

    private static MonsterDefinition? ResolveNpcDefinition(GameConfiguration config, string? npcKey, bool allowMonsters)
    {
        if (string.IsNullOrWhiteSpace(npcKey))
        {
            return null;
        }

        var trimmed = npcKey.Trim();
        var pool = allowMonsters
            ? config.Monsters.AsEnumerable()
            : config.Monsters.Where(m => m.ObjectKind != NpcObjectKind.Monster);

        if (short.TryParse(trimmed, out var number))
        {
            return config.Monsters.FirstOrDefault(m => m.Number == number && (allowMonsters || m.ObjectKind != NpcObjectKind.Monster))
                ?? (allowMonsters ? null : config.Monsters.FirstOrDefault(m => m.Number == number));
        }

        return pool.FirstOrDefault(m => string.Equals(CleanLocalizedName(m.Designation), trimmed, StringComparison.OrdinalIgnoreCase))
            ?? pool.FirstOrDefault(m => CleanLocalizedName(m.Designation).Contains(trimmed, StringComparison.OrdinalIgnoreCase));
    }

    /// <summary>Request payload for creating a spawn area.</summary>
    /// <param name="Map">Map name or number.</param>
    /// <param name="Npc">NPC/Monster designation or number.</param>
    /// <param name="X">Horizontal tile (0..255).</param>
    /// <param name="Y">Vertical tile (0..255).</param>
    /// <param name="Direction">Optional direction name or number (default South).</param>
    /// <param name="Quantity">Optional spawn quantity (default 1, max 50).</param>
    /// <param name="AllowMonsters">Whether combat monsters may be resolved.</param>
    public sealed record CreateNpcSpawnRequest(
        string? Map,
        string? Npc,
        int X,
        int Y,
        string? Direction = "South",
        int Quantity = 1,
        bool AllowMonsters = false);

    /// <summary>Request payload for moving an existing spawn area.</summary>
    /// <param name="X">Horizontal tile (0..255).</param>
    /// <param name="Y">Vertical tile (0..255).</param>
    /// <param name="Direction">Optional direction name or number (default South).</param>
    public sealed record MoveNpcSpawnRequest(
        int X,
        int Y,
        string? Direction = "South");

    /// <summary>Request payload for creating all Ancient Full 1-Zen test merchant NPCs.</summary>
    /// <param name="Map">Optional map name or number (default Lorencia).</param>
    /// <param name="Coordinates">Optional starting tile coordinates; extended in X+2 when more shops are needed.</param>
    /// <param name="Direction">Optional facing direction name or number (default South).</param>
    public sealed record CreateAncientTestShopsRequest(
        string? Map = "Lorencia",
        IReadOnlyList<AncientTestShopBuilder.SpawnCoord>? Coordinates = null,
        string? Direction = "South");
}
