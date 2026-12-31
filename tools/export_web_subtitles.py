"""Export explicitly selected local subtitle tracks and playback preferences to a new directory."""
import argparse
import configparser
import hashlib
import json
from pathlib import Path
import re
import subprocess

LIMIT = 16 * 1024 * 1024


def settings(path):
    cfg = configparser.ConfigParser(interpolation=None, strict=False)
    cfg.read_string(path.read_text('utf-8-sig'))
    play = cfg['Play']
    result = {}
    for field, key, lo, hi in [('opacity','DanmuAlpha',0,100), ('size','DanmuFontSize',12,56),
                               ('speed','DanmuSpeed',20,800), ('stroke','DanmuStroke',0,100)]:
        v = play.get(key,'')
        if re.fullmatch(r'\d{1,3}',v) and lo <= int(v) <= hi:
            result[field] = int(v)
    for field,key in [('hide','HideDanmu'),('bold','DanmuBold'),('glow','DanmuGlow'),
                      ('protect','BottomSubProtect'),('noBottom','HideBottom'),('noTop','HideTop')]:
        if play.get(key,'').lower() in ('true','false','0','1'):
            result[field] = play.getboolean(key)
    font = play.get('DanmuFont','')
    if re.fullmatch(r'[\w -]{1,48}',font):
        result['font'] = font
    return result


def run(cmd, timeout):
    return subprocess.run(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                          check=True, timeout=timeout, creationflags=getattr(subprocess,'BELOW_NORMAL_PRIORITY_CLASS',0)).stdout


def extract(path, out):
    # Only local containers; no network protocols or filenames supplied by track metadata.
    source = ['-v','error','-protocol_whitelist','file','-format_whitelist','matroska,webm,mov,mp4,m4a,3gp,3g2,mj2,avi,mpegts','-i',str(path)]
    streams = json.loads(run(['ffprobe',*source,'-select_streams','s','-show_entries',
        'stream=index,codec_name:stream_tags=title,language:stream_disposition=default,forced','-of','json'],30))['streams']
    if len(streams)>64:
        raise ValueError('Too many subtitle tracks')
    tracks = []
    outputs = []
    for s in streams:
        n = int(s['index'])
        tags,flags = s.get('tags',{}),s.get('disposition',{})
        codec = s.get('codec_name','unknown')
        lang = tags.get('language','und')
        title = tags.get('title','').strip()
        if not re.fullmatch('[a-zA-Z0-9-]{1,16}',lang): lang = 'und'
        if re.search(r'[/\\:\x00-\x1f]',title): title = ''
        track = dict(id=n, lang=lang,title=title[:72],codec=codec,default=bool(flags.get('default')),forced=bool(flags.get('forced')))
        tracks.append(track)
        if codec not in ('ass','ssa','subrip','srt','mov_text','webvtt','text'):
            continue
        kind = 'ass' if codec in ('ass','ssa') else 'srt'
        track['type'] = kind
        outputs += ['-map',f'0:{n}','-c:s','copy' if codec in ('ass','subrip') else kind,
                    '-map_metadata','-1','-f',kind,str(out/f'{n}.txt')]
    if outputs:
        run(['ffmpeg','-nostdin','-n',*source,*outputs],600)
    for t in tracks:
        if 'type' not in t: continue
        file = out / (str(t['id'])+'.txt')
        if file.stat().st_size > LIMIT: raise ValueError('Subtitle too large')
        data = file.read_bytes()
        if (b'Dialogue:' if t['type']=='ass' else b'-->') not in data:
            file.unlink()
            del t['type']
    write(out/'tracks.json', tracks)
    return tracks


def write(p, data):
    p.write_text(json.dumps(data,ensure_ascii=False,separators=(',',':')),encoding='utf-8')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('out', type=Path, help='new, private staging directory')
    parser.add_argument('--settings', type=Path, help='optional KikoPlay settings.ini')
    parser.add_argument('media', type=Path, nargs='*', help='absolute paths as stored in the KikoPlay playlist')
    args = parser.parse_args()
    if not args.media and not args.settings:
        parser.error('select media and/or settings')
    args.out.mkdir()
    if args.settings:
        write(args.out / 'profile.json', settings(args.settings))
    for path in args.media:
        if not path.is_absolute() or path.drive.startswith(chr(92) * 2) or not path.is_file():
            parser.error('only absolute local file paths are supported')
        # Match KikoPlay pathHash; this is a lookup key, not access control.
        key = hashlib.md5(path.as_posix().encode('utf-8')).hexdigest()
        dest = args.out / key
        dest.mkdir()
        tracks = extract(path, dest)
        print(key, sum('type' in t for t in tracks), 'usable tracks')


if __name__ == '__main__':
    main()
