# Needs neovim or nano or MS Edit
# On Windows, can be installed with: winget install Neovim.Neovim

import tempfile
import os
import pathlib
import subprocess
import textwrap

import shutil

editor = shutil.which("nvim") or shutil.which("edit") or shutil.which("nano")

if editor == None:
    print("Error: Install neovim with winget install Neovim.Neovim")
    import sys
    sys.exit(1)

def get_git_username():
    try:
        result = subprocess.run(
            ["git", "config", "user.name"],
            capture_output=True,
            text=True,
            check=True
        )
        return result.stdout.strip()
    except subprocess.CalledProcessError:
        return None
    except FileNotFoundError:
        return None

with tempfile.NamedTemporaryFile(mode="w+", suffix=".txt") as tmp:
    subprocess.run([editor, tmp.name])
    tmp.file.seek(0)
    entry = tmp.file.read()

lines0 = entry.split("\n")
lines = [ wrapped for line in lines0 for wrapped in textwrap.wrap(line, width=120) ]

import datetime

now = datetime.datetime.now()

iso = now.isoformat("T", timespec="seconds")

formatted = iso

formatted += "  "
formatted += get_git_username() or "Anonymous"
formatted += ":    "

pad_len = len(formatted)

for i in range(len(lines)):
    if i == 0:
        formatted += lines[i]
    else:
        formatted += "\n" + " " * pad_len + lines[i]

with open("NOTES.txt", "r+") as f:
    orig = f.read()
    f.seek(0)
    if orig.strip():
        f.write(formatted + "\n" + orig)
    else:
        f.write(formatted)
