# ps5-homebrew-ui - Visual comparison tolerances and capture validation.
# Copyright (C) 2026 BlackBearReloaded
# SPDX-License-Identifier: GPL-3.0-or-later

from pathlib import Path
import tempfile
import unittest

try:
    from PIL import Image
except ImportError:
    Image = None
else:
    from tools import visual_regression as visual


@unittest.skipIf(Image is None, "Pillow is required on the visual test host")
class VisualTests(unittest.TestCase):
    def test_calibration_rejects_clipped_rail_and_wrong_size(self):
        frame = Image.new("RGB", (1920, 1080))
        frame.paste((82, 224, 204), (112, 70, 1808, 1010))
        frame.paste("black", (120, 78, 1800, 1002))
        frame.putpixel((960, 540), (255, 255, 255))
        visual.calibration(frame, frame.size)
        frame.paste("black", (0, 0, 120, 1080))
        with self.assertRaisesRegex(ValueError, "calibration"):
            visual.calibration(frame, frame.size)
        with self.assertRaisesRegex(ValueError, "expected"):
            visual.calibration(frame, (3840, 2160))

    def test_rounding_and_isolated_noise(self):
        expected = Image.new("RGB", visual.SIZE)
        frame = Image.new("RGB", visual.SIZE, (24, 0, 24))
        frame.putpixel((23, 20), (255, 255, 255))
        self.assertEqual(visual.changes(expected, frame), (1, None))

    def test_local_and_distributed_changes(self):
        expected = Image.new("RGB", visual.SIZE)
        local = expected.copy()
        local.paste("red", (2, 2, 12, 12))
        count, mask = visual.changes(expected, local)
        self.assertEqual(count, 100)
        self.assertEqual(mask.getbbox(), (2, 2, 12, 12))
        scattered = expected.copy()
        for y in range(0, 720, 20):
            for x in range(0, 1280, 20):
                scattered.putpixel((x, y), (0, 0, 255))
        self.assertIsNotNone(visual.changes(expected, scattered)[1])

    def test_incomplete_update_leaves_reference_untouched(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "normal").mkdir()
            capture = root / "normal/21-components-matrix-acrylic-focused.png"
            Image.new("RGB", visual.SIZE).save(capture)
            with self.assertRaisesRegex(ValueError, "expected one capture"):
                visual.check(root, root / "references", update=True)
            self.assertFalse((root / "references").exists())
            Image.new("RGB", (1, 1)).save(capture)
            with self.assertRaisesRegex(ValueError, "unexpected size"):
                visual.check(root)
