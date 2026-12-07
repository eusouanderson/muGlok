import { observer } from "mobx-react";
import React from "react";
import styled from "styled-components";
import { store } from "../../store";
import { clickSound } from "../../utils/sound";
import { update } from "../../utils/updater";

const isButtonActive = (): boolean => store.progressStatus === "idle" && store.gameStarted === false;

const RepairStyledButton = styled.button<{ active: boolean }>`
  position: absolute;
  bottom: 32px;
  left: 30px;
  padding: 7px 14px;
  border-radius: 5px;
  border: 1px solid rgba(255, 255, 255, 0.3);
  background: rgba(20, 24, 34, 0.78);
  color: #ffffff;
  font-family: "Manrope", sans-serif;
  font-size: 12px;
  font-weight: 600;
  cursor: ${(props) => (props.active ? "pointer" : "not-allowed")};
  opacity: ${(props) => (props.active ? 1 : 0.5)};
  transition: background 0.2s ease;

  &:hover {
    background: ${(props) => (props.active ? "rgba(45, 58, 82, 0.9)" : "rgba(20, 24, 34, 0.78)")};
  }
`;

export const RepairButton = observer(() => {
  const active = isButtonActive();

  const handleRepair = async (): Promise<void> => {
    if (!active) {
      return;
    }
    await clickSound();
    const serverId = store.selectedServerId || undefined;
    await update({ forceRepair: true, serverId });
  };

  return (
    <RepairStyledButton active={active} disabled={!active} onClick={handleRepair} type="button">
      Repair Client
    </RepairStyledButton>
  );
});
