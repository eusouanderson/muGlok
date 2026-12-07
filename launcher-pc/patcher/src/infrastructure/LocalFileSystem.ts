import * as fs from "fs";
import * as path from "path";
import { IFileSystem } from "../types/Patcher.types";

const DRIVE_PREFIX_REGEX = /^[a-zA-Z]:/;

export class LocalFileSystem implements IFileSystem {
  public async copyFile(fromPath: string, toPath: string): Promise<void> {
    await this.ensureDirectory(path.dirname(toPath));
    await fs.promises.copyFile(fromPath, toPath);
  }

  public async ensureDirectory(dirPath: string): Promise<void> {
    await fs.promises.mkdir(dirPath, { recursive: true });
  }

  public async exists(filePath: string): Promise<boolean> {
    try {
      await fs.promises.access(filePath, fs.constants.F_OK);
      return true;
    } catch (err) {
      return false;
    }
  }

  public async getFileSize(filePath: string): Promise<number> {
    const stats = await fs.promises.stat(filePath);
    return stats.size;
  }

  public async moveFile(fromPath: string, toPath: string): Promise<void> {
    await this.ensureDirectory(path.dirname(toPath));
    try {
      await fs.promises.rename(fromPath, toPath);
    } catch (err) {
      const code = (err as NodeJS.ErrnoException).code;
      if (code === "EXDEV") {
        await fs.promises.copyFile(fromPath, toPath);
        await fs.promises.unlink(fromPath);
        return;
      }
      throw err;
    }
  }

  public async removeFile(filePath: string): Promise<void> {
    try {
      await fs.promises.unlink(filePath);
    } catch (err) {
      const code = (err as NodeJS.ErrnoException).code;
      if (code !== "ENOENT") {
        throw err;
      }
    }
  }

  public resolveSafePath(rootDir: string, relativePath: string): string {
    if (typeof relativePath !== "string" || relativePath.trim().length === 0) {
      throw new Error("Relative path must be a non-empty string.");
    }
    if (relativePath.indexOf("\0") !== -1) {
      throw new Error("Relative path must not contain null bytes.");
    }

    const normalizedInput = relativePath.trim().replace(/\\/g, "/");
    if (normalizedInput.indexOf("/") === 0 || DRIVE_PREFIX_REGEX.test(normalizedInput)) {
      throw new Error(`Unsafe absolute path rejected: ${relativePath}`);
    }

    const resolvedRoot = path.resolve(rootDir);
    const resolvedTarget = path.resolve(resolvedRoot, normalizedInput);
    const expectedPrefix = resolvedRoot.charAt(resolvedRoot.length - 1) === path.sep
      ? resolvedRoot
      : resolvedRoot + path.sep;

    const targetComparable = process.platform === "win32" ? resolvedTarget.toLowerCase() : resolvedTarget;
    const prefixComparable = process.platform === "win32" ? expectedPrefix.toLowerCase() : expectedPrefix;

    if (targetComparable.indexOf(prefixComparable) !== 0) {
      throw new Error(`Path escapes install directory: ${relativePath}`);
    }

    return resolvedTarget;
  }
}
