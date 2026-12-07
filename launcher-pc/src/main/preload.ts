import { contextBridge, ipcRenderer, IpcRendererEvent } from "electron";
import { IPatchProgress, IPatchResult } from "../../patcher/src/types/Patcher.types";
import { ILauncherFeedSnapshot } from "../../server-directory/src/types/ServerDirectory.types";

contextBridge.exposeInMainWorld("muLauncher", {
  closeApp: (): void => {
    ipcRenderer.send("close-app");
  },
  getClientConfig: (): Promise<unknown> => ipcRenderer.invoke("get-client-config"),
  loadLauncherFeed: (): Promise<ILauncherFeedSnapshot> => ipcRenderer.invoke("load-launcher-feed"),
  moveWindow: (coords: { mouseX: number; mouseY: number }): Promise<boolean> =>
    ipcRenderer.invoke("move-window", coords),
  onGameClosed: (listener: () => void): (() => void) => {
    const handler = (): void => listener();
    ipcRenderer.on("game-closed", handler);
    return () => {
      ipcRenderer.removeListener("game-closed", handler);
    };
  },
  onGameStarted: (listener: () => void): (() => void) => {
    const handler = (): void => listener();
    ipcRenderer.on("game-started", handler);
    return () => {
      ipcRenderer.removeListener("game-started", handler);
    };
  },
  onPatchProgress: (listener: (progress: IPatchProgress) => void): (() => void) => {
    const handler = (_event: IpcRendererEvent, progress: IPatchProgress): void => listener(progress);
    ipcRenderer.on("patch-progress", handler);
    return () => {
      ipcRenderer.removeListener("patch-progress", handler);
    };
  },
  runPatch: (options?: { forceRepair?: boolean; serverId?: string }): Promise<IPatchResult> =>
    ipcRenderer.invoke("run-patch", options),
  saveClientConfig: (config: unknown): Promise<boolean> => ipcRenderer.invoke("save-client-config", config),
  selectServer: (serverId: string): Promise<string> => ipcRenderer.invoke("select-server", serverId),
  startGame: (options?: { serverId?: string }): Promise<{ errorMessage?: string; ok: boolean }> =>
    ipcRenderer.invoke("start-game", options),
});
