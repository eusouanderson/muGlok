// <copyright file="ShadowClonePlayer.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameLogic.LegacyTree;

using System.Threading;
using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.DataModel.Entities;
using MUnique.OpenMU.GameLogic.Attributes;
using MUnique.OpenMU.GameLogic.Offline;
using MUnique.OpenMU.GameLogic.PlayerActions.Skills;
using MUnique.OpenMU.GameLogic.PlugIns;
using MUnique.OpenMU.GameLogic.Views;
using MUnique.OpenMU.GameLogic.Views.World;
using MUnique.OpenMU.Interfaces;
using MUnique.OpenMU.Pathfinding;
using MUnique.OpenMU.PlugIns;

/// <summary>
/// Ephemeral in-memory mirror clone of a player spawned during a Legacy of Power Shadow Clone Trial.
/// Shares the owner's class, visual equipment, learned skills, and 100% of base attributes,
/// fights strictly without potions, and disappears once resolved or timed out.
/// </summary>
public sealed class ShadowClonePlayer : Player
{
    private const int TickDelayMs = 550;
    private const double MaxLeashDistance = 22.0;

    private readonly CancellationTokenSource _aiCts = new();
    private Task? _aiTask;
    private DateTime _lastSafezoneNoticeUtc = DateTime.MinValue;

    /// <summary>
    /// Initializes a new instance of the <see cref="ShadowClonePlayer"/> class.
    /// </summary>
    public ShadowClonePlayer(IGameContext gameContext, Player owner, LegacyBossDefinition trialBoss, ushort trialMapNumber)
        : base(gameContext)
    {
        this.Owner = owner;
        this.OwnerCharacterId = owner.SelectedCharacter?.Id ?? Guid.Empty;
        this.TrialBoss = trialBoss;
        this.TrialMapNumber = trialMapNumber;
    }

    /// <summary>Gets the player who owns and must defeat this clone.</summary>
    public Player Owner { get; }

    /// <summary>Gets the owner character identifier.</summary>
    public Guid OwnerCharacterId { get; }

    /// <summary>Gets the Legacy boss whose reward is guarded by this clone.</summary>
    public LegacyBossDefinition TrialBoss { get; }

    /// <summary>Gets the map number where the trial started.</summary>
    public ushort TrialMapNumber { get; }

    /// <summary>Gets the UTC expiration timestamp for the trial.</summary>
    public DateTime ExpiresAtUtc { get; private set; }

    /// <summary>Gets or sets a value indicating whether the trial outcome has already been resolved.</summary>
    internal bool TrialResolved { get; set; }

    /// <inheritdoc />
    protected override bool IsPlayerStoreOpeningAfterEnterSupported => false;

    /// <summary>
    /// Builds a valid MU protocol name (maximum 10 characters) for the shadow clone.
    /// </summary>
    public static string BuildCloneName(string ownerName)
    {
        var baseName = string.IsNullOrWhiteSpace(ownerName) ? "Hero" : ownerName.Trim();
        var full = "S_" + baseName;
        return full.Length <= 10 ? full : full[..10];
    }

    /// <summary>
    /// Creates an in-memory mirror <see cref="Account"/> and <see cref="Character"/> copying class,
    /// appearance (equipped items slot &lt;= 11), learned skills, Legacy Tree state, and 100% of attributes.
    /// </summary>
    public static (Account Account, Character Character) CreateMirrorCharacter(Player owner, Point spawnPoint)
    {
        var source = owner.SelectedCharacter
                     ?? throw new InvalidOperationException("Owner has no selected character.");

        var account = new Persistence.BasicModel.Account
        {
            LoginName = $"__shadow_{Guid.NewGuid():N}",
            State = AccountState.Normal,
        };

        var cloneChar = new Persistence.BasicModel.Character
        {
            Id = Guid.NewGuid(),
            Name = BuildCloneName(source.Name),
            CharacterClass = source.CharacterClass,
            CurrentMap = owner.CurrentMap?.Definition ?? source.CurrentMap,
            PositionX = spawnPoint.X,
            PositionY = spawnPoint.Y,
            State = HeroState.PlayerKiller2ndStage,
            LegacyTreeState = source.LegacyTreeState?.ToArray(),
        };

        foreach (var attr in source.Attributes)
        {
            if (attr.Definition is null)
            {
                continue;
            }

            cloneChar.Attributes.Add(new Persistence.BasicModel.StatAttribute(attr.Definition, attr.Value));
        }

        var inventory = new Persistence.BasicModel.ItemStorage();
        if (source.Inventory is not null)
        {
            foreach (var item in source.Inventory.Items)
            {
                if (item.ItemSlot > 11 || item.Definition is null)
                {
                    continue;
                }

                var clonedItem = new Persistence.BasicModel.Item
                {
                    Definition = item.Definition,
                    Level = item.Level,
                    Durability = Math.Max(item.Durability, 1),
                    ItemSlot = item.ItemSlot,
                    HasSkill = item.HasSkill,
                    SocketCount = item.SocketCount,
                };

                foreach (var opt in item.ItemOptions)
                {
                    if (opt.ItemOption is null)
                    {
                        continue;
                    }

                    clonedItem.ItemOptions.Add(new Persistence.BasicModel.ItemOptionLink
                    {
                        ItemOption = opt.ItemOption,
                        Level = opt.Level,
                    });
                }

                inventory.Items.Add(clonedItem);
            }
        }

        cloneChar.Inventory = inventory;

        foreach (var learned in source.LearnedSkills)
        {
            if (learned.Skill is null)
            {
                continue;
            }

            cloneChar.LearnedSkills.Add(new Persistence.BasicModel.SkillEntry
            {
                Skill = learned.Skill,
                Level = learned.Level,
            });
        }

        account.Characters.Add(cloneChar);
        return (account, cloneChar);
    }

    /// <summary>
    /// Spawns this shadow clone on the owner's map and starts its combat AI loop.
    /// </summary>
    public async ValueTask<bool> SpawnAsync(Point spawnPoint, TimeSpan duration)
    {
        try
        {
            var (account, character) = CreateMirrorCharacter(this.Owner, spawnPoint);
            this.Account = account;
            this.ExpiresAtUtc = DateTime.UtcNow + duration;

            await this.PlayerState.TryAdvanceToAsync(GameLogic.PlayerState.LoginScreen).ConfigureAwait(false);
            await this.PlayerState.TryAdvanceToAsync(GameLogic.PlayerState.Authenticated).ConfigureAwait(false);
            await this.PlayerState.TryAdvanceToAsync(GameLogic.PlayerState.CharacterSelection).ConfigureAwait(false);

            await this.GameContext.AddPlayerAsync(this).ConfigureAwait(false);
            await this.SetSelectedCharacterAsync(character).ConfigureAwait(false);

            this.SetReclaimableAttributesToMaximum();
            if (this.Position != spawnPoint)
            {
                await this.MoveAsync(spawnPoint).ConfigureAwait(false);
            }

            this._aiTask = Task.Run(() => this.RunCombatLoopAsync(this._aiCts.Token));
            return true;
        }
        catch (Exception ex)
        {
            this.Logger.LogWarning(ex, "Failed to spawn Shadow Clone for {Owner}.", this.Owner.Name);
            await this.DespawnAsync().ConfigureAwait(false);
            return false;
        }
    }

    /// <summary>
    /// Stops the clone AI loop and cleanly removes the clone from the world.
    /// </summary>
    public async ValueTask DespawnAsync()
    {
        this.TrialResolved = true;
        try
        {
            await this._aiCts.CancelAsync().ConfigureAwait(false);
        }
        catch
        {
            // Ignore already disposed CTS.
        }

        try
        {
            await this.DisconnectAsync().ConfigureAwait(false);
        }
        catch (Exception ex)
        {
            this.Logger.LogDebug(ex, "Error disconnecting Shadow Clone.");
        }
    }

    /// <inheritdoc />
    protected override ICustomPlugInContainer<IViewPlugIn> CreateViewPlugInContainer() => NullViewPlugInContainer.Instance;

    /// <inheritdoc />
    protected override async ValueTask DisposeAsyncCore()
    {
        try
        {
            await this._aiCts.CancelAsync().ConfigureAwait(false);
        }
        catch
        {
            // Ignore.
        }

        if (this._aiTask is { } aiTask)
        {
            try
            {
                await aiTask.ConfigureAwait(false);
            }
            catch
            {
                // Ignore task cancellation exceptions.
            }
        }

        this._aiCts.Dispose();
        await base.DisposeAsyncCore().ConfigureAwait(false);
    }

    private async Task RunCombatLoopAsync(CancellationToken ct)
    {
        while (!ct.IsCancellationRequested && !this.TrialResolved && this.IsAlive)
        {
            try
            {
                await Task.Delay(TickDelayMs, ct).ConfigureAwait(false);
            }
            catch (OperationCanceledException)
            {
                break;
            }

            if (this.TrialResolved || !this.IsAlive)
            {
                break;
            }

            try
            {
                if (DateTime.UtcNow >= this.ExpiresAtUtc)
                {
                    await ShadowCloneTrialManager.HandleOwnerFailedAsync(this.Owner, "tempo esgotado").ConfigureAwait(false);
                    break;
                }

                if (this.Owner.PlayerState.CurrentState != GameLogic.PlayerState.EnteredWorld
                    || !this.Owner.IsAlive
                    || this.Owner.CurrentMap != this.CurrentMap)
                {
                    await ShadowCloneTrialManager.HandleOwnerFailedAsync(this.Owner, "você saiu do duelo").ConfigureAwait(false);
                    break;
                }

                if (this.Owner.IsAtSafezone())
                {
                    if (DateTime.UtcNow - this._lastSafezoneNoticeUtc > TimeSpan.FromSeconds(10))
                    {
                        this._lastSafezoneNoticeUtc = DateTime.UtcNow;
                        await this.Owner.InvokeViewPlugInAsync<IShowMessagePlugIn>(v =>
                            v.ShowMessageAsync("[Provação da Sombra] Saia da zona segura para enfrentar sua Sombra!", MessageType.BlueNormal)).ConfigureAwait(false);
                    }

                    continue;
                }

                var dist = this.GetDistanceTo(this.Owner);
                if (dist > MaxLeashDistance)
                {
                    await ShadowCloneTrialManager.HandleOwnerFailedAsync(this.Owner, "você se afastou demais da sua Sombra").ConfigureAwait(false);
                    break;
                }

                var chosenSkill = this.PickOffensiveSkill();
                var range = Math.Max(2, (int)(chosenSkill?.Skill?.Range ?? 2));
                if (dist > range)
                {
                    await this.StepTowardOwnerAsync().ConfigureAwait(false);
                    continue;
                }

                await this.ExecuteStrikeAsync(chosenSkill).ConfigureAwait(false);
            }
            catch (Exception ex)
            {
                this.Logger.LogWarning(ex, "Shadow Clone combat tick failed for {Owner}.", this.Owner.Name);
            }
        }
    }

    private SkillEntry? PickOffensiveSkill()
    {
        if (this.SkillList?.Skills is not { } skills)
        {
            return null;
        }

        SkillEntry? best = null;
        foreach (var entry in skills)
        {
            if (entry.Skill is not { } skill)
            {
                continue;
            }

            if (skill.DamageType == DamageType.None)
            {
                continue;
            }

            if (skill.SkillType is not (SkillType.AreaSkillAutomaticHits or SkillType.AreaSkillExplicitHits or SkillType.DirectHit))
            {
                continue;
            }

            if (!this.HasEnoughResources(entry))
            {
                continue;
            }

            if (best is null || skill.AttackDamage > best.Skill!.AttackDamage)
            {
                best = entry;
            }
        }

        return best;
    }

    private async ValueTask StepTowardOwnerAsync()
    {
        if (this.IsWalking || this.CurrentMap is not { } map)
        {
            return;
        }

        var pathFinder = await this.GameContext.PathFinderPool.GetAsync().ConfigureAwait(false);
        try
        {
            pathFinder.ResetPathFinder();
            var path = pathFinder.FindPath(this.Position, this.Owner.Position, map.Terrain.AIgrid, false);
            if (path is null || path.Count == 0)
            {
                return;
            }

            var stepsCount = Math.Min(path.Count, 4);
            var steps = new WalkingStep[stepsCount];
            for (var i = 0; i < stepsCount; i++)
            {
                var node = path[i];
                var prevPos = i == 0 ? this.Position : steps[i - 1].To;
                steps[i] = new WalkingStep(prevPos, node.Point, prevPos.GetDirectionTo(node.Point));
            }

            await this.WalkToAsync(steps[stepsCount - 1].To, steps).ConfigureAwait(false);
        }
        finally
        {
            this.GameContext.PathFinderPool.Return(pathFinder);
        }
    }

    private async ValueTask ExecuteStrikeAsync(SkillEntry? chosenSkill)
    {
        this.Rotation = this.Position.GetDirectionTo(this.Owner.Position);
        if (chosenSkill?.Skill is not { } skill)
        {
            await this.Owner.AttackByAsync(this, null, false).ConfigureAwait(false);
            await this.ForEachWorldObserverAsync<IShowAnimationPlugIn>(
                p => p.ShowAnimationAsync(this, 120, this.Owner, this.Rotation),
                includeThis: false).ConfigureAwait(false);
            return;
        }

        if (skill.SkillType is SkillType.AreaSkillAutomaticHits or SkillType.AreaSkillExplicitHits)
        {
            var rotationByte = AreaSkillTargetSelector.ConvertAngleToRotation((float)this.Position.GetAngleDegreeTo(this.Owner.Position));
            await this.ForEachWorldObserverAsync<IShowAreaSkillAnimationPlugIn>(
                p => p.ShowAreaSkillAnimationAsync(this, skill, this.Owner.Position, rotationByte),
                includeThis: false).ConfigureAwait(false);
            await this.Owner.AttackByAsync(this, chosenSkill, false).ConfigureAwait(false);
            return;
        }

        var strategy = this.GameContext.PlugInManager.GetStrategy<short, ITargetedSkillPlugin>(skill.Number);
        if (strategy is not null)
        {
            await strategy.PerformSkillAsync(this, this.Owner, (ushort)skill.Number).ConfigureAwait(false);
        }
        else
        {
            await this.ForEachWorldObserverAsync<IShowSkillAnimationPlugIn>(
                p => p.ShowSkillAnimationAsync(this, this.Owner, skill, true),
                includeThis: false).ConfigureAwait(false);
            await this.Owner.AttackByAsync(this, chosenSkill, false).ConfigureAwait(false);
        }
    }

    private sealed class NullViewPlugInContainer : ICustomPlugInContainer<IViewPlugIn>
    {
        public static readonly NullViewPlugInContainer Instance = new();

        public T? GetPlugIn<T>()
            where T : class, IViewPlugIn
            => null;
    }
}
