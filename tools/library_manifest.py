"""Check the library catalog or refresh its repository URLs and staged pins."""

import argparse
import json
import subprocess
from graphlib import TopologicalSorter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "retronomicon-libraries.json"


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True).strip()


def repositories():
    result = {}
    entries = git("config", "-f", ".gitmodules", "--get-regexp", r"^submodule\..*\.path$")
    for entry in entries.splitlines():
        key, path = entry.split(maxsplit=1)
        if path == "wiki":
            continue
        url = git("config", "-f", ".gitmodules", key[:-4] + "url")
        result[path] = {"url": url, "revision": git("rev-parse", ":" + path)}
    return dict(sorted(result.items()))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--update", action="store_true", help="write repository metadata from Git")
    args = parser.parse_args()
    data = json.loads(MANIFEST.read_text())
    libraries = data["libraries"]
    repos = repositories()
    if {lib["repository"] for lib in libraries.values()} - {"."} != set(repos):
        raise SystemExit("Library repositories must match the workspace submodules except wiki")
    for field in ("target", "buildTarget"):
        if len({lib[field] for lib in libraries.values()}) != len(libraries):
            raise SystemExit(f"Duplicate {field} in library manifest")
    graph = TopologicalSorter()
    for name, lib in libraries.items():
        dependencies = lib["dependencies"] + lib.get("workspaceDependencies", [])
        missing = set(dependencies) - libraries.keys()
        if missing:
            raise SystemExit(f"{name} has unknown dependencies: {sorted(missing)}")
        graph.add(name, *dependencies)
    graph.prepare()  # Raises CycleError with the offending path.
    if args.update:
        data["repositories"] = repos
        MANIFEST.write_text(json.dumps(data, indent=2) + "\n")
    elif data["repositories"] != repos:
        raise SystemExit("Repository URLs or staged pins changed. Run tools/library_manifest.py --update")
    print(f"Verified {len(libraries)} libraries across {len(repos)} repositories")


if __name__ == "__main__":
    main()
