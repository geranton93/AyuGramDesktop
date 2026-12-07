'''
Checks that a packaged TelegramWidgetHelper still has the identity its client
expects at run time, the one Telegram/cmake/widget_helper_identity.py recorded
in the client while building it:

- macOS, client unsigned or signed ad hoc: the helper's CDHash must be the built
  one (platform/mac/widget_helper_mac.mm, BuiltRequirement), so nothing may
  re-sign or change the helper after the build;
- macOS, client signed with a certificate: the helper must carry the recorded
  identifier and entitlements and the client's own leaf certificate
  (SignerRequirement), as Telegram/build/sign_mac.py signs it;
- Windows: the Authenticode image digest and image extent of the helper must
  be the built ones, an appended signature is allowed
  (platform/win/widget_helper_image_win.cpp);
- Linux: the SHA-256 of the whole helper file must be the built one
  (platform/linux/widget_helper_linux.cpp).
'''

import argparse
import pathlib
import plistlib
import re
import subprocess
import sys
import tempfile
import xml.parsers.expat

PROJECT = pathlib.Path(__file__).resolve().parents[1]
sys.path.append(str(PROJECT / 'cmake'))
import widget_helper_identity  # noqa: E402

HEADER_FOLDER = pathlib.Path('gen/widget_helper_identity')
HEADER_NAME = 'widget_helper_identity.h'
MAC_HELPER = pathlib.Path('Contents/Helpers/TelegramWidgetHelper')

DIGESTS = re.compile(
    r'^inline constexpr BuiltDigest kBuiltDigests\[\] = \{\n(.*?)^\};',
    re.MULTILINE | re.DOTALL)
ENTRY = re.compile(
    r'^\t\{ "([^"\\]+)", "([0-9a-f]+)"((?:, 0x[0-9a-f]+)*) \},$',
    re.MULTILINE)
IDENTIFIER = re.compile(
    r'^inline constexpr auto kIdentifier = "([^"\\]*)";$',
    re.MULTILINE)
ENTITLEMENTS = 'inline constexpr auto kEntitlements ='
LITERAL = re.compile(r'^\t"((?:[^"\\]|\\.)*)"(;?)$')
ESCAPES = {'\\': 0x5c, '"': 0x22, '?': 0x3f, 't': 0x09, 'n': 0x0a}


class Identity:
    def __init__(self, digests, identifier, entitlements):
        self.digests = digests
        self.identifier = identifier
        self.entitlements = entitlements


def decode_literal(text):
    result = bytearray()
    index = 0
    while index < len(text):
        if text[index] != '\\':
            result.append(ord(text[index]))
            index += 1
            continue
        escaped = text[index + 1:index + 2]
        octal = text[index + 1:index + 4]
        if escaped in ESCAPES:
            result.append(ESCAPES[escaped])
            index += 2
        elif re.fullmatch('[0-7]{3}', octal):
            result.append(int(octal, 8))
            index += 4
        else:
            raise RuntimeError('the build identity has an unknown escape')
    return bytes(result)


def parse_entitlements(lines):
    try:
        start = lines.index(ENTITLEMENTS)
    except ValueError:
        return None
    data = bytearray()
    for line in lines[start + 1:]:
        found = LITERAL.match(line)
        if not found:
            raise RuntimeError('the build identity has unreadable entitlements')
        data += decode_literal(found.group(1))
        if found.group(2):
            break
    else:
        raise RuntimeError('the build identity has unterminated entitlements')
    try:
        parsed = plistlib.loads(bytes(data))
    except (ValueError, xml.parsers.expat.ExpatError) as error:
        raise RuntimeError(
            'the build identity has unreadable entitlements: ' + str(error))
    if not isinstance(parsed, dict):
        raise RuntimeError('the build identity has unreadable entitlements')
    return parsed


def parse_header(text):
    block = DIGESTS.search(text)
    if not block:
        raise RuntimeError('the build identity has no kBuiltDigests')
    digests = []
    for arch, digest, bounds in ENTRY.findall(block.group(1)):
        digests.append(tuple([arch, digest] + [
            int(bound, 16) for bound in re.findall('0x[0-9a-f]+', bounds)]))
    if not digests:
        raise RuntimeError('the build identity has no digests')
    identifier = IDENTIFIER.search(text)
    return Identity(
        digests,
        identifier.group(1) if identifier else None,
        parse_entitlements(text.splitlines()))


def find_header(build_dir, config):
    relative = HEADER_FOLDER / config / HEADER_NAME
    direct = build_dir / 'Telegram' / relative
    if direct.is_file():
        return direct
    found = sorted(build_dir.glob('**/' + relative.as_posix()))
    if len(found) != 1:
        raise RuntimeError(
            'expected one ' + relative.as_posix() + ' in ' + str(build_dir)
            + ', found ' + str(len(found)))
    return found[0]


def expected_pairs(identity):
    return sorted((entry[0], entry[1]) for entry in identity.digests)


def check_sha256(helper, identity):
    found = sorted(widget_helper_identity.sha256_digests(helper))
    if found != expected_pairs(identity):
        raise RuntimeError(
            'the helper SHA-256 ' + str(found) + ' differs from the built '
            + str(expected_pairs(identity))
            + ', it was changed after the build')
    return 'built SHA-256', found


def check_authenticode(helper, identity):
    image = helper.read_bytes()
    arch, layout = widget_helper_identity.pe_architecture(image)
    digest = widget_helper_identity.image_digest(image, layout)
    for entry in identity.digests:
        if entry[0] != arch:
            continue
        if len(entry) != 2 + len(widget_helper_identity.PE_DIGEST_BOUNDS):
            raise RuntimeError('the build identity has no image bounds')
        expected, checksum, certificate, unsigned = entry[1:]
        if layout[:2] != (checksum, certificate):
            raise RuntimeError('the helper headers moved after the build')
        if layout[2] != unsigned:
            raise RuntimeError(
                'the helper image ends at ' + hex(layout[2])
                + ' instead of the built ' + hex(unsigned)
                + ', it was changed after the build')
        if digest != expected:
            raise RuntimeError(
                'the helper image digest ' + digest + ' differs from the built '
                + expected + ', it was changed after the build')
        return 'built Authenticode digest', [(arch, digest)]
    raise RuntimeError('the build identity has no ' + arch + ' digest')


def run_codesign(arguments):
    return subprocess.run(
        ['codesign'] + arguments,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True)


def signature_kind(path):
    result = run_codesign(['--display', '--verbose=4', str(path)])
    if result.returncode != 0:
        if 'not signed at all' in result.stderr:
            return 'unsigned'
        raise RuntimeError(
            'codesign --display ' + str(path) + ' failed: '
            + result.stderr.strip())
    if re.search(r'^Signature=adhoc$', result.stderr, re.MULTILINE):
        return 'adhoc'
    return 'certificate'


def leaf_certificate(path, directory, name):
    prefix = pathlib.Path(directory) / name
    widget_helper_identity.codesign([
        '--display',
        '--extract-certificates=' + str(prefix),
        str(path),
    ])
    leaf = pathlib.Path(str(prefix) + '0')
    if not leaf.is_file():
        raise RuntimeError(str(path) + ' has no signing certificate')
    return leaf.read_bytes()


def check_cdhash(helper, identity, app):
    if identity.identifier is None:
        raise RuntimeError('the build identity has no identifier')
    expected = identity.entitlements if identity.entitlements is not None else {}
    kind = 'unsigned' if app is None else signature_kind(app)
    if kind in ('unsigned', 'adhoc'):
        found = sorted(widget_helper_identity.cdhashes(
            helper,
            identity.identifier,
            expected,
            None))
        if found != expected_pairs(identity):
            raise RuntimeError(
                'the helper CDHash ' + str(found) + ' differs from the built '
                + str(expected_pairs(identity)) + ', a client that is '
                + ('unsigned' if kind == 'unsigned' else 'signed ad hoc')
                + ' refuses it: the helper was re-signed or changed after the build')
        return 'built CDHash', found
    found = []
    for arch in widget_helper_identity.architectures(helper):
        name = 'the ' + arch + ' slice'
        info = widget_helper_identity.display(helper, arch)
        if re.search(r'^Signature=adhoc$', info, re.MULTILINE):
            raise RuntimeError(
                name + ' is signed ad hoc inside a client signed with a certificate')
        widget_helper_identity.find(
            '^Identifier=(' + re.escape(identity.identifier) + ')$',
            info,
            name + ' has no identifier ' + identity.identifier)
        widget_helper_identity.check_slice(helper, arch, info, expected, None)
        found.append((arch, widget_helper_identity.find(
            r'^CDHash=([0-9a-f]{40})$',
            info,
            name + ' has no CDHash')))
    widget_helper_identity.codesign(
        ['--verify', '--all-architectures', '--strict', str(helper)])
    with tempfile.TemporaryDirectory(prefix='widget-helper-certificates-') as directory:
        if leaf_certificate(helper, directory, 'helper') != leaf_certificate(app, directory, 'app'):
            raise RuntimeError(
                'the helper is signed with another leaf certificate than ' + str(app))
    return 'client leaf certificate', sorted(found)


def main():
    parser = argparse.ArgumentParser(
        description='Check a packaged widget helper against the identity its client was built with.')
    parser.add_argument(
        '--kind',
        choices=['cdhash', 'authenticode', 'sha256'],
        required=True)
    parser.add_argument('--helper', type=pathlib.Path)
    parser.add_argument('--app', type=pathlib.Path)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument('--header', type=pathlib.Path)
    source.add_argument('--build-dir', type=pathlib.Path)
    parser.add_argument('--config', default='Release')
    args = parser.parse_args()
    if args.app is not None and args.kind != 'cdhash':
        parser.error('--app applies to --kind cdhash only')
    helper = args.helper
    if helper is None:
        if args.app is None:
            parser.error('--helper is required without --app')
        helper = args.app / MAC_HELPER
    if helper.is_symlink() or not helper.is_file():
        raise RuntimeError(str(helper) + ' is not a regular file')
    header = args.header or find_header(args.build_dir, args.config)
    identity = parse_header(header.read_text())
    if args.kind == 'sha256':
        source, found = check_sha256(helper, identity)
    elif args.kind == 'authenticode':
        source, found = check_authenticode(helper, identity)
    else:
        source, found = check_cdhash(helper, identity, args.app)
    print('Widget helper identity checked: ' + str(helper) + ' matches the '
        + source + ' (' + ', '.join(arch + ' ' + digest for arch, digest in found)
        + ') from ' + str(header), flush=True)


if __name__ == '__main__':
    try:
        main()
    except (OSError, RuntimeError) as error:
        print('Widget helper identity check failed: ' + str(error), file=sys.stderr)
        sys.exit(1)
