import * as fs from "fs";
import * as path from "path";
import { DEFAULT_RESOLUTION_INDEX, isValidResolutionIndex } from "../domain/ResolutionPresets";
import { RuntimeIniDocument } from "../domain/RuntimeIniDocument";
import { IClientSettings, IClientSettingsStore } from "../types/ClientSettings.types";

export const RUNTIME_INI_FILE_NAME = "client_runtime.ini";
const RUNTIME_SECTION = "Runtime";

export const DEFAULT_CLIENT_SETTINGS: IClientSettings = {
  colorDepth: 1,
  language: "Eng",
  musicOn: false,
  resolution: DEFAULT_RESOLUTION_INDEX,
  screenMode: "windowed",
  soundOn: true,
};

const parseIntOr = (value: string | undefined, fallback: number): number => {
  if (value === undefined || value.trim().length === 0) {
    return fallback;
  }
  const parsed = Number.parseInt(value, 10);
  return Number.isFinite(parsed) ? parsed : fallback;
};

/**
 * Reads/writes the launcher-managed keys of `client_runtime.ini` in the client
 * directory. Writes are atomic (temp file + rename) and preserve every other key.
 */
export class ClientRuntimeIniStore implements IClientSettingsStore {
  private readonly iniPath: string;

  public constructor(clientDirectory: string) {
    this.iniPath = path.join(clientDirectory, RUNTIME_INI_FILE_NAME);
  }

  public get filePath(): string {
    return this.iniPath;
  }

  public async load(): Promise<IClientSettings> {
    const doc = await this.readDocument();
    const resolution = parseIntOr(doc.get(RUNTIME_SECTION, "Resolution"), DEFAULT_CLIENT_SETTINGS.resolution);
    const windowMode = parseIntOr(doc.get(RUNTIME_SECTION, "WindowMode"), 1);
    const language =
      doc.get(RUNTIME_SECTION, "LangSelection") || doc.get(RUNTIME_SECTION, "Language") || DEFAULT_CLIENT_SETTINGS.language;

    return {
      colorDepth: parseIntOr(doc.get(RUNTIME_SECTION, "ColorDepth"), DEFAULT_CLIENT_SETTINGS.colorDepth) === 0 ? 0 : 1,
      language,
      musicOn: parseIntOr(doc.get(RUNTIME_SECTION, "MusicOnOff"), DEFAULT_CLIENT_SETTINGS.musicOn ? 1 : 0) !== 0,
      resolution: isValidResolutionIndex(resolution) ? resolution : DEFAULT_CLIENT_SETTINGS.resolution,
      screenMode: windowMode === 0 ? "fullscreen" : "windowed",
      soundOn: parseIntOr(doc.get(RUNTIME_SECTION, "SoundOnOff"), DEFAULT_CLIENT_SETTINGS.soundOn ? 1 : 0) !== 0,
    };
  }

  public async save(settings: IClientSettings): Promise<void> {
    if (!isValidResolutionIndex(settings.resolution)) {
      throw new Error(`Invalid resolution index: ${settings.resolution}`);
    }

    const doc = await this.readDocument();
    doc.set(RUNTIME_SECTION, "Resolution", String(settings.resolution));
    doc.set(RUNTIME_SECTION, "WindowMode", settings.screenMode === "fullscreen" ? "0" : "1");
    doc.set(RUNTIME_SECTION, "ColorDepth", settings.colorDepth === 0 ? "0" : "1");
    doc.set(RUNTIME_SECTION, "SoundOnOff", settings.soundOn ? "1" : "0");
    doc.set(RUNTIME_SECTION, "MusicOnOff", settings.musicOn ? "1" : "0");
    const language = settings.language.trim();
    if (language.length > 0) {
      doc.set(RUNTIME_SECTION, "LangSelection", language);
    }

    await fs.promises.mkdir(path.dirname(this.iniPath), { recursive: true });
    const tempPath = `${this.iniPath}.muglok.tmp`;
    await fs.promises.writeFile(tempPath, doc.serialize(), "utf8");
    await fs.promises.rename(tempPath, this.iniPath);
  }

  private async readDocument(): Promise<RuntimeIniDocument> {
    try {
      const content = await fs.promises.readFile(this.iniPath, "utf8");
      return RuntimeIniDocument.parse(content);
    } catch (err) {
      const code = (err as NodeJS.ErrnoException).code;
      if (code === "ENOENT") {
        return RuntimeIniDocument.parse("");
      }
      throw err;
    }
  }
}
