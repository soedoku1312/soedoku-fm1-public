#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Named, local project snapshots from full M-Flasher backups. Never writes hardware."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import sys

SIZE = 1024 * 1024

def verify(binary, metadata):
    data = binary.read_bytes()
    info = json.loads(metadata.read_text())
    if len(data) != SIZE or info.get('model') != 'FM-1':
        raise ValueError('Expected an FM-1 full 1 MiB backup.')
    if info.get('flash') not in ('0xB36014', '0x856014'):
        raise ValueError('Unrecognized flash ID.')
    digest = hashlib.sha256(data).hexdigest()
    if digest != str(info.get('sha256','')).lower():
        raise ValueError('Backup SHA-256 does not match M-Flasher metadata.')
    return digest

def archive(src, name, root):
    if not name or len(name)>80 or name in ('.','..') or any(c in name for c in '/\\\x00\n\r'):
        raise ValueError('Choose a simple project name (max. 80 characters).')
    meta=src.with_suffix('.json')
    digest=verify(src,meta)
    root.mkdir(parents=True,exist_ok=True)
    dest=root/name
    if dest.exists(): raise FileExistsError('Project exists; choose a different name.')
    # Never overwrite an existing project. Publish only verified copies.
    dest.mkdir(mode=0o700)
    try:
        shutil.copyfile(src,dest/'flash.bin')
        shutil.copyfile(meta,dest/'flash.json')
        if verify(dest/'flash.bin',dest/'flash.json') != digest:
            raise ValueError('Backup changed during copy.')
        (dest/'project.json').write_text(json.dumps({'name':name,'sha256':digest},indent=2)+'\n')
    except BaseException:
        shutil.rmtree(dest)
        raise
    return dest

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--root',type=Path,default=Path.home()/'Documents'/'SOEDOKU Projects')
    sub=p.add_subparsers(dest='command',required=True)
    a=sub.add_parser('save');a.add_argument('backup',type=Path);a.add_argument('name')
    sub.add_parser('list')
    a=sub.add_parser('verify');a.add_argument('name')
    args=p.parse_args()
    if args.command=='save': print('Verified local project:',archive(args.backup,args.name,args.root))
    elif args.command=='list':
        for path in sorted(args.root.glob('*/project.json')):
            print(path.parent.name)
    else:
        if Path(args.name).name!=args.name or args.name in ('.','..'): raise ValueError('Invalid project name')
        dest=args.root/args.name
        digest=verify(dest/'flash.bin',dest/'flash.json')
        if digest!=json.loads((dest/'project.json').read_text())['sha256']: raise ValueError('Project manifest mismatch.')
        print('Verified:',dest,'\nSHA-256:',digest)
        print('Full flash snapshot, NOT a standalone song file. Restore only on the matching original unit with the appropriate recovery procedure.')
if __name__=='__main__':
    try: main()
    except (OSError,ValueError,KeyError) as e:
        print('Error:',e,file=sys.stderr);sys.exit(1)
