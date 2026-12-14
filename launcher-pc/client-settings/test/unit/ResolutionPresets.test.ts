import * as assert from "assert";
import {
  describeAspect,
  fitsDisplay,
  listResolutionOptions,
  RESOLUTION_PRESETS,
  suggestBestFit,
} from "../../src/domain/ResolutionPresets";
import { IDisplayBounds } from "../../src/types/ClientSettings.types";

export interface ITestCase {
  name: string;
  run: () => void | Promise<void>;
}

const fullHdDisplay: IDisplayBounds = {
  screenHeight: 1080,
  screenWidth: 1920,
  workAreaHeight: 1040,
  workAreaWidth: 1920,
};

export const resolutionPresetsTests: ITestCase[] = [
  {
    name: "Resolution presets match the C++ client table (indices 0..17, stable order)",
    run: () => {
      const expected: Array<[number, number]> = [
        [640, 480], [800, 600], [1024, 768], [1280, 960], [1360, 768], [1440, 900], [1600, 900], [1680, 1050],
        [1920, 1080], [1280, 720], [1366, 768], [1280, 1024], [1600, 1200], [1920, 1200], [2560, 1440],
        [3440, 1440], [3840, 2160], [2560, 1080],
      ];
      assert.strictEqual(RESOLUTION_PRESETS.length, expected.length);
      RESOLUTION_PRESETS.forEach((preset, i) => {
        assert.strictEqual(preset.index, i);
        assert.deepStrictEqual([preset.width, preset.height], expected[i]);
      });
    },
  },
  {
    name: "describeAspect labels common ratios",
    run: () => {
      assert.strictEqual(describeAspect(1920, 1080), "16:9");
      assert.strictEqual(describeAspect(1366, 768), "16:9");
      assert.strictEqual(describeAspect(1680, 1050), "16:10");
      assert.strictEqual(describeAspect(1024, 768), "4:3");
      assert.strictEqual(describeAspect(1280, 1024), "5:4");
    },
  },
  {
    name: "Windowed mode excludes resolutions that do not fit the work area (taskbar + title bar)",
    run: () => {
      const fullHd = RESOLUTION_PRESETS[8];
      assert.strictEqual(fitsDisplay(fullHd, fullHdDisplay, "fullscreen"), true);
      assert.strictEqual(fitsDisplay(fullHd, fullHdDisplay, "windowed"), false);
      const windowed = listResolutionOptions(fullHdDisplay, "windowed").map((o) => o.index);
      assert.ok(windowed.indexOf(8) < 0, "1920x1080 should not be offered windowed on a 1080p monitor");
      assert.ok(windowed.indexOf(14) < 0, "2560x1440 should not be offered on a 1080p monitor");
      assert.ok(windowed.indexOf(6) >= 0, "1600x900 fits windowed on 1080p");
    },
  },
  {
    name: "Ultrawide 3440x1440 fits fullscreen on a 3440x1440 monitor but not windowed (chrome exceeds work area)",
    run: () => {
      const ultrawide: IDisplayBounds = { screenHeight: 1440, screenWidth: 3440, workAreaHeight: 1401, workAreaWidth: 3440 };
      const preset = RESOLUTION_PRESETS[15];
      assert.deepStrictEqual([preset.width, preset.height], [3440, 1440]);
      assert.strictEqual(fitsDisplay(preset, ultrawide, "fullscreen"), true);
      assert.strictEqual(fitsDisplay(preset, ultrawide, "windowed"), false);
      assert.ok(listResolutionOptions(ultrawide, "fullscreen").some((o) => o.index === 15));
      assert.ok(!listResolutionOptions(ultrawide, "windowed").some((o) => o.index === 15));
    },
  },
  {
    name: "Currently selected resolution is always kept in the list, options sorted by area",
    run: () => {
      const options = listResolutionOptions(fullHdDisplay, "windowed", 14);
      assert.ok(options.some((o) => o.index === 14));
      for (let i = 1; i < options.length; i += 1) {
        assert.ok(options[i - 1].width * options[i - 1].height <= options[i].width * options[i].height);
      }
      assert.strictEqual(options[0].label, "640 x 480 (4:3)");
    },
  },
  {
    name: "suggestBestFit picks the largest preset that fits the monitor",
    run: () => {
      assert.strictEqual(suggestBestFit(fullHdDisplay, "fullscreen").index, 8);
      // 1680x1050 + 39px window chrome = 1089 > 1040 work area height, so the
      // largest windowed fit on a 1080p monitor with taskbar is 1600x900.
      assert.strictEqual(suggestBestFit(fullHdDisplay, "windowed").index, 6);
      const tiny: IDisplayBounds = { screenHeight: 400, screenWidth: 500, workAreaHeight: 400, workAreaWidth: 500 };
      assert.strictEqual(suggestBestFit(tiny, "windowed").index, 1);
    },
  },
];
