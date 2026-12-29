#!/usr/bin/env python3
"""Check the flags of the completion tables of libx against the manual pages of this system.

A command without a manual page here is skipped, and counted. The built-ins of the shell are checked
against the help of bash. Exit 1: a flag or a sub-command its page does not have.
"""

import pathlib
import platform
import re
import shutil
import subprocess
import sys

# commands whose options are told by more than their own page
ALSO_READ: dict = {"apt": ["apt-get"]}

# plugins, a package of their own: the page of the program need not know them, only their own page tells them
PLUGINS: list = ["docker compose"]

# under this many commands checked, the system did not install its pages: not a pass
LEAST_CHECKED: int = 60

# the system whose manual page is the one of each package manager (prefix of ID in os-release)
PACKAGE_MANAGERS: dict = {"apt": "debian", "apt-get": "debian", "apk": "alpine", "dnf": "fedora", "pacman": "arch",
                          "zypper": "opensuse"}

def read_tables(folder: pathlib.Path) -> tuple[dict, set]:
    """Return {command: (flags, sub-commands)} and the names of the shell tables."""
    commands: dict = {}
    builtins: set = set()

    for table in sorted(folder.glob("*.txt")):
        name: str = ""
        for line in table.read_text(encoding="utf-8").splitlines():
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            if line.startswith("["):
                name = line[1:line.index("]", 2)]
                commands.setdefault(name, ([], []))
                if table.name == "shell.txt":
                    builtins.add(name)
                continue
            line = line.removeprefix("!")
            if line.startswith("= "):
                continue
            left: str = line.split("|")[0].strip()
            if left.startswith("> "):
                commands[name][1].append(left.split()[1])
                continue
            commands[name][0].extend(word.split("=")[0].removesuffix("[") for word in left.split())
    return commands, builtins

def run(command: list) -> str:
    """Return the output of a program, empty when it fails."""
    done = subprocess.run(command, capture_output=True, text=True, errors="replace", check=False,
                          env={"PATH": "/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin",
                               "MANWIDTH": "200", "LC_ALL": "C.UTF-8", "PAGER": "cat", "MANPAGER": "cat"})

    return done.stdout if done.returncode == 0 else ""

def page(name: str) -> str:
    """Return the text of the manual page of a program, without its formatting."""
    # Pages of programs only: "man kill" may give the system call, "man cpio" the file format
    for section in ("1", "8"):
        text: str = run(["man", "-s", section, name])

        text = re.sub(".\b", "", text)  # bold and underline of a terminal
        text = re.sub("\x1b\\[[0-9;]*m", "", text)
        # mandoc may answer "lsusb" with the page of another program, lsusb.py
        if text and not text.lstrip().lower().startswith(f"{name}."):
            return text.replace("‐", "-").replace("−", "-")
    return ""

def has_word(text: str, word: str) -> bool:
    """Tell if a flag or a name is written in the text."""
    if re.search(rf"(?<![\w-]){re.escape(word)}(?![\w-])", text):
        return True
    if not word.startswith("--"):
        return False
    bare: str = word[2:].removeprefix("no-")
    return f"--[no-]{bare}" in text or f"--[no]{bare}" in text

def text_of(name: str, builtin: bool) -> str:
    """Return what documents a command of a table: "git commit" is the page git-commit, else the one of git."""
    if builtin and shutil.which("bash"):
        topic: str = "test" if name == "[" else name
        text: str = run(["bash", "-c", 'help -- "$1"', "bash", topic])
        if text:
            return text
    if " " not in name:
        text = page(name)
        return text + "".join(page(other) for other in ALSO_READ.get(name, [])) if text else ""
    return page(name.replace(" ", "-")) or ("" if name in PLUGINS else page(name.split()[0]))

def main() -> int:
    """Check every command of the tables."""
    if len(sys.argv) != 2:
        sys.stderr.write("usage: check-completion.py <folder of the tables>\n")
        return 1

    commands, builtins = read_tables(pathlib.Path(sys.argv[1]))
    checked: int = 0
    skipped: list = []
    faults: list = []

    system: str = platform.freedesktop_os_release().get("ID", "")

    for name, (flags, subcommands) in commands.items():
        if not flags and not subcommands:
            continue
        # A package manager elsewhere than on its system is another version, or another program of the same name
        native: str = PACKAGE_MANAGERS.get(name.split()[0], "")
        text: str = "" if native and not system.startswith(native) else text_of(name, name in builtins)
        if not text:
            skipped.append(name)
            continue
        checked += 1
        faults.extend(f"{name}: {flag}" for flag in flags if not has_word(text, flag))
        faults.extend(f"{name}: sub-command {sub}" for sub in subcommands
                      if f"{name} {sub}" not in PLUGINS and not has_word(text, sub) and not page(f"{name}-{sub}"))

    print(f"checked: {checked}, without a page here: {len(skipped)} ({' '.join(skipped)})")
    for fault in faults:
        print(f"not in the page: {fault}")
    if checked < LEAST_CHECKED:
        sys.stderr.write(f"only {checked} commands checked, at least {LEAST_CHECKED} expected\n")
        return 1
    return 1 if faults else 0

if __name__ == "__main__":
    sys.exit(main())
