import * as crypto from "crypto";
import * as fs from "fs";
import { IChecksumVerifier } from "../types/Patcher.types";

export class Sha256Verifier implements IChecksumVerifier {
  public computeSha256(filePath: string): Promise<string> {
    return new Promise((resolve, reject) => {
      const hash = crypto.createHash("sha256");
      const stream = fs.createReadStream(filePath);

      stream.on("data", (chunk: Buffer | string) => {
        hash.update(chunk);
      });

      stream.on("error", (err: Error) => {
        reject(err);
      });

      stream.on("end", () => {
        resolve(hash.digest("hex").toLowerCase());
      });
    });
  }

  public async verifyFile(filePath: string, expectedSha256: string): Promise<boolean> {
    const actual = await this.computeSha256(filePath);
    return actual === expectedSha256.trim().toLowerCase();
  }
}
