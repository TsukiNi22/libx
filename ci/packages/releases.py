"""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""
Edition:
##  29/12/2026 by TsukiNi

File Name:
##  releases.py

File Description:
##  Supported distribution versions, from the release data of each distribution
"""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""""

##### Import #####
# Import that can't be in the try
from sys import exit, stderr

# Import that can be checked
try:
    from argparse import ArgumentParser, Namespace # Used to read the command line
    from datetime import date # Used to tell the supported releases
    from urllib.request import Request, urlopen # Used to read the release data
    from time import sleep # Used between two tries
    import json # Used to read and write the data
    import re # Used to read the Fedora release names
except ImportError as e:
    stderr.write(f"Import Error ({__file__}): {e}\n")
    exit(255)

# Check if the program is call and not imported
if __name__ != "__main__":
    stderr.write(f"The {__file__} can only be executed and not imported!\n")
    exit(255)

##### Const #####
FEDORA_URL: str = "https://bodhi.fedoraproject.org/releases/?rows_per_page=100&exclude_archived=true"
CYCLE_URL: str = "https://endoflife.date/api/{family}.json"
FLOOR: str = "ubuntu:24.04" # Oldest image able to build a libutils project (std::format: libstdc++ 13)
TRIES: int = 4

##### Tools #####
def fetch(url: str) -> object: # Read a JSON document, a few tries, never a built-in list instead
    request = Request(url, headers={"Accept": "application/json", "User-Agent": "packages-releases"})

    error = ""
    for attempt in range(TRIES):
        try:
            with urlopen(request, timeout=30) as response:
                return json.load(response)
        except (OSError, ValueError) as e:
            error = str(e)
            sleep(2 ** attempt)

    stderr.write(f"Error: release data unreachable ({url}): {error}\n")
    exit(1)

def fedora() -> tuple[list[int], list[int]]: # Current releases, then the pending ones (branched, rawhide)
    current: list[int] = []
    pending: list[int] = []
    for release in fetch(FEDORA_URL)["releases"]:
        if release["id_prefix"] != "FEDORA" or not re.fullmatch(r"F\d+", release["name"]):
            continue
        if release["state"] == "current":
            current.append(int(release["version"]))
        elif release["state"] == "pending":
            pending.append(int(release["version"]))

    if not current:
        stderr.write("Error: no current Fedora release in the release data\n")
        exit(1)

    return sorted(current), sorted(pending)

def releases(family: str) -> list[dict]: # Every published release of Debian / Ubuntu, oldest first
    today = date.today().isoformat()
    found: list[dict] = []
    for release in fetch(CYCLE_URL.format(family=family)):
        if release["releaseDate"] > today:
            continue
        found.append({
            "family": family,
            "image": f"{family}:{release['cycle']}",
            "released": release["releaseDate"],
            "supported": release["eol"] is False or str(release["eol"]) > today,
            "lts": family == "debian" or bool(release.get("lts")),
        })

    return sorted(found, key=lambda release: release["released"])

##### Program #####
def plan(floor: str) -> dict:
    every = {family: releases(family) for family in ("ubuntu", "debian")}
    family = floor.partition(":")[0]
    since = next((release["released"] for release in every.get(family, []) if release["image"] == floor), None)
    if since is None:
        stderr.write(f"Error: unknown floor image '{floor}' (debian:<version> or ubuntu:<version>)\n")
        exit(1)

    # Supported releases, the ones older than the floor cannot be built for
    supported = [release for name in every for release in every[name] if release["supported"]]
    usable = [release for release in supported if release["released"] >= since]
    for release in supported:
        if release["released"] < since and release["lts"]:
            stderr.write(f"::notice title=Not covered::{release['image']} is older than the floor {floor}\n")
    if not usable:
        stderr.write(f"Error: no supported Debian / Ubuntu release at or after the floor {floor}\n")
        exit(1)

    # The .deb is built in the oldest usable long term release: it then runs on every newer one
    build = min(usable, key=lambda release: (not release["lts"], release["released"]))

    # Installation checks: Ubuntu LTS + latest, Debian supported releases + testing
    ubuntu = [release for release in usable if release["family"] == "ubuntu"]
    images = [(release["image"], False) for release in ubuntu if release["lts"] or release == ubuntu[-1]]
    images += [(release["image"], False) for release in usable if release["family"] == "debian"]
    images.append(("debian:testing", True))

    current, pending = fedora()
    images += [(f"fedora:{version}", False) for version in current]
    images += [("fedora:rawhide" if version == pending[-1] else f"fedora:{version}", True) for version in pending]
    images.append(("archlinux:latest", False))

    return {
        "deb_image": build["image"],
        "fedora_oldest": current[0],
        "fedora_versions": " ".join(str(version) for version in current + pending),
        "matrix": {"include": [{"image": image, "experimental": experimental} for image, experimental in images]},
    }

def parse() -> Namespace:
    parser = ArgumentParser(description="Supported distribution versions, from their release data.")
    parser.add_argument("command", choices=("plan", "fedora"), help="plan: build images and check matrix, fedora: versions to index")
    parser.add_argument("--floor", default=FLOOR, help=f"oldest Debian / Ubuntu image able to build the project (default: {FLOOR})")
    parser.add_argument("--github", action="store_true", help="key=value lines, for $GITHUB_OUTPUT")
    return parser.parse_args()

args = parse()

if args.command == "fedora":
    current, pending = fedora()
    print(" ".join(str(version) for version in current + pending))
    exit(0)

result = plan(args.floor or FLOOR)
if args.github:
    for key, value in result.items():
        print(f"{key}={json.dumps(value) if isinstance(value, dict) else value}")
else:
    print(json.dumps(result, indent=4))
exit(0)
