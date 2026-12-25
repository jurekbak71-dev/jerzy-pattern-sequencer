"""Native MPC skin for FLstoodio. Discrete menu overlays, labelled Q-Link banks,
touch cells, and dedicated playback LEDs; no embedded browser or fake controls."""
import sys,json
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
sys.path.insert(0,str(Path(sys.argv[1]).resolve()/"tools"))
import gen_ui as g
root=Path(__file__).resolve().parents[1]
out=root/"plugin/build/Jerzy - VST - Jerzy FLstoodio v0.9.0/Plugin Skins"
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
def field(d,c,label,p,x,y,w=182,h=72,q=None,menu=True):
    box(d,x,y,w,h,"#184856","#4a8594")
    txt(d,(x+8,y+12),((f"Q{q} " if q else "")+label),16,"#a9d8d8","lm")
    bh=h-23
    if p in targets:
        i=targets.index(p)*2+357
        bw=37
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
    maps.append({"Tab":idx+1,"SubTab":1,"Bank Direction":"Column","Q-Links":{f"Q-Link {i}":qlinks.get(i,-1) for i in range(1,17)}})
maps=[]
# 32 steps, dedicated light strip above each tile (blue = current position),
# green = programmed note. Pitch is displayed and can be changed with Q5
# after selecting a step, or with the Step selector.
im,d=panel("STEP SEQUENCER");c=[];head(d,c,0)
for i in range(32):
    x=18+(i%8)*109;y=87+(i//8)*114
    txt(d,(x+4,y-8),f"{i+1:02d}",17,"#9cc8d0","lm")
    c.append(led((x+38,y-17,65,10),292+i))
    c.append(button("step",(x,y,104,68),38+i,"","#16865e"))
    box(d,x,y+70,104,30,"#144963","#3198ff",5)
    c.append(val((x,y+70,104,30),23,70+i))
# large Q banks: physical column order 13,9,5,1 and 14,10,6,2
qs={13:5,9:7,5:341,1:8,14:340,10:10,6:11,2:12}
for lab,p,x,y,q in [("Pattern",5,900,77,13),("Edit step",340,1082,77,14),
                     ("MIDI port",7,900,151,9),("Velocity",10,1082,151,10),
                     ("Step note",341,900,225,5),("Swing",11,1082,225,6),
                     ("Channel",8,900,299,1),("Chance",12,1082,299,2)]:
    field(d,c,lab,p,x,y,174,70,q)
readout(d,c,"Instrument",279,900,377,356,61)
c.append(button("addstep",(900,446,174,52),6,"+ PATTERN","#aa7818"))
c.append(button("stepmute",(1082,446,174,52),13,"MUTE","#b93142"))
c.append(button("pads",(900,505,174,52),271,"PAD EDIT","#16865e"))
c.append(button("bank",(1082,505,174,52),272,"PADS 17-32","#1378cc"))
c.append(button("stepprev",(18,550,86,52),284,"< PAGE","#1378cc"))
readout(d,c,"Step page",270,108,548,146,56)
c.append(button("stepnext",(258,550,86,52),285,"PAGE >","#1378cc"))
field(d,c,"Steps",9,350,548,154,56,15)
c.append(button("patprev",(510,550,104,52),290,"< PAT","#1378cc"))
c.append(button("patnext",(620,550,104,52),291,"PAT >","#1378cc"))
field(d,c,"Grid",20,730,548,158,56,16)
field(d,c,"Note vel",356,900,562,174,54,7)
readout(d,c,"Status",34,1082,562,174,54)
qs[16]=20;qs[7]=356
qs[15]=9
finish(0,im,c,qs,["896 73 182 300","1078 73 182 300","346 544 162 64"])
# Playlist: full pattern, row determines the instrument. No rejection due to default preview route.
im,d=panel("SONG MODE");c=[];head(d,c,1)
qs={13:24,9:25,5:26,14:345,10:346}
for lab,p,x,w,q in [("Pattern",24,18,164,13),("Output",25,187,190,9),("Channels",26,382,156,5),("Grid",345,543,156,14),("Repeats",346,704,155,10)]:
    field(d,c,lab,p,x,75,w,72,q)
c.append(button("songprev",(865,85,80,55),288,"< PAGE","#1378cc"))
readout(d,c,"Page",27,949,78,129,69)
c.append(button("songnext",(1082,85,80,55),289,"PAGE >","#1378cc"))
readout(d,c,"Status",34,1166,78,91,69)
txt(d,(18,167),"INSTRUMENT / OUTPUT",17,"#a4c6cf","lm")
for col in range(8):
    x=242+col*126;txt(d,(x+61,168),str(col+1),18,"#b2d8e1");c.append(led((x+5,181,112,7),332+col))
for row in range(8):
    y=191+row*49;box(d,18,y,216,46,"#184856","#30727e",5);c.append(val((22,y,208,46),25,262+row))
    for col in range(8):
        x=242+col*126;i=row*8+col
        c.append(button("song-cell",(x,y,122,46),102+i,"","#145bb0"))
        c.append(val((x,y,122,46),23,102+i));c.append(hit("clip-hit-"+str(i),(x,y,122,46),102+i))
txt(d,(18,608),"Tap to place/remove complete patterns. Repeats = cycles; blue = clip, --- = continuation.",19,"#b6d2d9","lm")
finish(1,im,c,qs,["14 71 702 80"])
# Piano Roll: time horizontal, ascending pitch vertically, contiguous note blocks.
im,d=panel("PIANO ROLL");c=[];head(d,c,2)
qs={13:14,9:16,5:17,1:22,14:20,10:21,6:19,2:18}
for j,(lab,p,q) in enumerate([("Pattern",14,13),("Port",16,9),("Channel",17,5),("Octave",22,1),("Grid",20,14),("Note len",21,10),("Velocity",19,6)]):
    field(d,c,lab,p,18+j*176,75,170,70,q)
c.append(button("addpiano",(18,150,142,43),15,"+ PATTERN","#aa7818"))
c.append(button("barminus",(166,150,60,43),342,"- STEP","#1378cc"))
field(d,c,"Pattern steps",18,230,148,132,48,2,False)
c.append(button("barplus",(366,150,60,43),343,"+ STEP","#1378cc"))
c.append(button("pianoprev",(432,150,89,43),286,"< TIME","#1378cc"))
readout(d,c,"Time page",23,525,149,140,44)
c.append(button("pianonext",(670,150,89,43),287,"TIME >","#1378cc"))
readout(d,c,"Instrument",279,765,149,285,45)
readout(d,c,"Status",34,1055,149,200,45)
names=["B","A#","A","G#","G","F#","F","E","D#","D","C#","C"]
for col in range(8):
    x=116+col*142;txt(d,(x+68,208),str(col+1),16,"#acd6dc");c.append(led((x+5,219,129,8),324+col))
for row in range(12):
    y=230+row*31;dark="#" in names[row]
    box(d,18,y,90,30,"#16323f" if dark else "#497d86","#588f9e",3);txt(d,(63,y+15),names[row],20)
    for col in range(8):
        x=116+col*142;i=row*8+col
        c.append(button("note-dark" if dark else "note-light",(x,y,141,30),166+i,"","#16865e"))
txt(d,(18,614),"Time moves left to right. Tap to add/remove; Note len = note duration; pattern steps = total grid cells. Use octave and time page.",17,"#b6d2d9","lm")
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
# Audio: loaded WAV peak overview + actual sampler/linear playback controls.
im,d=panel("AUDIO / SAMPLER");c=[];head(d,c,0)
qs={13:347,9:348,5:350,1:351,14:352,10:353,6:14,2:20}
field(d,c,"Source",347,18,76,275,78,13)
field(d,c,"WAV file",348,301,76,530,78,9)
c.append(button("reload-wav",(840,86,206,57),349,"RELOAD WAV","#aa7818"))
readout(d,c,"WAV bank",355,1055,76,202,78)
box(d,18,167,1239,233,"#102d3a","#427986",7)
for j in range(32):
    name="wave-peak.png"
    if j==0:
        imw=Image.new("RGBA",(36,16*210));dw=ImageDraw.Draw(imw)
        for k in range(16):
            mid=k*210+105;half=max(1,int(k*6.8))
            dw.rectangle((1,mid-half,34,mid+half),fill="#53d5bd")
        imw.save(out/name)
    data=g.obj(("version",2),("imageType","FilmStrip"),("colour","0"),("image",name),("numFrames",16),("handleName","Data"))
    c.append(entry("WAV peak","Image",data,(27+j*38,178,36,210),p=431+j))
for lab,p,x,q in [("Gain",350,18,5),("Pan",351,225,1),("Start %",352,432,14),("End %",353,639,10),("Pattern",14,846,6)]:
    field(d,c,lab,p,x,415,200,76,q)
c.append(button("fit-wav",(1054,425,202,57),354,"FIT LENGTH","#aa7818"))
field(d,c,"Grid",20,18,505,200,76,2)
readout(d,c,"Pattern steps",18,225,505,200,76)
txt(d,(442,525),"Sampler: Step/Piano notes trigger WAV (C4 = original pitch).",20,"#b6d2d9","lm")
txt(d,(442,556),"Linear WAV: place pattern on Song > Audio row. No time stretch.",20,"#b6d2d9","lm")
txt(d,(18,607),"Put WAV files in Jerzy Samples on the SD/USB drive. Output = this plugin stereo.",18,"#b6d2d9","lm")
finish(4,im,c,qs,["14 72 822 86","14 411 1036 85"])
# Replacement strings quantize MPC's wheel/Q-Links to the exact parameter steps.
# Large range pages have explicit +/- buttons instead of coarse drag.
rep={}
def choices(p,labels):rep[p]=[str(x) for x in labels]
for p in (5,14,24,36):choices(p,[f"P{i}" for i in range(1,129)])
for p in (7,16,32):choices(p,["Jerzy A","Jerzy B"])
for p in (8,17,33):choices(p,range(1,17))
for p in (340,):choices(p,range(1,33))
for p in (10,19):choices(p,range(1,128))
choices(11,range(51));choices(12,range(16));choices(20,["1/4","1/8","1/16","1/32","1/4T","1/8T","1/16T","1/32T"]);choices(21,range(1,17));choices(22,range(-1,10));choices(26,["1-8","9-16"]);choices(28,["Full"]+list(range(1,17)));choices(4,range(-12,13))
notes=["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"]
choices(341,[notes[i%12]+str(i//12-1) for i in range(128)])
choices(273,[str(i) for i in range(113)])
choices(281,[f"{'B' if r>=16 else 'A'}:{r%16+1}" for r in range(32)])
choices(282,["A/B channel","Kick","Snare","Hi-hat","Drums","Percussion","Bass","Sub Bass","Piano","Keys","Organ","Synth","Lead","Pad","Strings","Guitar","Acoustic","Brass","Vocal","FX","Sampler","DrumSynth","Hype","TubeSynth"])
# three mode steps preserve old index 2 as pattern mode.
choices(2,["Pattern","Song","Pattern"]);choices(25,["Jerzy A","Jerzy B","Audio"]);choices(345,["Bar","1/4","1/8","1/16","1/32","1/4T","1/8T","1/16T","1/32T"]);choices(347,["MIDI","Sampler","Linear WAV"])
put(pd,"replacementStrings",[g.obj(("key",f"Parameter {p}"),("value",v)) for p,v in rep.items()])
(out/"TUI.json").write_text(g.dump_json(t)+"\n")
q={"version":4,"info":{"version":1,"type":"CompleteDescription"},"Screen Mode Q-Links":{"version":4,"map":maps},"Program Mode Q-Links":maps[0]["Q-Links"]}
(out/"Q-Links.json").write_text(json.dumps(q,indent=2)+"\n")
assert g.dump_json(load(out/"TUI.json"))==g.dump_json(t)
for name in g.referenced_images(t,set()):assert (out/name).is_file(),name
for idx,lo,expected in [(0,38,64),(1,102,64),(2,166,96)]:
    tab=get(pd,"tabs")[idx];cs=get(get(tab,"componentDefinition"),"componentsData")
    refs={v for e in cs for m in get(get(e,"handle remapping"),"map") for k,v in m if k=="value"}
    assert all(f"Parameter {i}" in refs for i in range(lo,lo+expected)),(idx,refs)
print("Five native pages, direct touch buttons and WAV overview")
