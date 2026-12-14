#!/usr/bin/env node
"use strict";

/**
 * MuGlok Local Patch & Catalog HTTP Server
 *
 * Generates a real SHA-256 patch manifest from the staged PC client directory
 * and serves:
 *   - GET /catalog.json        (IServerCatalog for launcher-pc server-directory)
 *   - GET /manifest.json       (IPatchManifest for launcher-pc patcher)
 *   - GET /files/<relPath>     (binary file downloads with Content-Length)
 *   - GET /health              (status summary)
 *
 * Usage:
 *   node tools/patch-server.js [--source <dir>] [--port 8088] [--host 127.0.0.1] [--version 0.2.0-s6]
 */

const crypto = require("crypto");
const fs = require("fs");
const http = require("http");
const path = require("path");

const parseArgs = (argv) => {
  const opts = {
    clientVersion: "0.2.0-s6",
    connectHost: "127.0.0.1",
    connectPort: 44405,
    host: "127.0.0.1",
    port: 8088,
    sourceDir: "/mnt/i/MuGlok-Dev/run-pc-test",
  };

  for (let i = 0; i < argv.length; i += 1) {
    const arg = argv[i];
    if (arg === "--source" && argv[i + 1]) {
      opts.sourceDir = path.resolve(argv[++i]);
    } else if (arg === "--port" && argv[i + 1]) {
      opts.port = Number(argv[++i]) || 8088;
    } else if (arg === "--host" && argv[i + 1]) {
      opts.host = argv[++i];
    } else if (arg === "--version" && argv[i + 1]) {
      opts.clientVersion = argv[++i];
    } else if (arg === "--connect-host" && argv[i + 1]) {
      opts.connectHost = argv[++i];
    } else if (arg === "--connect-port" && argv[i + 1]) {
      opts.connectPort = Number(argv[++i]) || 44405;
    }
  }
  return opts;
};

// NOTE: client_runtime.ini is intentionally NOT patch content. It is the
// per-user config the launcher rewrites on every Save (resolution, window
// mode, sound...); including it in the manifest made ApplyPatch revert the
// user's resolution choice on every Play.
const CORE_ROOT_FILES = [
  "Main.exe",
  "ogg.dll",
  "vorbisfile.dll",
  "wzAudio.dll",
];

const MANAGED_DATA_SUBDIRS = [
  "Data/Local",
  "Data/AllSeasons",
];

const sha256File = (filePath) => {
  const hash = crypto.createHash("sha256");
  const data = fs.readFileSync(filePath);
  hash.update(data);
  return {
    sha256: hash.digest("hex"),
    sizeBytes: data.length,
  };
};

const collectRecursiveFiles = (rootDir, relSubdir) => {
  const fullSubdir = path.join(rootDir, relSubdir);
  if (!fs.existsSync(fullSubdir)) {
    return [];
  }

  const results = [];
  const walk = (dir) => {
    const entries = fs.readdirSync(dir, { withFileTypes: true });
    for (const entry of entries) {
      if (entry.name.startsWith(".") || entry.name.endsWith(".muglok.tmp") || entry.name.endsWith(".muglok.bak")) {
        continue;
      }
      const fullPath = path.join(dir, entry.name);
      if (entry.isDirectory()) {
        walk(fullPath);
      } else if (entry.isFile()) {
        const rel = path.relative(rootDir, fullPath).split(path.sep).join("/");
        results.push({ fullPath, rel });
      }
    }
  };

  walk(fullSubdir);
  return results;
};

const buildManifestAndIndex = (opts) => {
  const baseUrl = `http://${opts.host}:${opts.port}`;
  const candidates = [];

  for (const name of CORE_ROOT_FILES) {
    const fullPath = path.join(opts.sourceDir, name);
    if (fs.existsSync(fullPath) && fs.statSync(fullPath).isFile()) {
      candidates.push({ fullPath, rel: name });
    }
  }

  for (const subdir of MANAGED_DATA_SUBDIRS) {
    candidates.push(...collectRecursiveFiles(opts.sourceDir, subdir));
  }

  candidates.sort((a, b) => a.rel.localeCompare(b.rel));

  const fileMap = new Map();
  const files = [];
  let totalBytes = 0;

  for (const item of candidates) {
    const { sha256, sizeBytes } = sha256File(item.fullPath);
    const encodedPath = item.rel
      .split("/")
      .map((segment) => encodeURIComponent(segment))
      .join("/");
    files.push({
      path: item.rel,
      sha256,
      sizeBytes,
      url: `${baseUrl}/files/${encodedPath}`,
    });
    fileMap.set(item.rel, item.fullPath);
    totalBytes += sizeBytes;
  }

  const manifest = {
    clientVersion: opts.clientVersion,
    files,
  };

  const catalog = {
    defaultServerId: "muglok-local",
    news: [
      {
        id: "muglok-s6-launcher-live",
        publishedAt: "2026-12-13",
        summary: `Launcher integrado ao cliente PC com patcher SHA-256 (${files.length} arquivos monitorados) e servidor OpenMU Season 6.`,
        title: "MuGlok Season 6 — Launcher & Patcher Ativos",
      },
      {
        id: "muglok-s6-gameplay-fixes",
        publishedAt: "2026-12-13",
        summary: "Fenrir, /move, joias, clique direito, menu ESC e deposito/saque de Zen no Bau validados.",
        title: "Estabilidade de Gameplay Validada",
      },
    ],
    servers: [
      {
        connectHost: opts.connectHost,
        connectPort: opts.connectPort,
        description: "Servidor OpenMU Season 6 Local (MuGlok)",
        id: "muglok-local",
        manifestUrl: `${baseUrl}/manifest.json`,
        name: "All Seasons",
        region: "BR-Local",
      },
    ],
  };

  return { catalog, fileMap, manifest, totalBytes };
};

const main = () => {
  const opts = parseArgs(process.argv.slice(2));
  if (!fs.existsSync(opts.sourceDir)) {
    console.error(`[patch-server] Source directory not found: ${opts.sourceDir}`);
    process.exit(1);
  }

  let state = buildManifestAndIndex(opts);

  const server = http.createServer((req, res) => {
    const rawUrl = req.url || "/";
    const pathname = rawUrl.split("?")[0];

    if (req.method === "GET" && pathname === "/health") {
      const payload = JSON.stringify({
        clientVersion: state.manifest.clientVersion,
        fileCount: state.manifest.files.length,
        ok: true,
        sourceDir: opts.sourceDir,
        totalBytes: state.totalBytes,
      });
      res.writeHead(200, { "Content-Type": "application/json; charset=utf-8" });
      res.end(payload);
      return;
    }

    if (req.method === "GET" && pathname === "/catalog.json") {
      res.writeHead(200, { "Content-Type": "application/json; charset=utf-8" });
      res.end(JSON.stringify(state.catalog, null, 2));
      return;
    }

    if (req.method === "GET" && pathname === "/manifest.json") {
      res.writeHead(200, { "Content-Type": "application/json; charset=utf-8" });
      res.end(JSON.stringify(state.manifest, null, 2));
      return;
    }

    if (req.method === "POST" && pathname === "/reload") {
      state = buildManifestAndIndex(opts);
      res.writeHead(200, { "Content-Type": "application/json; charset=utf-8" });
      res.end(
        JSON.stringify({
          fileCount: state.manifest.files.length,
          ok: true,
          totalBytes: state.totalBytes,
        }),
      );
      return;
    }

    if (req.method === "GET" && pathname.startsWith("/files/")) {
      const encodedRel = pathname.slice("/files/".length);
      let relPath;
      try {
        relPath = encodedRel
          .split("/")
          .map((segment) => decodeURIComponent(segment))
          .join("/");
      } catch (err) {
        res.writeHead(400, { "Content-Type": "text/plain" });
        res.end("Bad file path encoding");
        return;
      }

      const fullPath = state.fileMap.get(relPath);
      if (!fullPath || !fs.existsSync(fullPath)) {
        res.writeHead(404, { "Content-Type": "text/plain" });
        res.end("Not Found");
        return;
      }

      const stat = fs.statSync(fullPath);
      res.writeHead(200, {
        "Content-Length": stat.size,
        "Content-Type": "application/octet-stream",
      });
      fs.createReadStream(fullPath).pipe(res);
      return;
    }

    res.writeHead(404, { "Content-Type": "text/plain" });
    res.end("Not Found");
  });

  server.listen(opts.port, opts.host, () => {
    console.log(
      `[patch-server] Listening on http://${opts.host}:${opts.port} | source=${opts.sourceDir} | files=${state.manifest.files.length} | bytes=${state.totalBytes}`,
    );
  });
};

main();
