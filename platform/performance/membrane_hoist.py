#!/usr/bin/env python3
"""Stage exact M2 render-only experiment; never edits consumer checkout."""
import hashlib
from pathlib import Path
import sys

PIN = '732573d2647a70490774c24654a9291c5b48e7be'
BLOBS = {'core.hpp':'05d7e1a33f26cdadbb88d6beb9b289a180649ab8',
         'board.hpp':'8d75683587a4790ea94e9c9621596289aa056885',
         'board_test.cpp':'4ca99f015595d95f522ff691623243ab4aacaca0'}
OLD = '  for(int y=0;y<25;++y)for(int x=0;x<40;++x){float h=0;for(int i=0;i<modes;++i)h+=s.displacement[i]*bx[x][i/4]*by[y][i%4];field_[y*40+x]=int8_t(std::clamp(h*100.f,-127.f,127.f));}'
NEW = '''  for(int x=0;x<40;++x){
   std::array<float,modes> weighted{};
   for(int i=0;i<modes;++i)weighted[i]=s.displacement[i]*bx[x][i/4];
   for(int y=0;y<25;++y){float h=0;for(int i=0;i<modes;++i)h+=weighted[i]*by[y][i%4];field_[y*40+x]=int8_t(std::clamp(h*100.f,-127.f,127.f));}
  }'''

def blob(b):
    return hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()

def stage(src, dst):
    files = {name:(src/name).read_bytes() for name in BLOBS}
    for name,b in files.items():
        if blob(b)!=BLOBS[name]:
            raise ValueError('wrong blob: '+name)
    core=files['core.hpp'].decode()
    if core.count(OLD)!=1 or core.count('namespace membrane {')!=1:
        raise ValueError('unexpected source anchor')
    dst.mkdir(parents=True,exist_ok=False)
    for name,b in files.items():
        (dst/name).write_bytes(b)
    candidate=core.replace(OLD,NEW)
    (dst/'candidate.hpp').write_text(candidate.replace('namespace membrane {','namespace candidate {'),encoding='utf-8',newline='\n')
    (dst/'candidate').mkdir()
    (dst/'candidate'/'core.hpp').write_text(candidate,encoding='utf-8',newline='\n')
    for name in ('board.hpp','board_test.cpp'):
        (dst/'candidate'/name).write_bytes(files[name])

if __name__=='__main__':
    stage(Path(sys.argv[1]),Path(sys.argv[2]))
