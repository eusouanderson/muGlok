import { store } from "../../store";
import "../../types/LauncherBridge.types";
import { clientConfig } from "./clientConfigStore";

export const openConfigPanel = async () => {
  const config = await window.muLauncher.getClientConfig();

  clientConfig.update(config);
  store.showOptions = true;
};

export const closeConfigPanel = async (save: boolean = false) => {
  store.showOptions = false;

  if (save) {
    await saveClientConfig();
  }
};

export const saveClientConfig = async () => {
  return window.muLauncher.saveClientConfig({
    resolution: clientConfig.resolution,
    screenMode: clientConfig.screenMode,
    colorDeph: clientConfig.colorDeph,
    sound: clientConfig.sound,
    music: clientConfig.music,
    language: clientConfig.language,
  });
};
