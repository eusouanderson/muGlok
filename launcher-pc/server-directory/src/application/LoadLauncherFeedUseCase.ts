import { ServerCatalogValidator } from "../domain/ServerCatalogValidator";
import {
  ILauncherFeedSnapshot,
  IServerCatalog,
  IServerCatalogClient,
  IServerStatus,
  IServerStatusProbe,
} from "../types/ServerDirectory.types";

export interface ILoadLauncherFeedDependencies {
  catalogClient: IServerCatalogClient;
  statusProbe: IServerStatusProbe;
  validator?: ServerCatalogValidator;
}

export interface ILoadLauncherFeedOptions {
  catalogUrl?: string;
  fallbackCatalog: IServerCatalog;
  probeTimeoutMs?: number;
  selectedServerId?: string;
}

export class LoadLauncherFeedUseCase {
  private readonly catalogClient: IServerCatalogClient;
  private readonly statusProbe: IServerStatusProbe;
  private readonly validator: ServerCatalogValidator;

  public constructor(deps: ILoadLauncherFeedDependencies) {
    this.catalogClient = deps.catalogClient;
    this.statusProbe = deps.statusProbe;
    this.validator = deps.validator || new ServerCatalogValidator();
  }

  public async execute(options: ILoadLauncherFeedOptions): Promise<ILauncherFeedSnapshot> {
    let catalog: IServerCatalog;
    let fallbackUsed = false;
    let warningMessage: string | undefined;

    if (options.catalogUrl && options.catalogUrl.trim().length > 0) {
      try {
        const rawCatalog = await this.catalogClient.fetchCatalog(options.catalogUrl.trim());
        catalog = this.validator.validate(rawCatalog);
      } catch (err) {
        const reason = err instanceof Error ? err.message : String(err);
        catalog = this.validator.validate(options.fallbackCatalog);
        fallbackUsed = true;
        warningMessage = `Using fallback server catalog (${reason})`;
      }
    } else {
      catalog = this.validator.validate(options.fallbackCatalog);
    }

    const probeResults = await Promise.all(
      catalog.servers.map((server) =>
        this.statusProbe.probe(server.id, server.connectHost, server.connectPort, options.probeTimeoutMs),
      ),
    );

    const statuses: { [serverId: string]: IServerStatus } = {};
    for (const statusResult of probeResults) {
      statuses[statusResult.serverId] = statusResult;
    }

    let selectedServerId = catalog.defaultServerId || catalog.servers[0].id;
    if (options.selectedServerId) {
      const requestedExists = catalog.servers.some((server) => server.id === options.selectedServerId);
      if (requestedExists) {
        selectedServerId = options.selectedServerId;
      }
    }

    return {
      fallbackUsed,
      news: catalog.news,
      selectedServerId,
      servers: catalog.servers,
      statuses,
      warningMessage,
    };
  }
}
