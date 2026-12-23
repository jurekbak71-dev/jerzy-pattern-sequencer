"""Native MPC graphical controls bound to existing VST parameters."""
import sys,json
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
sys.path.insert(0,str(Path(sys.argv[1]).resolve()/"tools"))
import gen_ui as g
root=Path(__file__).resolve().parents[1]
out=root/"plugin/build/Jerzy - VST - Jerzy FLstoodio v0.6.0/Plugin Skins"
def get(o,k): return next(v for a,v in o if a==k)
def put(o,k,v):
    for i,(a,b) in enumerate(o):
        if a==k:o[i]=(a,v);return
    raise KeyError(k)
def load(p):return json.loads(p.read_text(),object_pairs_hook=g.Obj)
t=load(out/"TUI.json")
pd=get(t,"pageData")
defs=get(get(pd,"componentDefinitions"),"localComponentDefinitions")
font="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def txt(d,xy,s,n,col="#e8ecef"):d.text(xy,s,font=ImageFont.truetype(font,n),fill=col,anchor="mm")
def add(name,children,actions):
    defs.append(g.obj(("key",name),("value",g.component_definition(actions,children,"00000000"))))
def entry(name,kind,data,bounds,focus="No",p=None):
    return g.entry(name,kind,data,bounds,focus,"Show" if focus=="No" else "Hide","Always",remap=[("Data",f"Parameter {p}")] if p is not None else [])
def val(bounds,n=25):
    return entry("value","Label",g.label_data("Value","fff5f5f5",n,"horizontallyCentred verticallyCentred"),bounds)
for lane,accent in [("A","#54d9c0"),("B","#f0b765")]:
    w,h=138,110
    strip=Image.new("RGBA",(w,h*129))
    for i in range(129):
        frame=Image.new("RGBA",(w,h));d=ImageDraw.Draw(frame)
        d.rounded_rectangle((2,2,w-3,h-3),10,fill="#283139" if i==0 else "#30433d" if lane=="A" else "#493b29",outline="#53616a" if i==0 else accent,width=3)
        d.rounded_rectangle((12,12,w-13,19),3,fill="#48535b" if i==0 else accent)
        if i: d.rectangle((12,88,12+round(114*i/128),95),fill=accent)
        else: txt(d,(69,79),"PAUSE",13,"#95a2aa")
        strip.paste(frame,(0,i*h))
    strip.save(out/f"step-{lane}.png")
    add("step"+lane,[entry("pad","Knob",g.knob_filmstrip_data(f"step-{lane}.png",129),"0 0 138 110"),val("0 33 138 40",29)],g.control_actions("knob overlay"))
for idx,tab in enumerate(get(pd,"tabs")):
    comp=get(tab,"componentDefinition")
    original=get(comp,"componentsData")
    if idx==0 or idx>2:continue
    lane="A" if idx==1 else "B"
    accent="#54d9c0" if idx==1 else "#f0b765"
    base=10 if idx==1 else 22
    bg=Image.new("RGB",(1280,628),"#10171d");d=ImageDraw.Draw(bg)
    txt(d,(640,42),f"PATTERN {lane}  /  STEP SEQUENCER",29,accent)
    txt(d,(640,90),"TOUCH / Q-LINK: SELECT PITCH   /   DOUBLE TAP: EDIT",16,"#aebac4")
    children=[]
    for i in range(8):
        x=32+i*153
        txt(d,(x+69,139),f"{i+1:02d}",22,accent)
        children.append(entry(f"Step {i+1}","step"+lane,g.obj(("version",1),("handleName","Data")),f"{x} 165 138 110","Yes",base+i))
    txt(d,(640,320),"MIDI ROUTING  /  PATTERN SETTINGS",20,accent)
    for i,e in enumerate(original[8:12]):
        b=get(e,"bounds")
        put(b,"bounds",f"{23+i*320} 365 278 107")
        children.append(e)
    txt(d,(640,560),"Rest = silent step   |   Notes are saved with the MPC project",17,"#9ba9b2")
    name=f"graphical-{lane}.png";bg.save(out/name)
    put(comp,"backgroundData",g.background_data("ff10171d",name))
    put(comp,"componentsData",children)
    put(tab,"qlinkBoundsData",[])
# Two full-width rows of eight native step controls (no fake interaction).
for idx,tab in enumerate(get(pd,"tabs")):
    if idx not in (5,6): continue
    comp=get(tab,"componentDefinition")
    start=0 if idx==5 else 16
    bg=Image.new("RGB",(1280,628),"#10171d");d=ImageDraw.Draw(bg)
    txt(d,(640,36),f"RACK / STEPS {start+1:02d}–{start+16:02d}",29,"#54d9c0")
    txt(d,(640,80),"Choose bank + track on Rack page. Touch / Q-Link to edit pitch.",20,"#c0cbd0")
    children=[]
    for i in range(16):
        x=32+(i%8)*153;y=145+(i//8)*223
        txt(d,(x+69,y-23),f"{start+i+1:02d}",22,"#54d9c0")
        children.append(entry(f"Rack step {start+i+1}","stepA",g.obj(("version",1),("handleName","Data")),f"{x} {y} 138 110","Yes",49+start+i))
    txt(d,(640,560),"Rest = silent step   |   Set length 32 in Rack for two bars",19,"#9ba9b2")
    name=f"rack-{idx}.png";bg.save(out/name)
    put(comp,"backgroundData",g.background_data("ff10171d",name))
    put(comp,"componentsData",children)
    put(tab,"qlinkBoundsData",[])
(out/"TUI.json").write_text(g.dump_json(t)+"\n")
assert g.dump_json(load(out/"TUI.json"))==g.dump_json(t)
for name in g.referenced_images(t,set()):assert (out/name).is_file(),name
for lane in ("A","B"):assert Image.open(out/f"step-{lane}.png").size==(138,110*129)
print("Graphical pattern skin: 16 real pitch controls, assets and ordered JSON verified")
