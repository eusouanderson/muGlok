// <copyright file="OpenNpcWindowPlugIn.cs" company="MUnique">
// Licensed under the MIT License. See LICENSE file in the project root for full license information.
// </copyright>

namespace MUnique.OpenMU.GameServer.RemoteView.NPC;

using System.Runtime.InteropServices;
using Microsoft.Extensions.Logging;
using MUnique.OpenMU.DataModel.Configuration;
using MUnique.OpenMU.GameLogic.Views.NPC;
using MUnique.OpenMU.Network;
using MUnique.OpenMU.Network.Packets.ServerToClient;
using MUnique.OpenMU.PlugIns;

/// <summary>
/// The default implementation of the <see cref="IOpenNpcWindowPlugIn"/> which is forwarding everything to the game client with specific data packets.
/// </summary>
[PlugIn]
[Display(Name = nameof(PlugInResources.OpenNpcWindowPlugIn_Name), Description = nameof(PlugInResources.OpenNpcWindowPlugIn_Description), ResourceType = typeof(PlugInResources))]
[Guid("3d77d6ef-479c-45f6-8ec9-a7bb046d306a")]
public class OpenNpcWindowPlugIn : IOpenNpcWindowPlugIn
{
    private readonly RemotePlayer _player;

    /// <summary>
    /// Initializes a new instance of the <see cref="OpenNpcWindowPlugIn"/> class.
    /// </summary>
    /// <param name="player">The player.</param>
    public OpenNpcWindowPlugIn(RemotePlayer player) => this._player = player;

    /// <inheritdoc/>
    public async ValueTask OpenNpcWindowAsync(NpcWindow window)
    {
        if (window == NpcWindow.NpcDialog)
        {
            if (this._player.OpenedNpc is not null)
            {
                // The client shows the contribution points only at the npc of the own gens.
                var contribution = (uint)Math.Max(this._player.GensMember?.Contribution ?? 0, 0);
                await this._player.Connection.SendOpenNpcDialogAsync(this._player.OpenedNpc.Definition.Number.ToUnsigned(), contribution).ConfigureAwait(false);
            }
        }
        else if (window == NpcWindow.LugardDoppelgangerEntry)
        {
            await this.OpenDoppelgangerEntryWindowAsync().ConfigureAwait(false);
        }
        else
        {
            if (TryConvert(window, out var responseWindow))
            {
                await this._player.Connection.SendNpcWindowResponseAsync(responseWindow).ConfigureAwait(false);
            }
            else
            {
                this._player.Logger.LogWarning(
                    "Unhandled NpcWindow {0} for NPC {1} ({2}); ignoring safely.",
                    window,
                    this._player.OpenedNpc?.Definition.Number,
                    this._player.OpenedNpc?.Definition.Designation);
            }
        }
    }

    private static bool TryConvert(NpcWindow window, out NpcWindowResponse.NpcWindow result)
    {
        switch (window)
        {
            case NpcWindow.Merchant: result = NpcWindowResponse.NpcWindow.Merchant; return true;
            case NpcWindow.Merchant1: result = NpcWindowResponse.NpcWindow.Merchant1; return true;
            case NpcWindow.VaultStorage: result = NpcWindowResponse.NpcWindow.VaultStorage; return true;
            case NpcWindow.ChaosMachine: result = NpcWindowResponse.NpcWindow.ChaosMachine; return true;
            case NpcWindow.DevilSquare: result = NpcWindowResponse.NpcWindow.DevilSquare; return true;
            case NpcWindow.BloodCastle: result = NpcWindowResponse.NpcWindow.BloodCastle; return true;
            case NpcWindow.PetTrainer: result = NpcWindowResponse.NpcWindow.PetTrainer; return true;
            case NpcWindow.Lahap: result = NpcWindowResponse.NpcWindow.Lahap; return true;
            case NpcWindow.CastleSeniorNPC: result = NpcWindowResponse.NpcWindow.CastleSeniorNPC; return true;
            case NpcWindow.CastleSiegeGuardsman: result = NpcWindowResponse.NpcWindow.CastleSiegeGuardsman; return true;
            case NpcWindow.ElphisRefinery: result = NpcWindowResponse.NpcWindow.ElphisRefinery; return true;
            case NpcWindow.RefineStoneMaking: result = NpcWindowResponse.NpcWindow.RefineStoneMaking; return true;
            case NpcWindow.RemoveJohOption: result = NpcWindowResponse.NpcWindow.RemoveJohOption; return true;
            case NpcWindow.IllusionTemple: result = NpcWindowResponse.NpcWindow.IllusionTemple; return true;
            case NpcWindow.ChaosCardCombination: result = NpcWindowResponse.NpcWindow.ChaosCardCombination; return true;
            case NpcWindow.CherryBlossomBranchesAssembly: result = NpcWindowResponse.NpcWindow.CherryBlossomBranchesAssembly; return true;
            case NpcWindow.SeedMaster: result = NpcWindowResponse.NpcWindow.SeedMaster; return true;
            case NpcWindow.SeedResearcher: result = NpcWindowResponse.NpcWindow.SeedResearcher; return true;
            case NpcWindow.StatReInitializer: result = NpcWindowResponse.NpcWindow.StatReInitializer; return true;
            case NpcWindow.DelgadoLuckyCoinRegistration: result = NpcWindowResponse.NpcWindow.DelgadoLuckyCoinRegistration; return true;
            case NpcWindow.DoorkeeperTitusDuelWatch: result = NpcWindowResponse.NpcWindow.DoorkeeperTitusDuelWatch; return true;
            case NpcWindow.MossMerchant: result = NpcWindowResponse.NpcWindow.MossMerchant; return true;
            case NpcWindow.LugardDoppelgangerEntry: result = NpcWindowResponse.NpcWindow.LugardDoppelgangerEntry; return true;
            case NpcWindow.JerintGaionEvententry: result = NpcWindowResponse.NpcWindow.JerintGaionEvententry; return true;
            case NpcWindow.JuliaWarpMarketServer: result = NpcWindowResponse.NpcWindow.JuliaWarpMarketServer; return true;
            case NpcWindow.CombineLuckyItem: result = NpcWindowResponse.NpcWindow.CombineLuckyItem; return true;
            default:
                result = default;
                return false;
        }
    }

    /// <summary>
    /// Opens the entrance window of the doppelganger event.
    /// The client reads the minutes until the entrance opens from the byte after the window.
    /// The event can always be entered, so it's 0 ("You may now enter.").
    /// </summary>
    private async ValueTask OpenDoppelgangerEntryWindowAsync()
    {
        if (this._player.Connection is not { Connected: true } connection)
        {
            return;
        }

        int WritePacket()
        {
            var length = NpcWindowResponseRef.Length;
            var span = connection.Output.GetSpan(length)[..length];
            span.Clear();
            _ = new NpcWindowResponseRef(span)
            {
                Window = NpcWindowResponse.NpcWindow.LugardDoppelgangerEntry,
            };

            return length;
        }

        await connection.SendAsync(WritePacket).ConfigureAwait(false);
    }
}
