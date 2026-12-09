"""Security checks for local package extraction; no vendor payload required."""
import io
from pathlib import Path, PurePosixPath
import tarfile
import tempfile
import unittest

import unitypackage_extract as subject


class ExtractionSafety(unittest.TestCase):
    def test_original_path_and_observed_trailer(self):
        self.assertEqual(str(subject.safe_path(b'Assets/Example/head.fbx\n00')), 'Assets/Example/head.fbx')

    def test_reject_traversal_absolute_and_windows_special_paths(self):
        for value in ('../outside', '/Assets/x', 'Assets/../x', 'Assets/C:/x',
                      'Assets\\x', 'Assets/./x', 'Assets//x', 'Assets/CON.fbx',
                      'Assets/LPT1', 'Assets/space ', 'Assets/dot.', 'Assets/x\nBAD'):
            with self.subTest(path=value), self.assertRaises(ValueError):
                subject.safe_path(value.encode())

    def test_existing_payload_is_preserved(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = PurePosixPath('Assets/body.fbx')
            subject.put(root, path, b'original')
            subject.put(root, path, b'original')
            with self.assertRaises(ValueError):
                subject.put(root, path, b'different')
            self.assertEqual((root / str(path)).read_bytes(), b'original')

    def test_resolved_destination_escape(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaises(ValueError):
                subject.target_inside(Path(directory), PurePosixPath('../outside'))

    def test_destination_cannot_be_project_or_shared_root(self):
        root = Path(subject.__file__).resolve().parents[2]
        for destination in (root, root / 'docs/maps/_ThirdParty'):
            with self.assertRaises(ValueError):
                subject.extract(root / 'missing.unitypackage', destination)

    def test_archive_rejects_links(self):
        self.check_bad_archive([('a' * 32 + '/asset', tarfile.SYMTYPE)])

    def test_archive_rejects_unknown_and_duplicate_members(self):
        self.check_bad_archive([('../escape', tarfile.REGTYPE)])
        self.check_bad_archive([('a' * 32 + '/pathname', tarfile.REGTYPE)] * 2)

    def check_bad_archive(self, members):
        cache = io.BytesIO()
        with tarfile.open(fileobj=cache, mode='w') as archive:
            for name, kind in members:
                entry = tarfile.TarInfo(name)
                entry.type = kind
                archive.addfile(entry, io.BytesIO())
        cache.seek(0)
        with tempfile.TemporaryDirectory() as directory, self.assertRaises(ValueError):
            subject.extract_cached(Path('unused'), Path(directory), cache)


if __name__ == '__main__':
    unittest.main()
