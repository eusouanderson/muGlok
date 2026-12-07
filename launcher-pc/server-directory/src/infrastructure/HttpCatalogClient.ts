import * as http from "http";
import * as https from "https";
import { URL } from "url";
import { IServerCatalogClient } from "../types/ServerDirectory.types";

const MAX_REDIRECTS = 5;

export class HttpCatalogClient implements IServerCatalogClient {
  private readonly requestTimeoutMs: number;

  public constructor(requestTimeoutMs: number = 5000) {
    this.requestTimeoutMs = requestTimeoutMs;
  }

  public async fetchCatalog(catalogUrl: string): Promise<unknown> {
    const body = await this.fetchTextOnce(catalogUrl, 0);
    return JSON.parse(body);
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
        fail(new Error(`Invalid catalog URL: ${targetUrl}`));
        return;
      }

      const client = this.selectClient(parsedUrl);
      const req = client.get(parsedUrl.toString(), (res) => {
        const statusCode = res.statusCode || 0;
        if (this.isRedirect(statusCode) && res.headers.location) {
          res.resume();
          if (redirectCount >= MAX_REDIRECTS) {
            fail(new Error(`Too many redirects while fetching catalog ${targetUrl}`));
            return;
          }
          const nextUrl = new URL(res.headers.location, parsedUrl).toString();
          this.fetchTextOnce(nextUrl, redirectCount + 1).then(succeed, fail);
          return;
        }

        if (statusCode !== 200) {
          res.resume();
          fail(new Error(`HTTP ${statusCode} while fetching catalog ${targetUrl}`));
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
        req.destroy(new Error(`Request timeout while fetching catalog ${targetUrl}`));
      });

      req.on("error", (err: Error) => {
        fail(err);
      });
    });
  }

  private isRedirect(statusCode: number): boolean {
    return statusCode === 301 || statusCode === 302 || statusCode === 303 || statusCode === 307 || statusCode === 308;
  }

  private selectClient(parsedUrl: URL): typeof http | typeof https {
    if (parsedUrl.protocol === "https:") {
      return https;
    }
    if (parsedUrl.protocol === "http:") {
      return http;
    }
    throw new Error(`Unsupported catalog URL protocol: ${parsedUrl.protocol}`);
  }
}
