import { exec, execFile } from "child_process";
import { BrowserWindow } from "electron";
import * as fs from "fs";
import * as path from "path";
import { allowMultipleWindows } from "../config";

export interface IGameStartResult {
  errorMessage?: string;
  ok: boolean;
}

export const isProcessRunning = async (processName: string): Promise<boolean> => {
  const normalizedTarget = processName.trim().toLowerCase();
  if (!normalizedTarget) {
    return false;
  }

  if (process.platform === "win32") {
    return new Promise((resolve) => {
      execFile(
        "tasklist",
        ["/FI", `IMAGENAME eq ${processName}`, "/FO", "CSV", "/NH"],
        (err, stdout) => {
          if (err || !stdout) {
            resolve(false);
            return;
          }

          const lines = stdout
            .split(/\r?\n/)
            .map((line) => line.trim())
            .filter((line) => line.length > 0);
          const matched = lines.some((line) => line.toLowerCase().startsWith(`"${normalizedTarget}"`));
          resolve(matched);
        },
      );
    });
  }

  const cmd = process.platform === "darwin" ? "ps -ax -o comm=" : process.platform === "linux" ? "ps -A -o comm=" : "";
  if (!cmd) {
    return false;
  }

  return new Promise((resolve) => {
    exec(cmd, (err, stdout) => {
      if (err || !stdout) {
        resolve(false);
        return;
      }

      const lines = stdout
        .split(/\r?\n/)
        .map((line) => path.basename(line.trim()).toLowerCase())
        .filter((line) => line.length > 0);
      resolve(lines.some((name) => name === normalizedTarget));
    });
  });
};

export const start = async (executablePath: string, window: BrowserWindow): Promise<IGameStartResult> => {
  if (!fs.existsSync(executablePath)) {
    return {
      errorMessage: `Client executable not found: ${executablePath}`,
      ok: false,
    };
  }

  const executableName = path.basename(executablePath);
  if (allowMultipleWindows === false && (await isProcessRunning(executableName))) {
    return {
      errorMessage: "Game client is already running.",
      ok: false,
    };
  }

  return new Promise((resolve) => {
    let settled = false;
    const mainProcess = execFile(executablePath, [], { cwd: path.dirname(executablePath) }, (err) => {
      if (!settled) {
        settled = true;
        if (err) {
          resolve({
            errorMessage: err.message,
            ok: false,
          });
        } else {
          resolve({ ok: true });
        }
      }
    });

    if (mainProcess.pid) {
      window.webContents.send("game-started");
      settled = true;
      resolve({ ok: true });
    }

    mainProcess.on("exit", () => {
      if (!window.isDestroyed()) {
        window.webContents.send("game-closed");
      }
    });
  });
};
