// <copyright file="LegacyTreePowerUps.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameLogic.Attributes;

using MUnique.OpenMU.AttributeSystem;
using MUnique.OpenMU.DataModel.Entities;
using MUnique.OpenMU.GameLogic.LegacyTree;

/// <summary>
/// Applies passive bonuses from a character's Legacy of Power tree directly into
/// the lock-free <see cref="AttributeSystem"/> (zero combat-loop overhead).
/// </summary>
public sealed class LegacyTreePowerUps : IDisposable
{
    private readonly List<(AttributeDefinition Target, IElement Element)> _powerUps = new();
    private AttributeSystem? _attributes;

    /// <summary>
    /// Applies all invested Legacy Tree node bonuses to <paramref name="attributes"/>,
    /// replacing any previously applied elements.
    /// </summary>
    public void Apply(Character character, AttributeSystem attributes)
    {
        lock (this._powerUps)
        {
            this.RemoveWithinLock();
            var state = LegacyTreeService.LoadState(character);
            foreach (var (nodeId, rank) in state.NodeRanks)
            {
                if (rank == 0 || !LegacyTreeCatalog.TryGetNode(nodeId, out var node) || node is null)
                {
                    continue;
                }

                var clampedRank = Math.Min(rank, node.MaxRank);
                foreach (var bonus in node.Bonuses)
                {
                    var value = bonus.AggregateType == AggregateType.Multiplicate
                        ? MathF.Pow(bonus.ValuePerRank, clampedRank)
                        : bonus.ValuePerRank * clampedRank;
                    var element = new SimpleElement(value, bonus.AggregateType);
                    attributes.AddElement(element, bonus.Stat);
                    this._powerUps.Add((bonus.Stat, element));
                }
            }

            this._attributes = attributes;
        }
    }

    /// <summary>
    /// Removes all applied Legacy Tree elements from the attribute system.
    /// </summary>
    public void Remove()
    {
        lock (this._powerUps)
        {
            this.RemoveWithinLock();
        }
    }

    /// <inheritdoc />
    public void Dispose() => this.Remove();

    private void RemoveWithinLock()
    {
        if (this._attributes is { } attributes)
        {
            foreach (var (target, element) in this._powerUps)
            {
                attributes.RemoveElement(element, target);
            }
        }

        this._powerUps.Clear();
        this._attributes = null;
    }
}
