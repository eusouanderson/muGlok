import React, { useEffect } from "react";
import styled, { createGlobalStyle } from "styled-components";
import { store } from "../store";
import { AppBackground } from "./AppBackground";
import { CloseButton } from "./buttons/CloseButton";
import { OptionsButton } from "./buttons/OptionsButton";
import { PlayButton } from "./buttons/PlayButton";
import { RepairButton } from "./buttons/RepairButton";
import { ConfigPanel } from "./config-panel/ConfigPanel";
import { Logo } from "./Logo";
import { ProgressBar } from "./progress-bar/ProgressBar";
import { ServerNewsPanel } from "./ServerNewsPanel";
import { Sparks } from "./Sparks";
import { WindowControls } from "./WindowControls";
import { WindowDrag } from "./WindowDrag";
import { XMu } from "./XMu";

const GlobalStyle = createGlobalStyle`
  html, body {
    background-color: transparent;
    margin: 0;
    overflow: hidden;
    font-family: 'Manrope', sans-serif;
  }

  body * {
    box-sizing: border-box;
  }
`;

const AppWrapper = styled.div`
  padding: 10px 20px 20px 20px;
`;

const AppLayout = styled.div`
  width: 100%;
  height: 520px;
  position: relative;
  font-family: "Manrope", sans-serif;

  ${AppBackground} {
    box-shadow: 0 0 10px rgba(0, 0, 0, 0.5);
    border-radius: 20px;
  }

  ${WindowControls} {
    position: absolute;
    top: 60px;
    right: 30px;
  }

  ${ProgressBar} {
    position: absolute;
    bottom: 105px;
    left: 30px;
    transform: translate(0, 50%);
    width: calc(100% - (30px + 30px + 30px + 150px));
  }
`;

export const App = () => {
  useEffect(() => {
    store.loadFeed();
  }, []);

  return (
    <React.Fragment>
      <GlobalStyle />
      <AppWrapper>
        <AppLayout>
          <WindowDrag>
            <AppBackground src="assets/images/background.jpg" />
            <Sparks />
            <Logo src="assets/images/mu.png" />
          </WindowDrag>

          <XMu />

          <WindowControls>
            <OptionsButton />
            <CloseButton />
          </WindowControls>

          <ServerNewsPanel />

          <ProgressBar />

          <RepairButton />

          <PlayButton />

          <ConfigPanel />
        </AppLayout>
      </AppWrapper>
    </React.Fragment>
  );
};
