import { app, BrowserWindow, ipcMain, screen } from "electron";
import electronLocalshortcut from "electron-localshortcut";
import * as path from "path";
import {
  ApplyPatchUseCase,
  HttpFileDownloader,
  IPatchProgress,
  IPatchResult,
  LocalFileSystem,
  Sha256Verifier,
} from "../../../patcher/src";
import {
  HttpCatalogClient,
  ILauncherFeedSnapshot,
  LoadLauncherFeedUseCase,
  TcpServerStatusProbe,
} from "../../../server-directory/src";
import {
  ClientRuntimeIniStore,
  fitsDisplay,
  IDisplayBounds,
  RESOLUTION_PRESETS,
  toOption,
} from "../../../client-settings/src";
import { availableLanguages, height, resolveLauncherRuntimeConfig, width } from "../config";
import { start } from "./GameClient";
declare const MAIN_WINDOW_WEBPACK_ENTRY: string;
declare const MAIN_WINDOW_PRELOAD_WEBPACK_ENTRY: string;

const development = process.argv.some((arg) => arg.startsWith("--role=development"));

export const createWindow = () => {
  // Create the browser window.
  const mainWindow = new BrowserWindow({
    width,
    height,
    transparent: true,
    backgroundColor: "#00000000",
    frame: false,
    resizable: false,
    webPreferences: {
      contextIsolation: true,
      nodeIntegration: false,
      preload: MAIN_WINDOW_PRELOAD_WEBPACK_ENTRY,
    },
  });

  // disable F11
  mainWindow.setMenu(null);

  mainWindow.setProgressBar(-1);

  mainWindow.once("ready-to-show", () => {
    mainWindow.show();
  });

  // main frame url, can be remote :)
  mainWindow.loadURL(MAIN_WINDOW_WEBPACK_ENTRY);

  if (development) {
    electronLocalshortcut.register(mainWindow, "F12", () => {
      mainWindow.webContents.toggleDevTools();
    });

    electronLocalshortcut.register(mainWindow, "F5", () => {
      mainWindow.reload();
    });
  }

  mainWindow.on("move", () => {
    mainWindow.webContents.send("window-moved");
  });

  // Exit
  ipcMain.once("close-app", () => {
    app.exit();
  });

  // Move Window
  ipcMain.handle("move-window", (event, { mouseX, mouseY }) => {
    const { x, y } = screen.getCursorScreenPoint();

    mainWindow.setBounds(
      {
        width,
        height,
        x: x - mouseX,
        y: y - mouseY,
      },
      false,
    );

    return true;
  });

  const portableDirectory = app.isPackaged ? path.dirname(app.getPath("exe")) : process.cwd();
  const runtimeConfig = resolveLauncherRuntimeConfig(portableDirectory, app.getPath("userData"));
  let selectedServerId: string | undefined = runtimeConfig.fallbackCatalog.defaultServerId;
  let lastFeedSnapshot: ILauncherFeedSnapshot | undefined;

  const findServerById = (serverId?: string) => {
    const servers = lastFeedSnapshot ? lastFeedSnapshot.servers : runtimeConfig.fallbackCatalog.servers;
    if (!serverId) {
      return servers[0];
    }
    return servers.find((server) => server.id === serverId) || servers[0];
  };

  ipcMain.handle("load-launcher-feed", async (): Promise<ILauncherFeedSnapshot> => {
    const useCase = new LoadLauncherFeedUseCase({
      catalogClient: new HttpCatalogClient(),
      statusProbe: new TcpServerStatusProbe(),
    });
    const snapshot = await useCase.execute({
      catalogUrl: runtimeConfig.catalogUrl,
      fallbackCatalog: runtimeConfig.fallbackCatalog,
      selectedServerId,
    });
    lastFeedSnapshot = snapshot;
    selectedServerId = snapshot.selectedServerId;
    return snapshot;
  });

  ipcMain.handle("select-server", async (_event, requestedServerId: string): Promise<string> => {
    const servers = lastFeedSnapshot ? lastFeedSnapshot.servers : runtimeConfig.fallbackCatalog.servers;
    const match = servers.find((server) => server.id === requestedServerId);
    if (match) {
      selectedServerId = match.id;
    }
    return selectedServerId || servers[0].id;
  });

  // Run Patcher
  ipcMain.handle(
    "run-patch",
    async (_event, options?: { forceRepair?: boolean; serverId?: string }): Promise<IPatchResult> => {
      const targetServer = findServerById(options && options.serverId);
      const manifestUrl = (targetServer && targetServer.manifestUrl) || runtimeConfig.manifestUrl;

      if (!manifestUrl) {
        const skippedProgress: IPatchProgress = {
          downloadedBytes: 0,
          filePercent: 100,
          message: "Patch manifest URL not configured",
          status: "skipped",
          totalBytes: 0,
          totalPercent: 100,
        };
        if (!mainWindow.isDestroyed()) {
          mainWindow.webContents.send("patch-progress", skippedProgress);
        }
        return {
          appliedFiles: [],
          ok: true,
          rolledBack: false,
          skippedFiles: [],
          status: "skipped",
        };
      }

      const downloader = new HttpFileDownloader();
      const useCase = new ApplyPatchUseCase({
        checksumVerifier: new Sha256Verifier(),
        downloader,
        fileSystem: new LocalFileSystem(),
        manifestClient: downloader,
      });

      return useCase.execute(
        {
          forceRepair: Boolean(options && options.forceRepair),
          installDirectory: runtimeConfig.clientDirectory,
          manifestUrl,
        },
        (progress: IPatchProgress) => {
          if (!mainWindow.isDestroyed()) {
            mainWindow.webContents.send("patch-progress", progress);
          }
        },
      );
    },
  );

  // Start Game
  ipcMain.handle("start-game", async (_event, _options?: { serverId?: string }) => {
    try {
      return await start(runtimeConfig.clientExecutablePath, mainWindow);
    } catch (err) {
      return {
        errorMessage: err instanceof Error ? err.message : String(err),
        ok: false,
      };
    }
  });

  // Screen settings live in client_runtime.ini next to Main.exe: that is the
  // file the C++ client reads at startup (GameClientRuntimeConfig.cpp), so the
  // resolution/mode chosen here resize the game window on the next Play.
  const clientSettingsStore = new ClientRuntimeIniStore(runtimeConfig.clientDirectory);

  const getDisplayBounds = (): IDisplayBounds => {
    const display = screen.getPrimaryDisplay();
    return {
      screenWidth: display.size.width,
      screenHeight: display.size.height,
      workAreaWidth: display.workAreaSize.width,
      workAreaHeight: display.workAreaSize.height,
    };
  };

  ipcMain.handle("get-client-config", async () => {
    const settings = await clientSettingsStore.load();
    const display = getDisplayBounds();
    return {
      resolution: settings.resolution,
      // Legacy renderer flags: screenMode 1 = fullscreen, 0 = windowed.
      screenMode: settings.screenMode === "fullscreen" ? 1 : 0,
      colorDeph: settings.colorDepth,
      sound: settings.soundOn ? 1 : 0,
      music: settings.musicOn ? 1 : 0,
      language: settings.language,
      availableResolution: RESOLUTION_PRESETS.map((preset) => ({
        ...toOption(preset),
        fitsFullscreen: fitsDisplay(preset, display, "fullscreen"),
        fitsWindowed: fitsDisplay(preset, display, "windowed"),
      })),
      availableLanguages,
    };
  });

  ipcMain.handle(
    "save-client-config",
    async (_event, config: { colorDeph: number; language: string; music: number; resolution: number; screenMode: number; sound: number }) => {
      try {
        await clientSettingsStore.save({
          colorDepth: config.colorDeph === 0 ? 0 : 1,
          language: config.language,
          musicOn: config.music !== 0,
          resolution: config.resolution,
          screenMode: config.screenMode === 1 ? "fullscreen" : "windowed",
          soundOn: config.sound !== 0,
        });
        return true;
      } catch (err) {
        // tslint:disable-next-line:no-console
        console.error("Failed to save client settings:", err);
        return false;
      }
    },
  );
};
