#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SERVER_DIR="$ROOT_DIR/server-openmu/src/Startup"
DOTNET_BIN="${DOTNET_BIN:-/home/bob/.dotnet/dotnet}"

if [ ! -x "$DOTNET_BIN" ]; then
  echo "Erro: dotnet SDK nao encontrado em $DOTNET_BIN" >&2
  exit 1
fi

if [ ! -f "$SERVER_DIR/bin/Release/MUnique.OpenMU.Startup.dll" ]; then
  echo "Erro: OpenMU ainda nao compilado em $SERVER_DIR/bin/Release/MUnique.OpenMU.Startup.dll" >&2
  exit 1
fi

export PATH="$(dirname "$DOTNET_BIN"):$PATH"
export DOTNET_CLI_TELEMETRY_OPTOUT=1

# Admin Panel stays restricted to localhost:5080; public account registration
# listens on isolated port 5081 (port-isolation middleware blocks all other routes).
export OPENMU_PUBLIC_REGISTER_PORT="${OPENMU_PUBLIC_REGISTER_PORT:-5081}"
export ASPNETCORE_URLS="${OPENMU_ADMIN_URL:-http://127.0.0.1:5080;http://0.0.0.0:${OPENMU_PUBLIC_REGISTER_PORT}}"

# Optional local secrets (Admin Panel bootstrap user): ~/.config/muglok/admin.env
# may define OPENMU_ADMIN_USER / OPENMU_ADMIN_PASSWORD. Kept OUTSIDE the repo so
# no credentials are committed; see TASK-028.
ADMIN_ENV_FILE="${MUGLOK_ADMIN_ENV:-$HOME/.config/muglok/admin.env}"
if [ -f "$ADMIN_ENV_FILE" ]; then
  set -a
  # shellcheck disable=SC1090
  . "$ADMIN_ENV_FILE"
  set +a
fi

RESOLVE_IP="${OPENMU_RESOLVE_IP:-127.0.0.1}"
EXTRA_ARGS="${OPENMU_EXTRA_ARGS:-}"
USE_DEMO="${OPENMU_DEMO:-0}"
for arg in "$@"; do
  case "$arg" in
    --demo|-demo) USE_DEMO=1 ;;
    *) EXTRA_ARGS="$EXTRA_ARGS $arg" ;;
  esac
done

MODE_ARGS=()
if [ "$USE_DEMO" = "1" ] || [ "${OPENMU_MODE:-postgres}" = "demo" ]; then
  MODE_ARGS=(-demo)
  MODE_LABEL="DEMO (RAM only)"
else
  "$ROOT_DIR/tools/pg-muglok.sh" start
  "$ROOT_DIR/tools/pg-muglok.sh" write-connection-settings "$SERVER_DIR/bin/Release/ConnectionSettings.xml"
  MODE_LABEL="PostgreSQL persistente (porta ${MUGLOK_PG_PORT:-5433})"
fi

echo "Iniciando OpenMU local [$MODE_LABEL] -version:season6 -resolveIP:$RESOLVE_IP..."
echo "Admin Panel: http://127.0.0.1:5080 | Public Register: http://$RESOLVE_IP:$OPENMU_PUBLIC_REGISTER_PORT/api/public/register | ConnectServer: $RESOLVE_IP:44405 | GameServer: $RESOLVE_IP:45901"

cd "$SERVER_DIR"
# shellcheck disable=SC2086
exec "$DOTNET_BIN" bin/Release/MUnique.OpenMU.Startup.dll \
  "${MODE_ARGS[@]}" -autostart -version:season6 "-resolveIP:$RESOLVE_IP" $EXTRA_ARGS
