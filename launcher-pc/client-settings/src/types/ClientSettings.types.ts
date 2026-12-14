/**
 * Types for the client-settings domain.
 * The launcher persists these values into `client_runtime.ini` (next to Main.exe),
 * which is the file the C++ client actually reads at startup
 * (client-crossplatform/source/Platform/GameClientRuntimeConfig.cpp).
 */

export interface IResolutionPreset {
  /** Stable index written to `Resolution=` in client_runtime.ini. Never renumber. */
  index: number;
  width: number;
  height: number;
}

export interface IResolutionOption extends IResolutionPreset {
  label: string;
  aspect: string;
}

export interface IDisplayBounds {
  /** Full monitor size (used for fullscreen). */
  screenWidth: number;
  screenHeight: number;
  /** Usable area excluding taskbar (used for windowed mode). */
  workAreaWidth: number;
  workAreaHeight: number;
}

export type TScreenMode = "windowed" | "fullscreen";

export interface IClientSettings {
  resolution: number;
  screenMode: TScreenMode;
  /** 0 = 16 bit, 1 = 32 bit (legacy client flag). */
  colorDepth: number;
  soundOn: boolean;
  musicOn: boolean;
  language: string;
}

export interface IClientSettingsStore {
  load(): Promise<IClientSettings>;
  save(settings: IClientSettings): Promise<void>;
}
