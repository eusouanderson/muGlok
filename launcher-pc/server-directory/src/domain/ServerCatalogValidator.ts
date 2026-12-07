import { INewsItem, IServerCatalog, IServerDefinition } from "../types/ServerDirectory.types";

export class ServerCatalogValidator {
  public validate(raw: unknown): IServerCatalog {
    if (typeof raw !== "object" || raw === null || Array.isArray(raw)) {
      throw new Error("Invalid server catalog: root value must be an object.");
    }

    const record = raw as {
      defaultServerId?: unknown;
      news?: unknown;
      servers?: unknown;
    };

    if (!Array.isArray(record.servers) || record.servers.length === 0) {
      throw new Error("Invalid server catalog: servers must be a non-empty array.");
    }

    const servers: IServerDefinition[] = [];
    const seenServerIds: { [id: string]: boolean } = {};

    for (let i = 0; i < record.servers.length; i += 1) {
      const server = this.validateServer(record.servers[i], i);
      const idKey = server.id.toLowerCase();
      if (seenServerIds[idKey]) {
        throw new Error(`Invalid server catalog: duplicate server id "${server.id}".`);
      }
      seenServerIds[idKey] = true;
      servers.push(server);
    }

    const news: INewsItem[] = [];
    if (record.news !== undefined) {
      if (!Array.isArray(record.news)) {
        throw new Error("Invalid server catalog: news must be an array.");
      }
      for (let i = 0; i < record.news.length; i += 1) {
        news.push(this.validateNewsItem(record.news[i], i));
      }
    }

    let defaultServerId = servers[0].id;
    if (record.defaultServerId !== undefined) {
      if (typeof record.defaultServerId !== "string" || record.defaultServerId.trim().length === 0) {
        throw new Error("Invalid server catalog: defaultServerId must be a non-empty string.");
      }
      const requestedDefault = record.defaultServerId.trim();
      const exists = servers.some((s) => s.id === requestedDefault);
      if (!exists) {
        throw new Error(`Invalid server catalog: defaultServerId "${requestedDefault}" not found in servers.`);
      }
      defaultServerId = requestedDefault;
    }

    return {
      defaultServerId,
      news,
      servers,
    };
  }

  private validateHttpUrl(rawUrl: unknown, fieldName: string): string | undefined {
    if (rawUrl === undefined) {
      return undefined;
    }
    if (typeof rawUrl !== "string") {
      throw new Error(`Invalid server catalog: ${fieldName} must be a string.`);
    }
    const trimmed = rawUrl.trim();
    if (trimmed.length === 0) {
      return undefined;
    }
    if (trimmed.indexOf("http://") !== 0 && trimmed.indexOf("https://") !== 0) {
      throw new Error(`Invalid server catalog: ${fieldName} must start with http:// or https://.`);
    }
    return trimmed;
  }

  private validateNewsItem(entry: unknown, index: number): INewsItem {
    if (typeof entry !== "object" || entry === null || Array.isArray(entry)) {
      throw new Error(`Invalid news entry at index ${index}: expected object.`);
    }
    const item = entry as {
      id?: unknown;
      publishedAt?: unknown;
      summary?: unknown;
      title?: unknown;
      url?: unknown;
    };

    const id = this.validateRequiredString(item.id, `news[${index}].id`);
    const title = this.validateRequiredString(item.title, `news[${index}].title`);
    const summary = this.validateRequiredString(item.summary, `news[${index}].summary`);
    const publishedAt = this.validateRequiredString(item.publishedAt, `news[${index}].publishedAt`);
    const url = this.validateHttpUrl(item.url, `news[${index}].url`);

    return {
      id,
      publishedAt,
      summary,
      title,
      url,
    };
  }

  private validateOptionalString(rawValue: unknown, fieldName: string): string | undefined {
    if (rawValue === undefined) {
      return undefined;
    }
    if (typeof rawValue !== "string") {
      throw new Error(`Invalid server catalog: ${fieldName} must be a string.`);
    }
    const trimmed = rawValue.trim();
    return trimmed.length > 0 ? trimmed : undefined;
  }

  private validatePort(rawPort: unknown, index: number): number {
    if (
      typeof rawPort !== "number" ||
      !isFinite(rawPort) ||
      Math.floor(rawPort) !== rawPort ||
      rawPort < 1 ||
      rawPort > 65535
    ) {
      throw new Error(`Invalid server[${index}].connectPort: must be an integer between 1 and 65535.`);
    }
    return rawPort;
  }

  private validateRequiredString(rawValue: unknown, fieldName: string): string {
    if (typeof rawValue !== "string" || rawValue.trim().length === 0) {
      throw new Error(`Invalid server catalog: ${fieldName} must be a non-empty string.`);
    }
    return rawValue.trim();
  }

  private validateServer(entry: unknown, index: number): IServerDefinition {
    if (typeof entry !== "object" || entry === null || Array.isArray(entry)) {
      throw new Error(`Invalid server entry at index ${index}: expected object.`);
    }

    const candidate = entry as {
      connectHost?: unknown;
      connectPort?: unknown;
      description?: unknown;
      id?: unknown;
      manifestUrl?: unknown;
      name?: unknown;
      region?: unknown;
    };

    return {
      connectHost: this.validateRequiredString(candidate.connectHost, `servers[${index}].connectHost`),
      connectPort: this.validatePort(candidate.connectPort, index),
      description: this.validateOptionalString(candidate.description, `servers[${index}].description`),
      id: this.validateRequiredString(candidate.id, `servers[${index}].id`),
      manifestUrl: this.validateHttpUrl(candidate.manifestUrl, `servers[${index}].manifestUrl`),
      name: this.validateRequiredString(candidate.name, `servers[${index}].name`),
      region: this.validateOptionalString(candidate.region, `servers[${index}].region`),
    };
  }
}
