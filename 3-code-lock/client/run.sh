#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
if [ ! -x .venv/bin/python ]; then
    /usr/bin/python3 -m venv .venv
    .venv/bin/python -m pip install -r client/requirements.txt
fi
exec .venv/bin/python client/web_client.py "$@"
