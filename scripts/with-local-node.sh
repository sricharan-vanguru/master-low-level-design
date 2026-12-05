#!/bin/sh
# Runs a command with the project-local Node (.tools/node) first on PATH
# and npm's cache/logs kept inside .tools/ (avoids home-directory quota).
# Usage: scripts/with-local-node.sh npm run dev
ROOT=$(cd "$(dirname "$0")/.." && pwd)
PATH="$ROOT/.tools/node/bin:$PATH"
npm_config_cache="$ROOT/.tools/npm-cache"
npm_config_logs_dir="$ROOT/.tools/npm-logs"
npm_config_update_notifier=false
export PATH npm_config_cache npm_config_logs_dir npm_config_update_notifier
exec "$@"
