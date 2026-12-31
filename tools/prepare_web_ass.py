"""Build a separate offline web directory with optional styled ASS support."""
import argparse
import hashlib
from pathlib import Path
import shutil
import tarfile


ARCHIVE_SHA256 = '79129acd3465ca50413903c7e04efdc6b0c503bfdad25af3c5fd8146e432791f'
ASSETS = ('COPYRIGHT', 'subtitles-octopus.js', 'subtitles-octopus-worker.js',
          'subtitles-octopus-worker.wasm')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('package', type=Path, help='libass-wasm-4.1.0.tgz from npm')
    parser.add_argument('font', type=Path, help='licensed OpenType fallback font')
    parser.add_argument('font_license', type=Path)
    parser.add_argument('out', type=Path, help='new output directory outside the source tree')
    args = parser.parse_args()
    source = Path(__file__).resolve().parents[1] / 'web'
    if args.out.resolve().is_relative_to(source.parent):
        parser.error('choose a directory outside the repository')
    if hashlib.sha256(args.package.read_bytes()).hexdigest() != ARCHIVE_SHA256:
        parser.error('unexpected libass-wasm archive')
    marker = '<!-- Optional ASS renderer -->'
    entry = (source / 'index.html').read_text('utf-8')
    if entry.count(marker) != 1:
        parser.error('unexpected web entry')
    args.out.mkdir()
    for name in ('islands', 'css', 'js'):
        shutil.copytree(source / name, args.out / name)
    for name in ('classic.html', 'kikoplay.svg'):
        shutil.copyfile(source / name, args.out / name)
    lib = args.out / 'js' / 'lan-lib'
    lib.mkdir()
    with tarfile.open(args.package, 'r:gz') as archive:
        for name in (*ASSETS, 'LICENSE'):
            prefix = 'package/' if name == 'LICENSE' else 'package/dist/js/'
            with archive.extractfile(prefix + name) as asset:
                (lib / name).write_bytes(asset.read())
    shutil.copyfile(args.font, lib / 'han.otf')
    shutil.copyfile(args.font_license, lib / 'FONT-LICENSE.txt')
    script = '<script src="js/lan-lib/subtitles-octopus.js"></script>'
    (args.out / 'index.html').write_text(entry.replace(marker, script), 'utf-8')


if __name__ == '__main__':
    main()
