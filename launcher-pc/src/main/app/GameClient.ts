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
  const cmd = (() => {
    switch (process.platform) {
      case "win32":
        return `tasklist`;
      case "darwin":
        return `ps -ax | grep ${processName}`;
      case "linux":
        return `ps -A`;
      default:
        return "";
    }
  })();

  if (!cmd) {
    return false;
  }

  return new Promise((resolve, reject) => {
    exec(cmd, (err, stdout) => {
      if (err) {
        reject(err);
        return;
      }

      resolve(stdout.toLowerCase().indexOf(processName.toLowerCase()) > -1);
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

  if (allowMultipleWindows === false && (await isProcessRunning("MU"))) {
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
