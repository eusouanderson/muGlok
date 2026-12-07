export type PatchStatus =
  | "idle"
  | "checking"
  | "downloading"
  | "verifying"
  | "installing"
  | "completed"
  | "failed"
  | "skipped";

export type PatchActionType = "download" | "repair" | "skip";

export interface IPatchFile {
  path: string;
  sha256: string;
  sizeBytes: number;
  url: string;
}

export interface IPatchManifest {
  clientVersion: string;
  files: IPatchFile[];
}

export interface IPatchProgress {
  currentFile?: string;
  downloadedBytes: number;
  filePercent: number;
  message?: string;
  status: PatchStatus;
  totalBytes: number;
  totalPercent: number;
}

export interface IPatcherConfig {
  forceRepair?: boolean;
  installDirectory: string;
  manifestUrl: string;
  maxRetries?: number;
  requestTimeoutMs?: number;
}

export interface IPatchPlanItem {
  action: PatchActionType;
  file: IPatchFile;
  reason: string;
}

export interface IPatchPlan {
  clientVersion: string;
  items: IPatchPlanItem[];
  totalBytesToDownload: number;
}

export interface IPatchResult {
  appliedFiles: string[];
  clientVersion?: string;
  errorMessage?: string;
  ok: boolean;
  rolledBack: boolean;
  skippedFiles: string[];
  status: PatchStatus;
}

export interface IChecksumVerifier {
  computeSha256(filePath: string): Promise<string>;
  verifyFile(filePath: string, expectedSha256: string): Promise<boolean>;
}

export interface IFileSystem {
  copyFile(fromPath: string, toPath: string): Promise<void>;
  ensureDirectory(dirPath: string): Promise<void>;
  exists(filePath: string): Promise<boolean>;
  getFileSize(filePath: string): Promise<number>;
  moveFile(fromPath: string, toPath: string): Promise<void>;
  removeFile(filePath: string): Promise<void>;
  resolveSafePath(rootDir: string, relativePath: string): string;
}

export interface IFileDownloader {
  downloadFile(
    url: string,
    destinationPath: string,
    onProgress?: (receivedBytes: number, totalBytes: number) => void,
  ): Promise<void>;
}

export interface IManifestClient {
  fetchManifest(manifestUrl: string): Promise<unknown>;
}

export interface IPatchLogger {
  error(message: string): void;
  info(message: string): void;
}
