import {
  IChecksumVerifier,
  IFileSystem,
  IPatchManifest,
  IPatchPlan,
  IPatchPlanItem,
} from "../types/Patcher.types";

export class PatchPlanBuilder {
  private readonly checksumVerifier: IChecksumVerifier;
  private readonly fileSystem: IFileSystem;

  public constructor(fileSystem: IFileSystem, checksumVerifier: IChecksumVerifier) {
    this.fileSystem = fileSystem;
    this.checksumVerifier = checksumVerifier;
  }

  public async buildPlan(
    manifest: IPatchManifest,
    installDirectory: string,
    forceRepair: boolean = false,
  ): Promise<IPatchPlan> {
    const items: IPatchPlanItem[] = [];
    let totalBytesToDownload = 0;

    for (const file of manifest.files) {
      const targetPath = this.fileSystem.resolveSafePath(installDirectory, file.path);

      if (forceRepair) {
        items.push({
          action: "repair",
          file,
          reason: "Forced repair requested",
        });
        totalBytesToDownload += file.sizeBytes;
        continue;
      }

      const exists = await this.fileSystem.exists(targetPath);

      if (!exists) {
        items.push({
          action: "download",
          file,
          reason: "File does not exist locally",
        });
        totalBytesToDownload += file.sizeBytes;
        continue;
      }

      const localSize = await this.fileSystem.getFileSize(targetPath);
      if (localSize !== file.sizeBytes) {
        items.push({
          action: "repair",
          file,
          reason: "File size mismatch",
        });
        totalBytesToDownload += file.sizeBytes;
        continue;
      }

      const checksumOk = await this.checksumVerifier.verifyFile(targetPath, file.sha256);
      if (!checksumOk) {
        items.push({
          action: "repair",
          file,
          reason: "SHA-256 checksum mismatch",
        });
        totalBytesToDownload += file.sizeBytes;
        continue;
      }

      items.push({
        action: "skip",
        file,
        reason: "File matches expected size and SHA-256",
      });
    }

    return {
      clientVersion: manifest.clientVersion,
      items,
      totalBytesToDownload,
    };
  }
}
