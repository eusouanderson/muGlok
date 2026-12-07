import React from "react";
import styled from "styled-components";
import "../../types/LauncherBridge.types";
import { clickSound } from "../../utils/sound";
import { RemoveIcon } from "./../icons/icons";
import { Button } from "./Button";

const closeApp = async () => {
  await clickSound();
  window.muLauncher.closeApp();
};

export const CloseButton = styled(({ ...props }) => {
  return <Button Icon={RemoveIcon} onClick={closeApp} {...props} />;
})``;
