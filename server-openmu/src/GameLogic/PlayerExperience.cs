// <copyright file="PlayerExperience.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameLogic;

using MUnique.OpenMU.GameLogic.Attributes;
using MUnique.OpenMU.GameLogic.PlugIns;
using MUnique.OpenMU.GameLogic.Views.Character;
using MUnique.OpenMU.GameLogic.Views.World;
using Nito.AsyncEx;

/// <summary>
/// The experience and the leveling of a <see cref="Player"/>.
/// </summary>
internal sealed class PlayerExperience
{
    private readonly Player _player;

    private readonly AsyncLock _lock = new();

    /// <summary>
    /// Initializes a new instance of the <see cref="PlayerExperience"/> class.
    /// </summary>
    /// <param name="player">The player.</param>
    public PlayerExperience(Player player)
    {
        this._player = player;
    }

    /// <summary>
    /// Adds experience points after killing the target object.
    /// </summary>
    /// <param name="killedObject">The killed object.</param>
    /// <returns>The gained experience.</returns>
    public async ValueTask<int> AddAfterKillAsync(IAttackable killedObject)
    {
        if (this._player.SelectedCharacter?.CharacterClass is not { } characterClass
            || this._player.Attributes is not { } attributes)
        {
            return 0;
        }

        if (!this._player.GameContext.IsInfiniteLevelEnabled)
        {
            var isMasterClassic = characterClass.IsMasterClass
                                  && (int)attributes[Stats.Level] == this._player.GameContext.Configuration.MaximumLevel;
            var expClassic = await this.CalculateAfterKillCoreAsync(killedObject, isMasterClassic).ConfigureAwait(false);
            if (expClassic == 0)
            {
                return 0;
            }

            if (isMasterClassic)
            {
                await this.AddMasterExperienceAsync(expClassic, killedObject).ConfigureAwait(false);
            }
            else
            {
                await this.AddExperienceAsync(expClassic, killedObject).ConfigureAwait(false);
            }

            if (this._player.GameContext.PlugInManager.GetPlugInPoint<IPlayerGainedExperiencePlugIn>() is { } classicPlugIn)
            {
                await classicPlugIn.PlayerGainedExperienceAsync(this._player, expClassic, killedObject, isMasterClassic).ConfigureAwait(false);
            }

            return expClassic;
        }

        var normalExperience = await this.CalculateAfterKillCoreAsync(killedObject, isMasterExperience: false).ConfigureAwait(false);
        if (normalExperience > 0)
        {
            await this.AddExperienceAsync(normalExperience, killedObject).ConfigureAwait(false);
            if (this._player.GameContext.PlugInManager.GetPlugInPoint<IPlayerGainedExperiencePlugIn>() is { } normalPlugIn)
            {
                await normalPlugIn.PlayerGainedExperienceAsync(this._player, normalExperience, killedObject, false).ConfigureAwait(false);
            }
        }

        var masterExperience = 0;
        if (this.CanGainMasterExperience())
        {
            masterExperience = await this.CalculateAfterKillCoreAsync(killedObject, isMasterExperience: true).ConfigureAwait(false);
            if (masterExperience > 0)
            {
                await this.AddMasterExperienceAsync(masterExperience, killedObject).ConfigureAwait(false);
                if (this._player.GameContext.PlugInManager.GetPlugInPoint<IPlayerGainedExperiencePlugIn>() is { } masterPlugIn)
                {
                    await masterPlugIn.PlayerGainedExperienceAsync(this._player, masterExperience, killedObject, true).ConfigureAwait(false);
                }
            }
        }

        return normalExperience > 0 ? normalExperience : masterExperience;
    }

    /// <summary>
    /// Calculates the amount of experience gained after a kill, without applying it to the character.
    /// </summary>
    /// <param name="killedObject">The killed monster.</param>
    /// <returns>The calculated experience amount.</returns>
    public ValueTask<int> CalculateAfterKillAsync(IAttackable killedObject)
    {
        return this.CalculateAfterKillCoreAsync(killedObject, isMasterExperience: false);
    }

    private async ValueTask<int> CalculateAfterKillCoreAsync(IAttackable killedObject, bool isMasterExperience)
    {
        if (this._player.SelectedCharacter?.CharacterClass is null
            || this._player.Attributes is not { } attributes)
        {
            return 0;
        }

        var expRateAttribute = isMasterExperience ? Stats.MasterExperienceRate : Stats.ExperienceRate;
        var gameRate = isMasterExperience ? this._player.GameContext.MasterExperienceRate : this._player.GameContext.ExperienceRate;

        var experience = killedObject.CalculateBaseExperience(attributes[Stats.TotalLevel]);
        experience *= gameRate;
        experience *= attributes[expRateAttribute] + attributes[Stats.BonusExperienceRate];
        experience *= this._player.CurrentMap?.Definition.ExpMultiplier ?? 1;

        if (this._player.GameContext.PlugInManager.GetPlugInPoint<IExperienceCalculationPlugIn>() is { } plugInPoint)
        {
            var args = new ExperienceCalculationArgs(killedObject, isMasterExperience, experience);
            await plugInPoint.CalculateExperienceAsync(this._player, args).ConfigureAwait(false);
            experience = args.Experience;
        }

        var minMultiplier = attributes[Stats.RandomExperienceMinMultiplier];
        var maxMultiplier = attributes[Stats.RandomExperienceMaxMultiplier];
        if (minMultiplier > 0 && maxMultiplier > 0)
        {
            var minimumExperience = (int)(experience * minMultiplier);
            var maximumExperience = (int)(experience * maxMultiplier);
            if (minimumExperience < maximumExperience)
            {
                return Rand.NextInt(minimumExperience, maximumExperience);
            }
        }

        return (int)experience;
    }

    /// <summary>
    /// Adds the master experience to the current character.
    /// </summary>
    /// <param name="experience">The experience that should be added.</param>
    /// <param name="killedObject">The killed object that caused the experience gain.</param>
    public async ValueTask AddMasterExperienceAsync(int experience, IAttackable? killedObject)
    {
        using var d = await this._lock.LockAsync().ConfigureAwait(false);
        await this.AddMasterExperienceCoreAsync(experience, killedObject).ConfigureAwait(false);
    }

    /// <summary>
    /// Adds the experience to the current character.
    /// </summary>
    /// <param name="experience">The experience that should be added.</param>
    /// <param name="killedObject">The killed object that caused the experience gain.</param>
    public async ValueTask AddExperienceAsync(int experience, IAttackable? killedObject)
    {
        using var d = await this._lock.LockAsync().ConfigureAwait(false);
        await this.AddExperienceCoreAsync(experience, killedObject).ConfigureAwait(false);
    }

    /// <summary>
    /// Determines whether the player can also earn master experience in parallel with infinite normal leveling.
    /// </summary>
    private bool CanGainMasterExperience()
    {
        if (this._player.SelectedCharacter?.CharacterClass is not { } characterClass
            || this._player.Attributes is not { } attributes)
        {
            return false;
        }

        var currentLevel = (int)attributes[Stats.Level];
        var currentMasterLevel = (int)attributes[Stats.MasterLevel];
        return characterClass.IsMasterClass
               && currentLevel >= this._player.GameContext.Configuration.MaximumLevel
               && currentMasterLevel < this._player.GameContext.Configuration.MaximumMasterLevel;
    }

    private async ValueTask AddMasterExperienceCoreAsync(int experience, IAttackable? killedObject)
    {
        var player = this._player;
        if (player.Attributes![Stats.MasterLevel] >= player.GameContext.Configuration.MaximumMasterLevel)
        {
            await player.InvokeViewPlugInAsync<IAddExperiencePlugIn>(p => p.AddExperienceAsync(0, killedObject, ExperienceType.MaxMasterLevelReached)).ConfigureAwait(false);
            return;
        }

        if (killedObject is not null && killedObject.Attributes[Stats.Level] < player.GameContext.Configuration.MinimumMonsterLevelForMasterExperience)
        {
            await player.InvokeViewPlugInAsync<IAddExperiencePlugIn>(p => p.AddExperienceAsync(0, killedObject, ExperienceType.MonsterLevelTooLowForMasterExperience)).ConfigureAwait(false);
            return;
        }

        long exp = experience;

        bool lvlup = false;
        var expTable = player.GameContext.MasterExperienceTable;
        if (expTable[(int)player.Attributes[Stats.MasterLevel] + 1] - player.SelectedCharacter!.MasterExperience < exp)
        {
            exp = expTable[(int)player.Attributes[Stats.MasterLevel] + 1] - player.SelectedCharacter.MasterExperience;
            lvlup = true;
        }

        player.SelectedCharacter.MasterExperience += exp;

        await player.InvokeViewPlugInAsync<IAddExperiencePlugIn>(p => p.AddExperienceAsync((int)exp, killedObject, ExperienceType.Master)).ConfigureAwait(false);

        if (lvlup)
        {
            player.Attributes[Stats.MasterLevel]++;
            player.SelectedCharacter.MasterLevelUpPoints += (int)player.Attributes[Stats.MasterPointsPerLevelUp];
            player.SetReclaimableAttributesToMaximum();
            player.Logger.LogDebug("Character {0} leveled up to master level {1}", player.SelectedCharacter.Name, player.Attributes[Stats.MasterLevel]);

            if (player.GameContext.PlugInManager.GetPlugInPoint<ICharacterMasterLevelUpPlugIn>() is { } plugInPoint)
            {
                await plugInPoint.CharacterMasterLeveledUpAsync(player).ConfigureAwait(false);
            }

            await player.InvokeViewPlugInAsync<IUpdateLevelPlugIn>(p => p.UpdateMasterLevelAsync()).ConfigureAwait(false);
            await player.ForEachWorldObserverAsync<IShowEffectPlugIn>(p => p.ShowEffectAsync(player, IShowEffectPlugIn.EffectType.LevelUp), true).ConfigureAwait(false);
        }
    }

    private async ValueTask AddExperienceCoreAsync(int experience, IAttackable? killedObject)
    {
        var player = this._player;
        var maxLevel = player.GameContext.IsInfiniteLevelEnabled
            ? InfiniteLevelCurve.MaxSafeLevel
            : player.GameContext.Configuration.MaximumLevel;
        var remainingExperience = experience;
        while (remainingExperience > 0)
        {
            var currentLevel = (int)player.Attributes![Stats.Level];
            if (currentLevel >= maxLevel)
            {
                await player.InvokeViewPlugInAsync<IAddExperiencePlugIn>(p => p.AddExperienceAsync(0, killedObject, ExperienceType.MaxLevelReached)).ConfigureAwait(false);
                return;
            }

            long gainedExperience = remainingExperience;
            bool isLevelUp = false;
            var expForNextLevel = player.GameContext.GetExperienceForLevel(currentLevel + 1);
            var remainingForNextLevel = expForNextLevel - player.SelectedCharacter!.Experience;
            if (remainingForNextLevel <= gainedExperience)
            {
                gainedExperience = Math.Max(0L, remainingForNextLevel);
                isLevelUp = true;
            }

            player.SelectedCharacter.Experience += gainedExperience;

            await player.InvokeViewPlugInAsync<IAddExperiencePlugIn>(p => p.AddExperienceAsync((int)gainedExperience, killedObject, ExperienceType.Normal)).ConfigureAwait(false);

            if (!isLevelUp)
            {
                return;
            }

            player.Attributes[Stats.Level] = currentLevel + 1;
            player.SelectedCharacter.LevelUpPoints += (int)player.Attributes[Stats.PointsPerLevelUp];
            player.SetReclaimableAttributesToMaximum();
            player.Logger.LogDebug("Character {0} leveled up to {1}", player.SelectedCharacter.Name, player.Attributes[Stats.Level]);

            player.GameContext.PlugInManager.GetPlugInPoint<ICharacterLevelUpPlugIn>()?.CharacterLeveledUp(player);

            await player.InvokeViewPlugInAsync<IUpdateLevelPlugIn>(p => p.UpdateLevelAsync()).ConfigureAwait(false);
            await player.ForEachWorldObserverAsync<IShowEffectPlugIn>(p => p.ShowEffectAsync(player, IShowEffectPlugIn.EffectType.LevelUp), true).ConfigureAwait(false);

            remainingExperience -= (int)gainedExperience;
            if (remainingExperience <= 0
                || (int)player.Attributes[Stats.Level] >= maxLevel
                || player.GameContext.Configuration.PreventExperienceOverflow)
            {
                return;
            }
        }
    }
}
