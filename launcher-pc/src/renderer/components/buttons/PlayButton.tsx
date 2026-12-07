import { observer } from "mobx-react";
import styled from "styled-components";
import { store } from "../../store";
import "../../types/LauncherBridge.types";
import { clickSound } from "../../utils/sound";
import { update } from "../../utils/updater";

const isActive = () => store.progressStatus === "idle" && store.gameStarted === false;

export const PlayButton = observer(styled.div.attrs({
  onClick: async () => {
    await clickSound();
    const serverId = store.selectedServerId || undefined;
    const patchResult = await update({ forceRepair: false, serverId });
    if (!patchResult.ok) {
      return;
    }
    const startResult = await window.muLauncher.startGame({ serverId });
    if (startResult && !startResult.ok && startResult.errorMessage) {
      store.statusMessage = startResult.errorMessage;
    }
  },
})`
  position: absolute;
  bottom: 30px;
  right: 30px;
  width: 150px;
  height: 150px;
  border-radius: 50%;
  overflow: hidden;
  background: url(assets/images/play-button.png) no-repeat;

  filter: grayscale(${() => (isActive() ? "0" : "70%")});
  pointer-events: ${() => (isActive() ? "all" : "none")};

  &:before {
    content: "";
    display: block;
    width: 150px;
    height: 150px;
    background: url(assets/images/play-button-active.png) no-repeat;
    opacity: 0;
    transition: ease opacity 0.3s, ease filter 0.3s;
  }

  &:hover {
    cursor: pointer;

    &:before {
      opacity: 1;
    }
  }

  &:active {
    &:before {
      filter: contrast(150%);
    }
  }
`);
