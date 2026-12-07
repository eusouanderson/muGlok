import * as fs from "fs";
import * as http from "http";
import * as https from "https";
import * as path from "path";
import { URL } from "url";
import { IFileDownloader, IManifestClient } from "../types/Patcher.types";

const MAX_REDIRECTS = 5;

export class HttpFileDownloader implements IFileDownloader, IManifestClient {
  private readonly maxRetries: number;
  private readonly requestTimeoutMs: number;

  public constructor(requestTimeoutMs: number = 15000, maxRetries: number = 2) {
    this.requestTimeoutMs = requestTimeoutMs;
    this.maxRetries = maxRetries;
  }

  public async downloadFile(
    url: string,
    destinationPath: string,
    onProgress?: (receivedBytes: number, totalBytes: number) => void,
  ): Promise<void> {
    let lastError: Error | null = null;
    for (let attempt = 0; attempt <= this.maxRetries; attempt += 1) {
      try {
        await fs.promises.mkdir(path.dirname(destinationPath), { recursive: true });
        await this.downloadOnce(url, destinationPath, 0, onProgress);
        return;
      } catch (err) {
        lastError = err instanceof Error ? err : new Error(String(err));
        await this.safeUnlink(destinationPath);
      }
    }

    throw lastError || new Error(`Failed to download ${url}`);
  }

  public async fetchManifest(manifestUrl: string): Promise<unknown> {
    let lastError: Error | null = null;
    for (let attempt = 0; attempt <= this.maxRetries; attempt += 1) {
      try {
        const body = await this.fetchTextOnce(manifestUrl, 0);
        return JSON.parse(body);
      } catch (err) {
        lastError = err instanceof Error ? err : new Error(String(err));
      }
    }

    throw lastError || new Error(`Failed to fetch manifest from ${manifestUrl}`);
  }

  private downloadOnce(
    targetUrl: string,
    destinationPath: string,
    redirectCount: number,
    onProgress?: (receivedBytes: number, totalBytes: number) => void,
  ): Promise<void> {
    return new Promise((resolve, reject) => {
      let settled = false;
      const fail = (err: Error) => {
        if (!settled) {
          settled = true;
          reject(err);
        }
      };
      const succeed = () => {
        if (!settled) {
          settled = true;
          resolve();
        }
      };

      let parsedUrl: URL;
      try {
        parsedUrl = new URL(targetUrl);
      } catch (err) {
        fail(new Error(`Invalid URL: ${targetUrl}`));
        return;
      }

      const client = this.selectClient(parsedUrl);
      const req = client.get(parsedUrl.toString(), (res) => {
        const statusCode = res.statusCode || 0;
        if (this.isRedirect(statusCode) && res.headers.location) {
          res.resume();
          if (redirectCount >= MAX_REDIRECTS) {
            fail(new Error(`Too many redirects while downloading ${targetUrl}`));
            return;
          }
          const nextUrl = new URL(res.headers.location, parsedUrl).toString();
          this.downloadOnce(nextUrl, destinationPath, redirectCount + 1, onProgress).then(succeed, fail);
          return;
        }

        if (statusCode !== 200) {
          res.resume();
          fail(new Error(`HTTP ${statusCode} while downloading ${targetUrl}`));
          return;
        }

        const totalBytes = Number(res.headers["content-length"] || 0);
        let receivedBytes = 0;
        const fileStream = fs.createWriteStream(destinationPath);

        res.on("data", (chunk: Buffer) => {
          receivedBytes += chunk.length;
          if (onProgress) {
            onProgress(receivedBytes, totalBytes);
          }
        });

        res.on("error", (err: Error) => {
          fileStream.destroy();
          fail(err);
        });

        fileStream.on("error", (err: Error) => {
          res.destroy();
          fail(err);
        });

        fileStream.on("close", () => {
          succeed();
        });

        res.pipe(fileStream);
      });

      req.setTimeout(this.requestTimeoutMs, () => {
        req.destroy(new Error(`Request timeout while downloading ${targetUrl}`));
      });

      req.on("error", (err: Error) => {
        fail(err);
      });
    });
  }

  private fetchTextOnce(targetUrl: string, redirectCount: number): Promise<string> {
    return new Promise((resolve, reject) => {
      let settled = false;
      const fail = (err: Error) => {
        if (!settled) {
          settled = true;
          reject(err);
        }
      };
      const succeed = (value: string) => {
        if (!settled) {
          settled = true;
          resolve(value);
        }
      };

      let parsedUrl: URL;
      try {
        parsedUrl = new URL(targetUrl);
      } catch (err) {
        fail(new Error(`Invalid manifest URL: ${targetUrl}`));
        return;
      }

      const client = this.selectClient(parsedUrl);
      const req = client.get(parsedUrl.toString(), (res) => {
        const statusCode = res.statusCode || 0;
        if (this.isRedirect(statusCode) && res.headers.location) {
          res.resume();
          if (redirectCount >= MAX_REDIRECTS) {
            fail(new Error(`Too many redirects while fetching ${targetUrl}`));
            return;
          }
          const nextUrl = new URL(res.headers.location, parsedUrl).toString();
          this.fetchTextOnce(nextUrl, redirectCount + 1).then(succeed, fail);
          return;
        }

        if (statusCode !== 200) {
          res.resume();
          fail(new Error(`HTTP ${statusCode} while fetching manifest ${targetUrl}`));
          return;
        }

        const chunks: Buffer[] = [];
        res.on("data", (chunk: Buffer) => {
          chunks.push(chunk);
        });
        res.on("error", (err: Error) => {
          fail(err);
        });
        res.on("end", () => {
          succeed(Buffer.concat(chunks).toString("utf8"));
        });
      });

      req.setTimeout(this.requestTimeoutMs, () => {
        req.destroy(new Error(`Request timeout while fetching manifest ${targetUrl}`));
      });

      req.on("error", (err: Error) => {
        fail(err);
      });
    });
  }

  private isRedirect(statusCode: number): boolean {
    return statusCode === 301 || statusCode === 302 || statusCode === 303 || statusCode === 307 || statusCode === 308;
  }

  private async safeUnlink(filePath: string): Promise<void> {
    try {
      await fs.promises.unlink(filePath);
    } catch (err) {
      const code = (err as NodeJS.ErrnoException).code;
      if (code !== "ENOENT") {
        throw err;
      }
    }
  }

  private selectClient(parsedUrl: URL): typeof http | typeof https {
    if (parsedUrl.protocol === "https:") {
      return https;
    }
    if (parsedUrl.protocol === "http:") {
      return http;
    }
    throw new Error(`Unsupported URL protocol: ${parsedUrl.protocol}`);
  }
}
