"""Recover Unity original paths without Unity or executing package scripts. Assets stay local."""
import argparse
import collections
import gzip
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import tarfile
import tempfile


def safe_path(raw):
    # This archive has a literal newline + 00 trailer. Accept only that observed metadata trailer.
    lines = raw.decode('utf-8-sig').splitlines()
    if len(lines) > 2 or (len(lines) == 2 and lines[1] not in ('00', '')):
        raise ValueError('Unexpected pathname trailer')
    value = lines[0] if lines else ''
    path = PurePosixPath(value)
    if (not value or '\\' in value or ':' in value or path.is_absolute()
            or '..' in path.parts or '.' in value.split('/') or path.parts[0] != 'Assets'
            or any(part.endswith(('.', ' ')) or not part or
                   re.fullmatch(r'(?i)(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(?:\..*)?', part)
                   for part in value.split('/'))):
        raise ValueError('Unsafe package path')
    return path


def target_inside(root, relative):
    target = root.joinpath(*relative.parts)
    if not target.resolve().is_relative_to(root.resolve()):
        raise ValueError('Destination escape')
    return target


def put(root, relative, data):
    target = target_inside(root, relative)
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.exists():
        if target.read_bytes() != data:
            raise ValueError('Refusing to overwrite existing local file: ' + str(relative))
    else:
        with target.open('xb') as stream:
            stream.write(data)


def extract(package, destination):
    destination = destination.resolve()
    workspace = Path(__file__).resolve().parents[2]
    allowed = (workspace / 'docs/maps/_ThirdParty').resolve()
    if not destination.is_relative_to(allowed) or destination == allowed:
        raise ValueError('Destination must be a dedicated folder inside docs/maps/_ThirdParty')
    destination.mkdir(parents=True, exist_ok=True)
    # Cache the bounded gzip payload once: random metadata seeks on gzip otherwise decompress it hundreds of times.
    with tempfile.TemporaryFile(dir=destination) as cache:
        with gzip.open(package, 'rb') as compressed:
            expanded = 0
            while chunk := compressed.read(1024 * 1024):
                expanded += len(chunk)
                if expanded > 2_000_000_000:
                    raise ValueError('Expanded archive exceeds extraction limit')
                cache.write(chunk)
        cache.seek(0)
        return extract_cached(package, destination, cache)


def extract_cached(package, destination, cache):
    rows, used = [], set()
    with tarfile.open(fileobj=cache, mode='r:') as archive:
        members = {}
        total = 0
        for member in archive.getmembers():
            if not member.isdir() and not member.isfile():
                raise ValueError('Links/devices are not accepted')
            if not (re.fullmatch(r'[0-9a-f]{32}(?:/(?:asset|asset.meta|pathname|preview.png))?', member.name)
                    or member.name in ('packagemanagermanifest', 'packagemanagermanifest/asset',
                                           'packagemanagermanifest/pathname', '.icon.png')):
                raise ValueError('Unexpected archive member')
            if member.name in members:
                raise ValueError('Duplicate archive member')
            total += member.size
            if total > 2_000_000_000 or member.size > 500_000_000:
                raise ValueError('Archive exceeds local extraction limits')
            members[member.name] = member
        for name, member in members.items():
            if not re.fullmatch(r'[0-9a-f]{32}/pathname', name):
                continue
            relative = safe_path(archive.extractfile(member).read())
            key = str(relative).casefold()
            if key in used:
                raise ValueError('Duplicate original path')
            used.add(key)
            guid = name.split('/')[0]
            meta_member = members.get(guid + '/asset.meta')
            meta = archive.extractfile(meta_member).read() if meta_member else b''
            folder = b'folderAsset: yes' in meta
            asset_member = members.get(guid + '/asset')
            data = archive.extractfile(asset_member).read() if asset_member else None
            if folder:
                target_inside(destination, relative).mkdir(parents=True, exist_ok=True)
            elif data is not None:
                put(destination, relative, data)
            else:
                raise ValueError('Asset payload missing')
            if meta:
                put(destination, PurePosixPath(str(relative) + '.meta'), meta)
            rows.append({'guid': guid, 'path': str(relative), 'folder': folder,
                         'bytes': len(data or b''), 'sha256': hashlib.sha256(data or b'').hexdigest()})
    manifest = {'package_sha256': hashlib.sha256(package.read_bytes()).hexdigest(),
                'source': package.name, 'scope': 'third party local only; scripts preserved but never executed',
                'entries': rows, 'counts': dict(collections.Counter(
                    Path(row['path']).suffix.lower() for row in rows if not row['folder']))}
    put(destination, PurePosixPath('inventory.json'), json.dumps(manifest, ensure_ascii=False, indent=2).encode())
    return manifest


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('package', type=Path)
    parser.add_argument('destination', type=Path)
    args = parser.parse_args()
    report = extract(args.package, args.destination)
    print(json.dumps({'entries': len(report['entries']), 'counts': report['counts'],
                      'package_sha256': report['package_sha256']}, indent=2))
