#!/usr/bin/env python3
import importlib.util
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


SCRIPT = Path(__file__).resolve().parents[1] / "package_fork_update.py"
SPEC = importlib.util.spec_from_file_location("package_fork_update", SCRIPT)
package = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(package)

RELEASE = Path("/release")


class PayloadPathsTest(unittest.TestCase):
	def relative(self, target):
		return [path.relative_to(RELEASE).as_posix() for path in package.payload_paths(RELEASE, target)]

	def test_windows_payloads_carry_the_widget_helper(self):
		self.assertEqual(self.relative("win"), [
			"AyuGram.exe",
			"Updater.exe",
			"modules/x86/TelegramWidgetHelper.exe",
			"modules/x86/d3d/d3dcompiler_47.dll",
		])
		self.assertEqual(self.relative("win64"), [
			"AyuGram.exe",
			"Updater.exe",
			"modules/x64/TelegramWidgetHelper.exe",
			"modules/x64/d3d/d3dcompiler_47.dll",
		])
		self.assertEqual(self.relative("winarm"), [
			"AyuGram.exe",
			"Updater.exe",
			"modules/arm64/TelegramWidgetHelper.exe",
		])

	def test_linux_payload_carries_the_widget_helper(self):
		self.assertEqual(self.relative("linux"), [
			"AyuGram",
			"Updater",
			"TelegramHelpers/TelegramWidgetHelper",
		])

	def test_mac_payload_is_the_bundle_with_the_widget_helper(self):
		self.assertEqual(self.relative("mac"), ["AyuGram.app"])
		self.assertEqual(
			package.widget_helper_path(RELEASE, "mac").relative_to(RELEASE).as_posix(),
			"AyuGram.app/Contents/Helpers/TelegramWidgetHelper")

	def test_packer_names_files_from_the_first_path_folder(self):
		for target in ("linux", "win", "win64", "winarm"):
			paths = package.payload_paths(RELEASE, target)
			self.assertEqual(paths[0].parent, RELEASE)


class MissingHelperTest(unittest.TestCase):
	def run_package(self, release, target, arch=None):
		root = release.parent
		keys = root / "keys"
		keys.mkdir(exist_ok=True)
		for name in ("root-public.pem", "manifest.min.json", "manifest.sig"):
			(keys / name).write_text("x")
		for name in ("primary.pem", "secondary.pem", "Packer"):
			(root / name).write_text("x")
		command = [
			sys.executable, str(SCRIPT),
			"--packer", str(root / "Packer"),
			"--release-dir", str(release),
			"--output-dir", str(root / "artifacts"),
			"--keys-dir", str(keys),
			"--primary-key", str(root / "primary.pem"),
			"--secondary-key", str(root / "secondary.pem"),
			"--target", target,
			"--version", "7005001",
			"--channel", "stable",
		]
		if arch:
			command += ["--arch", arch]
		return subprocess.run(command, capture_output=True, text=True)

	def test_bundle_without_helper_is_refused(self):
		with tempfile.TemporaryDirectory() as directory:
			release = Path(directory) / "Release"
			(release / "AyuGram.app" / "Contents" / "MacOS").mkdir(parents=True)
			result = self.run_package(release, "mac", "arm64")
			self.assertNotEqual(result.returncode, 0)
			self.assertIn("widget helper", result.stderr)

	@unittest.skipIf(os.name == "nt", "symbolic links need privileges on Windows")
	def test_linked_helper_is_refused(self):
		with tempfile.TemporaryDirectory() as directory:
			release = Path(directory) / "Release"
			helpers = release / "AyuGram.app" / "Contents" / "Helpers"
			helpers.mkdir(parents=True)
			(Path(directory) / "outside").write_text("x")
			(helpers / "TelegramWidgetHelper").symlink_to(Path(directory) / "outside")
			result = self.run_package(release, "mac", "x86_64")
			self.assertNotEqual(result.returncode, 0)
			self.assertIn("widget helper", result.stderr)

	def test_linux_release_without_helper_is_refused(self):
		with tempfile.TemporaryDirectory() as directory:
			release = Path(directory) / "Release"
			release.mkdir()
			for name in ("AyuGram", "Updater"):
				(release / name).write_text("x")
			result = self.run_package(release, "linux")
			self.assertNotEqual(result.returncode, 0)
			self.assertIn("TelegramWidgetHelper", result.stderr)


if __name__ == "__main__":
	unittest.main()
