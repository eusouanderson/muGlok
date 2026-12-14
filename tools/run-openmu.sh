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
export ASPNETCORE_URLS="${OPENMU_ADMIN_URL:-http://127.0.0.1:5080}"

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

echo "Iniciando OpenMU local (-demo -autostart -version:season6 -resolveIP:$RESOLVE_IP)..."
echo "Admin Panel: $ASPNETCORE_URLS | ConnectServer: $RESOLVE_IP:44405 | GameServer: $RESOLVE_IP:45901"

cd "$SERVER_DIR"
# shellcheck disable=SC2086
exec "$DOTNET_BIN" bin/Release/MUnique.OpenMU.Startup.dll \
  -demo -autostart -version:season6 "-resolveIP:$RESOLVE_IP" $EXTRA_ARGS
