import { PatchManifestValidator } from "../domain/PatchManifestValidator";
import { PatchPlanBuilder } from "../domain/PatchPlanBuilder";
import {
  IChecksumVerifier,
  IFileDownloader,
  IFileSystem,
  IManifestClient,
  IPatcherConfig,
  IPatchLogger,
  IPatchPlanItem,
  IPatchProgress,
  IPatchResult,
} from "../types/Patcher.types";

export interface IApplyPatchDependencies {
  checksumVerifier: IChecksumVerifier;
  downloader: IFileDownloader;
  fileSystem: IFileSystem;
  logger?: IPatchLogger;
  manifestClient: IManifestClient;
  planBuilder?: PatchPlanBuilder;
  validator?: PatchManifestValidator;
}

interface IStagedItem {
  expectedSha256: string;
  relativePath: string;
  targetPath: string;
  tempPath: string;
}

interface IBackupItem {
  backupPath: string;
  existedBefore: boolean;
  targetPath: string;
}

export class ApplyPatchUseCase {
  private readonly checksumVerifier: IChecksumVerifier;
  private readonly downloader: IFileDownloader;
  private readonly fileSystem: IFileSystem;
  private readonly logger?: IPatchLogger;
  private readonly manifestClient: IManifestClient;
  private readonly planBuilder: PatchPlanBuilder;
  private readonly validator: PatchManifestValidator;

  public constructor(deps: IApplyPatchDependencies) {
    this.checksumVerifier = deps.checksumVerifier;
    this.downloader = deps.downloader;
    this.fileSystem = deps.fileSystem;
    this.logger = deps.logger;
    this.manifestClient = deps.manifestClient;
    this.validator = deps.validator || new PatchManifestValidator();
    this.planBuilder = deps.planBuilder || new PatchPlanBuilder(this.fileSystem, this.checksumVerifier);
  }

  public async execute(
    config: IPatcherConfig,
    onProgress?: (progress: IPatchProgress) => void,
  ): Promise<IPatchResult> {
    const skippedFiles: string[] = [];
    const appliedFiles: string[] = [];
    const stagedItems: IStagedItem[] = [];
    const backups: IBackupItem[] = [];
    let clientVersion: string | undefined;

    try {
      this.emit(onProgress, {
        downloadedBytes: 0,
        filePercent: 0,
        message: "Checking updates...",
        status: "checking",
        totalBytes: 0,
        totalPercent: 0,
      });

      const rawManifest = await this.manifestClient.fetchManifest(config.manifestUrl);
      const manifest = this.validator.validate(rawManifest);
      clientVersion = manifest.clientVersion;

      const plan = await this.planBuilder.buildPlan(manifest, config.installDirectory, Boolean(config.forceRepair));
      const pendingItems: IPatchPlanItem[] = [];
      for (const item of plan.items) {
        if (item.action === "skip") {
          skippedFiles.push(item.file.path);
        } else {
          pendingItems.push(item);
        }
      }

      if (pendingItems.length === 0) {
        this.emit(onProgress, {
          downloadedBytes: 0,
          filePercent: 100,
          message: "Client is up to date",
          status: "completed",
          totalBytes: 0,
          totalPercent: 100,
        });
        return {
          appliedFiles,
          clientVersion,
          ok: true,
          rolledBack: false,
          skippedFiles,
          status: "completed",
        };
      }

      const totalBytes = plan.totalBytesToDownload > 0 ? plan.totalBytesToDownload : pendingItems.length;
      let completedBytes = 0;

      for (const item of pendingItems) {
        const targetPath = this.fileSystem.resolveSafePath(config.installDirectory, item.file.path);
        const tempPath = `${targetPath}.muglok.tmp`;
        stagedItems.push({
          expectedSha256: item.file.sha256,
          relativePath: item.file.path,
          targetPath,
          tempPath,
        });

        await this.fileSystem.removeFile(tempPath);
        await this.downloader.downloadFile(item.file.url, tempPath, (receivedBytes, reportedTotal) => {
          const expectedFileBytes = reportedTotal > 0 ? reportedTotal : item.file.sizeBytes;
          const filePercent = expectedFileBytes > 0
            ? Math.min(100, (receivedBytes / expectedFileBytes) * 100)
            : 100;
          const totalDownloaded = Math.min(totalBytes, completedBytes + receivedBytes);
          const totalPercent = totalBytes > 0 ? Math.min(100, (totalDownloaded / totalBytes) * 100) : 100;

          this.emit(onProgress, {
            currentFile: item.file.path,
            downloadedBytes: totalDownloaded,
            filePercent,
            message: `Downloading ${item.file.path}`,
            status: "downloading",
            totalBytes,
            totalPercent,
          });
        });

        this.emit(onProgress, {
          currentFile: item.file.path,
          downloadedBytes: Math.min(totalBytes, completedBytes + item.file.sizeBytes),
          filePercent: 100,
          message: `Verifying ${item.file.path}`,
          status: "verifying",
          totalBytes,
          totalPercent: totalBytes > 0
            ? Math.min(100, ((completedBytes + item.file.sizeBytes) / totalBytes) * 100)
            : 100,
        });

        const isValid = await this.checksumVerifier.verifyFile(tempPath, item.file.sha256);
        if (!isValid) {
          throw new Error(`SHA-256 mismatch for ${item.file.path}`);
        }

        completedBytes += item.file.sizeBytes > 0 ? item.file.sizeBytes : 1;
      }

      this.emit(onProgress, {
        downloadedBytes: totalBytes,
        filePercent: 100,
        message: "Installing verified files...",
        status: "installing",
        totalBytes,
        totalPercent: 100,
      });

      for (const staged of stagedItems) {
        const existedBefore = await this.fileSystem.exists(staged.targetPath);
        const backupPath = `${staged.targetPath}.muglok.bak`;

        if (existedBefore) {
          await this.fileSystem.copyFile(staged.targetPath, backupPath);
        }

        backups.push({
          backupPath,
          existedBefore,
          targetPath: staged.targetPath,
        });

        await this.fileSystem.moveFile(staged.tempPath, staged.targetPath);
        appliedFiles.push(staged.relativePath);
      }

      await this.cleanupBackups(backups);

      this.emit(onProgress, {
        downloadedBytes: totalBytes,
        filePercent: 100,
        message: "Patch completed",
        status: "completed",
        totalBytes,
        totalPercent: 100,
      });

      return {
        appliedFiles,
        clientVersion,
        ok: true,
        rolledBack: false,
        skippedFiles,
        status: "completed",
      };
    } catch (err) {
      const errorMessage = err instanceof Error ? err.message : String(err);
      if (this.logger) {
        this.logger.error(`Patch failed: ${errorMessage}`);
      }

      await this.cleanupTempFiles(stagedItems);
      await this.rollback(backups);

      this.emit(onProgress, {
        downloadedBytes: 0,
        filePercent: 0,
        message: errorMessage,
        status: "failed",
        totalBytes: 0,
        totalPercent: 0,
      });

      return {
        appliedFiles: [],
        clientVersion,
        errorMessage,
        ok: false,
        rolledBack: true,
        skippedFiles,
        status: "failed",
      };
    }
  }

  private async cleanupBackups(backups: IBackupItem[]): Promise<void> {
    for (const backup of backups) {
      if (backup.existedBefore) {
        await this.fileSystem.removeFile(backup.backupPath);
      }
    }
  }

  private async cleanupTempFiles(stagedItems: IStagedItem[]): Promise<void> {
    for (const staged of stagedItems) {
      try {
        await this.fileSystem.removeFile(staged.tempPath);
      } catch (err) {
        if (this.logger) {
          this.logger.error(`Failed to clean temp file ${staged.tempPath}`);
        }
      }
    }
  }

  private emit(onProgress: ((progress: IPatchProgress) => void) | undefined, progress: IPatchProgress): void {
    if (onProgress) {
      onProgress(progress);
    }
  }

  private async rollback(backups: IBackupItem[]): Promise<void> {
    for (let i = backups.length - 1; i >= 0; i -= 1) {
      const backup = backups[i];
      try {
        if (backup.existedBefore) {
          const hasBackup = await this.fileSystem.exists(backup.backupPath);
          if (hasBackup) {
            await this.fileSystem.moveFile(backup.backupPath, backup.targetPath);
          }
        } else {
          await this.fileSystem.removeFile(backup.targetPath);
        }
      } catch (err) {
        if (this.logger) {
          this.logger.error(`Rollback error for ${backup.targetPath}`);
        }
      }
    }
  }
}
