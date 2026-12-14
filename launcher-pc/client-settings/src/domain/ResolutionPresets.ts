import { IDisplayBounds, IResolutionOption, IResolutionPreset, TScreenMode } from "../types/ClientSettings.types";

/**
 * Canonical resolution table. MUST stay identical to `kResolutionPresets` in
 * client-crossplatform/source/Platform/GameClientRuntimeConfig.cpp.
 * Indices 0..8 are legacy-compatible; append new presets at the end only.
 */
export const RESOLUTION_PRESETS: ReadonlyArray<IResolutionPreset> = [
  { index: 0, width: 640, height: 480 },
  { index: 1, width: 800, height: 600 },
  { index: 2, width: 1024, height: 768 },
  { index: 3, width: 1280, height: 960 },
  { index: 4, width: 1360, height: 768 },
  { index: 5, width: 1440, height: 900 },
  { index: 6, width: 1600, height: 900 },
  { index: 7, width: 1680, height: 1050 },
  { index: 8, width: 1920, height: 1080 },
  { index: 9, width: 1280, height: 720 },
  { index: 10, width: 1366, height: 768 },
  { index: 11, width: 1280, height: 1024 },
  { index: 12, width: 1600, height: 1200 },
  { index: 13, width: 1920, height: 1200 },
  { index: 14, width: 2560, height: 1440 },
  { index: 15, width: 3440, height: 1440 },
  { index: 16, width: 3840, height: 2160 },
  { index: 17, width: 2560, height: 1080 },
];

export const DEFAULT_RESOLUTION_INDEX = 1;

/** Approximate window chrome (title bar + borders) added by Windows in windowed mode. */
const WINDOW_CHROME_WIDTH = 16;
const WINDOW_CHROME_HEIGHT = 39;

const gcd = (a: number, b: number): number => (b === 0 ? a : gcd(b, a % b));

export const describeAspect = (width: number, height: number): string => {
  const ratio = width / height;
  if (Math.abs(ratio - 16 / 9) < 0.02) {
    return "16:9";
  }
  if (Math.abs(ratio - 16 / 10) < 0.02) {
    return "16:10";
  }
  if (Math.abs(ratio - 4 / 3) < 0.02) {
    return "4:3";
  }
  if (Math.abs(ratio - 5 / 4) < 0.02) {
    return "5:4";
  }
  const divisor = gcd(width, height);
  return `${width / divisor}:${height / divisor}`;
};

export const findPreset = (index: number): IResolutionPreset | undefined =>
  RESOLUTION_PRESETS.find((preset) => preset.index === index);

export const isValidResolutionIndex = (index: number): boolean => findPreset(index) !== undefined;

export const toOption = (preset: IResolutionPreset): IResolutionOption => {
  const aspect = describeAspect(preset.width, preset.height);
  return {
    ...preset,
    aspect,
    label: `${preset.width} x ${preset.height} (${aspect})`,
  };
};

export const fitsDisplay = (preset: IResolutionPreset, display: IDisplayBounds, mode: TScreenMode): boolean => {
  if (mode === "fullscreen") {
    return preset.width <= display.screenWidth && preset.height <= display.screenHeight;
  }
  return (
    preset.width + WINDOW_CHROME_WIDTH <= display.workAreaWidth &&
    preset.height + WINDOW_CHROME_HEIGHT <= display.workAreaHeight
  );
};

/**
 * Lists resolutions sorted by pixel count. Presets that do not fit the monitor
 * for the chosen mode are excluded, but the currently selected preset is always
 * kept so the user never sees a silently changed value.
 */
export const listResolutionOptions = (
  display: IDisplayBounds | undefined,
  mode: TScreenMode,
  selectedIndex?: number,
): IResolutionOption[] => {
  const filtered = RESOLUTION_PRESETS.filter(
    (preset) => !display || fitsDisplay(preset, display, mode) || preset.index === selectedIndex,
  );
  return filtered
    .slice()
    .sort((a, b) => a.width * a.height - b.width * b.height || a.width - b.width)
    .map(toOption);
};

/** Picks the largest preset that fits the monitor; used as a sensible suggestion. */
export const suggestBestFit = (display: IDisplayBounds, mode: TScreenMode): IResolutionPreset => {
  const candidates = RESOLUTION_PRESETS.filter((preset) => fitsDisplay(preset, display, mode));
  if (candidates.length === 0) {
    return findPreset(DEFAULT_RESOLUTION_INDEX) as IResolutionPreset;
  }
  return candidates.reduce((best, current) =>
    current.width * current.height > best.width * best.height ? current : best,
  );
};
