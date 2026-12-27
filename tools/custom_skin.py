"""Native MPC skin for FLstoodio. Discrete menu overlays, labelled Q-Link banks,
touch cells, and dedicated playback LEDs; no embedded browser or fake controls."""
import sys,json
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
sys.path.insert(0,str(Path(sys.argv[1]).resolve()/"tools"))
import gen_ui as g
root=Path(__file__).resolve().parents[1]
out=root/"plugin/build/Jerzy - VST - Jerzy FLstoodio v0.13.0/Plugin Skins"
def get(o,k):return next(v for a,v in o if a==k)
def put(o,k,v):
    for i,(a,b) in enumerate(o):
        if a==k:o[i]=(a,v);return
    o.append((k,v))
def load(p):return json.loads(p.read_text(),object_pairs_hook=g.Obj)
t=load(out/"TUI.json");pd=get(t,"pageData");defs=get(get(pd,"componentDefinitions"),"localComponentDefinitions")
font="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def txt(d,xy,s,n,col="#e8f5fb",anchor="mm"):d.text(xy,s,font=ImageFont.truetype(font,n),fill=col,anchor=anchor)
def entry(name,kind,data,bounds,focus="No",p=None):
    if not isinstance(bounds,str):bounds=" ".join(map(str,bounds))
    return g.entry(name,kind,data,bounds,focus,"Show","Always",remap=[("Data",f"Parameter {p}")] if p is not None else [])
def val(bounds,n,p,align="horizontallyCentred verticallyCentred"):
    return entry("value","Label",g.label_data("Value","fff0f9fc",n,align),bounds,p=p)
def add(name,children,actions,ignore=False):
    defs.append(g.obj(("key",name),("value",g.component_definition(actions,children,"00000000",ignore_mouse=ignore))))
def box(d,x,y,w,h,fill="#183d48",line="#326273",r=8):
    d.rounded_rectangle((x+1,y+1,x+w-2,y+h-2),r,fill=fill,outline=line,width=2)
def button_asset(name,w,h,label,oncolor,offcolor="#253e4a"):
    for flag in [0,1]:
        im=Image.new("RGBA",(w,h));d=ImageDraw.Draw(im)
        box(d,0,0,w,h,oncolor if flag else offcolor,"#8accc9" if flag else "#3d6070",6)
        if label:txt(d,(w/2,h/2),label,20 if w>110 else 17)
        elif name=="step":d.rounded_rectangle((w//2-14,h//2-9,w//2+14,h//2+9),5,fill="#70ffad" if flag else "#476171")
        im.save(out/f"{name}-{flag}.png")
def button(name,bounds,p,label="",color="#16865e",group=1,index=1):
    x,y,w,h=bounds;button_asset(name,w,h,label,color)
    return entry(name,"Button",g.button_data(name+"-1.png",name+"-0.png",index,group),bounds,p=p)
def hit(name,bounds,p):
    return entry(name,"Button",g.button_data("transparent.png","transparent.png",1,1),bounds,p=p)
Image.new("RGBA",(8,8)).save(out/"transparent.png")
def led(bounds,p):
    w,h=bounds[2:]; name=f"led-{w}-{h}.png";im=Image.new("RGBA",(w,2*h));d=ImageDraw.Draw(im)
    d.rounded_rectangle((1,1,w-2,h-2),3,fill="#2a4350")
    d.rounded_rectangle((1,h+1,w-2,2*h-2),3,fill="#32a9ff")
    im.save(out/name)
    data=g.obj(("version",2),("imageType","FilmStrip"),("colour","0"),("image",name),("numFrames",2),("handleName","Data"))
    return entry("play LED","Image",data,bounds,p=p)
# Direct touch buttons, using the native Button component already used by the step grid.
targets=[5,7,8,9,10,11,12,340,341,14,16,17,18,19,20,21,22,24,25,26,4,32,33,273,281,282,36,28,345,346,347,348,350,351,352,353,356]
old_order=[13,9,5,1,14,10,6,2,15,11,7,3,16,12,8,4]
extra=[463,470,475,476,484,486,489,491]
field_q=[]
def field(d,c,label,p,x,y,w=182,h=72,q=None,menu=True):
    box(d,x,y,w,h,"#184856","#4a8594")
    txt(d,(x+8,y+12),((f"B{old_order.index(q)//4+1}K{old_order.index(q)%4+1} " if q else "")+label),16,"#a9d8d8","lm")
    bh=h-23
    if q:field_q.append((q,p,x,y,w,h))
    if p in targets or p in extra:
        i=targets.index(p)*2+357 if p in targets else extra.index(p)*2+542
        bw=min(52,max(37,(w-62)//2))
        c.append(button(f"minus-{bh}",(x+2,y+22,bw,bh),i,"−","#1378cc"))
        c.append(button(f"plus-{bh}",(x+w-bw-2,y+22,bw,bh),i+1,"+","#1378cc"))
        c.append(val((x+bw+3,y+22,w-2*bw-6,bh),18,p))
    else:c.append(val((x+3,y+22,w-6,bh),22,p))
def readout(d,c,label,p,x,y,w=220,h=55):
    box(d,x,y,w,h,"#123541","#356473")
    txt(d,(x+8,y+11),label,16,"#8bbcc6","lm");c.append(val((x+3,y+22,w-6,h-23),23,p))
def panel(title):
    im=Image.new("RGB",(1280,628),"#0d2937");d=ImageDraw.Draw(im)
    d.rectangle((0,0,1279,66),fill="#153b4a");txt(d,(18,24),title,25,"#7ce6ce","lm")
    return im,d
def head(d,c,mode):
    c.append(val((18,39,390,24),20,280,"left verticallyCentred"))
    c.append(button("enable",(654,9,142,48),1,"ENABLE","#16865e"))
    c.append(button("mode-pattern",(805,9,150,48),2,"PATTERN","#1378cc",3,0))
    c.append(button("mode-song",(962,9,150,48),2,"SONG","#b67d12",3,1))
    c.append(button("panic",(1119,9,140,48),3,"PANIC","#c73742"))
def finish(idx,im,children,qlinks,rects):
    name=f"fl-page-{idx}.png";im.save(out/name)
    tab=get(pd,"tabs")[idx];comp=get(tab,"componentDefinition")
    put(comp,"backgroundData",g.background_data("ff0d2937",name));put(comp,"componentsData",children);put(tab,"qlinkBoundsData",rects)
    # 1by4: explicit Row banking, logical slots 1..16 correspond to B1K1..B4K4.
    for q,p,*_ in field_q:assert qlinks.get(q)==p,(idx,q,p,qlinks)
    bounds=[]
    for bank in range(4):
        fields=[f[2:] for f in field_q if old_order.index(f[0])//4==bank]
        if fields:
            x=min(f[0] for f in fields);y=min(f[1] for f in fields);r=max(f[0]+f[2] for f in fields);b=max(f[1]+f[3] for f in fields);bounds.append(f"{x} {y} {r-x} {b-y}")
        else:bounds.append("0 0 1 1")
    put(tab,"qlinkBoundsData",bounds)
    maps.append({"Tab":idx+1,"SubTab":1,"Bank Direction":"Row","Q-Links":{f"Q-Link {i+1}":qlinks.get(slot,-1) for i,slot in enumerate(old_order)}})
    field_q.clear()
maps=[]
# Enumerators are shared with C++, avoiding hand-maintained numeric indices.
import re
symbols={};last=-1
body=(root/'plugin/src/studio_params.hpp').read_text().split('enum P {',1)[1].split('};',1)[0]
for token in body.replace('\n','').split(','):
    if not token.strip():continue
    parts=token.strip().split('=');name=parts[0];last=eval(parts[1],{},symbols) if len(parts)>1 else last+1;symbols[name]=last
globals().update(symbols)
# Conditional children use the documented bounds invalidating handle.
def visible(e,choice):
    b=get(e,'bounds');put(b,'version',2);put(b,'showWhenDataModelInvalid','Hide');put(b,'additionalInvalidatingHandles',[f'IndexedEnabling/{choice}/2/Parameter {RackZoom}']);return e
# Add exact +/- controls for new fields to the shared field builder.
newtargets=[RackBase,RackRow,PianoBase,RackZoom,RowPitch,RackEdit]
basefield=field
def field(d,c,label,p,x,y,w=300,h=76,q=None,menu=True):
    if p not in newtargets:return basefield(d,c,label,p,x,y,w,h,q,menu)
    box(d,x,y,w,h,'#184856','#4a8594');txt(d,(x+8,y+12),(f'B{old_order.index(q)//4+1}K{old_order.index(q)%4+1} ' if q else '')+label,16,'#a9d8d8','lm')
    if q:field_q.append((q,p,x,y,w,h))
    k=RackAdjust+newtargets.index(p)*2
    c.append(button('rack-minus',(x+2,y+24,52,h-26),k,'−','#1378cc'));c.append(button('rack-plus',(x+w-54,y+24,52,h-26),k+1,'+','#1378cc'));c.append(val((x+57,y+24,w-114,h-26),22,p))
# Four visible note lanes, 32 steps; optional 16-step enlarged view.
im,d=panel('CHANNEL RACK / MIDI');c=[];head(d,c,0)
qs={13:StepSelect,9:StepPort,5:StepChannel,1:StepVel,14:Grid,10:StepLength,6:StepSwing,2:RackBase}
for j,(lab,p,q) in enumerate([('Pattern',StepSelect,13),('MIDI port',StepPort,9),('Channel',StepChannel,5),('Note velocity',StepVel,1)]):field(d,c,lab,p,18+j*310,72,304,76,q)
readout(d,c,'TARGET / MANUAL NAME',PatternTarget,18,151,404,58)
c.append(button('rack-add',(430,155,192,50),StepAdd,'+ PATTERN','#aa7818'))
c.append(button('rack-select',(630,155,195,50),RackEdit,'SELECT NOTE','#1378cc'))
c.append(button('rack-zoom',(833,155,194,50),RackZoom,'16 STEPS','#1378cc'))
c.append(button('rack-pads',(1035,155,220,50),PadEdit,'PADS SELECT','#16865e'))
for row in range(4):
 y=225+row*65
 c.append(button('rack-row',(18,y,204,60),RackHit+row,'','#1378cc'))
 c.append(val((22,y,196,60),23,RackNote+row));c.append(hit('row-hit',(18,y,204,60),RackHit+row))
 for zoom,cols in [(0,32),(1,16)]:
  w=1024//cols
  strip=Image.new('RGBA',(w,60*4));draw=ImageDraw.Draw(strip)
  for frame,color in enumerate(['#244650','#1b966d','#1268d2','#dfb432']):box(draw,0,frame*60,w,60,color,'#6bafbc',5)
  name=f'rack-{cols}.png';strip.save(out/name)
  data=g.obj(('version',2),('imageType','FilmStrip'),('colour','0'),('image',name),('numFrames',4),('handleName','Data'))
  for col in range(cols):
   x=232+col*w;k=row*32+col
   c.append(visible(entry('rack state','Image',data,(x,y,w,60),p=RackVisual+k),zoom))
   c.append(visible(hit('rack touch',(x,y,w,60),RackTouch+k),zoom))
for j,(lab,p,q) in enumerate([('Grid',Grid,14),('Length / grid steps',StepLength,10),('Pattern swing %',StepSwing,6),('First row note',RackBase,2)]):field(d,c,lab,p,18+j*310,488,304,76,q)
c.append(button('rp',(18,573,112,48),StepPrev,'< TIME','#1378cc'));readout(d,c,'PAGE',StepPage,136,570,112,54);c.append(button('rn',(254,573,112,48),StepNext,'TIME >','#1378cc'))
c.append(button('row-up',(374,573,130,48),RowPrev,'ROWS −','#1378cc'));c.append(button('row-down',(512,573,130,48),RowNext,'ROWS +','#1378cc'))
readout(d,c,'SELECTED NOTE',PianoFocusView,650,570,234,54);readout(d,c,'PATTERN STEPS',LengthView,892,570,180,54)
c.append(button('lenmore',(1080,573,175,48),LengthBankUp,'+128 STEPS','#1378cc'))
finish(0,im,c,qs,[])
# Song: four 72px rows; whole clips rendered as connected bands.
im,d=panel('SONG / MIDI ARRANGER');c=[];head(d,c,1)
qs={13:SongSelect,9:SongPort,5:SongGrid,1:TrackMidi,14:TrackAlias}
for j,(lab,p,q) in enumerate([('Place pattern',SongSelect,13),('Track bank',SongPort,9),('Snap',SongGrid,5),('Selected track MIDI',TrackMidi,1)]):field(d,c,lab,p,18+j*310,72,304,76,q)
c.append(button('sp',(18,155,88,48),SongPrev,'<','#1378cc'));readout(d,c,'TIMELINE',SongPage,114,151,304,57);c.append(button('sn',(426,155,88,48),SongNext,'>','#1378cc'))
c.append(button('zout',(522,155,70,48),ZoomMinus,'−','#1378cc'));readout(d,c,'ZOOM',SongZoom,600,151,130,57);c.append(button('zin',(738,155,70,48),ZoomPlus,'+','#1378cc'))
c.append(button('append',(816,155,174,48),AppendClip,'APPEND','#16865e'));c.append(button('loop',(998,155,128,48),SongLoop,'LOOP','#aa7818'));c.append(button('song-mute',(1134,155,122,48),TrackMute,'MUTE','#c73742'))
w,h=128,68;strip=Image.new('RGBA',(w,h*101));ds=ImageDraw.Draw(strip);shapes=[(a,b) for a in range(4) for b in range(a+1,5)]
for frame in range(1,21):
 a,b=shapes[(frame-1)%10];y=frame*h;ds.rectangle((a*w//4,y+2,b*w//4-1,y+h-3),fill='#258e8b' if frame>10 else '#245e9e');ds.line((a*w//4,y+2,b*w//4-1,y+2),fill='#7af2c1',width=3)
strip.save(out/'clips013.png');data=g.obj(('version',2),('imageType','FilmStrip'),('colour','0'),('image','clips013.png'),('numFrames',101),('handleName','Data'))
for col in range(8):c.append(led((234+col*128,213,124,8),SongLED+col))
for row in range(4):
 y=225+row*70;c.append(button('song-row',(18,y,204,68),TrackSelectBase+row,'','#16865e'));c.append(val((20,y,200,68),21,RouteLabel+row));c.append(hit('song-row-hit',(18,y,204,68),TrackSelectBase+row))
 for col in range(8):
  x=232+col*128;p=SongCell+row*8+col;d.rectangle((x,y,x+127,y+67),fill='#112e3c',outline='#326273');c.append(entry('clip','Image',data,(x,y,128,68),p=SongVisual+row*16+col));c.append(val((x,y,128,68),24,p));c.append(hit('clip-hit',(x,y,128,68),p))
for j,(lab,p) in enumerate([('DELETE',DeleteClip),('COPY',DuplicateClip),('MOVE <',MoveBack),('MOVE >',MoveForward),('TRIM',TrimRight),('EXTEND',ExtendRight)]):c.append(button('act'+str(p),(18+j*207,512,200,50),p,lab,'#c73742' if j==0 else '#1378cc'))
field(d,c,'Selected track name',TrackAlias,18,568,304,58,14);readout(d,c,'CLIP / POSITION / TICKS',ClipInfo,330,568,588,58);readout(d,c,'STATUS',Feedback,926,568,330,58)
finish(1,im,c,qs,[])
# Eight pitch rows with 44px keys, horizontal time and continuous MIDI note range.
im,d=panel('PIANO ROLL / SHARED PATTERN');c=[];head(d,c,0)
qs={13:PianoSelect,9:PianoBase,5:Duration,1:PianoVel,14:Grid,10:PianoBars}
for j,(lab,p,q) in enumerate([('Pattern',PianoSelect,13),('Lowest note',PianoBase,9),('New note / grid cells',Duration,5),('Selected note velocity',PianoVel,1)]):field(d,c,lab,p,18+j*310,72,304,76,q)
c.append(button('pselect',(18,156,200,50),PianoEdit,'SELECT NOTE','#1378cc'));c.append(button('pp',(226,156,130,50),PianoPrev,'< TIME','#1378cc'));readout(d,c,'TIME',PianoPage,364,151,220,60);c.append(button('pn',(592,156,130,50),PianoNext,'TIME >','#1378cc'));readout(d,c,'NOTE',PianoFocusView,730,151,260,60);readout(d,c,'TARGET',PatternTarget,998,151,258,60)
for col in range(8):c.append(led((136+col*140,216,134,8),PianoLED+col))
for row in range(8):
 y=229+row*40;box(d,18,y,110,38,'#295663');c.append(val((18,y,110,38),20,StepPitch+row))
 for col in range(8):c.append(button('piano-note',(134+col*140,y,138,38),PianoCell+row*8+col,'','#16865e'))
field(d,c,'Grid',Grid,18,555,304,70,14);field(d,c,'Length / grid steps',PianoBars,330,555,304,70,10);readout(d,c,'TOTAL STEPS',LengthView,642,555,240,70);c.append(button('plminus',(890,564,175,52),LengthBankDown,'−128 STEPS','#1378cc'));c.append(button('plplus',(1073,564,182,52),LengthBankUp,'+128 STEPS','#1378cc'))
finish(2,im,c,qs,[])
# Settings retains useful MIDI diagnostics and song bounds; no audio controls.
im,d=panel('SETTINGS / MIDI');c=[];head(d,c,0)
qs={13:SongLengthFine,9:LoopStartFine,5:LoopEndFine,1:NameAlias}
for j,(lab,p,q) in enumerate([('Song length / snap cells',SongLengthFine,13),('Loop start / snap cells',LoopStartFine,9),('Loop end / snap cells',LoopEndFine,5),('Route alias',NameAlias,1)]):field(d,c,lab,p,18+j*310,72,304,76,q)
for j,(lab,p) in enumerate([('MANUAL END',SongManual),('LOOP SONG',SongLoop),('LOAD NAMES',LoadNames),('TEST MIDI',TestNote)]):c.append(button('set'+str(p),(18+j*310,160,304,58),p,lab,'#1378cc'))
readout(d,c,'AUTO / MANUAL SONG STEPS',SongLengthRead,18,230,304,70);readout(d,c,'LOOP START',LoopStartRead,330,230,304,70);readout(d,c,'LOOP END',LoopEndRead,642,230,304,70);readout(d,c,'NAME EDITED FOR',NameRoute,954,230,302,70)
# Same +/- controls as pattern fields; target route follows current pattern.
for j,(lab,p) in enumerate([('END +128',SongLenUp),('START +128',LoopStartUp),('LOOP +128',LoopEndUp),('LIVE THRU',Live)]):c.append(button('ext'+str(p),(18+j*310,309,304,54),p,lab,'#1378cc'))
c.append(button('song-export',(18,376,405,62),SaveSong,'EXPORT WHOLE SONG .MID','#16865e'));c.append(button('pattern-export',(431,376,405,62),Save,'EXPORT PATTERN','#16865e'));readout(d,c,'EXPORT STATUS',ExportStatusParam,844,371,412,72)
for j,(lab,p) in enumerate([('MIDI SERVICE',Ready),('HOST CLOCK',HostStatus),('A RECEIVERS',SubA),('B RECEIVERS',SubB)]):readout(d,c,lab,p,18+j*310,456,304,70)
readout(d,c,'NOTES SENT',Sent,18,536,304,70);readout(d,c,'SEND ERRORS',SendErrors,330,536,304,70);readout(d,c,'SONG TITLE',SongTitle,642,536,614,70)
finish(3,im,c,qs,[])
# Every mapped discrete parameter gets an exact choice count.
rep={}
def choices(p,labels):rep[p]=list(map(str,labels))
for p in (StepSelect,PianoSelect,SongSelect,ExportSelect):choices(p,[f'P{i}' for i in range(1,129)])
for p in (StepPort,PianoPort,LivePort):choices(p,['Jerzy A','Jerzy B'])
for p in (StepChannel,PianoChannel,LiveChannel):choices(p,range(1,17))
for p in (StepVel,PianoVel,DefaultVel):choices(p,range(1,128))
for p in (StepLength,PianoBars,SongLengthFine,LoopStartFine,LoopEndFine):choices(p,range(1,129))
choices(StepSwing,range(51));choices(Grid,['1/4','1/8','1/16','1/32','1/4T','1/8T','1/16T','1/32T']);choices(SongGrid,['Bar']+rep[Grid]);choices(SongZoom,rep[SongGrid]);choices(Duration,range(1,17));choices(SongPort,[f'{i*4+1}-{i*4+4}' for i in range(8)]);choices(TrackMidi,[f"{'B' if r>=16 else 'A'}:{r%16+1}" for r in range(32)]);choices(Mode,['Pattern','Song','Pattern'])
choices(NameAlias,['A/B channel','Kick','Snare','Hi-hat','Drums','Percussion','Bass','Sub Bass','Piano','Keys','Organ','Synth','Lead','Pad','Strings','Guitar','Acoustic','Brass','Vocal','FX','Sampler','DrumSynth','Hype','TubeSynth']);choices(TrackAlias,rep[NameAlias])
for p,n in [(RackBase,125),(PianoBase,121),(RowPitch,128)]:choices(p,[f'{["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"][i%12]}{i//12-1} / {i}' for i in range(n)])
choices(RackRow,range(1,5))
choices(RackZoom,['32','16'])
put(pd,'replacementStrings',[g.obj(('key',f'Parameter {p}'),('value',v)) for p,v in rep.items()])
put(pd,'tabs',get(pd,'tabs')[:4])
(out/'TUI.json').write_text(g.dump_json(t)+'\n')
q={'version':4,'info':{'version':1,'type':'CompleteDescription'},'Screen Mode Q-Links':{'version':4,'map':maps},'Program Mode Q-Links':maps[0]['Q-Links']}
for name in ['Q-Links.json','Q-Links - 1by4.json']:(out/name).write_text(json.dumps(q,indent=2)+'\n')
for name in g.referenced_images(t,set()):assert (out/name).is_file(),name
print('Four MIDI pages, rack 32/16, four large song rows, explicit Q-Link map verified')
