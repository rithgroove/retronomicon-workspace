import json
import sys
import unittest
from graphlib import CycleError
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from fetch_libraries import MANIFEST, fetch, resolve
from library_manifest import check_versions, tag_commit


class LibrarySelection(unittest.TestCase):
    def setUp(self):
        self.catalog = json.loads(MANIFEST.read_text())

    def plan(self, *names):
        return resolve(self.catalog, names)

    def test_lua_uses_workspace_sources_and_engine(self):
        plan = self.plan("lua")
        self.assertEqual(plan["submodules"], self.plan("engine")["submodules"])
        self.assertEqual(plan["options"]["RETRONOMICON_SCRIPTING_BACKEND"], "LUA")
        self.assertEqual(self.plan("engine")["options"]["RETRONOMICON_SCRIPTING_BACKEND"], "NONE")
        self.assertIn("Retronomicon::Lua", self.plan("lua", "vulkan")["targets"])

    def test_python_selects_only_one_script_backend(self):
        plan = self.plan("python")
        self.assertEqual(plan["submodules"], self.plan("engine")["submodules"])
        self.assertEqual(plan["options"]["RETRONOMICON_SCRIPTING_BACKEND"], "PYTHON")
        self.assertIn("Retronomicon::Python", plan["targets"])
        with self.assertRaises(ValueError):
            self.plan("lua", "python")

    def test_input_only(self):
        plan = self.plan("input")
        self.assertEqual(plan["submodules"], {".": ["retronomicon-input"]})
        self.assertEqual(plan["options"]["RETRONOMICON_FOUNDATION_LIBRARIES"], "input")

    def test_graphics_only_needs_core_and_stb(self):
        plan = self.plan("graphics")
        self.assertEqual(plan["libraries"], ["core", "graphics"])
        self.assertEqual(plan["submodules"]["retronomicon"], ["external/stb"])

    def test_game_skips_examples_and_merges_shared_repositories(self):
        plan = self.plan("platformer", "conversation", "platformer")
        self.assertEqual(plan, self.plan("conversation", "platformer"))
        self.assertEqual(plan["libraries"].count("engine"), 1)
        self.assertEqual(plan["submodules"]["retronomicon"],
                         ["external/catch2", "external/json", "external/stb"])
        self.assertNotIn("retronomicon-platformer-demo", plan["submodules"]["."])
        self.assertEqual(plan["options"]["RETRONOMICON_BUILD_CONVERSATION_EXAMPLE"], "OFF")
        self.assertEqual(plan["options"]["RETRONOMICON_BUILD_PLATFORMER_DEMO"], "OFF")

    def test_sdl_is_shared_only_when_available(self):
        for driver in ("sdl", "vulkan"):
            plan = self.plan("sdl-mixer", driver)
            self.assertLess(plan["libraries"].index(driver), plan["libraries"].index("sdl-mixer"))
            self.assertEqual(plan["submodules"]["retronomicon-audio"], ["external/SDL2_mixer"])
        for names in [("sdl-mixer",), ("opengl", "sdl-mixer")]:
            self.assertIn("external/SDL2", self.plan(*names)["submodules"]["retronomicon-audio"])

    def test_platform_flags_cannot_override_selection(self):
        plan = resolve(self.catalog, ["opengl"], ["GLFW_BUILD_WAYLAND=OFF"])
        self.assertEqual(plan["options"]["GLFW_BUILD_WAYLAND"], "OFF")
        with self.assertRaises(ValueError):
            resolve(self.catalog, ["opengl"], ["RETRONOMICON_GRAPHICS_BACKEND=SDL"])

    def test_invalid_choices(self):
        for names in [("unknown",), ("sdl", "opengl"), ("openal", "sdl-mixer")]:
            with self.assertRaises(ValueError):
                self.plan(*names)
        self.catalog["libraries"]["input"]["dependencies"] = ["engine"]
        with self.assertRaises(CycleError):
            self.plan("engine")

    def test_pin_mismatch_prevents_fetch(self):
        with patch("fetch_libraries.repositories", return_value={}), patch("subprocess.run") as run:
            with self.assertRaises(ValueError):
                fetch(self.catalog, self.plan("input"), False)
            run.assert_not_called()

    def test_versions_must_match_the_remote_tags(self):
        repos = {"input": {"url": "u", "version": "0.0.1", "revision": "abc"}}
        with patch("library_manifest.tag_commit", return_value="abc") as tag:
            check_versions(repos)
            tag.assert_called_once_with("u", "v0.0.1")
        for commit in ("def", None):
            with patch("library_manifest.tag_commit", return_value=commit), self.assertRaises(SystemExit):
                check_versions(repos)
        repos["input"]["version"] = None
        with self.assertRaises(SystemExit):
            check_versions(repos)

    def test_tag_commit_reads_both_kinds_of_tags(self):
        for output, commit in (("tag\trefs/tags/v1\nabc\trefs/tags/v1^{}", "abc"), ("abc\trefs/tags/v1", "abc"), ("", None)):
            with patch("library_manifest.git", return_value=output):
                self.assertEqual(tag_commit("u", "v1"), commit)

    def test_no_recursive_codec_fetch(self):
        plan = self.plan("sdl", "sdl-mixer")
        with patch("fetch_libraries.repositories", return_value=self.catalog["repositories"]), \
                patch("subprocess.run") as run:
            fetch(self.catalog, plan, True)
        self.assertEqual(len(run.call_args_list), len(plan["submodules"]))
        for call in run.call_args_list:
            self.assertNotIn("--recursive", call.args[0])
            self.assertIn("--depth", call.args[0])
        self.assertIn("external/freetype", plan["submodules"]["drivers/graphics/sdl/external/SDL2_ttf"])


if __name__ == "__main__":
    unittest.main()
