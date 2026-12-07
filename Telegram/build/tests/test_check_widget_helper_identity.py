#!/usr/bin/env python3
import importlib.util
import pathlib
import plistlib
import struct
import subprocess
import tempfile
import unittest
from unittest import mock


SCRIPT = pathlib.Path(__file__).resolve().parents[1] / "check_widget_helper_identity.py"
SPEC = importlib.util.spec_from_file_location("check_widget_helper_identity", SCRIPT)
checker = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(checker)
identity = checker.widget_helper_identity

IDENTIFIER = "com.tdesktop.Telegram.WidgetHelper"
HELPER_ENTITLEMENTS = {
    "com.apple.security.hardened-process": True,
    "com.apple.security.hardened-process.enhanced-security-version-string": "2",
}
APP_ENTITLEMENTS = {"com.apple.security.device.camera": True}
BUILT_CDHASH = "1" * 40


def build_pe(length=512):
    image = bytearray(length)
    image[0:2] = b"MZ"
    struct.pack_into("<I", image, 0x3C, 0x40)
    image[0x40:0x44] = b"PE\0\0"
    optional = 0x58
    struct.pack_into("<HH12xH", image, 0x44, 0x8664, 0, 112 + 16 * 8)
    struct.pack_into("<H", image, optional, 0x20B)
    struct.pack_into("<I", image, optional + 60, 0x200)
    struct.pack_into("<I", image, optional + 108, 16)
    image[0x180:0x190] = b"body-of-the-test"
    return image


def sign_pe(image, padding=0):
    checksum = 0x58 + 64
    entry = 0x58 + 112 + 32
    table = len(image) + padding
    signed = bytearray(image) + bytes(padding) + b"certificate-blob"
    struct.pack_into("<II", signed, entry, table, 16)
    struct.pack_into("<I", signed, checksum, 0xDEADBEEF)
    return signed


def completed(code=0, stdout="", stderr=""):
    return subprocess.CompletedProcess([], code, stdout, stderr)


class FakeCodesign:
    def __init__(self):
        self.signatures = {}

    def add(self, path, kind, cdhash=BUILT_CDHASH, identifier=IDENTIFIER,
            entitlements=None, leaf=b"", runtime=True):
        self.signatures[str(path)] = {
            "kind": kind,
            "cdhash": cdhash,
            "identifier": identifier,
            "entitlements": entitlements,
            "leaf": leaf,
            "runtime": runtime,
        }

    def result(self, arguments):
        path = arguments[-1]
        signature = self.signatures.get(path)
        if "--verify" in arguments:
            return completed()
        if signature is None or signature["kind"] == "unsigned":
            return completed(1, stderr=path + ": code object is not signed at all")
        for argument in arguments:
            if argument.startswith("--extract-certificates="):
                prefix = argument.split("=", 1)[1]
                pathlib.Path(prefix + "0").write_bytes(signature["leaf"])
                return completed()
        if "--entitlements" in arguments:
            entitlements = signature["entitlements"]
            return completed(stdout=plistlib.dumps(entitlements).decode() if entitlements else "")
        flags = (["adhoc"] if signature["kind"] == "adhoc" else []) + (
            ["runtime"] if signature["runtime"] else [])
        lines = [
            "Executable=" + path,
            "Identifier=" + signature["identifier"],
            "Format=Mach-O thin (arm64)",
            "CodeDirectory v=20500 size=900 flags=0x10002(" + (",".join(flags) or "none")
            + ") hashes=20+7 location=embedded",
            "CDHash=" + signature["cdhash"],
        ]
        if signature["kind"] == "adhoc":
            lines.append("Signature=adhoc")
        else:
            lines.append("Authority=Developer ID Application: Test (TEAMID1234)")
        return completed(stderr="\n".join(lines) + "\n")

    def raising(self, arguments):
        result = self.result(arguments)
        if result.returncode != 0:
            raise RuntimeError("codesign failed: " + result.stderr)
        return result


class HeaderTest(unittest.TestCase):
    def test_round_trip_of_the_generated_mac_header(self):
        entitlements = dict(HELPER_ENTITLEMENTS)
        entitlements["quoted"] = 'a "b" \\ c\tü?'
        text = identity.header([("arm64", BUILT_CDHASH)], IDENTIFIER, entitlements)
        parsed = checker.parse_header(text)
        self.assertEqual(parsed.digests, [("arm64", BUILT_CDHASH)])
        self.assertEqual(parsed.identifier, IDENTIFIER)
        self.assertEqual(parsed.entitlements, entitlements)

    def test_round_trip_of_the_generated_windows_header(self):
        text = identity.header([("x64", "ab" * 32, 0x98, 0xD8, 0x200)], None, None)
        parsed = checker.parse_header(text)
        self.assertEqual(parsed.digests, [("x64", "ab" * 32, 0x98, 0xD8, 0x200)])
        self.assertIsNone(parsed.identifier)
        self.assertIsNone(parsed.entitlements)

    def test_header_is_found_in_the_telegram_build_folder(self):
        with tempfile.TemporaryDirectory() as directory:
            build = pathlib.Path(directory)
            header = build / "Telegram/gen/widget_helper_identity/Release/widget_helper_identity.h"
            header.parent.mkdir(parents=True)
            header.write_text(identity.header([("x86_64", "0" * 64)], None, None))
            self.assertEqual(checker.find_header(build, "Release"), header)
            with self.assertRaises(RuntimeError):
                checker.find_header(build, "Debug")


class LinuxTest(unittest.TestCase):
    def test_sha256_must_be_the_built_one(self):
        with tempfile.TemporaryDirectory() as directory:
            helper = pathlib.Path(directory) / "TelegramWidgetHelper"
            data = bytearray(64)
            data[0:4] = b"\x7fELF"
            data[4:6] = b"\x02\x01"
            struct.pack_into("<H", data, 18, 62)
            helper.write_bytes(bytes(data))
            built = checker.parse_header(identity.header(identity.sha256_digests(helper), None, None))
            self.assertEqual(checker.check_sha256(helper, built)[1][0][0], "x86_64")
            helper.write_bytes(bytes(data) + b"stripped-later")
            with self.assertRaisesRegex(RuntimeError, "changed after the build"):
                checker.check_sha256(helper, built)


class WindowsTest(unittest.TestCase):
    def built(self, image):
        arch, layout = identity.pe_architecture(bytes(image))
        digest = identity.image_digest(bytes(image), layout)
        return checker.parse_header(identity.header([(arch, digest) + layout], None, None))

    def test_unsigned_and_signed_helpers_match(self):
        image = build_pe()
        built = self.built(image)
        with tempfile.TemporaryDirectory() as directory:
            helper = pathlib.Path(directory) / "TelegramWidgetHelper.exe"
            helper.write_bytes(bytes(image))
            self.assertEqual(checker.check_authenticode(helper, built)[1][0][0], "x64")
            helper.write_bytes(bytes(sign_pe(image)))
            self.assertEqual(checker.check_authenticode(helper, built)[1][0][0], "x64")

    def test_changed_or_moved_images_are_refused(self):
        image = build_pe()
        built = self.built(image)
        with tempfile.TemporaryDirectory() as directory:
            helper = pathlib.Path(directory) / "TelegramWidgetHelper.exe"
            helper.write_bytes(bytes(sign_pe(image, padding=8)))
            with self.assertRaisesRegex(RuntimeError, "image ends at"):
                checker.check_authenticode(helper, built)
            changed = bytearray(image)
            changed[0x180] ^= 1
            helper.write_bytes(bytes(changed))
            with self.assertRaisesRegex(RuntimeError, "image digest"):
                checker.check_authenticode(helper, built)


class MacTest(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.app = pathlib.Path(self.directory.name) / "AyuGram.app"
        self.helper = self.app / checker.MAC_HELPER
        self.helper.parent.mkdir(parents=True)
        self.helper.write_bytes(b"\xcf\xfa\xed\xfe")
        self.built = checker.parse_header(identity.header(
            [("arm64", BUILT_CDHASH)], IDENTIFIER, HELPER_ENTITLEMENTS))
        self.codesign = FakeCodesign()
        self.patches = [
            mock.patch.object(identity, "codesign", self.codesign.raising),
            mock.patch.object(checker, "run_codesign", self.codesign.result),
        ]
        for patch in self.patches:
            patch.start()

    def tearDown(self):
        for patch in reversed(self.patches):
            patch.stop()
        self.directory.cleanup()

    def test_ad_hoc_client_needs_the_built_helper(self):
        self.codesign.add(self.app, "adhoc")
        self.codesign.add(self.helper, "adhoc", entitlements=HELPER_ENTITLEMENTS)
        source, found = checker.check_cdhash(self.helper, self.built, self.app)
        self.assertEqual((source, found), ("built CDHash", [("arm64", BUILT_CDHASH)]))
        self.assertEqual(checker.check_cdhash(self.helper, self.built, None)[0], "built CDHash")

    def test_unsigned_client_needs_the_built_helper(self):
        self.codesign.add(self.app, "unsigned")
        self.codesign.add(self.helper, "adhoc", entitlements=HELPER_ENTITLEMENTS)
        self.assertEqual(checker.check_cdhash(self.helper, self.built, self.app)[0], "built CDHash")

    def test_ad_hoc_client_refuses_a_re_signed_helper(self):
        self.codesign.add(self.app, "adhoc")
        # What `codesign --force --deep --sign -` leaves: another CDHash, no runtime flag, no entitlements.
        self.codesign.add(self.helper, "adhoc", cdhash="2" * 40, identifier="TelegramWidgetHelper",
            runtime=False)
        with self.assertRaises(RuntimeError):
            checker.check_cdhash(self.helper, self.built, self.app)
        self.codesign.add(self.helper, "adhoc", cdhash="2" * 40, entitlements=HELPER_ENTITLEMENTS)
        with self.assertRaisesRegex(RuntimeError, "re-signed or changed"):
            checker.check_cdhash(self.helper, self.built, self.app)

    def test_certificate_client_needs_its_own_leaf_identifier_and_entitlements(self):
        self.codesign.add(self.app, "certificate", leaf=b"leaf", entitlements=APP_ENTITLEMENTS)
        self.codesign.add(self.helper, "certificate", cdhash="3" * 40, leaf=b"leaf",
            entitlements=HELPER_ENTITLEMENTS)
        source, found = checker.check_cdhash(self.helper, self.built, self.app)
        self.assertEqual((source, found), ("client leaf certificate", [("arm64", "3" * 40)]))

    def test_certificate_client_refuses_deep_signing_results(self):
        self.codesign.add(self.app, "certificate", leaf=b"leaf", entitlements=APP_ENTITLEMENTS)
        self.codesign.add(self.helper, "certificate", leaf=b"leaf", identifier="TelegramWidgetHelper",
            entitlements=HELPER_ENTITLEMENTS)
        with self.assertRaisesRegex(RuntimeError, "has no identifier"):
            checker.check_cdhash(self.helper, self.built, self.app)
        self.codesign.add(self.helper, "certificate", leaf=b"leaf", entitlements=APP_ENTITLEMENTS)
        with self.assertRaisesRegex(RuntimeError, "entitlements"):
            checker.check_cdhash(self.helper, self.built, self.app)
        self.codesign.add(self.helper, "certificate", leaf=b"other", entitlements=HELPER_ENTITLEMENTS)
        with self.assertRaisesRegex(RuntimeError, "another leaf certificate"):
            checker.check_cdhash(self.helper, self.built, self.app)
        self.codesign.add(self.helper, "adhoc", entitlements=HELPER_ENTITLEMENTS)
        with self.assertRaisesRegex(RuntimeError, "signed ad hoc"):
            checker.check_cdhash(self.helper, self.built, self.app)


if __name__ == "__main__":
    unittest.main()
