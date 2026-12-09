"""Reject unsafe catalog rows before Unreal imports them (no files written by tests)."""
import csv
import importlib.util
import io
from pathlib import Path
import unittest
from unittest.mock import patch, Mock

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("body_parts_import", ROOT / "Tools/unreal/m9_body_parts.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

class BodyPartsDataTest(unittest.TestCase):
    def setUp(self):
        with (ROOT / "Tools/unreal/data/body_parts.csv").open(encoding="utf-8-sig") as source:
            self.parts = list(csv.DictReader(source))
        with (ROOT / "Tools/unreal/data/part_palettes.csv").open(encoding="utf-8-sig") as source:
            self.palettes = list(csv.DictReader(source))

    def read(self):
        streams = []
        for rows in (self.parts, self.palettes):
            stream = io.StringIO()
            writer = csv.DictWriter(stream, fieldnames=rows[0].keys())
            writer.writeheader()
            writer.writerows(rows)
            stream.seek(0)
            streams.append(stream)
        with patch.object(Path, "open", side_effect=streams):
            return module.read_data()

    def test_rotation_axes_are_not_swapped(self):
        unreal = Mock()
        module.make_rotation(unreal, {"pitch": "-90", "yaw": "12", "roll": "3"})
        unreal.Rotator.assert_called_once_with(pitch=-90.0, yaw=12.0, roll=3.0)

    def test_actual_data(self):
        parts, palettes = self.read()
        self.assertGreater(len(parts), 0)
        self.assertIn(0, palettes["hair"])
        self.assertIn(0, palettes["eyes"])

    def test_duplicate_part(self):
        self.parts.append(dict(self.parts[0]))
        with self.assertRaises(ValueError): self.read()

    def test_id_does_not_fit_replication(self):
        self.parts[0]["part_id"] = "256"
        with self.assertRaises(ValueError): self.read()

    def test_unknown_type(self):
        self.parts[0]["type"] = "Unknown"
        with self.assertRaises(ValueError): self.read()

    def test_ambiguous_mesh(self):
        self.parts[0]["mesh"] = "/Game/Test"
        with self.assertRaises(ValueError): self.read()

    def test_missing_bone(self):
        self.parts[0]["bone"] = ""
        with self.assertRaises(ValueError): self.read()

    def test_nonfinite_transform(self):
        self.parts[0]["scale"] = "nan"
        with self.assertRaises(ValueError): self.read()

    def test_invalid_palette(self):
        self.palettes[0]["r"] = "1.1"
        with self.assertRaises(ValueError): self.read()

    def test_palette_gap(self):
        self.palettes[0]["index"] = "254"
        with self.assertRaises(ValueError): self.read()

if __name__ == "__main__":
    unittest.main()
