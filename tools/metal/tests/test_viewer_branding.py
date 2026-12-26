"""Check the viewer identity across native UI assets and launch guards."""
from pathlib import Path
import struct
import unittest
from unittest.mock import patch
import xml.etree.ElementTree as ET

if __package__:
    from .test_scripts import load
else:
    from test_scripts import load


SKINS = Path(__file__).resolve().parents[3] / "indra/newview/skins"
DEFAULT = SKINS / "default"


class ViewerBrandingTests(unittest.TestCase):
    def test_product_name_survives_localization(self):
        names = {"APP_NAME": "Rezium Viewer", "CAPITALIZED_APP_NAME": "REZIUM VIEWER",
                 "ALCHEMY": "Rezium Viewer"}
        for path in SKINS.glob("*/xui/*/strings.xml"):
            with self.subTest(path=path):
                strings = ET.parse(path)
                for key, expected in names.items():
                    entry = strings.find(f"string[@name='{key}']")
                    if path == DEFAULT / "xui/en/strings.xml" or entry is not None:
                        self.assertIsNotNone(entry)
                        self.assertEqual(expected, entry.text.strip())

    def test_login_and_about_use_the_same_icon(self):
        login = ET.parse(DEFAULT / "xui/en/panel_login.xml")
        self.assertEqual("Rezium Viewer", login.find(".//text[@name='rezium_title']").get("value"))
        logo = login.find(".//icon[@name='rezium_logo']").get("image_name")
        for path in SKINS.glob("*/xui/en/floater_about.xml"):
            with self.subTest(path=path):
                about = ET.parse(path)
                self.assertEqual(logo, about.find(".//icon[@name='viewer_logo']").get("image_name"))
        for skin in ("default", "alchemy"):
            textures = ET.parse(SKINS / skin / "textures/textures.xml")
            entry = textures.find(f"texture[@name='{logo}']")
            image = (DEFAULT / "textures" / entry.get("file_name")).read_bytes()
            self.assertEqual(b"\x89PNG\r\n\x1a\n", image[:8])
            self.assertEqual((128, 128), struct.unpack(">II", image[16:24]))

    def test_both_names_block_launching_a_second_viewer(self):
        session = load("viewer_session")
        preflight = load("cua_preflight")
        for name in ("Rezium Viewer", "Rezium Viewer Test", "Alchemy Native Preview"):
            with self.subTest(name=name):
                exe = f"/Applications/{name}.app/Contents/MacOS/{name}"
                self.assertTrue(preflight.command_is_viewer_main(exe))
                with patch.object(session.subprocess, "run") as ps, \
                     patch.object(session, "process_executable", return_value=exe):
                    ps.return_value.stdout = "42 " + exe
                    with self.assertRaisesRegex(session.QAError, "Another viewer"):
                        session.refuse_sibling_viewer("/Elsewhere/Viewer")
