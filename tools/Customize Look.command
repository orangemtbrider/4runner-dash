#!/bin/zsh
# Double-click to open the 4Runner Dash look customizer in your browser.
# Leave this window open while you use it; close it when you're done.
cd "${0:A:h}/.."
python3 tools/look/server.py
