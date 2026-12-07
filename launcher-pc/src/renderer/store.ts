import { action, observable } from "mobx";
import { INewsItem, IServerDefinition, IServerStatus } from "../../server-directory/src/types/ServerDirectory.types";
import { TProgressStatus } from "./components/progress-bar/ProgressBar";
import "./types/LauncherBridge.types";

class Store {
  @observable public downloadingFile: string = "";
  @observable public feedLoading: boolean = false;
  @observable public feedWarning: string = "";
  @observable public fileProgress: number = 0;
  @observable public gameStarted: boolean = false;
  @observable public news: INewsItem[] = [];
  @observable public progressStatus: TProgressStatus = "idle";
  @observable public selectedServerId: string = "";
  @observable public servers: IServerDefinition[] = [];
  @observable public serverStatuses: { [serverId: string]: IServerStatus } = {};
  @observable public showOptions: boolean = false;
  @observable public statusMessage: string = "";
  @observable public totalProgress: number = 0;

  @action
  public async loadFeed(): Promise<void> {
    this.feedLoading = true;
    try {
      const snapshot = await window.muLauncher.loadLauncherFeed();
      this.servers = snapshot.servers;
      this.selectedServerId = snapshot.selectedServerId;
      this.serverStatuses = snapshot.statuses;
      this.news = snapshot.news;
      this.feedWarning = snapshot.warningMessage || "";
    } catch (err) {
      this.feedWarning = err instanceof Error ? err.message : String(err);
    } finally {
      this.feedLoading = false;
    }
  }

  @action
  public async selectServer(serverId: string): Promise<void> {
    this.selectedServerId = await window.muLauncher.selectServer(serverId);
  }
}

export const store = new Store();

if (typeof window !== "undefined" && window.muLauncher) {
  window.muLauncher.onGameStarted(() => {
    store.gameStarted = true;
  });

  window.muLauncher.onGameClosed(() => {
    store.gameStarted = false;
  });
}
