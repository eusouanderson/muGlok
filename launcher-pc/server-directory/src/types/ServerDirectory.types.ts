export type ServerAvailability = "online" | "offline" | "unknown";

export interface IServerDefinition {
  connectHost: string;
  connectPort: number;
  description?: string;
  id: string;
  manifestUrl?: string;
  name: string;
  region?: string;
}

export interface INewsItem {
  id: string;
  publishedAt: string;
  summary: string;
  title: string;
  url?: string;
}

export interface IServerCatalog {
  defaultServerId?: string;
  news: INewsItem[];
  servers: IServerDefinition[];
}

export interface IServerStatus {
  checkedAt: string;
  latencyMs?: number;
  serverId: string;
  status: ServerAvailability;
}

export interface ILauncherFeedSnapshot {
  fallbackUsed: boolean;
  news: INewsItem[];
  selectedServerId: string;
  servers: IServerDefinition[];
  statuses: { [serverId: string]: IServerStatus };
  warningMessage?: string;
}

export interface IServerCatalogClient {
  fetchCatalog(catalogUrl: string): Promise<unknown>;
}

export interface IServerStatusProbe {
  probe(serverId: string, host: string, port: number, timeoutMs?: number): Promise<IServerStatus>;
}
