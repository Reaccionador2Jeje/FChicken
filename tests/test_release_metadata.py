import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "scripts" / "release-metadata.py"


class ReleaseMetadataTests(unittest.TestCase):
    def test_generates_manifest_and_checksum(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            image = root / "FChicken-test.iso"
            image.write_bytes(b"FChicken test image\x00\x01")
            output = root / "out"
            result = subprocess.run(
                [sys.executable, str(SCRIPT), "--image", str(image),
                 "--version", "0.3.0-rc.1", "--target", "x86_64",
                 "--edition", "classic", "--channel", "preview",
                 "--output-dir", str(output)],
                check=False, capture_output=True, text=True,
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            manifest_path = output / "FChicken-test.manifest.json"
            checksum_path = output / "FChicken-test.sha256"
            self.assertTrue(manifest_path.is_file())
            self.assertTrue(checksum_path.is_file())
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
            expected = hashlib.sha256(image.read_bytes()).hexdigest()
            self.assertEqual(manifest["artifact"]["sha256"], expected)
            self.assertEqual(manifest["artifact"]["size_bytes"], image.stat().st_size)
            self.assertEqual(manifest["edition"], "classic")
            self.assertEqual(manifest["channel"], "preview")
            self.assertEqual(checksum_path.read_text(encoding="ascii"),
                             f"{expected}  {image.name}\n")

    def test_rejects_invalid_version(self):
        with tempfile.TemporaryDirectory() as directory:
            image = Path(directory) / "image.iso"
            image.write_bytes(b"test")
            result = subprocess.run(
                [sys.executable, str(SCRIPT), "--image", str(image),
                 "--version", "latest", "--target", "x86_64"],
                check=False, capture_output=True, text=True,
            )
            self.assertEqual(result.returncode, 2)
            self.assertIn("invalid version", result.stderr)

    def test_rejects_empty_image(self):
        with tempfile.TemporaryDirectory() as directory:
            image = Path(directory) / "empty.iso"
            image.touch()
            result = subprocess.run(
                [sys.executable, str(SCRIPT), "--image", str(image),
                 "--version", "1.0.0", "--target", "x86_64"],
                check=False, capture_output=True, text=True,
            )
            self.assertEqual(result.returncode, 2)
            self.assertIn("image is empty", result.stderr)


if __name__ == "__main__":
    unittest.main()
