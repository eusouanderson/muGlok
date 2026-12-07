import * as assert from "assert";
import * as fs from "fs";
import * as path from "path";
import { PatchManifestValidator } from "../../src/domain/PatchManifestValidator";

export interface ITestCase {
  name: string;
  run: () => Promise<void> | void;
}

const VALID_HASH = "2cf24dba5fb0a30e26e83b2ac5b9e29e1b161e5c1fa7425e73043362938b9824";

export const patchManifestValidatorTests: ITestCase[] = [
  {
    name: "PatchManifestValidator accepts valid fixture manifest",
    run: () => {
      const fixturePath = path.resolve(__dirname, "../../../../patcher/test/fixtures/sample-manifest.json");
      const raw: unknown = JSON.parse(fs.readFileSync(fixturePath, "utf8"));
      const validator = new PatchManifestValidator();
      const manifest = validator.validate(raw);
      assert.strictEqual(manifest.clientVersion, "1.0.0");
      assert.strictEqual(manifest.files.length, 2);
      assert.strictEqual(manifest.files[1].path, "Data/Local/Text.bmd");
    },
  },
  {
    name: "PatchManifestValidator rejects path traversal",
    run: () => {
      const validator = new PatchManifestValidator();
      assert.throws(() => {
        validator.validate({
          clientVersion: "1.0.0",
          files: [{ path: "../evil.exe", sha256: VALID_HASH, sizeBytes: 10, url: "https://example.local/evil.exe" }],
        });
      }, /path traversal/);
    },
  },
  {
    name: "PatchManifestValidator rejects absolute paths",
    run: () => {
      const validator = new PatchManifestValidator();
      assert.throws(() => {
        validator.validate({
          clientVersion: "1.0.0",
          files: [{ path: "C:\\Windows\\evil.exe", sha256: VALID_HASH, sizeBytes: 10, url: "http://127.0.0.1/a" }],
        });
      }, /absolute paths/);
    },
  },
  {
    name: "PatchManifestValidator rejects invalid sha256",
    run: () => {
      const validator = new PatchManifestValidator();
      assert.throws(() => {
        validator.validate({
          clientVersion: "1.0.0",
          files: [{ path: "main.exe", sha256: "not-a-sha256", sizeBytes: 10, url: "http://127.0.0.1/main.exe" }],
        });
      }, /sha256/);
    },
  },
  {
    name: "PatchManifestValidator rejects non-http url and negative sizeBytes",
    run: () => {
      const validator = new PatchManifestValidator();
      assert.throws(() => {
        validator.validate({
          clientVersion: "1.0.0",
          files: [{ path: "main.exe", sha256: VALID_HASH, sizeBytes: 10, url: "file:///etc/passwd" }],
        });
      }, /http/);

      assert.throws(() => {
        validator.validate({
          clientVersion: "1.0.0",
          files: [{ path: "main.exe", sha256: VALID_HASH, sizeBytes: -1, url: "http://127.0.0.1/main.exe" }],
        });
      }, /sizeBytes/);
    },
  },
  {
    name: "PatchManifestValidator rejects duplicate paths",
    run: () => {
      const validator = new PatchManifestValidator();
      assert.throws(() => {
        validator.validate({
          clientVersion: "1.0.0",
          files: [
            { path: "Data/a.bmd", sha256: VALID_HASH, sizeBytes: 5, url: "http://127.0.0.1/a.bmd" },
            { path: "Data\\A.bmd", sha256: VALID_HASH, sizeBytes: 5, url: "http://127.0.0.1/a.bmd" },
          ],
        });
      }, /duplicate/);
    },
  },
];
