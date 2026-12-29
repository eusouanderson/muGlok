#!/usr/bin/env bash
set -euo pipefail

# Isolated PostgreSQL 17 manager for MuGlok OpenMU persistence.
# Keeps data in ~/.local/share/muglok-pgdata (port 5433 by default) so it never
# touches any other project's PostgreSQL cluster (~/.local/share/postgresql/data).

PG_BIN_DIR="${PG_BIN_DIR:-/home/bob/.local/bin}"
INITDB="$PG_BIN_DIR/initdb"
PG_CTL="$PG_BIN_DIR/pg_ctl"
PSQL="$PG_BIN_DIR/psql"
PG_ISREADY="$PG_BIN_DIR/pg_isready"
PG_DUMP="$PG_BIN_DIR/pg_dump"

MUGLOK_PGDATA="${MUGLOK_PGDATA:-$HOME/.local/share/muglok-pgdata}"
MUGLOK_PG_PORT="${MUGLOK_PG_PORT:-5433}"
MUGLOK_PG_ENV="${MUGLOK_PG_ENV:-$HOME/.config/muglok/pg.env}"
MUGLOK_PG_LOG="${MUGLOK_PG_LOG:-$HOME/.local/share/muglok-pg.log}"
MUGLOK_PG_DB="${MUGLOK_PG_DB:-openmu}"
MUGLOK_PG_HOST="${MUGLOK_PG_HOST:-127.0.0.1}"

require_bins() {
  for bin in "$INITDB" "$PG_CTL" "$PSQL" "$PG_ISREADY" "$PG_DUMP"; do
    if [ ! -x "$bin" ]; then
      echo "Erro: binario PostgreSQL nao encontrado: $bin" >&2
      exit 1
    fi
  done
}

gen_pass() {
  if command -v openssl >/dev/null 2>&1; then
    openssl rand -hex 16
  else
    python3 -c 'import secrets; print(secrets.token_hex(16))'
  fi
}

ensure_env() {
  local env_dir
  env_dir="$(dirname "$MUGLOK_PG_ENV")"
  mkdir -p "$env_dir"
  chmod 700 "$env_dir"

  if [ ! -f "$MUGLOK_PG_ENV" ]; then
    local super_pass config_pass account_pass friend_pass guild_pass
    super_pass="$(gen_pass)"
    config_pass="$(gen_pass)"
    account_pass="$(gen_pass)"
    friend_pass="$(gen_pass)"
    guild_pass="$(gen_pass)"

    umask 077
    cat > "$MUGLOK_PG_ENV" <<EOF
PG_SUPERUSER=postgres
PG_SUPERPASS=$super_pass
PG_DB=$MUGLOK_PG_DB
PG_HOST=$MUGLOK_PG_HOST
PG_PORT=$MUGLOK_PG_PORT
PG_CONFIG_PASS=$config_pass
PG_ACCOUNT_PASS=$account_pass
PG_FRIEND_PASS=$friend_pass
PG_GUILD_PASS=$guild_pass
EOF
    chmod 600 "$MUGLOK_PG_ENV"
    echo "Credenciais locais geradas em $MUGLOK_PG_ENV (chmod 600)."
  fi

  # shellcheck disable=SC1090
  source "$MUGLOK_PG_ENV"
  PG_PORT="${MUGLOK_PG_PORT:-${PG_PORT:-5433}}"
  PG_HOST="${MUGLOK_PG_HOST:-${PG_HOST:-127.0.0.1}}"
  PG_DB="${MUGLOK_PG_DB:-${PG_DB:-openmu}}"
}

cmd_init() {
  require_bins
  ensure_env

  if [ -f "$MUGLOK_PGDATA/PG_VERSION" ]; then
    echo "Cluster MuGlok PostgreSQL ja inicializado em $MUGLOK_PGDATA."
    return 0
  fi

  mkdir -p "$(dirname "$MUGLOK_PGDATA")"
  local pwfile
  pwfile="$(mktemp)"
  chmod 600 "$pwfile"
  printf '%s' "$PG_SUPERPASS" > "$pwfile"

  echo "Inicializando cluster PostgreSQL isolado em $MUGLOK_PGDATA (porta $PG_PORT)..."
  local rc=0
  "$INITDB" \
    -D "$MUGLOK_PGDATA" \
    -U "$PG_SUPERUSER" \
    --encoding=UTF8 \
    --locale=C.UTF-8 \
    --auth=scram-sha-256 \
    --pwfile="$pwfile" >/dev/null || rc=$?
  rm -f "$pwfile"
  if [ "$rc" -ne 0 ]; then
    exit "$rc"
  fi

  cat >> "$MUGLOK_PGDATA/postgresql.conf" <<EOF

# MuGlok local OpenMU configuration
listen_addresses = '$PG_HOST'
port = $PG_PORT
unix_socket_directories = '/tmp'
shared_buffers = 128MB
work_mem = 4MB
max_connections = 60
log_min_messages = warning
EOF
  echo "Cluster MuGlok PostgreSQL inicializado."
}

is_running() {
  "$PG_CTL" -D "$MUGLOK_PGDATA" status >/dev/null 2>&1
}

cmd_start() {
  require_bins
  ensure_env

  if [ ! -f "$MUGLOK_PGDATA/PG_VERSION" ]; then
    cmd_init
  fi

  if is_running; then
    echo "MuGlok PostgreSQL ja esta rodando ($PG_HOST:$PG_PORT)."
  else
    echo "Iniciando MuGlok PostgreSQL ($PG_HOST:$PG_PORT)..."
    "$PG_CTL" -D "$MUGLOK_PGDATA" -l "$MUGLOK_PG_LOG" -o "-p $PG_PORT" start >/dev/null
  fi

  local tries=0
  until "$PG_ISREADY" -h "$PG_HOST" -p "$PG_PORT" -U "$PG_SUPERUSER" >/dev/null 2>&1; do
    tries=$((tries + 1))
    if [ "$tries" -ge 30 ]; then
      echo "Erro: PostgreSQL nao ficou pronto em $PG_HOST:$PG_PORT. Verifique $MUGLOK_PG_LOG" >&2
      tail -n 20 "$MUGLOK_PG_LOG" >&2 || true
      exit 1
    fi
    sleep 0.5
  done
  echo "MuGlok PostgreSQL pronto em $PG_HOST:$PG_PORT."
}

cmd_stop() {
  require_bins
  if [ -f "$MUGLOK_PGDATA/PG_VERSION" ] && is_running; then
    "$PG_CTL" -D "$MUGLOK_PGDATA" -m fast stop >/dev/null
    echo "MuGlok PostgreSQL parado."
  else
    echo "MuGlok PostgreSQL nao esta rodando."
  fi
}

cmd_status() {
  require_bins
  ensure_env
  if [ ! -f "$MUGLOK_PGDATA/PG_VERSION" ]; then
    echo "MuGlok PostgreSQL: NAO inicializado ($MUGLOK_PGDATA)"
    return 1
  fi
  "$PG_CTL" -D "$MUGLOK_PGDATA" status
  "$PG_ISREADY" -h "$PG_HOST" -p "$PG_PORT" -U "$PG_SUPERUSER"
}

cmd_psql() {
  require_bins
  ensure_env
  PGPASSWORD="$PG_SUPERPASS" exec "$PSQL" -h "$PG_HOST" -p "$PG_PORT" -U "$PG_SUPERUSER" -d "$PG_DB" "$@"
}

cmd_backup() {
  require_bins
  ensure_env
  local backup_dir="${MUGLOK_PG_BACKUP_DIR:-$HOME/.local/share/muglok-backups}"
  mkdir -p "$backup_dir"
  local ts out
  ts="$(date +%Y%m%d-%H%M%S)"
  out="$backup_dir/openmu-$ts.sql.gz"
  PGPASSWORD="$PG_SUPERPASS" "$PG_DUMP" -h "$PG_HOST" -p "$PG_PORT" -U "$PG_SUPERUSER" "$PG_DB" | gzip > "$out"
  chmod 600 "$out"
  echo "Backup salvo em: $out"
}

cmd_write_connection_settings() {
  local dest="${1:-}"
  if [ -z "$dest" ]; then
    echo "Uso: $0 write-connection-settings <caminho/ConnectionSettings.xml>" >&2
    exit 1
  fi
  ensure_env
  mkdir -p "$(dirname "$dest")"

  local base_conn="Server=$PG_HOST;Port=$PG_PORT;Database=$PG_DB;Command Timeout=120;"
  umask 077
  cat > "$dest" <<EOF
<?xml version="1.0" encoding="utf-8" ?>
<ConnectionSettings xmlns="http://www.munique.net/ConnectionSettings">
  <Connections>
    <Connection>
      <ContextTypeName>MUnique.OpenMU.Persistence.EntityFramework.EntityDataContext</ContextTypeName>
      <ConnectionString>${base_conn}User Id=${PG_SUPERUSER};Password=${PG_SUPERPASS};</ConnectionString>
      <DatabaseEngine>Npgsql</DatabaseEngine>
    </Connection>
    <Connection>
      <ContextTypeName>MUnique.OpenMU.Persistence.EntityFramework.AdminAuth.AdminPanelContext</ContextTypeName>
      <ConnectionString>${base_conn}User Id=${PG_SUPERUSER};Password=${PG_SUPERPASS};</ConnectionString>
      <DatabaseEngine>Npgsql</DatabaseEngine>
    </Connection>
    <Connection>
      <ContextTypeName>MUnique.OpenMU.Persistence.EntityFramework.TypedContext</ContextTypeName>
      <ConnectionString>${base_conn}User Id=${PG_SUPERUSER};Password=${PG_SUPERPASS};</ConnectionString>
      <DatabaseEngine>Npgsql</DatabaseEngine>
    </Connection>
    <Connection>
      <ContextTypeName>MUnique.OpenMU.Persistence.EntityFramework.ConfigurationContext</ContextTypeName>
      <ConnectionString>${base_conn}User Id=config;Password=${PG_CONFIG_PASS};</ConnectionString>
      <DatabaseEngine>Npgsql</DatabaseEngine>
    </Connection>
    <Connection>
      <ContextTypeName>MUnique.OpenMU.Persistence.EntityFramework.AccountContext</ContextTypeName>
      <ConnectionString>${base_conn}User Id=account;Password=${PG_ACCOUNT_PASS};</ConnectionString>
      <DatabaseEngine>Npgsql</DatabaseEngine>
    </Connection>
    <Connection>
      <ContextTypeName>MUnique.OpenMU.Persistence.EntityFramework.TradeContext</ContextTypeName>
      <ConnectionString>${base_conn}User Id=account;Password=${PG_ACCOUNT_PASS};</ConnectionString>
      <DatabaseEngine>Npgsql</DatabaseEngine>
    </Connection>
    <Connection>
      <ContextTypeName>MUnique.OpenMU.Persistence.EntityFramework.FriendContext</ContextTypeName>
      <ConnectionString>${base_conn}User Id=friend;Password=${PG_FRIEND_PASS};</ConnectionString>
      <DatabaseEngine>Npgsql</DatabaseEngine>
    </Connection>
    <Connection>
      <ContextTypeName>MUnique.OpenMU.Persistence.EntityFramework.GuildContext</ContextTypeName>
      <ConnectionString>${base_conn}User Id=guild;Password=${PG_GUILD_PASS};</ConnectionString>
      <DatabaseEngine>Npgsql</DatabaseEngine>
    </Connection>
  </Connections>
</ConnectionSettings>
EOF
  chmod 600 "$dest"
  echo "ConnectionSettings.xml local gerado em $dest (sem credenciais no Git)."
}

action="${1:-status}"
shift || true

case "$action" in
  init) cmd_init ;;
  start) cmd_start ;;
  stop) cmd_stop ;;
  status) cmd_status ;;
  psql) cmd_psql "$@" ;;
  backup) cmd_backup ;;
  write-connection-settings) cmd_write_connection_settings "$@" ;;
  *)
    echo "Uso: $0 {init|start|stop|status|psql|backup|write-connection-settings <dest>}" >&2
    exit 1
    ;;
esac
