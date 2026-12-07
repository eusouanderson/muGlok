import * as net from "net";
import { IServerStatus, IServerStatusProbe } from "../types/ServerDirectory.types";

const DEFAULT_PROBE_TIMEOUT_MS = 2500;

export class TcpServerStatusProbe implements IServerStatusProbe {
  public probe(
    serverId: string,
    host: string,
    port: number,
    timeoutMs: number = DEFAULT_PROBE_TIMEOUT_MS,
  ): Promise<IServerStatus> {
    return new Promise((resolve) => {
      const startedAt = Date.now();
      const socket = new net.Socket();
      let settled = false;

      const finish = (status: "online" | "offline", latencyMs?: number) => {
        if (settled) {
          return;
        }
        settled = true;
        socket.removeAllListeners();
        socket.destroy();
        resolve({
          checkedAt: new Date().toISOString(),
          latencyMs,
          serverId,
          status,
        });
      };

      socket.setTimeout(timeoutMs);

      socket.once("connect", () => {
        const latencyMs = Math.max(0, Date.now() - startedAt);
        finish("online", latencyMs);
      });

      socket.once("timeout", () => {
        finish("offline");
      });

      socket.once("error", () => {
        finish("offline");
      });

      try {
        socket.connect(port, host);
      } catch (err) {
        finish("offline");
      }
    });
  }
}
