import * as assert from "assert";
import * as fs from "fs";
import * as os from "os";
import * as path from "path";
import { ClientRuntimeIniStore, DEFAULT_CLIENT_SETTINGS } from "../../src/infrastructure/ClientRuntimeIniStore";
import { ITestCase } from "../unit/ResolutionPresets.test";

const withTempDir = async (fn: (dir: string) => Promise<void>): Promise<void> => {
  const dir = await fs.promises.mkdtemp(path.join(os.tmpdir(), "muglok-client-settings-"));
  try {
    await fn(dir);
  } finally {
    await fs.promises.rm(dir, { force: true, recursive: true });
  }
};

export const clientRuntimeIniStoreTests: ITestCase[] = [
  {
    name: "ClientRuntimeIniStore returns defaults when client_runtime.ini does not exist",
    run: () =>
      withTempDir(async (dir) => {
        const settings = await new ClientRuntimeIniStore(dir).load();
        assert.deepStrictEqual(settings, DEFAULT_CLIENT_SETTINGS);
      }),
  },
  {
    name: "ClientRuntimeIniStore round-trips settings and preserves server/protocol keys",
    run: () =>
      withTempDir(async (dir) => {
        const iniPath = path.join(dir, "client_runtime.ini");
        await fs.promises.writeFile(
          iniPath,
          "[Runtime]\r\nProtocolProfile=openmu_s6\r\nConnectServerHost=127.0.0.1\r\nWindowMode=1\r\nResolution=2\r\nLanguage=Eng\r\n",
          "utf8",
        );
        const store = new ClientRuntimeIniStore(dir);
        const loaded = await store.load();
        assert.strictEqual(loaded.resolution, 2);
        assert.strictEqual(loaded.screenMode, "windowed");
        assert.strictEqual(loaded.language, "Eng");

        await store.save({ ...loaded, musicOn: true, resolution: 8, screenMode: "fullscreen" });

        const raw = await fs.promises.readFile(iniPath, "utf8");
        assert.ok(raw.indexOf("ProtocolProfile=openmu_s6") >= 0);
        assert.ok(raw.indexOf("ConnectServerHost=127.0.0.1") >= 0);
        assert.ok(raw.indexOf("Resolution=8") >= 0);
        assert.ok(raw.indexOf("WindowMode=0") >= 0);
        assert.ok(raw.indexOf("MusicOnOff=1") >= 0);
        assert.strictEqual(fs.existsSync(`${iniPath}.muglok.tmp`), false);

        const reloaded = await store.load();
        assert.strictEqual(reloaded.resolution, 8);
        assert.strictEqual(reloaded.screenMode, "fullscreen");
        assert.strictEqual(reloaded.musicOn, true);
      }),
  },
  {
    name: "ClientRuntimeIniStore rejects invalid resolution and falls back on corrupt values",
    run: () =>
      withTempDir(async (dir) => {
        const store = new ClientRuntimeIniStore(dir);
        await assert.rejects(() => store.save({ ...DEFAULT_CLIENT_SETTINGS, resolution: 99 }));
        await fs.promises.writeFile(path.join(dir, "client_runtime.ini"), "[Runtime]\nResolution=abc\nWindowMode=x\n");
        const loaded = await store.load();
        assert.strictEqual(loaded.resolution, DEFAULT_CLIENT_SETTINGS.resolution);
        assert.strictEqual(loaded.screenMode, "windowed");
      }),
  },
];
