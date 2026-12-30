"""Initialize just the pinned libraries requested for a workspace build."""

import argparse
import json
import subprocess
import sys
from graphlib import TopologicalSorter
from pathlib import Path

from library_manifest import MANIFEST, ROOT, repositories


def resolve(catalog, requested, definitions=()):
    libraries = catalog["libraries"]
    pending = list(requested)
    selected = {}
    while pending:
        name = pending.pop()
        if name in selected:
            continue
        if name not in libraries:
            raise ValueError(f"Unknown library {name!r}. Choose from {', '.join(libraries)}")
        lib = libraries[name]
        deps = lib["dependencies"] + lib.get("workspaceDependencies", [])
        selected[name] = deps
        pending.extend(deps)

    # A shared target is a dependency only when its provider was selected.
    provided = {target: name for name in selected
                for target in libraries[name].get("providesTargets", [])}
    graph = TopologicalSorter()
    for name in sorted(selected):
        fallback = libraries[name].get("fallbackSubmodules", {})
        providers = [provided[target] for target in fallback if target in provided]
        graph.add(name, *selected[name], *providers)
    order = list(graph.static_order())
    options = {}
    paths = {}
    for name in order:
        lib = libraries[name]
        for key, value in lib.get("options", {}).items():
            if key in options and options[key] != value:
                raise ValueError(f"Conflicting choices for {key}: {options[key]} and {value}")
            options[key] = value
        repo = lib["repository"]
        if repo != ".":  # Workspace-owned modules already exist in this checkout.
            paths.setdefault(".", set()).add(repo)
        children = set(lib.get("submodules", []))
        for target, path in lib.get("fallbackSubmodules", {}).items():
            if target not in provided:
                children.add(path)
        if children:
            paths.setdefault(repo, set()).update(children)
        for child, nested in lib.get("nestedSubmodules", {}).items():
            paths.setdefault(f"{repo}/{child}", set()).update(nested)

    # Clear cached choices left over from a previous selection.
    for key, selector in catalog["selectors"].items():
        options.setdefault(key, selector["default"])
    for lib in libraries.values():
        for key in lib.get("options", {}):
            if key.startswith("RETRONOMICON_BUILD_"):
                options.setdefault(key, "OFF")
    options["RETRONOMICON_BUILD_CONVERSATION_EXAMPLE"] = "OFF"
    options["RETRONOMICON_BUILD_SANDBOX"] = "OFF"
    options["RETRONOMICON_FOUNDATION_LIBRARIES"] = "" if "engine" in selected else ";".join(order)
    for definition in definitions:
        key, separator, value = definition.partition("=")
        if not separator or not key.isidentifier():
            raise ValueError(f"Expected -DNAME=VALUE, got {definition!r}")
        if key in options:
            raise ValueError(f"{key} is determined by the library selection")
        options[key] = value
    return {
        "libraries": order,
        "targets": [libraries[n]["target"] for n in order],
        "submodules": {parent: sorted(children) for parent, children in paths.items()},
        "options": options,
    }


def fetch(catalog, plan, shallow):
    pins = repositories(catalog["repositories"])
    for path in plan["submodules"]["."]:
        if pins.get(path) != catalog["repositories"][path]:
            raise ValueError(f"Manifest and Git index disagree for {path}. Check tools/library_manifest.py")
    for parent, paths in plan["submodules"].items():
        # Explicit paths at each level avoid unrelated drivers and optional codecs.
        cmd = ["git", "submodule", "update", "--init", "--checkout", "--jobs", "4"]
        if shallow:
            cmd += ["--depth", "1"]
        subprocess.run(cmd + ["--", *paths], cwd=ROOT / parent, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("libraries", nargs="+", help="IDs from retronomicon-libraries.json")
    parser.add_argument("--dry-run", action="store_true", help="print the JSON plan without changes")
    parser.add_argument("--shallow", action="store_true", help="request depth-one submodule clones")
    parser.add_argument("--configure", type=Path, metavar="BUILD_DIR", help="also configure CMake")
    parser.add_argument("-D", action="append", default=[], metavar="NAME=VALUE",
                        help="additional CMake setting, e.g. -DGLFW_BUILD_WAYLAND=OFF")
    args = parser.parse_args()
    if args.D and not (args.configure or args.dry_run):
        parser.error("-D requires --configure or --dry-run")
    try:
        catalog = json.loads(MANIFEST.read_text())
        plan = resolve(catalog, args.libraries, args.D)
        if args.dry_run:
            print(json.dumps(plan, indent=2))
            return
        print("Selected", ", ".join(plan["libraries"]), flush=True)
        fetch(catalog, plan, args.shallow)
        if args.configure:
            subprocess.run(["cmake", "-S", ROOT, "-B", args.configure,
                            *(f"-D{k}={v}" for k, v in plan["options"].items())], check=True)
    except (ValueError, OSError, subprocess.CalledProcessError) as error:
        sys.exit(str(error))


if __name__ == "__main__":
    main()
