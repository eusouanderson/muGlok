import { IPatchFile, IPatchManifest } from "../types/Patcher.types";

const SHA256_REGEX = /^[a-fA-F0-9]{64}$/;
const DRIVE_PREFIX_REGEX = /^[a-zA-Z]:/;

export class PatchManifestValidator {
  public validate(raw: unknown): IPatchManifest {
    if (typeof raw !== "object" || raw === null || Array.isArray(raw)) {
      throw new Error("Invalid manifest: root value must be an object.");
    }

    const record = raw as { clientVersion?: unknown; files?: unknown };
    if (typeof record.clientVersion !== "string" || record.clientVersion.trim().length === 0) {
      throw new Error("Invalid manifest: clientVersion must be a non-empty string.");
    }

    if (!Array.isArray(record.files)) {
      throw new Error("Invalid manifest: files must be an array.");
    }

    const seenPaths: { [normalizedPath: string]: boolean } = {};
    const validatedFiles: IPatchFile[] = [];

    for (let i = 0; i < record.files.length; i += 1) {
      const validated = this.validateFileEntry(record.files[i], i);
      const dedupeKey = validated.path.toLowerCase();
      if (seenPaths[dedupeKey]) {
        throw new Error(`Invalid manifest: duplicate file path "${validated.path}".`);
      }
      seenPaths[dedupeKey] = true;
      validatedFiles.push(validated);
    }

    return {
      clientVersion: record.clientVersion.trim(),
      files: validatedFiles,
    };
  }

  private validateFileEntry(entry: unknown, index: number): IPatchFile {
    if (typeof entry !== "object" || entry === null || Array.isArray(entry)) {
      throw new Error(`Invalid manifest file entry at index ${index}: expected object.`);
    }

    const candidate = entry as {
      path?: unknown;
      sha256?: unknown;
      sizeBytes?: unknown;
      url?: unknown;
    };

    const safePath = this.validateRelativePath(candidate.path, index);
    const sha256 = this.validateSha256(candidate.sha256, index);
    const sizeBytes = this.validateSizeBytes(candidate.sizeBytes, index);
    const url = this.validateUrl(candidate.url, index);

    return {
      path: safePath,
      sha256,
      sizeBytes,
      url,
    };
  }

  private validateRelativePath(rawPath: unknown, index: number): string {
    if (typeof rawPath !== "string" || rawPath.trim().length === 0) {
      throw new Error(`Invalid manifest file at index ${index}: path must be a non-empty string.`);
    }

    if (rawPath.indexOf("\0") !== -1) {
      throw new Error(`Invalid manifest file at index ${index}: path contains null byte.`);
    }

    const normalized = rawPath.trim().replace(/\\/g, "/");
    if (normalized.indexOf("/") === 0 || DRIVE_PREFIX_REGEX.test(normalized)) {
      throw new Error(`Invalid manifest file at index ${index}: absolute paths are not allowed.`);
    }

    const segments = normalized.split("/");
    const cleanSegments: string[] = [];
    for (const segment of segments) {
      if (segment.length === 0 || segment === ".") {
        continue;
      }
      if (segment === "..") {
        throw new Error(`Invalid manifest file at index ${index}: path traversal is not allowed.`);
      }
      cleanSegments.push(segment);
    }

    if (cleanSegments.length === 0) {
      throw new Error(`Invalid manifest file at index ${index}: empty normalized path.`);
    }

    return cleanSegments.join("/");
  }

  private validateSha256(rawHash: unknown, index: number): string {
    if (typeof rawHash !== "string" || !SHA256_REGEX.test(rawHash.trim())) {
      throw new Error(`Invalid manifest file at index ${index}: sha256 must be 64 hex characters.`);
    }
    return rawHash.trim().toLowerCase();
  }

  private validateSizeBytes(rawSize: unknown, index: number): number {
    if (typeof rawSize !== "number" || !isFinite(rawSize) || Math.floor(rawSize) !== rawSize || rawSize < 0) {
      throw new Error(`Invalid manifest file at index ${index}: sizeBytes must be a non-negative integer.`);
    }
    return rawSize;
  }

  private validateUrl(rawUrl: unknown, index: number): string {
    if (typeof rawUrl !== "string") {
      throw new Error(`Invalid manifest file at index ${index}: url must be a string.`);
    }
    const trimmed = rawUrl.trim();
    if (trimmed.indexOf("http://") !== 0 && trimmed.indexOf("https://") !== 0) {
      throw new Error(`Invalid manifest file at index ${index}: url must start with http:// or https://.`);
    }
    return trimmed;
  }
}
