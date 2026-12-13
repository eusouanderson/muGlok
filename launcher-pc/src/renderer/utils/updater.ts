import { IPatchProgress, IPatchResult } from "../../../patcher/src/types/Patcher.types";
import { store } from "../store";
import "../types/LauncherBridge.types";

const isActivePatchStatus = (status: IPatchProgress["status"]): boolean =>
  status === "checking" || status === "downloading" || status === "verifying" || status === "installing";

export const update = async (options?: { forceRepair?: boolean; serverId?: string }): Promise<IPatchResult> => {
  store.progressStatus = "active";
  store.fileProgress = 0;
  store.totalProgress = 0;
  store.statusMessage = options && options.forceRepair ? "Repairing client files..." : "Checking updates...";

  const unsubscribe = window.muLauncher.onPatchProgress((progress: IPatchProgress) => {
    store.progressStatus = isActivePatchStatus(progress.status) ? "active" : "idle";
    store.downloadingFile = progress.currentFile || "";
    store.fileProgress = progress.filePercent;
    store.totalProgress = progress.totalPercent;
    store.statusMessage = progress.message || "";
  });

  try {
    const result = await window.muLauncher.runPatch(options);
    if (!result.ok) {
      store.statusMessage = result.errorMessage || "Patch failed";
    } else if (result.status === "skipped") {
      store.statusMessage = "";
    } else if (options && options.forceRepair) {
      store.statusMessage = `Repair completed (${result.appliedFiles.length} file(s))`;
    } else if (result.appliedFiles.length > 0) {
      store.statusMessage = `Updated ${result.appliedFiles.length} file(s)${
        result.clientVersion ? ` (v${result.clientVersion})` : ""
      }`;
    } else {
      store.statusMessage = `Client up to date${result.clientVersion ? ` (v${result.clientVersion})` : ""}`;
    }
    return result;
  } catch (err) {
    const errorMessage = err instanceof Error ? err.message : String(err);
    store.statusMessage = errorMessage;
    return {
      appliedFiles: [],
      errorMessage,
      ok: false,
      rolledBack: false,
      skippedFiles: [],
      status: "failed",
    };
  } finally {
    unsubscribe();
    store.progressStatus = "idle";
    store.downloadingFile = "";
    store.fileProgress = 0;
    store.totalProgress = 0;
  }
};
