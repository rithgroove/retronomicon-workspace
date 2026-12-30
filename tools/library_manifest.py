"""Check the library catalog or refresh its repository URLs and staged pins."""

import argparse
import json
import subprocess
from concurrent.futures import ThreadPoolExecutor
from graphlib import TopologicalSorter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "retronomicon-libraries.json"


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True).strip()


def repositories(known):
    """Reads URLs and staged pins from Git. The versions come from the manifest entries."""
    result = {}
    entries = git("config", "-f", ".gitmodules", "--get-regexp", r"^submodule\..*\.path$")
    for entry in entries.splitlines():
        key, path = entry.split(maxsplit=1)
        if path == "wiki":
            continue
        url = git("config", "-f", ".gitmodules", key[:-4] + "url")
        version = known.get(path, {}).get("version")
        result[path] = {"url": url, "version": version, "revision": git("rev-parse", ":" + path)}
    return dict(sorted(result.items()))


def tag_commit(url, tag):
    """The commit of a tag on the remote, or None if the tag does not exist."""
    output = git("ls-remote", url, f"refs/tags/{tag}", f"refs/tags/{tag}^{{}}")
    refs = dict(reversed(line.split("\t")) for line in output.splitlines())
    # An annotated tag has a second entry for the commit it points to.
    return refs.get(f"refs/tags/{tag}^{{}}", refs.get(f"refs/tags/{tag}"))


def check_versions(repos):
    missing = [path for path, repo in repos.items() if not repo["version"]]
    if missing:
        raise SystemExit(f"Add a version to {', '.join(missing)}")
    with ThreadPoolExecutor(4) as pool:
        commits = pool.map(lambda repo: tag_commit(repo["url"], "v" + repo["version"]), repos.values())
        errors = [f"{path}: v{repo['version']} is {commit or 'missing'}, but the pin is {repo['revision']}"
                  for (path, repo), commit in zip(repos.items(), commits) if commit != repo["revision"]]
    if errors:
        raise SystemExit("\n".join(errors))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--update", action="store_true", help="write repository metadata from Git")
    args = parser.parse_args()
    data = json.loads(MANIFEST.read_text())
    libraries = data["libraries"]
    repos = repositories(data["repositories"])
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
    check_versions(repos)
    print(f"Verified {len(libraries)} libraries across {len(repos)} repositories")


if __name__ == "__main__":
    main()
