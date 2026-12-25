"""Small source-only checks for portable defaults and title address contracts."""
from pathlib import Path
import re
import unittest
import tomllib

ROOT = Path(__file__).resolve().parents[1]


def config(path):
    with path.open("rb") as source:
        return tomllib.load(source)


class ReleaseConfigTest(unittest.TestCase):
    def test_original_game_data_is_required_even_without_mods(self):
        # The program and every ARC file, but no movie, music or voice file and
        # no whole image: another dump with the same game data must start.
        catalog = dict(re.findall(
            r'\{"(ARC/[^"]+)", \d+, "([0-9a-f]{64})"\}',
            (ROOT / "src/mods/mmx4_resident_catalog.h").read_text(encoding="utf-8")))
        # The catalog hashes these three to the end of their last sector.
        padded = {"ARC/MOJIPAT.ARC", "ARC/PL00SEP.ARC", "ARC/PL01SEP.ARC"}
        for path in (ROOT / "game.toml", ROOT / "packaging/release/game.toml"):
            with self.subTest(path=path):
                game = config(path)["game"]
                self.assertNotIn("required_disc_sha256", game)
                self.assertNotIn("required_disc_fps", game)
                files = game["required_disc_files"]
                self.assertEqual(set(files), set(catalog) | {"SLUS_005.61"})
                self.assertEqual({k: files[k] for k in set(catalog) - padded},
                                 {k: v for k, v in catalog.items() if k not in padded})
        packages = (ROOT / "mods/preloaded/packages").rglob("manifest.toml")
        for manifest in packages:
            for target in config(manifest)["target"]:
                for name, digest in target["disc_files"].items():
                    self.assertEqual(files[name], digest, f"{manifest}: {name}")

    def test_two_player_launcher_contract(self):
        # This selects both the visible Netplay entry point and the P2
        # Controls row; compiling netplay support alone does not expose them.
        for path in (ROOT / "game.toml", ROOT / "packaging/release/game.toml"):
            with self.subTest(path=path):
                self.assertEqual(config(path)["game"]["players"], 2)

    def test_coop_camera_choices(self):
        package = config(ROOT / "mods/preloaded/packages/mmx4.coop/0.0.1/manifest.toml")
        cameras = next(option for option in package["option"] if option["id"] == "cameras")
        self.assertEqual(cameras["feature"], "coop")
        self.assertEqual(cameras["default"], "unified")
        self.assertEqual([(choice["value"], choice["label"]) for choice in cameras["choice"]],
                         [("unified", "Unified"), ("split", "Split")])

    def test_display_defaults(self):
        for path in (ROOT / "game.toml", ROOT / "packaging/release/game.toml"):
            with self.subTest(path=path):
                video = config(path)["video"]
                self.assertEqual(video["renderer"], "opengl")
                self.assertEqual(video["internal_resolution"], "1080p")
                self.assertEqual(video["resolution_reference_lines"], 240)
                self.assertNotIn("supersampling", video)

    def test_coop_hud_choices(self):
        package = config(ROOT / "mods/preloaded/packages/mmx4.coop/0.0.1/manifest.toml")
        layout = next(option for option in package["option"] if option["id"] == "hud_layout")
        self.assertEqual(layout["feature"], "coop")
        self.assertEqual(layout["default"], "stacked")
        self.assertEqual([(choice["value"], choice["label"]) for choice in layout["choice"]],
                         [("stacked", "Stacked"), ("side_by_side", "Side by side")])

    def test_portable_player_contract_matches_development(self):
        dev = config(ROOT / "game.toml")
        player = config(ROOT / "packaging/release/game.toml")
        for table in ("widescreen", "controller", "audio"):
            with self.subTest(table=table):
                self.assertEqual(player[table], dev[table])
        for key in ("id", "load_address", "entry_pc", "text_size", "stack_base"):
            self.assertEqual(player["game"][key], dev["game"][key])
        self.assertNotIn("overlay_autocompile_cmd", player["runtime"])
        self.assertNotIn("audit", player)

    def test_recompiler_hook_contract_matches_development(self):
        # Keep the shipped codegen metadata aligned with the trusted hooks
        # used to generate the resident game code. Order and hex case do not
        # change the address contract.
        dev = config(ROOT / "game.toml")["recompiler"]
        player = config(ROOT / "packaging/release/game.toml")["recompiler"]
        for key in ("mod_function_entry_funcs", "mod_instruction_sites"):
            with self.subTest(key=key):
                self.assertSetEqual(
                    {f"0x{int(address, 0):08X}" for address in player[key]},
                    {f"0x{int(address, 0):08X}" for address in dev[key]},
                    f"Release {key} differs from the development hook contract",
                )


if __name__ == "__main__":
    unittest.main()
