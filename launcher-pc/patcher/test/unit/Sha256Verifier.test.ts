import * as assert from "assert";
import * as fs from "fs";
import * as os from "os";
import * as path from "path";
import { Sha256Verifier } from "../../src/infrastructure/Sha256Verifier";
import { ITestCase } from "./PatchManifestValidator.test";

export const sha256VerifierTests: ITestCase[] = [
  {
    name: "Sha256Verifier computes exact sha256 and verifies matching/mismatching files",
    run: async () => {
      const tempDir = await fs.promises.mkdtemp(path.join(os.tmpdir(), "muglok-sha256-"));
      try {
        const samplePath = path.join(tempDir, "sample.bin");
        await fs.promises.writeFile(samplePath, "hello", "utf8");

        const verifier = new Sha256Verifier();
        const digest = await verifier.computeSha256(samplePath);
        assert.strictEqual(digest, "2cf24dba5fb0a30e26e83b2ac5b9e29e1b161e5c1fa7425e73043362938b9824");
        assert.strictEqual(
          await verifier.verifyFile(samplePath, "2CF24DBA5FB0A30E26E83B2AC5B9E29E1B161E5C1FA7425E73043362938B9824"),
          true,
        );
        assert.strictEqual(await verifier.verifyFile(samplePath, "0".repeat(64)), false);
      } finally {
        await fs.promises.rm(tempDir, { recursive: true, force: true });
      }
    },
  },
];
