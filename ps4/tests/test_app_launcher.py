import importlib.util
import struct
import tempfile
import unittest
from pathlib import Path
from unittest.mock import Mock, patch

SOURCE = Path(__file__).resolve().parents[1] / "addons/script.ps4.launcher/default.py"
spec = importlib.util.spec_from_file_location("ps4_launcher", SOURCE)
launcher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(launcher)


def title_sfo(title):
    value = title.encode("utf-8") + b"\0"
    return (struct.pack("<4s4I", b"\0PSF", 0x101, 36, 44, 1)
            + struct.pack("<HHIII", 0, 0x204, len(value), len(value), 0)
            + b"TITLE\0\0\0" + value)


class AppLauncherTests(unittest.TestCase):
    def test_reads_utf8_title_and_handles_corrupt_metadata(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "param.sfo"
            valid = title_sfo("Zażółć – Kodi")
            path.write_bytes(valid)
            self.assertEqual(launcher.read_title(path), "Zażółć – Kodi")
            for broken in (b"", valid[:19], valid[:-1], b"FAIL" + valid[4:]):
                path.write_bytes(broken)
                self.assertEqual(launcher.read_title(path), "")
            path.unlink()
            self.assertEqual(launcher.read_title(path), "")

    def test_lists_installed_packages_without_stale_metadata_or_duplicates(self):
        with tempfile.TemporaryDirectory() as folder:
            base = Path(folder)
            internal, external, metadata = (base / name for name in ("internal", "external", "meta"))
            for root, title in ((internal, "CUSA00001"), (external, "CUSA00002"),
                                (external, "CUSA00001"), (internal, "PSMC00001"),
                                (internal, "BAD(ID)01")):
                (root / title).mkdir(parents=True)
                (root / title / "app.pkg").touch()
            for title in ("CUSA00001", "CUSA00003"):
                (metadata / title).mkdir(parents=True)
                (metadata / title / "param.sfo").write_bytes(title_sfo("A game"))
            (metadata / "CUSA00001" / "icon0.png").touch()
            apps = launcher.installed_apps((internal, external, base / "absent"), metadata)
            self.assertEqual([(a[0], a[1]) for a in apps],
                             [("A game", "CUSA00001"), ("CUSA00002", "CUSA00002")])
            self.assertTrue(apps[0][2].endswith("icon0.png"))
            self.assertEqual(apps[1][2], "")

    def test_cancel_does_not_launch_and_selection_uses_validated_id(self):
        xbmc, addon, gui = Mock(), Mock(), Mock()
        apps = [("A game", "CUSA00001", "")]
        with patch.dict("sys.modules", xbmc=xbmc, xbmcaddon=addon, xbmcgui=gui), \
                patch.object(launcher, "installed_apps", return_value=apps):
            gui.Dialog.return_value.select.return_value = -1
            launcher.main()
            xbmc.executebuiltin.assert_not_called()
            gui.Dialog.return_value.select.return_value = 0
            launcher.main()
            xbmc.executebuiltin.assert_called_once_with("LaunchPS4App(CUSA00001)")


if __name__ == "__main__":
    unittest.main()
