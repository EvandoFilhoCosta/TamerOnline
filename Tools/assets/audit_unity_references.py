"""Inventory local textures and Unity GUID references as data, without running package scripts."""
import collections
import json
from pathlib import Path
import re
import struct

LOCAL = Path(__file__).resolve().parents[2] / 'docs/maps/_ThirdParty/ModularStylizedCharacter'
inventory = json.loads((LOCAL / 'inventory.json').read_text(encoding='utf-8'))
paths = {row['guid']: row['path'] for row in inventory['entries']}
textures, references, binary_assets = [], [], []
for row in inventory['entries']:
    path = LOCAL / row['path']
    if path.suffix.lower() == '.png' and not row['folder']:
        with path.open('rb') as stream:
            header = stream.read(24)
        if header[:8] != b'\x89PNG\r\n\x1a\n':
            raise ValueError('Unexpected PNG header: ' + row['path'])
        width, height = struct.unpack('>II', header[16:24])
        textures.append({'path': row['path'], 'width': width, 'height': height,
                         'over_2048_budget': max(width, height) > 2048})
    elif path.suffix.lower() in ('.mat', '.prefab', '.asset') and not row['folder']:
        payload = path.read_bytes()
        if not payload.startswith((b'%YAML', b'---', b'\xef\xbb\xbf%YAML')):
            binary_assets.append(row['path'])
            continue
        text = payload.decode('utf-8-sig')
        refs = sorted(set(re.findall(r'guid:\s*([0-9a-f]{32})', text)))
        hidden = re.findall(r'bodyParts:\s*([0-9a-f]+)', text)
        hidden_parts = []
        for value in hidden:
            if len(value) % 8:
                raise ValueError('Unexpected body-region serialization: ' + row['path'])
            data = bytes.fromhex(value)
            hidden_parts.extend(struct.unpack('<' + 'I' * (len(data) // 4), data))
        references.append({'path': row['path'], 'references': [
            {'guid': guid, 'path': paths.get(guid), 'scope': 'package' if guid in paths else 'external/builtin'}
            for guid in refs], 'hidden_body_region_ids': hidden_parts})
report = {'scope': 'read-only Unity data; no shader reconstruction or runtime validation',
          'textures': textures, 'references': references, 'binary_assets_not_decoded': binary_assets,
          'texture_sizes': dict(collections.Counter(f"{x['width']}x{x['height']}" for x in textures)),
          'over_2048_budget': sum(x['over_2048_budget'] for x in textures)}
(LOCAL / 'unity-reference-audit.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
print(json.dumps({'textures': len(textures), 'reference_files': len(references),
                  'texture_sizes': report['texture_sizes'], 'over_2048_budget': report['over_2048_budget'],
                  'binary_assets_not_decoded': len(binary_assets)}, indent=2))
