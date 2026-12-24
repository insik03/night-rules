"""Offline verification of a staged Windows game and its freshly extracted Content/Data folder.

Pass the Windows folder and the directory produced by UnrealPak -Extract -Filter=*Content/Data/*.
Does not run the game. The UFS manifest checks inclusion, not playback or decoding.
"""
import argparse
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / 'NightRulesPrototype'


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def identical(source, staged):
    def digest(file):
        with file.open('rb') as stream:
            return hashlib.file_digest(stream, 'sha256').digest()
    require(digest(source) == digest(staged), f'Stale or different file: {staged}')


def verify_speech(docs, manifest, entries):
    clips = set()
    spoken = 0
    for key, rows in manifest.items():
        lines = [s.strip() for s in docs[key].splitlines() if s.strip()][1:]
        require(lines == [r['subtitle'] for r in rows], f'Subtitle mismatch: {key}')
        for row in rows:
            clip = row['asset']
            if not clip:
                continue
            require(row['subtitle'].startswith(('“','‘')), f'Non-dialogue voice: {key}')
            require(key not in ('rules','note','roster','service_ledger','doyun_front','doyun_reverse'),
                    f'Reading a document should be silent: {key}')
            for ext in ('uasset', 'ubulk'):
                name = f'NightRulesPrototype/Content/Audio/Voice/Day1/{clip}.{ext}'
                require(name in entries, f'Missing {name}')
            spoken += 1
            clips.add(clip)
    for call in ('first_call', 'second_call', 'final_call'):
        require(any(r['asset'] for r in manifest[call]), f'Missing phone voice: {call}')
    return spoken, len(clips)


def verify(windows, extracted):
    content = PROJECT / 'Content'
    staged = windows / PROJECT.name
    data = extracted / PROJECT.name / 'Content/Data'
    require(not data.samefile(content/'Data'), 'Expected extracted game data, got source directory')
    exe = Path('Binaries/Win64/NightRulesPrototype.exe')
    require((windows/'NightRulesPrototype.exe').stat().st_size > 0, 'Empty launcher')
    identical(PROJECT/exe, staged/exe)
    identical(ROOT/'docs/first-play-ko.txt', windows/'처음 플레이 안내.txt')
    for f in (content/'Fonts').iterdir():
        if f.suffix in ('.ttf','.txt'):
            identical(f, staged/'Content/Fonts'/f.name)
    entries = {s.split('\t')[0].replace('\\','/') for s in
               (windows/'Manifest_UFSFiles_Win64.txt').read_text(encoding='utf-8-sig').splitlines()}
    for f in (content/'Data').iterdir():
        if f.is_file():
            require(f'NightRulesPrototype/Content/Data/{f.name}' in entries, f'Not staged: {f.name}')
            identical(f, data/f.name)
    require('NightRulesPrototype/Content/PrototypeAssets/M_ClueMetal_v1.uasset' in entries,
            'Missing material for final panels')
    for ext in ('.pak','.ucas','.utoc'):
        item = staged/'Content/Paks'/('NightRulesPrototype-Windows'+ext)
        require(item.stat().st_size > 0, f'Empty game container: {item}')
    def read(name):
        return json.loads((data/name).read_text(encoding='utf-8-sig'))
    docs = read('day1.json')['documents'] | read('endings.json')['documents']
    voices = read('voices.json')
    spoken, clips = verify_speech(docs, voices, entries)
    print(f'PACKAGE_OK {windows.parent.name}: binary, guide, fonts, data, panel material; '
          f'{len(voices)} subtitle sets, {spoken} voiced lines, {clips} unique clips in UFS manifest')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('windows', type=Path)
    parser.add_argument('extracted', type=Path)
    args = parser.parse_args()
    verify(args.windows, args.extracted)
