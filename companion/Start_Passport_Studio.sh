#!/usr/bin/env bash
set -euo pipefail

# One-command Linux launcher for AI Passport Studio.
# Uses a native pywebview window when WebKit2GTK/Qt is available; falls back
# cleanly to --browser mode otherwise.
DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"

if [ -x "$DIR/.venv/bin/python" ]; then
    PYTHON="$DIR/.venv/bin/python"
else
    PYTHON="$(command -v python3 || command -v python)"
fi

if [ "$#" -gt 0 ]; then
    exec "$PYTHON" "$DIR/studio_app.py" "$@"
fi

if "$PYTHON" -c "import webview" >/dev/null 2>&1; then
    exec "$PYTHON" "$DIR/studio_app.py"
fi

echo "pywebview is not installed; starting AI Passport Studio in browser mode."
exec "$PYTHON" "$DIR/studio_app.py" --browser
