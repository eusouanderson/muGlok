import { IPatchProgress, IPatchResult } from "../../../patcher/src/types/Patcher.types";
import { ILauncherFeedSnapshot } from "../../../server-directory/src/types/ServerDirectory.types";

export interface IClientSavePayload {
  colorDeph: number;
  language: string;
  music: number;
  resolution: number;
  screenMode: number;
  sound: number;
}

export interface IMuLauncherApi {
  closeApp: () => void;
  getClientConfig: () => Promise<IClientConfigResponse>;
  loadLauncherFeed: () => Promise<ILauncherFeedSnapshot>;
  moveWindow: (coords: { mouseX: number; mouseY: number }) => Promise<boolean>;
  onGameClosed: (listener: () => void) => () => void;
  onGameStarted: (listener: () => void) => () => void;
  onPatchProgress: (listener: (progress: IPatchProgress) => void) => () => void;
  runPatch: (options?: { forceRepair?: boolean; serverId?: string }) => Promise<IPatchResult>;
  saveClientConfig: (config: IClientSavePayload) => Promise<boolean>;
  selectServer: (serverId: string) => Promise<string>;
  startGame: (options?: { serverId?: string }) => Promise<{ errorMessage?: string; ok: boolean }>;
}

declare global {
  interface Window {
    muLauncher: IMuLauncherApi;
  }
}
