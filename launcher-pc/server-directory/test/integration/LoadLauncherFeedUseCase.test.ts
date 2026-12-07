import * as assert from "assert";
import * as http from "http";
import * as net from "net";
import { AddressInfo } from "net";
import { LoadLauncherFeedUseCase } from "../../src/application/LoadLauncherFeedUseCase";
import { HttpCatalogClient } from "../../src/infrastructure/HttpCatalogClient";
import { TcpServerStatusProbe } from "../../src/infrastructure/TcpServerStatusProbe";
import { IServerCatalog } from "../../src/types/ServerDirectory.types";
import { ITestCase } from "../unit/ServerCatalogValidator.test";

const startTcpEchoServer = (): Promise<{ close: () => Promise<void>; port: number }> => {
  return new Promise((resolve, reject) => {
    const server = net.createServer((socket) => {
      socket.end();
    });
    server.on("error", reject);
    server.listen(0, "127.0.0.1", () => {
      const address = server.address() as AddressInfo;
      resolve({
        close: () =>
          new Promise((resClose) => {
            server.close(() => resClose());
          }),
        port: address.port,
      });
    });
  });
};

const getClosedPort = async (): Promise<number> => {
  const temp = await startTcpEchoServer();
  const port = temp.port;
  await temp.close();
  return port;
};

const startCatalogHttpServer = (payload: unknown): Promise<{ close: () => Promise<void>; url: string }> => {
  return new Promise((resolve, reject) => {
    const body = JSON.stringify(payload);
    const server = http.createServer((_req, res) => {
      res.writeHead(200, {
        "Content-Length": Buffer.byteLength(body, "utf8"),
        "Content-Type": "application/json",
      });
      res.end(body, "utf8");
    });
    server.on("error", reject);
    server.listen(0, "127.0.0.1", () => {
      const address = server.address() as AddressInfo;
      resolve({
        close: () =>
          new Promise((resClose) => {
            server.close(() => resClose());
          }),
        url: `http://127.0.0.1:${address.port}/catalog.json`,
      });
    });
  });
};

export const loadLauncherFeedUseCaseTests: ITestCase[] = [
  {
    name: "LoadLauncherFeedUseCase fetches remote catalog and probes online/offline servers",
    run: async () => {
      const onlineServer = await startTcpEchoServer();
      const offlinePort = await getClosedPort();
      const remoteCatalog: IServerCatalog = {
        defaultServerId: "srv-online",
        news: [
          {
            id: "n1",
            publishedAt: "2026-12-07",
            summary: "Local integration test news",
            title: "Server Online",
          },
        ],
        servers: [
          {
            connectHost: "127.0.0.1",
            connectPort: onlineServer.port,
            id: "srv-online",
            name: "Online Local",
          },
          {
            connectHost: "127.0.0.1",
            connectPort: offlinePort,
            id: "srv-offline",
            name: "Offline Local",
          },
        ],
      };

      const httpServer = await startCatalogHttpServer(remoteCatalog);
      try {
        const useCase = new LoadLauncherFeedUseCase({
          catalogClient: new HttpCatalogClient(2000),
          statusProbe: new TcpServerStatusProbe(),
        });

        const snapshot = await useCase.execute({
          catalogUrl: httpServer.url,
          fallbackCatalog: {
            news: [],
            servers: [{ id: "fallback", name: "Fallback", connectHost: "127.0.0.1", connectPort: offlinePort }],
          },
          probeTimeoutMs: 1000,
          selectedServerId: "srv-offline",
        });

        assert.strictEqual(snapshot.fallbackUsed, false);
        assert.strictEqual(snapshot.selectedServerId, "srv-offline");
        assert.strictEqual(snapshot.statuses["srv-online"].status, "online");
        assert.strictEqual(typeof snapshot.statuses["srv-online"].latencyMs, "number");
        assert.strictEqual(snapshot.statuses["srv-offline"].status, "offline");
        assert.strictEqual(snapshot.news.length, 1);
      } finally {
        await httpServer.close();
        await onlineServer.close();
      }
    },
  },
  {
    name: "LoadLauncherFeedUseCase falls back safely when catalog server is offline",
    run: async () => {
      const onlineServer = await startTcpEchoServer();
      const httpServer = await startCatalogHttpServer({});
      const closedUrl = httpServer.url;
      await httpServer.close();

      try {
        const useCase = new LoadLauncherFeedUseCase({
          catalogClient: new HttpCatalogClient(1000),
          statusProbe: new TcpServerStatusProbe(),
        });

        const snapshot = await useCase.execute({
          catalogUrl: closedUrl,
          fallbackCatalog: {
            defaultServerId: "local-fb",
            news: [{ id: "fb-news", title: "Offline Mode", summary: "Using fallback", publishedAt: "2026-12-07" }],
            servers: [{ id: "local-fb", name: "Local Fallback", connectHost: "127.0.0.1", connectPort: onlineServer.port }],
          },
          probeTimeoutMs: 1000,
        });

        assert.strictEqual(snapshot.fallbackUsed, true);
        assert.ok((snapshot.warningMessage || "").indexOf("fallback") !== -1);
        assert.strictEqual(snapshot.selectedServerId, "local-fb");
        assert.strictEqual(snapshot.statuses["local-fb"].status, "online");
        assert.strictEqual(snapshot.news.length, 1);
      } finally {
        await onlineServer.close();
      }
    },
  },
];
