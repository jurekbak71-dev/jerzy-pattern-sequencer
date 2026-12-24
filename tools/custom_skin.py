"""Four native MPC tabs. All cells are VST controls; artwork never substitutes for interaction."""
import sys,json
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
sys.path.insert(0,str(Path(sys.argv[1]).resolve()/"tools"))
import gen_ui as g
root=Path(__file__).resolve().parents[1]
out=root/"plugin/build/Jerzy - VST - Jerzy FLstoodio v0.7.0/Plugin Skins"
def get(o,k):return next(v for a,v in o if a==k)
def put(o,k,v):
    for i,(a,b) in enumerate(o):
        if a==k:o[i]=(a,v);return
    raise KeyError(k)
def load(p):return json.loads(p.read_text(),object_pairs_hook=g.Obj)
t=load(out/"TUI.json");pd=get(t,"pageData");defs=get(get(pd,"componentDefinitions"),"localComponentDefinitions")
font="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def txt(d,xy,s,n,col="#e8f5fb",anchor="mm"):d.text(xy,s,font=ImageFont.truetype(font,n),fill=col,anchor=anchor)
def entry(name,kind,data,bounds,focus="No",p=None):
    if not isinstance(bounds,str):bounds=" ".join(map(str,bounds))
    return g.entry(name,kind,data,bounds,focus,"Show","Always",remap=[("Data",f"Parameter {p}")] if p is not None else [])
def val(bounds,n=25,p=None):return entry("value","Label",g.label_data("Value","fff0f9fc",n,"horizontallyCentred verticallyCentred"),bounds,p=p)
def add(name,children,actions):defs.append(g.obj(("key",name),("value",g.component_definition(actions,children,"00000000"))))
def box(d,x,y,w,h,fill="#183d48",line="#326273",r=8):d.rounded_rectangle((x+1,y+1,x+w-2,y+h-2),r,fill=fill,outline=line,width=2)
def button_asset(name,w,h,label,oncolor,offcolor="#223f4d"):
    for flag in [0,1]:
        im=Image.new("RGBA",(w,h));d=ImageDraw.Draw(im)
        box(d,0,0,w,h,oncolor if flag else offcolor,"#8accc9" if flag else "#3d6070",6)
        if label:txt(d,(w/2,h/2),label,20 if w>100 else 17,"#e8f5fb")
        elif name=="step-toggle":d.rounded_rectangle((w//2-13,h//2-8,w//2+13,h//2+8),5,fill="#70ffad" if flag else "#476171")
        im.save(out/f"{name}-{flag}.png")
    return name
def button(name,bounds,p,label="",color="#16865e",group=1,id=1):
    x,y,w,h=bounds;asset=button_asset(name,w,h,label,color)
    return entry(name,"Button",g.button_data(asset+"-1.png",asset+"-0.png",id,group),bounds,p=p)
def hit(name,bounds,p):
    return entry(name,"Button",g.button_data("transparent.png","transparent.png",1,1),bounds,p=p)
Image.new("RGBA",(8,8)).save(out/"transparent.png")
Image.new("RGBA",(4,8)).save(out/"transparent-strip.png")
def panel(title):
    im=Image.new("RGB",(1280,628),"#0d2937");d=ImageDraw.Draw(im)
    d.rectangle((0,0,1279,66),fill="#153b4a");txt(d,(24,32),title,25,"#7ce6ce","lm")
    return im,d
# Compact control: real knob filmstrip and value text in one touch region.
def compact(name,w,h):
    strip=Image.new("RGBA",(w,h*2))
    for j in range(2):
        im=Image.new("RGBA",(w,h));d=ImageDraw.Draw(im);box(d,0,0,w,h,"#1b4755","#3b7182")
        strip.paste(im,(0,j*h))
    strip.save(out/f"{name}.png")
    add(name,[entry("dial","Knob",g.knob_filmstrip_data(f"{name}.png",2),(0,0,w,h)),val((0,0,w,h),24),entry("touch","Knob",g.knob_filmstrip_data("transparent-strip.png",2),(0,0,w,h))],g.control_actions("knob overlay"))
compact("ctrl",142,39)
# Pitch filmstrip includes the note name; the entire lower region is touch-active.
strip=Image.new("RGBA",(106,32*128))
for i in range(128):
    im=Image.new("RGBA",(106,32));d=ImageDraw.Draw(im);box(d,0,0,106,32,"#144963","#227ada",5)
    txt(d,(53,16),["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"][i%12]+str(i//12-1),20)
    strip.paste(im,(0,i*32))
strip.save(out/"pitch.png")
add("pitch",[entry("pitch","Knob",g.knob_filmstrip_data("pitch.png",128),(0,0,106,32))],g.control_actions("knob overlay"))
def control(d,children,label,p,x,y):
    txt(d,(x+71,y+11),label,17,"#9ed0d6")
    children.append(entry(label,"ctrl",g.obj(("version",1),("handleName","Data")),(x,y+25,142,39),"Yes",p))
def head(d,c,mode):
    c.append(button("enable"+str(mode),(820,14,138,40),1,"ENABLE","#16865e"))
    c.append(button("mode"+str(mode),(972,14,138,40),2,["STEP PLAY","SONG PLAY","PIANO PLAY"][mode],["#1378cc","#aa7818","#1378cc"][mode],3,mode))
    c.append(button("panic"+str(mode),(1124,14,132,40),3,"PANIC","#c73742"))
def finish(idx,im,children):
    name=f"fl-page-{idx}.png";im.save(out/name)
    tab=get(pd,"tabs")[idx];comp=get(tab,"componentDefinition")
    put(comp,"backgroundData",g.background_data("ff0d2937",name));put(comp,"componentsData",children);put(tab,"qlinkBoundsData",[])
# Step Sequencer: 8x4 square pads, each a real toggle and separate pitch strip.
im,d=panel("STEP SEQUENCER");c=[];head(d,c,0)
for i in range(32):
    x=24+(i%8)*116;y=95+(i//8)*126
    box(d,x,y,110,110,"#173e4a","#275f70",7)
    txt(d,(x+55,y-7),f"{i+1:02d}",17,"#93b7c7")
    c.append(button("step-toggle",(x+2,y+2,106,72),38+i,"","#16865e"))
    # Background image for the toggle itself includes a visible LED, not a decorative fake playhead.
    c.append(entry("Pitch "+str(i+1),"pitch",g.obj(("version",1),("handleName","Data")),(x+2,y+76,106,32),"Yes",70+i))
for j,(lab,p) in enumerate([("Pattern",5),("MIDI port",7),("Channel",8),("Steps",9),("Velocity",10),("Swing",11),("Chance",12)]):
    control(d,c,lab,p,975+(j%2)*148,78+(j//2)*86)
c.append(button("addstep",(975,437,142,45),6,"+ PATTERN","#aa7818"))
c.append(button("mute",(1123,437,142,45),13,"MUTE","#b93142"))
txt(d,(1046,518),"EDIT STATUS",17,"#a4c6cf");c.append(val((975,535,290,38),22,34))
txt(d,(24,614),"Tap pad: note/rest     |     Drag pitch / double tap: select note",18,"#a7c7d0","lm");finish(0,im,c)
# Song Mode: 8 output channels x 8 bars; labels reflect actual pattern IDs.
im,d=panel("SONG MODE");c=[];head(d,c,1)
for j,(lab,p) in enumerate([("Place pattern",24),("MIDI port",25),("Channels",26),("Bar range",27)]):
    control(d,c,lab,p,24+j*170,72)
txt(d,(780,93),"EDIT STATUS",17,"#a4c6cf");c.append(val((700,111,200,35),20,34))
txt(d,(24,161),"OUTPUT",17,"#a4c6cf","lm")
for col in range(8):txt(d,(191+col*137+65,161),f"+{col+1}",17,"#b2d8e1")
for row in range(8):
    y=180+row*52;box(d,24,y,147,48,"#184856","#30727e",5);c.append(val((24,y,147,48),23,262+row))
    for col in range(8):
        x=191+col*132;i=row*8+col
        c.append(button("song-cell",(x,y,128,48),102+i,"","#145bb0"))
        c.append(val((x,y,128,48),21,102+i))
        c.append(hit("clip-hit-"+str(i),(x,y,128,48),102+i))
txt(d,(24,610),"Select pattern, tap matching output row to place. Tap occupied cell to remove.",18,"#b6d2d9","lm");finish(1,im,c)
# Piano: chromatic columns, time rows. Duration and octave/time window controls.
im,d=panel("PIANO ROLL");c=[];head(d,c,2)
for j,(lab,p) in enumerate([("Pattern",14),("Port",16),("Channel",17),("Bars",18),("Octave",22),("Grid",20),("Length",21),("Time page",23)]):
    control(d,c,lab,p,24+j*150,69)
c.append(button("addpiano",(24,145,142,38),15,"+ PATTERN","#aa7818"))
control(d,c,"Velocity",19,180,139)
txt(d,(420,153),"EDIT STATUS",17,"#a4c6cf");c.append(val((340,170,160,29),20,34))
names=["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"]
for col in range(12):
    x=84+col*98
    box(d,x,207,94,34,"#16323f" if "#" in names[col] else "#47838e","#4c8194",4)
    txt(d,(x+47,224),names[col],20)
for row in range(8):
    y=245+row*44;txt(d,(45,y+20),f"{row+1}",19,"#a4c6cf")
    for col in range(12):
        x=84+col*98;i=row*12+col
        c.append(button("piano-black" if "#" in names[col] else "piano-white",(x,y,94,41),166+i,"","#16865e"))
txt(d,(24,611),"Tap to insert or erase. Length = number of grid cells. Octave / Time page move the view.",17,"#b6d2d9","lm");finish(2,im,c)
# Settings preserves export, live MIDI, copy and transport safety.
im,d=panel("SETTINGS");c=[];head(d,c,0)
# Remove STEP PLAY button on settings: settings does not change mode unless user selects it explicitly.
c.pop(1)
txt(d,(48,92),"MIDI & GLOBAL",21,"#7ce6ce","lm")
for j,(lab,p) in enumerate([("Transpose",4),("Live port",32),("Live channel",33)]):control(d,c,lab,p,48+j*155,112)
c.append(button("live",(528,137,142,39),31,"LIVE THRU","#1378cc"))
txt(d,(48,228),"PATTERN TO MPC",21,"#7ce6ce","lm")
for j,(lab,p) in enumerate([("Pattern",36),("Export bars",28)]):control(d,c,lab,p,48+j*155,248)
c.append(button("export-save",(358,273,142,39),29,"SAVE","#16865e"))
c.append(button("copy",(513,273,142,39),35,"COPY","#aa7818"))
txt(d,(790,258),"EXPORT STATUS",16,"#9ed0d6");c.append(val((700,278,180,39),23,30))
txt(d,(48,375),"STATUS",21,"#7ce6ce","lm")
for j,(lab,p) in enumerate([("MIDI service",0),("Edit status",34),("Play step",37)]):
    x=48+j*260;box(d,x,405,238,75)
    txt(d,(x+119,420),lab,18,"#9ed0d6");c.append(val((x,439,238,36),21,p))
txt(d,(48,545),"Export: STOP MPC first. Open Browser > Jerzy Exports on the plugin drive.",19,"#b6d2d9","lm")
txt(d,(48,579),"Choose a receiver track's MIDI input: Jerzy A or B and the matching channel.",19,"#b6d2d9","lm");finish(3,im,c)
(out/"TUI.json").write_text(g.dump_json(t)+"\n")
assert g.dump_json(load(out/"TUI.json"))==g.dump_json(t)
for name in g.referenced_images(t,set()):assert (out/name).is_file(),name
for idx,expected in [(0,64),(1,64),(2,96)]:
    # Binding coverage: all grid parameters are represented in the native page.
    tab=get(pd,"tabs")[idx]; cs=get(get(tab,"componentDefinition"),"componentsData")
    refs={v for e in cs for m in get(get(e,"handle remapping"),"map") for k,v in m if k=="value"}
    lo=[38,102,166][idx]
    assert all(f"Parameter {i}" in refs for i in range(lo,lo+expected)),(idx,refs)
print("Four native tabs; 32 step toggles + pitches, 64 clip cells, 96 piano cells; all bindings verified")
