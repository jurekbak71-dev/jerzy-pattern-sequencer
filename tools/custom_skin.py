"""Native MPC skin for FLstoodio. Discrete menu overlays, labelled Q-Link banks,
touch cells, and dedicated playback LEDs; no embedded browser or fake controls."""
import sys,json
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
sys.path.insert(0,str(Path(sys.argv[1]).resolve()/"tools"))
import gen_ui as g
root=Path(__file__).resolve().parents[1]
out=root/"plugin/build/Jerzy - VST - Jerzy FLstoodio v0.12.0/Plugin Skins"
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
# 32 large touch steps. The selected pattern has a single visible source.
im,d=panel("STEP SEQUENCER");c=[];head(d,c,0)
for i in range(32):
    x=18+(i%8)*105;y=145+(i//8)*96
    txt(d,(x+6,y-9),f"{i+1:02d}",16,"#9cc8d0","lm")
    c.append(led((x+38,y-17,60,10),292+i))
    c.append(button("step",(x,y,100,60),38+i,"","#16865e"))
    box(d,x,y+62,100,23,"#144963","#3198ff",4)
    c.append(val((x,y+61,53,24),17,70+i));c.append(val((x+54,y+61,46,24),17,510+i))
qs={13:5,9:7,5:8,1:11,14:340,10:341,6:10,2:9,15:20,11:12,7:463}
field(d,c,"Pattern",5,18,70,200,60,13)
c.append(button("addstep",(225,76,145,48),6,"+ PATTERN","#aa7818"))
readout(d,c,"SOURCE / SAMPLE",796,378,70,474,60)
c.append(button("step-midi",(860,76,178,48),347,"MIDI","#1378cc",3,0))
c.append(button("step-sampler",(1043,76,212,48),347,"SAMPLE","#16865e",3,1))
for lab,p,x,y,q in [("MIDI port",7,860,137,9),("Channel",8,1060,137,5),
                     ("Edit step",340,860,209,14),("Pitch",341,1060,209,10),
                     ("Velocity",10,860,281,6),("Swing",11,1060,281,1),
                     ("Grid",20,860,353,15),("Length",9,1060,353,2),
                     ("Chance",12,860,425,11),("New vel",463,1060,425,7)]:
    field(d,c,lab,p,x,y,195,68,q)
c.append(button("stepprev",(18,540,95,64),284,"< PAGE","#1378cc"))
readout(d,c,"Step page",270,118,540,165,64)
c.append(button("stepnext",(288,540,95,64),285,"PAGE >","#1378cc"))
readout(d,c,"Pattern steps",466,391,540,162,64)
c.append(button("length-bank-down",(558,540,90,64),464,"-128","#1378cc"))
c.append(button("length-bank-up",(653,540,90,64),465,"+128","#1378cc"))
c.append(button("stepmute",(748,540,104,64),13,"MUTE","#b93142"))
c.append(button("pads",(860,503,195,48),271,"PAD EDIT","#16865e"))
c.append(button("bank",(1060,503,195,48),272,"PADS 17-32","#1378cc"))
readout(d,c,"Select WAV in BROWSER",34,860,557,395,57)
finish(0,im,c,qs,[])
# Native linear timeline. Adjacent image slices join without tile borders;
# partial slices show the real clip boundaries at quarter-cell resolution.
im,d=panel("SONG / ARRANGER");c=[];head(d,c,1)
qs={13:24,9:25,5:345,1:486,14:489}
field(d,c,"Pattern",24,18,70,180,64,13)
field(d,c,"Tracks",25,203,70,165,64,9)
field(d,c,"Snap",345,373,70,163,64,5)
c.append(button("record-arm",(542,76,156,52),774,"● REC","#c73742"))
c.append(button("record-stop",(703,76,126,52),775,"■ STOP","#c73742"))
c.append(button("monitor",(834,76,158,52),776,"MONITOR","#16865e"))
readout(d,c,"Input / record",778,997,70,259,64)
c.append(button("songprev",(18,140,68,48),288,"<","#1378cc"))
readout(d,c,"Time",27,91,137,233,54)
c.append(button("songnext",(329,140,68,48),289,">","#1378cc"))
c.append(button("zoom-out",(402,140,62,48),572,"−","#1378cc"))
readout(d,c,"Zoom",558,469,137,99,54)
c.append(button("zoom-in",(573,140,62,48),573,"+","#1378cc"))
c.append(button("select-tool",(640,140,126,48),559,"SELECT","#1378cc",2,0))
c.append(button("draw-tool",(771,140,126,48),559,"INSERT","#16865e",2,1))
readout(d,c,"WAV source",570,902,137,248,54)
readout(d,c,"Input",777,1155,137,101,54)
# 8 large timeline touch targets; each has four fractional clip boundaries.
w,h=128,36
strip=Image.new("RGBA",(w,h*101));ds=ImageDraw.Draw(strip)
shapes=[(a,b) for a in range(4) for b in range(a+1,5)]
for frame in range(1,101):
    audio=frame>20;sel=(frame>60 if audio else frame>10)
    n=frame-(61 if sel else 21) if audio else frame-(11 if sel else 1)
    shape,peak=(n//4,n%4) if audio else (n,0)
    a,b=shapes[shape];x0=a*w//4;x1=b*w//4-1;y=frame*h
    base=("#147e82" if audio else "#215f9c") if not sel else ("#25a98f" if audio else "#287dc9")
    ds.rectangle((x0,y+1,x1,y+h-2),fill=base)
    ds.line((x0,y+1,x1,y+1),fill="#8fffe0" if sel else "#65b9c9",width=2)
    if a>0:ds.line((x0,y+1,x0,y+h-2),fill="#9fe7ed",width=2)
    if b<4:ds.line((x1,y+1,x1,y+h-2),fill="#9fe7ed",width=2)
    if audio:
        mid=y+h//2+3
        ds.line((x0,mid,x1,mid),fill="#c9f8d7")
        if peak:ds.rectangle((x0+1,mid-peak*3,max(x0+1,x1-1),mid+peak*3),fill="#9be9cb")
    else:
        ds.line((x0,y+h-5,x1,y+h-5),fill="#6ab8e8",width=2)
strip.save(out/"timeline-clips.png")
image_data=g.obj(("version",2),("imageType","FilmStrip"),("colour","0"),("image","timeline-clips.png"),("numFrames",101),("handleName","Data"))
txt(d,(18,205),"TRACK / ROUTE",16,"#a4c6cf","lm")
for col in range(8):
    x=232+col*w;txt(d,(x+w//2,205),str(col+1),16,"#b2d8e1");c.append(led((x+1,214,w-2,7),332+col))
for row in range(8):
    y=225+row*36
    c.append(button("track-row",(18,y,209,35),502+row,"","#166859"))
    c.append(val((21,y,203,35),18,262+row));c.append(hit("track-hit-"+str(row),(18,y,209,35),502+row))
    for col in range(8):
        x=232+col*w;i=row*16+col;p=102+row*8+col
        d.rectangle((x,y,x+w-1,y+h-1),fill="#112e3c",outline="#1c4051")
        c.append(entry("clip shape","Image",image_data,(x,y,w,h),p=638+i))
        c.append(val((x,y+1,w,h-2),18,p))
        c.append(hit("timeline-hit-"+str(i),(x,y,w,h),p))
readout(d,c,"Clip",569,18,514,276,51)
for j,(label,p) in enumerate([("DEL",561),("COPY",562),("←",563),("→",564),("TRIM L",565),("TRIM R",566),("LOOP +",567),("SPLIT",568)]):
    c.append(button("clip-action-"+str(p),(299+j*120,518,115,47),p,label,"#b93142" if p==561 else "#1378cc"))
c.append(button("track-type",(18,574,140,48),485,"AUDIO","#16865e"))
field(d,c,"MIDI route",486,163,568,205,56,1)
field(d,c,"Track name",489,373,568,240,56,14)
c.append(button("track-mute",(618,574,112,48),487,"MUTE","#b93142"))
c.append(button("track-solo",(735,574,112,48),488,"SOLO","#aa7818"))
c.append(button("append",(852,574,160,48),490,"APPEND","#16865e"))
readout(d,c,"Status",34,1017,568,239,56)
finish(1,im,c,qs,[])
# Piano Roll: time horizontal, ascending pitch vertically, contiguous note blocks.
im,d=panel("PIANO ROLL");c=[];head(d,c,2)
qs={13:14,9:16,5:17,1:22,14:20,10:21,6:19,2:18}
for j,(lab,p,q) in enumerate([("Pattern",14,13),("Port",16,9),("Channel",17,5),("Octave",22,1),("Grid",20,14),("Note len",21,10),("Note vel",19,6)]):
    field(d,c,lab,p,18+j*176,75,170,70,q)
c.append(button("addpiano",(18,150,142,43),15,"+ PATTERN","#aa7818"))
c.append(button("barminus",(166,150,60,43),464,"-128","#1378cc"))
field(d,c,"Fine len",18,230,148,132,48,2,False)
c.append(button("barplus",(366,150,60,43),465,"+128","#1378cc"))
c.append(button("pianoprev",(432,150,89,43),286,"< TIME","#1378cc"))
readout(d,c,"Time page",23,525,149,140,44)
c.append(button("pianonext",(670,150,89,43),287,"TIME >","#1378cc"))
readout(d,c,"Total steps",466,765,149,118,45)
c.append(button("piano-edit",(888,150,166,43),467,"SELECT NOTE","#16865e"))
readout(d,c,"Selected",468,1059,149,196,45)
names=["B","A#","A","G#","G","F#","F","E","D#","D","C#","C"]
for col in range(8):
    x=116+col*142;txt(d,(x+68,208),str(col+1),16,"#acd6dc");c.append(led((x+5,219,129,8),324+col))
for row in range(12):
    y=230+row*31;dark="#" in names[row]
    box(d,18,y,90,30,"#16323f" if dark else "#497d86","#588f9e",3);txt(d,(63,y+15),names[row],20)
    for col in range(8):
        x=116+col*142;i=row*8+col
        c.append(button("note-dark" if dark else "note-light",(x,y,141,30),166+i,"","#16865e"))
txt(d,(18,614),"Time moves left to right. SELECT NOTE: tap existing note, then Note vel; normal mode adds/removes notes.",17,"#b6d2d9","lm")
finish(2,im,c,qs,["14 71 704 78","718 71 540 78"])
# Settings: operational diagnostics, routing aliases, pad base and existing export.
im,d=panel("SETTINGS");c=[];head(d,c,1)
qs={13:4,9:32,5:33,1:273,14:281,10:282,6:36,2:28}
for lab,p,x,y,q,w in [("Transpose",4,18,78,13,195),("Live port",32,220,78,9,195),("Live channel",33,422,78,5,195),("Pad base note",273,624,78,1,195)]:
    field(d,c,lab,p,x,y,w,74,q)
c.append(button("live",(830,86,200,58),31,"LIVE THRU","#1378cc"))
c.append(button("test-midi",(1037,86,218,58),274,"TEST MIDI NOTE","#aa7818"))
txt(d,(18,177),"INSTRUMENT NAMES / SONG",22,"#7ce6ce","lm")
field(d,c,"Name route",281,18,192,220,73,14)
field(d,c,"Instrument",282,245,192,260,73,10)
c.append(button("load-names",(513,205,216,52),283,"LOAD NAMES","#aa7818"))
readout(d,c,"Song title",280,737,192,518,73)
txt(d,(18,291),"EXPORT / COPY PATTERN",22,"#7ce6ce","lm")
field(d,c,"Pattern",36,18,306,220,72,6)
field(d,c,"Export bars",28,245,306,260,72,2)
c.append(button("export-save",(513,315,216,53),29,"SAVE PATTERN","#16865e"))
c.append(button("copy",(737,315,216,53),35,"COPY PATTERN","#aa7818"))
readout(d,c,"Export",30,961,306,294,72)
txt(d,(18,405),"MIDI DIAGNOSTICS",22,"#7ce6ce","lm")
for j,(lab,p) in enumerate([("MIDI service",0),("Host clock",278),("A receivers",275),("B receivers",276),("Notes sent",277),("Send errors",344)]):
    readout(d,c,lab,p,18+j*207,422,200,72)
txt(d,(18,520),"TEST MIDI NOTE uses the current pattern's port and channel, even when MPC is stopped.",19,"#b6d2d9","lm")
txt(d,(18,554),"Receiver count 0 = no ALSA subscriber. Check Preferences > MIDI and receiver Monitor In.",19,"#b6d2d9","lm")
txt(d,(18,588),"Custom song/instrument names: edit Jerzy Names.txt on the drive, then LOAD NAMES.",19,"#b6d2d9","lm")
finish(3,im,c,qs,["14 74 810 82","14 188 495 194"])
# Full file list: touch row then open, preview, or send directly to Step/Song.
im,d=panel("SAMPLE BROWSER");c=[];head(d,c,0)
qs={13:14,9:350,5:351,1:352,14:353,10:347}
c.append(button("root-system",(18,76,130,54),779,"SYSTEM /","#1378cc"))
c.append(button("browser-root",(153,76,122,54),501,"DRIVE","#1378cc"))
c.append(button("browser-up",(280,76,110,54),493,"UP","#1378cc"))
readout(d,c,"Folder",496,395,70,861,65)
for j in range(8):
    y=144+j*47
    c.append(button("file-row",(18,y,748,44),788+j,"","#16865e"))
    c.append(val((32,y,720,44),21,780+j,"left verticallyCentred"))
    c.append(hit("file-pick-"+str(j),(18,y,748,44),788+j))
c.append(button("browser-prev",(18,527,110,55),499,"< PAGE","#1378cc"))
readout(d,c,"Page",498,133,523,123,62)
c.append(button("browser-next",(261,527,110,55),500,"PAGE >","#1378cc"))
c.append(button("browser-open",(376,527,190,55),492,"OPEN DIR","#1378cc"))
c.append(button("preview",(571,527,195,55),495,"PREVIEW","#aa7818"))
field(d,c,"Pattern",14,778,144,234,64,13)
field(d,c,"Source",347,1017,144,239,64,10)
readout(d,c,"Pattern sample",796,778,213,478,66)
c.append(button("load-wav",(778,285,234,64),494,"LOAD TO STEP","#16865e"))
c.append(button("use-song",(1017,285,239,64),560,"USE IN SONG","#1378cc"))
for lab,p,x,y,q in [("Gain",350,778,356,9),("Pan",351,1017,356,5),("Start %",352,778,428,1),("End %",353,1017,428,14)]:
    field(d,c,lab,p,x,y,234,66,q)
readout(d,c,"File count",497,778,501,220,68)
readout(d,c,"Status",34,1003,501,253,68)
txt(d,(18,608),"Touch a folder or WAV. OPEN DIR, PREVIEW, LOAD TO STEP or USE IN SONG.",20,"#b6d2d9","lm")
finish(4,im,c,qs,[])
# Dedicated Song length / loop controls, no large-range Q-Link.
im,d=panel("SONG SETUP");c=[];head(d,c,1)
qs={13:470,9:475,5:476,1:346}
c.append(button("song-manual",(18,88,232,58),469,"MANUAL LENGTH","#16865e"))
readout(d,c,"Song length (grid cells)",471,260,78,280,78)
field(d,c,"Song length fine",470,550,78,270,78,13)
c.append(button("songlen-minus",(830,88,160,58),472,"-128","#1378cc"))
c.append(button("songlen-plus",(998,88,160,58),473,"+128","#1378cc"))
c.append(button("song-loop",(18,195,232,58),474,"LOOP SONG","#16865e"))
readout(d,c,"Loop start (cells)",477,260,185,280,78)
field(d,c,"Start fine",475,550,185,270,78,9)
c.append(button("loopstart-minus",(830,195,160,58),479,"-128","#1378cc"))
c.append(button("loopstart-plus",(998,195,160,58),480,"+128","#1378cc"))
readout(d,c,"Loop end (cells)",478,260,292,280,78)
field(d,c,"End fine",476,550,292,270,78,5)
c.append(button("loopend-minus",(830,302,160,58),481,"-128","#1378cc"))
c.append(button("loopend-plus",(998,302,160,58),482,"+128","#1378cc"))
readout(d,c,"Grid",345,18,292,232,78)
readout(d,c,"Transport",483,18,402,280,78)
field(d,c,"New clip repeat",346,310,402,280,78,1)
txt(d,(18,510),"AUTO ends at last clip. MANUAL overrides length. Loop end is exclusive.",21,"#b6d2d9","lm")
txt(d,(18,547),"Song stops its own audio/MIDI; MPC transport is not controlled by the plugin.",21,"#b6d2d9","lm")
txt(d,(18,585),"Fine value uses 128-cell banks; +/-128 extends the range. Song grid is on Song tab.",19,"#b6d2d9","lm")
finish(5,im,c,qs,[])
# Replacement strings quantize MPC's wheel/Q-Links to the exact parameter steps.
# Large range pages have explicit +/- buttons instead of coarse drag.
rep={}
def choices(p,labels):rep[p]=[str(x) for x in labels]
for p in (5,14,24,36):choices(p,[f"P{i}" for i in range(1,129)])
for p in (7,16,32):choices(p,["Jerzy A","Jerzy B"])
for p in (8,17,33):choices(p,range(1,17))
for p in (340,):choices(p,range(1,33))
for p in (10,19):choices(p,range(1,128))
choices(11,range(51));choices(12,range(101));choices(20,["1/4","1/8","1/16","1/32","1/4T","1/8T","1/16T","1/32T"]);choices(21,range(1,17));choices(22,range(-1,10));choices(26,["1-8","9-16"]);choices(28,["Full"]+list(range(1,17)));choices(4,range(-12,13))
notes=["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"]
choices(341,[notes[i%12]+str(i//12-1) for i in range(128)])
choices(273,[str(i) for i in range(113)])
choices(281,[f"{'B' if r>=16 else 'A'}:{r%16+1}" for r in range(32)])
choices(282,["A/B channel","Kick","Snare","Hi-hat","Drums","Percussion","Bass","Sub Bass","Piano","Keys","Organ","Synth","Lead","Pad","Strings","Guitar","Acoustic","Brass","Vocal","FX","Sampler","DrumSynth","Hype","TubeSynth"])
# three mode steps preserve old index 2 as pattern mode.
choices(2,["Pattern","Song","Pattern"]);choices(25,["1-8","9-16","17-24","25-32","33-40"]);choices(345,["Bar","1/4","1/8","1/16","1/32","1/4T","1/8T","1/16T","1/32T"]);choices(346,range(1,129));choices(558,rep[345]);choices(559,["Select","Insert"]);choices(347,["MIDI","Sampler","Linear WAV"]);choices(9,range(1,129));choices(18,range(1,129));choices(470,range(1,129));choices(475,range(1,129));choices(476,range(1,129));choices(463,range(1,128));choices(484,range(1,9));choices(486,[f"{'B' if r>=16 else 'A'}:{r%16+1}" for r in range(32)]);choices(489,rep[282])
put(pd,"replacementStrings",[g.obj(("key",f"Parameter {p}"),("value",v)) for p,v in rep.items()])
(out/"TUI.json").write_text(g.dump_json(t)+"\n")
q={"version":4,"info":{"version":1,"type":"CompleteDescription"},"Screen Mode Q-Links":{"version":4,"map":maps},"Program Mode Q-Links":maps[0]["Q-Links"]}
(out/"Q-Links.json").write_text(json.dumps(q,indent=2)+"\n")
(out/"Q-Links - 1by4.json").write_text(json.dumps(q,indent=2)+"\n")
assert g.dump_json(load(out/"TUI.json"))==g.dump_json(t)
for name in g.referenced_images(t,set()):assert (out/name).is_file(),name
for idx,lo,expected in [(0,38,64),(1,102,64),(2,166,96)]:
    tab=get(pd,"tabs")[idx];cs=get(get(tab,"componentDefinition"),"componentsData")
    refs={v for e in cs for m in get(get(e,"handle remapping"),"map") for k,v in m if k=="value"}
    assert all(f"Parameter {i}" in refs for i in range(lo,lo+expected)),(idx,refs)
print("Six native pages, fixed mixed tracks, song setup and WAV browser")
