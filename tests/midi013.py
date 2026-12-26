# Independent SMF reader checks deltas, per-track EOT, note pairing and port metadata.
from pathlib import Path
b=Path('/tmp/fl013-test.mid').read_bytes();assert b[:14]==b'MThd\0\0\0\6\0\1\0\3\3\xc0'
i=14;tracks=[]
while i<len(b):
 assert b[i:i+4]==b'MTrk';n=int.from_bytes(b[i+4:i+8],'big');d=b[i+8:i+8+n];i+=8+n;j=0;t=0;notes={};ons=[];port=None
 def vl():
  global j
  v=0
  while True:
   x=d[j];j+=1;v=(v<<7)|(x&127)
   if x<128:return v
 while j<len(d):
  t+=vl();status=d[j];j+=1
  if status==255:
   typ=d[j];j+=1;ln=vl();value=d[j:j+ln];j+=ln
   if typ==0x21:port=value[0]
   if typ==0x2f:assert t==8960 and j==len(d)
  else:
   pitch,vel=d[j:j+2];j+=2
   if status&240==144:notes[pitch]=notes.get(pitch,0)+1;ons.append((t,pitch,vel))
   else:assert notes.get(pitch,0)>0;notes[pitch]-=1
 assert not any(notes.values());tracks.append((port,ons))
assert tracks[1][0]==0 and tracks[2][0]==1
assert len([x for x in tracks[1][1] if x[1]==36])==7
assert [x[0] for x in tracks[2][1]]==[1120*n for n in range(8)]
print('Independent SMF parser: exact lengths, 5/7 polymeter, ports, note offs PASS')
