import * as fs from "fs";
import * as path from "path";
import Registry from "winreg";
import { IServerCatalog } from "../../server-directory/src/types/ServerDirectory.types";

export const width: number = 960;

export const height: number = 540;

export const allowMultipleWindows: boolean = false;

export const registryKey = "HKCU\\Software\\WEBZEN\\Mu\\Config";

export interface ILauncherRuntimeConfig {
  catalogUrl: string;
  clientDirectory: string;
  clientExecutablePath: string;
  fallbackCatalog: IServerCatalog;
  manifestUrl: string;
}

const readOptionalConfigFile = (configFilePath: string): { [key: string]: unknown } => {
  try {
    if (!fs.existsSync(configFilePath)) {
      return {};
    }
    const raw = fs.readFileSync(configFilePath, "utf8");
    const parsed: unknown = JSON.parse(raw);
    if (typeof parsed === "object" && parsed !== null && !Array.isArray(parsed)) {
      return parsed as { [key: string]: unknown };
    }
    return {};
  } catch (err) {
    return {};
  }
};

const readNonEmptyString = (value: unknown): string | undefined => {
  if (typeof value === "string" && value.trim().length > 0) {
    return value.trim();
  }
  return undefined;
};

const resolveConfiguredPath = (baseDir: string, value: string): string =>
  path.isAbsolute(value) ? value : path.resolve(baseDir, value);

const detectDefaultClientDirectory = (primaryDirectory: string): string => {
  if (fs.existsSync(path.join(primaryDirectory, "Main.exe")) || fs.existsSync(path.join(primaryDirectory, "main.exe"))) {
    return primaryDirectory;
  }
  const parentDirectory = path.resolve(primaryDirectory, "..");
  if (fs.existsSync(path.join(parentDirectory, "Main.exe")) || fs.existsSync(path.join(parentDirectory, "main.exe"))) {
    return parentDirectory;
  }
  return path.join(primaryDirectory, "client");
};

const detectDefaultExecutablePath = (clientDirectory: string): string => {
  const upperMain = path.join(clientDirectory, "Main.exe");
  if (fs.existsSync(upperMain)) {
    return upperMain;
  }
  const lowerMain = path.join(clientDirectory, "main.exe");
  if (fs.existsSync(lowerMain)) {
    return lowerMain;
  }
  return upperMain;
};

export const resolveLauncherRuntimeConfig = (
  primaryDirectory: string,
  fallbackDirectory?: string,
): ILauncherRuntimeConfig => {
  const primaryConfigPath = path.join(primaryDirectory, "launcher.config.json");
  const fallbackConfigPath = fallbackDirectory ? path.join(fallbackDirectory, "launcher.config.json") : "";
  const usePrimaryConfig = fs.existsSync(primaryConfigPath);
  const configDirectory =
    usePrimaryConfig || !fallbackDirectory || !fs.existsSync(fallbackConfigPath)
      ? primaryDirectory
      : fallbackDirectory;
  const fileConfig = readOptionalConfigFile(path.join(configDirectory, "launcher.config.json"));

  const envClientDir = readNonEmptyString(process.env.MUGLOK_CLIENT_DIR);
  const fileClientDir = readNonEmptyString(fileConfig.clientDirectory);
  const clientDirectory = envClientDir
    ? resolveConfiguredPath(primaryDirectory, envClientDir)
    : fileClientDir
      ? resolveConfiguredPath(configDirectory, fileClientDir)
      : detectDefaultClientDirectory(primaryDirectory);

  const envClientExe = readNonEmptyString(process.env.MUGLOK_CLIENT_EXE);
  const fileClientExe = readNonEmptyString(fileConfig.clientExecutablePath);
  const clientExecutablePath = envClientExe
    ? resolveConfiguredPath(clientDirectory, envClientExe)
    : fileClientExe
      ? resolveConfiguredPath(clientDirectory, fileClientExe)
      : detectDefaultExecutablePath(clientDirectory);

  const manifestUrl =
    readNonEmptyString(process.env.MUGLOK_MANIFEST_URL) ||
    readNonEmptyString(fileConfig.manifestUrl) ||
    "";
  const catalogUrl =
    readNonEmptyString(process.env.MUGLOK_CATALOG_URL) ||
    readNonEmptyString(fileConfig.catalogUrl) ||
    "";

  const fallbackCatalog: IServerCatalog = {
    defaultServerId: "muglok-local",
    news: [
      {
        id: "muglok-intro",
        publishedAt: "2026-12-13",
        summary:
          "MuGlok Season 6 independent launcher. Configure launcher.config.json for remote updates and server feed.",
        title: "MuGlok Independent Launcher",
      },
    ],
    servers: [
      {
        connectHost: "127.0.0.1",
        connectPort: 44405,
        description: "Independent local test server",
        id: "muglok-local",
        manifestUrl: manifestUrl || undefined,
        name: "MuGlok Local Test",
        region: "Local",
      },
    ],
  };

  return {
    catalogUrl,
    clientDirectory,
    clientExecutablePath,
    fallbackCatalog,
    manifestUrl,
  };
};

export const clientConfig: IClientConfig = {
  resolution: {
    hive: Registry.HKCU,
    key: "\\Software\\WEBZEN\\Mu\\Config",
    value: "DisplayDeviceModeIndex",
    type: "REG_DWORD",
  },
  screenMode: {
    hive: Registry.HKCU,
    key: "\\Software\\WEBZEN\\Mu\\Config",
    value: "FullScreenMode",
    type: "REG_DWORD",
  },
  colorDeph: {
    hive: Registry.HKCU,
    key: "\\Software\\WEBZEN\\Mu\\Config",
    value: "DisplayColorBit",
    type: "REG_DWORD",
  },
  sound: {
    hive: Registry.HKCU,
    key: "\\Software\\WEBZEN\\Mu\\Config",
    value: "SoundOn",
    type: "REG_DWORD",
  },
  music: {
    hive: Registry.HKCU,
    key: "\\Software\\WEBZEN\\Mu\\Config",
    value: "MusicOn",
    type: "REG_DWORD",
  },
  language: {
    hive: Registry.HKCU,
    key: "\\Software\\WEBZEN\\Mu\\Config",
    value: "LangSelection",
    type: "REG_SZ",
  },
  user: {
    hive: Registry.HKCU,
    key: "\\Software\\WEBZEN\\Mu\\Config",
    value: "UserID",
    type: "REG_SZ",
  },
  availableResolution: [
    "0: 800x600 (4:3)",
    "1: 1024x768 (4:3)",
    "2: 1152x864 (4:3)",
    "3: 1280x720 (16:9) [Wide]",
    "4: 1280x800 (16:10) [Wide]",
    "5: 1280x960 (4:3)",
    "6: 1600x900 (16:9) [Wide]",
    "7: 1600x1200 (4:3)",
    "8: 1680x1050 (16:10) [Wide]",
    "9: 1920x1080 (16:9) [Wide]",
    "10: 1920x1200 (16:10) [Wide]",
    "11: 1920x1440 (4:3)",
    "12: 2048x1536 (4:3)",
    "13: 2560x1440 (16:9) [Wide]",
    "14: 2560x1600 (16:10) [Wide]",
    "15: 3480x2160 (16:9) [Wide]",
  ],
  availableLanguages: [
    ["Eng", "English"],
    ["Por", "Portuguese"],
    ["Spn", "Spanish"],
  ],
};
