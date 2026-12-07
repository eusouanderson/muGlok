import * as assert from "assert";
import * as fs from "fs";
import * as os from "os";
import * as path from "path";
import { PatchPlanBuilder } from "../../src/domain/PatchPlanBuilder";
import { LocalFileSystem } from "../../src/infrastructure/LocalFileSystem";
import { Sha256Verifier } from "../../src/infrastructure/Sha256Verifier";
import { IPatchManifest } from "../../src/types/Patcher.types";
import { ITestCase } from "./PatchManifestValidator.test";

export const patchPlanBuilderTests: ITestCase[] = [
  {
    name: "PatchPlanBuilder plans download, skip, and repair actions accurately",
    run: async () => {
      const tempDir = await fs.promises.mkdtemp(path.join(os.tmpdir(), "muglok-plan-"));
      try {
        const fsImpl = new LocalFileSystem();
        const verifier = new Sha256Verifier();
        const builder = new PatchPlanBuilder(fsImpl, verifier);

        const validFilePath = path.join(tempDir, "ok.txt");
        await fs.promises.writeFile(validFilePath, "hello", "utf8");
        const validHash = await verifier.computeSha256(validFilePath);

        const corruptedFilePath = path.join(tempDir, "Data", "corrupt.txt");
        await fs.promises.mkdir(path.dirname(corruptedFilePath), { recursive: true });
        await fs.promises.writeFile(corruptedFilePath, "bad!!", "utf8");

        const manifest: IPatchManifest = {
          clientVersion: "1.0.1",
          files: [
            { path: "ok.txt", sha256: validHash, sizeBytes: 5, url: "http://127.0.0.1/ok.txt" },
            {
              path: "Data/corrupt.txt",
              sha256: "486ea46224d1bb4fb680f34f7c9ad96a8f24ec88be73ea8e5a6c65260e9cb8a7",
              sizeBytes: 5,
              url: "http://127.0.0.1/corrupt.txt",
            },
            {
              path: "missing.bin",
              sha256: "2cf24dba5fb0a30e26e83b2ac5b9e29e1b161e5c1fa7425e73043362938b9824",
              sizeBytes: 12,
              url: "http://127.0.0.1/missing.bin",
            },
          ],
        };

        const plan = await builder.buildPlan(manifest, tempDir);
        assert.strictEqual(plan.items.length, 3);
        assert.strictEqual(plan.items[0].action, "skip");
        assert.strictEqual(plan.items[1].action, "repair");
        assert.strictEqual(plan.items[2].action, "download");
        assert.strictEqual(plan.totalBytesToDownload, 17);

        const forcedPlan = await builder.buildPlan(manifest, tempDir, true);
        assert.strictEqual(forcedPlan.items[0].action, "repair");
        assert.strictEqual(forcedPlan.items[1].action, "repair");
        assert.strictEqual(forcedPlan.items[2].action, "repair");
        assert.strictEqual(forcedPlan.totalBytesToDownload, 22);
      } finally {
        await fs.promises.rm(tempDir, { recursive: true, force: true });
      }
    },
  },
];
