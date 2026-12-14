import * as fs from "fs";
import * as path from "path";
import { IServerCatalog } from "../../server-directory/src/types/ServerDirectory.types";

export const width: number = 960;

export const height: number = 540;

export const allowMultipleWindows: boolean = false;

export const availableLanguages: [string, string][] = [
  ["Eng", "English"],
  ["Por", "Portuguese"],
  ["Spn", "Spanish"],
];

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

