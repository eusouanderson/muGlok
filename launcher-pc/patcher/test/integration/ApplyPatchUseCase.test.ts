import * as assert from "assert";
import * as crypto from "crypto";
import * as fs from "fs";
import * as http from "http";
import { AddressInfo } from "net";
import * as os from "os";
import * as path from "path";
import { ApplyPatchUseCase } from "../../src/application/ApplyPatchUseCase";
import { HttpFileDownloader } from "../../src/infrastructure/HttpFileDownloader";
import { LocalFileSystem } from "../../src/infrastructure/LocalFileSystem";
import { Sha256Verifier } from "../../src/infrastructure/Sha256Verifier";
import { IPatchProgress } from "../../src/types/Patcher.types";
import { ITestCase } from "../unit/PatchManifestValidator.test";

const sha256Hex = (content: string): string => crypto.createHash("sha256").update(content, "utf8").digest("hex");

const startLocalPatchServer = (routes: { [urlPath: string]: string }): Promise<{
  baseUrl: string;
  close: () => Promise<void>;
}> => {
  return new Promise((resolve, reject) => {
    const server = http.createServer((req, res) => {
      const urlPath = req.url || "/";
      if (Object.prototype.hasOwnProperty.call(routes, urlPath)) {
        const body = routes[urlPath];
        res.writeHead(200, {
          "Content-Length": Buffer.byteLength(body, "utf8"),
          "Content-Type": urlPath.endsWith(".json") ? "application/json" : "application/octet-stream",
        });
        res.end(body, "utf8");
      } else {
        res.writeHead(404);
        res.end("Not Found");
      }
    });

    server.on("error", reject);
    server.listen(0, "127.0.0.1", () => {
      const address = server.address() as AddressInfo;
      resolve({
        baseUrl: `http://127.0.0.1:${address.port}`,
        close: () =>
          new Promise((resClose) => {
            server.close(() => resClose());
          }),
      });
    });
  });
};

const createUseCase = (): ApplyPatchUseCase => {
  const downloader = new HttpFileDownloader(3000, 0);
  return new ApplyPatchUseCase({
    checksumVerifier: new Sha256Verifier(),
    downloader,
    fileSystem: new LocalFileSystem(),
    manifestClient: downloader,
  });
};

export const applyPatchUseCaseTests: ITestCase[] = [
  {
    name: "ApplyPatchUseCase installs clean files and skips them on second run",
    run: async () => {
      const tempDir = await fs.promises.mkdtemp(path.join(os.tmpdir(), "muglok-patch-clean-"));
      const mainContent = "MU_CLIENT_BINARY_V1";
      const textContent = "Localized Text BMD";
      const routes: { [urlPath: string]: string } = {
        "/files/Data/Local/Text.bmd": textContent,
        "/files/main.exe": mainContent,
      };
      const server = await startLocalPatchServer(routes);

      try {
        routes["/manifest.json"] = JSON.stringify({
          clientVersion: "1.0.0",
          files: [
            {
              path: "main.exe",
              sha256: sha256Hex(mainContent),
              sizeBytes: Buffer.byteLength(mainContent, "utf8"),
              url: `${server.baseUrl}/files/main.exe`,
            },
            {
              path: "Data/Local/Text.bmd",
              sha256: sha256Hex(textContent),
              sizeBytes: Buffer.byteLength(textContent, "utf8"),
              url: `${server.baseUrl}/files/Data/Local/Text.bmd`,
            },
          ],
        });

        const useCase = createUseCase();
        const seenStatuses: string[] = [];
        const firstResult = await useCase.execute(
          { installDirectory: tempDir, manifestUrl: `${server.baseUrl}/manifest.json` },
          (progress: IPatchProgress) => {
            seenStatuses.push(progress.status);
          },
        );

        assert.strictEqual(firstResult.ok, true);
        assert.strictEqual(firstResult.status, "completed");
        assert.deepStrictEqual(firstResult.appliedFiles, ["main.exe", "Data/Local/Text.bmd"]);
        assert.strictEqual(fs.readFileSync(path.join(tempDir, "main.exe"), "utf8"), mainContent);
        assert.strictEqual(fs.readFileSync(path.join(tempDir, "Data", "Local", "Text.bmd"), "utf8"), textContent);
        assert.ok(seenStatuses.indexOf("verifying") !== -1);
        assert.ok(seenStatuses.indexOf("installing") !== -1);

        const secondResult = await useCase.execute({
          installDirectory: tempDir,
          manifestUrl: `${server.baseUrl}/manifest.json`,
        });
        assert.strictEqual(secondResult.ok, true);
        assert.strictEqual(secondResult.appliedFiles.length, 0);
        assert.deepStrictEqual(secondResult.skippedFiles, ["main.exe", "Data/Local/Text.bmd"]);
      } finally {
        await server.close();
        await fs.promises.rm(tempDir, { recursive: true, force: true });
      }
    },
  },
  {
    name: "ApplyPatchUseCase rejects tampered file before install and preserves existing file",
    run: async () => {
      const tempDir = await fs.promises.mkdtemp(path.join(os.tmpdir(), "muglok-patch-tamper-"));
      const existingContent = "SAFE_ORIGINAL_CLIENT";
      const existingPath = path.join(tempDir, "main.exe");
      await fs.promises.writeFile(existingPath, existingContent, "utf8");

      const routes: { [urlPath: string]: string } = {
        "/files/main.exe": "TAMPERED_MALICIOUS_BYTES",
      };
      const server = await startLocalPatchServer(routes);

      try {
        routes["/manifest.json"] = JSON.stringify({
          clientVersion: "1.0.2",
          files: [
            {
              path: "main.exe",
              sha256: sha256Hex("EXPECTED_GOOD_BYTES"),
              sizeBytes: 19,
              url: `${server.baseUrl}/files/main.exe`,
            },
          ],
        });

        const useCase = createUseCase();
        const result = await useCase.execute({
          installDirectory: tempDir,
          manifestUrl: `${server.baseUrl}/manifest.json`,
        });

        assert.strictEqual(result.ok, false);
        assert.strictEqual(result.status, "failed");
        assert.strictEqual(result.rolledBack, true);
        assert.ok((result.errorMessage || "").indexOf("SHA-256 mismatch") !== -1);
        assert.strictEqual(fs.readFileSync(existingPath, "utf8"), existingContent);
        assert.strictEqual(fs.existsSync(`${existingPath}.muglok.tmp`), false);
      } finally {
        await server.close();
        await fs.promises.rm(tempDir, { recursive: true, force: true });
      }
    },
  },
  {
    name: "ApplyPatchUseCase rolls back already-swapped files when install fails mid-way",
    run: async () => {
      const tempDir = await fs.promises.mkdtemp(path.join(os.tmpdir(), "muglok-patch-rollback-"));
      const existingPath = path.join(tempDir, "main.exe");
      await fs.promises.writeFile(existingPath, "ORIGINAL_V1", "utf8");

      const newContent1 = "NEW_CLIENT_V2";
      const newContent2 = "NEW_DATA_V2";
      const routes: { [urlPath: string]: string } = {
        "/files/Data/new.bmd": newContent2,
        "/files/main.exe": newContent1,
      };
      const server = await startLocalPatchServer(routes);

      try {
        routes["/manifest.json"] = JSON.stringify({
          clientVersion: "2.0.0",
          files: [
            {
              path: "main.exe",
              sha256: sha256Hex(newContent1),
              sizeBytes: Buffer.byteLength(newContent1, "utf8"),
              url: `${server.baseUrl}/files/main.exe`,
            },
            {
              path: "Data/new.bmd",
              sha256: sha256Hex(newContent2),
              sizeBytes: Buffer.byteLength(newContent2, "utf8"),
              url: `${server.baseUrl}/files/Data/new.bmd`,
            },
          ],
        });

        const baseFs = new LocalFileSystem();
        let moveCalls = 0;
        const failingSecondMoveFs: LocalFileSystem = Object.assign(Object.create(LocalFileSystem.prototype), baseFs, {
          moveFile: async (fromPath: string, toPath: string): Promise<void> => {
            moveCalls += 1;
            if (moveCalls === 2) {
              throw new Error("Simulated disk write failure on second file");
            }
            await baseFs.moveFile(fromPath, toPath);
          },
        });

        const downloader = new HttpFileDownloader(3000, 0);
        const useCase = new ApplyPatchUseCase({
          checksumVerifier: new Sha256Verifier(),
          downloader,
          fileSystem: failingSecondMoveFs,
          manifestClient: downloader,
        });

        const result = await useCase.execute({
          installDirectory: tempDir,
          manifestUrl: `${server.baseUrl}/manifest.json`,
        });

        assert.strictEqual(result.ok, false);
        assert.strictEqual(result.status, "failed");
        assert.strictEqual(result.rolledBack, true);
        assert.strictEqual(fs.readFileSync(existingPath, "utf8"), "ORIGINAL_V1");
        assert.strictEqual(fs.existsSync(path.join(tempDir, "Data", "new.bmd")), false);
      } finally {
        await server.close();
        await fs.promises.rm(tempDir, { recursive: true, force: true });
      }
    },
  },
  {
    name: "ApplyPatchUseCase handles offline manifest server gracefully",
    run: async () => {
      const tempDir = await fs.promises.mkdtemp(path.join(os.tmpdir(), "muglok-patch-offline-"));
      const server = await startLocalPatchServer({});
      const closedUrl = `${server.baseUrl}/manifest.json`;
      await server.close();

      try {
        const useCase = createUseCase();
        const result = await useCase.execute({
          installDirectory: tempDir,
          manifestUrl: closedUrl,
        });

        assert.strictEqual(result.ok, false);
        assert.strictEqual(result.status, "failed");
        assert.strictEqual(result.appliedFiles.length, 0);
      } finally {
        await fs.promises.rm(tempDir, { recursive: true, force: true });
      }
    },
  },
  {
    name: "ApplyPatchUseCase forceRepair re-downloads and re-applies already valid files",
    run: async () => {
      const tempDir = await fs.promises.mkdtemp(path.join(os.tmpdir(), "muglok-patch-force-repair-"));
      const content = "CLIENT_INTEGRITY_BYTES";
      const filePath = path.join(tempDir, "main.exe");
      await fs.promises.writeFile(filePath, content, "utf8");

      const routes: { [urlPath: string]: string } = {
        "/files/main.exe": content,
      };
      const server = await startLocalPatchServer(routes);

      try {
        routes["/manifest.json"] = JSON.stringify({
          clientVersion: "1.0.3",
          files: [
            {
              path: "main.exe",
              sha256: sha256Hex(content),
              sizeBytes: Buffer.byteLength(content, "utf8"),
              url: `${server.baseUrl}/files/main.exe`,
            },
          ],
        });

        const useCase = createUseCase();
        const result = await useCase.execute({
          forceRepair: true,
          installDirectory: tempDir,
          manifestUrl: `${server.baseUrl}/manifest.json`,
        });

        assert.strictEqual(result.ok, true);
        assert.strictEqual(result.status, "completed");
        assert.deepStrictEqual(result.appliedFiles, ["main.exe"]);
        assert.strictEqual(result.skippedFiles.length, 0);
        assert.strictEqual(fs.readFileSync(filePath, "utf8"), content);
      } finally {
        await server.close();
        await fs.promises.rm(tempDir, { recursive: true, force: true });
      }
    },
  },
];
