import { observer } from "mobx-react";
import React from "react";
import styled from "styled-components";
import { ServerAvailability } from "../../../server-directory/src/types/ServerDirectory.types";
import { store } from "../store";

const Panel = styled.div`
  position: absolute;
  top: 135px;
  left: 30px;
  right: 210px;
  bottom: 155px;
  border-radius: 8px;
  background: rgba(12, 16, 24, 0.72);
  border: 1px solid rgba(255, 255, 255, 0.16);
  padding: 12px 14px;
  display: flex;
  flex-direction: column;
  gap: 8px;
  color: #f3f5f8;
  font-family: "Manrope", sans-serif;
`;

const HeaderRow = styled.div`
  display: flex;
  align-items: center;
  gap: 8px;
`;

const ServerSelect = styled.select`
  flex: 1;
  background: rgba(25, 32, 46, 0.92);
  color: #ffffff;
  border: 1px solid rgba(255, 255, 255, 0.24);
  border-radius: 4px;
  padding: 5px 8px;
  font-size: 12px;
`;

const StatusBadge = styled.span<{ availability: ServerAvailability }>`
  padding: 4px 8px;
  border-radius: 4px;
  font-size: 11px;
  font-weight: 700;
  text-transform: uppercase;
  background: ${(props) =>
    props.availability === "online"
      ? "rgba(46, 160, 67, 0.35)"
      : props.availability === "offline"
      ? "rgba(218, 54, 51, 0.35)"
      : "rgba(158, 167, 179, 0.3)"};
  color: ${(props) =>
    props.availability === "online" ? "#7ee787" : props.availability === "offline" ? "#ff7b72" : "#d0d7de"};
`;

const RefreshButton = styled.button`
  padding: 5px 10px;
  border-radius: 4px;
  border: 1px solid rgba(255, 255, 255, 0.24);
  background: rgba(34, 43, 60, 0.85);
  color: #ffffff;
  font-size: 11px;
  cursor: pointer;

  &:disabled {
    opacity: 0.5;
    cursor: wait;
  }
`;

const WarningBanner = styled.div`
  font-size: 11px;
  color: #f2cc60;
`;

const NewsList = styled.div`
  flex: 1;
  overflow-y: auto;
  display: flex;
  flex-direction: column;
  gap: 6px;
  padding-right: 4px;
`;

const NewsCard = styled.div`
  background: rgba(255, 255, 255, 0.06);
  border-radius: 5px;
  padding: 7px 10px;
`;

const NewsTitle = styled.div`
  font-size: 12px;
  font-weight: 700;
  display: flex;
  justify-content: space-between;
  gap: 8px;
`;

const NewsDate = styled.span`
  font-size: 10px;
  color: #9ea7b3;
  font-weight: 400;
`;

const NewsSummary = styled.div`
  font-size: 11px;
  color: #d0d7de;
  margin-top: 3px;
`;

export const ServerNewsPanel = observer(() => {
  const activeStatus = store.selectedServerId ? store.serverStatuses[store.selectedServerId] : undefined;
  const availability: ServerAvailability = activeStatus ? activeStatus.status : "unknown";
  const statusLabel =
    availability === "online" && typeof activeStatus?.latencyMs === "number"
      ? `Online (${activeStatus.latencyMs}ms)`
      : availability === "offline"
      ? "Offline"
      : "Checking";

  const handleServerChange = (event: React.ChangeEvent<HTMLSelectElement>): void => {
    store.selectServer(event.target.value);
  };

  const handleRefresh = (): void => {
    store.loadFeed();
  };

  return (
    <Panel>
      <HeaderRow>
        <ServerSelect disabled={store.servers.length === 0} onChange={handleServerChange} value={store.selectedServerId}>
          {store.servers.map((server) => (
            <option key={server.id} value={server.id}>
              {server.region ? `[${server.region}] ${server.name}` : server.name}
            </option>
          ))}
        </ServerSelect>
        <StatusBadge availability={availability}>{statusLabel}</StatusBadge>
        <RefreshButton disabled={store.feedLoading} onClick={handleRefresh} type="button">
          {store.feedLoading ? "..." : "Refresh"}
        </RefreshButton>
      </HeaderRow>

      {store.feedWarning ? <WarningBanner>{store.feedWarning}</WarningBanner> : null}

      <NewsList>
        {store.news.map((item) => (
          <NewsCard key={item.id}>
            <NewsTitle>
              <span>{item.title}</span>
              <NewsDate>{item.publishedAt}</NewsDate>
            </NewsTitle>
            <NewsSummary>{item.summary}</NewsSummary>
          </NewsCard>
        ))}
      </NewsList>
    </Panel>
  );
});
