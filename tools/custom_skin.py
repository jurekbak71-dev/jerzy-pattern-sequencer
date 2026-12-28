"""Native MPC skin for FLstoodio. Discrete menu overlays, labelled Q-Link banks,
touch cells, and dedicated playback LEDs; no embedded browser or fake controls."""
import sys,json
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
sys.path.insert(0,str(Path(sys.argv[1]).resolve()/"tools"))
import gen_ui as g
root=Path(__file__).resolve().parents[1]
out=root/"plugin/build/Jerzy - VST - Jerzy FLstoodio v0.15.0/Plugin Skins"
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
        if label:txt(d,(w/2,h/2),label,min(20 if w>110 else 17,max(11,int(w/(max(1,len(label))*.62)))))
        elif name=="step":d.rounded_rectangle((w//2-14,h//2-9,w//2+14,h//2+9),5,fill="#70ffad" if flag else "#476171")
        im.save(out/f"{name}-{flag}.png")
def button(name,bounds,p,label="",color="#16865e",group=1,index=1):
    x,y,w,h=bounds;name=f"{name}-{w}x{h}";button_asset(name,w,h,label,color)
    return entry(name,"Button",g.button_data(name+"-1.png",name+"-0.png",index,group),bounds,p=p)
def hit(name,bounds,p):
    return entry(name,"Button",g.button_data("transparent.png","transparent.png",1,1),bounds,p=p)
Image.new("RGBA",(8,8)).save(out/"transparent.png")
def led(bounds,p):
    w,h=bounds[2:]; name=f"led-{w}-{h}.png";im=Image.new("RGBA",(w,2*h));d=ImageDraw.Draw(im)
    d.rounded_rectangle((1,1,w-2,h-2),3,fill="#2a4350")
    d.rounded_rectangle((1,h+1,w-2,2*h-2),3,fill="#f7df34")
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
    txt(d,(x+8,y+12),label,16,"#a9d8d8","lm")
    bh=h-23
    if q:
        field_q.append((q,p,x+2,y+22,w-4,h-23));txt(d,(x+w-7,y+12),f"BANK {old_order.index(q)//4+1} / {old_order.index(q)%4+1}",11,"#8cb9c7","rm")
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
    c.append(button("enable",(654,9,142,48),1,"WŁĄCZ MIDI","#16865e"))
    c.append(button("mode-pattern",(805,9,150,48),2,"PATTERN","#1378cc",3,0))
    c.append(button("mode-song",(962,9,150,48),2,"UTWÓR","#b67d12",3,1))
    c.append(button("panic",(1119,9,140,48),3,"STOP NUT","#c73742"))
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
    box(d,x,y,w,h,'#184856','#4a8594');txt(d,(x+8,y+12),label,16,'#a9d8d8','lm')
    if q:
        field_q.append((q,p,x+2,y+22,w-4,h-23));txt(d,(x+w-7,y+12),f"BANK {old_order.index(q)//4+1} / {old_order.index(q)%4+1}",11,"#8cb9c7","rm")
    k=RackAdjust+newtargets.index(p)*2
    c.append(button('rack-minus',(x+2,y+24,52,h-26),k,'−','#1378cc'));c.append(button('rack-plus',(x+w-54,y+24,52,h-26),k+1,'+','#1378cc'));c.append(val((x+57,y+24,w-114,h-26),22,p))
# Bright visual states: inactive slate, programmed green, playhead blue,
# playing note yellow; orange border denotes edited/selected note.
def state_strip(name,w,h):
    im=Image.new("RGBA",(w,h*8));d=ImageDraw.Draw(im)
    for frame in range(8):
        y=frame*h;col=["#263640","#21ba83","#1689ff","#ffe443"][frame&3]
        edge="#ff8d29" if frame&4 else ("#f5fff7" if frame&2 else "#52717a")
        d.rounded_rectangle((1,y+1,w-2,y+h-2),4,fill=col,outline=edge,width=3 if frame&6 else 1)
        if frame&1 and w>=30:d.line((w//3,y+h//2,w*2//3,y+h//2),fill="#082e23" if not frame&2 else "#473900",width=3)
    im.save(out/name)
    return g.obj(("version",2),("imageType","FilmStrip"),("colour","0"),("image",name),("numFrames",8),("handleName","Data"))
def legend(d,y,x=18):
    for text,col,width in [("Pusta","#263640",90),("Nuta","#18b56c",88),("Pozycja","#1689ff",113),("Gra","#ffe443",76),("Wybrana","#ff8d29",115)]:
        d.rectangle((x,y-6,x+12,y+6),fill=col);txt(d,(x+18,y),text,13,"#d4e7ed","lm");x+=width
# Rack: a visible four-lane pattern editor, default 16 large pads. Compact 32 optional.
im,d=panel('RACK  /  PATTERN');c=[];head(d,c,0)
qs={13:StepSelect,9:StepPort,5:StepChannel,1:NameAlias,14:Grid,10:StepLength,6:Duration,2:StepVel,15:RackBase}
for j,(lab,p,q) in enumerate([('Pattern',StepSelect,13),('Port MIDI',StepPort,9),('Kanał MIDI',StepChannel,5),('Instrument (etykieta)',NameAlias,1)]):field(d,c,lab,p,18+j*310,72,304,68,q)
c.append(button('rack-add',(18,145,192,50),StepAdd,'+ PATTERN','#16865e'))
c.append(button('rack-copy',(218,145,154,50),Copy,'KOPIA','#1378cc'))
c.append(button('rack-select',(380,145,175,50),RackEdit,'EDYTUJ NUTĘ','#1378cc'))
c.append(button('rack-zoom',(563,145,164,50),RackZoom,'DUŻE 16','#1378cc'))
c.append(button('rack-pads',(735,145,155,50),PadEdit,'PADY ON','#16865e'))
c.append(button('rp',(898,145,65,50),StepPrev,'<','#1378cc'));readout(d,c,'KROKI',StepPage,969,145,212,50);c.append(button('rn',(1187,145,69,50),StepNext,'>','#1378cc'))
for zoom,cols in [(0,32),(1,16)]:
    w=1056//cols
    for col in range(cols):c.append(visible(led((200+col*w+3,204,w-6,9),StepLED+col),zoom))
    data=state_strip(f'rack015-{cols}.png',w-2,60)
    for row in range(4):
        y=218+row*63
        for col in range(cols):
            x=200+col*w;k=row*32+col
            c.append(visible(entry('rack state','Image',data,(x+1,y,w-2,60),p=RackVisual+k),zoom))
            c.append(visible(hit('rack touch',(x,y,w,62),RackPress+k),zoom))
for row in range(4):
    y=218+row*63;c.append(button('rack-row',(18,y,174,60),RackHit+row,'','#1378cc'))
    c.append(val((20,y,170,60),25,RackNote+row));c.append(hit('row-hit',(18,y,174,60),RackHit+row))
for j,(lab,p,q) in enumerate([('Siatka',Grid,14),('Kroki patternu',StepLength,10),('Długość nuty',Duration,6),('Velocity nuty',StepVel,2)]):field(d,c,lab,p,18+j*310,475,304,72,q)
field(d,c,'Pierwsza nuta',RackBase,18,552,302,67,15)
readout(d,c,'WYBRANA NUTA',PianoFocusView,328,552,244,67)
readout(d,c,'REALNA DŁUGOŚĆ',SelectedLength,580,552,214,67)
c.append(button('rack-new',(802,552,172,67),ClearNote,'NOWA NUTA','#1378cc'))
c.append(button('rack-del',(982,552,134,67),DeleteNote,'USUŃ NUTĘ','#bd3648'))
c.append(button('lenmore',(1124,552,132,67),LengthBankUp,'+128 KR.','#1378cc'))
finish(0,im,c,qs,[])
# Song: choose tool and tap a destination. Each of 8 large cells has two touch
# regions. A 3^4 frame filmstrip displays every occupied quarter of a cell.
im,d=panel('UTWÓR / ARANŻER MIDI');c=[];head(d,c,1)
qs={13:SongSelect,9:SongPort,5:SongGrid,1:TrackMidi,14:TrackAlias}
for j,(lab,p,q) in enumerate([('Wstaw pattern',SongSelect,13),('Ścieżki',SongPort,9),('Podział edycji',SongGrid,5),('Wyjście ścieżki',TrackMidi,1)]):field(d,c,lab,p,18+j*310,72,304,76,q)
for j,(idx,lab) in enumerate([(0,'DODAJ / WYBIERZ'),(2,'PRZENIEŚ'),(3,'KOPIUJ')]):c.append(button('tool'+str(idx),(18+j*208,153,200,48),ClipTool,lab,'#146ec2',4,idx))
c.append(button('match',(642,153,206,48),MatchRoute,'MIDI Z PATTERNU','#16865e'))
c.append(button('append',(856,153,190,48),AppendClip,'NA KONIEC','#16865e'))
c.append(button('after',(1054,153,202,48),AfterClip,'ZA WYBRANYM','#16865e'))
c.append(button('sp',(18,206,62,38),SongPrev,'<','#1378cc'));readout(d,c,'CZAS',SongPage,84,202,264,44);c.append(button('sn',(352,206,62,38),SongNext,'>','#1378cc'))
c.append(button('zout',(422,206,62,38),ZoomMinus,'−','#1378cc'));readout(d,c,'POWIĘKSZENIE',SongZoom,488,202,128,44);c.append(button('zin',(620,206,62,38),ZoomPlus,'+','#1378cc'))
c.append(button('prevclip',(690,206,145,38),ClipPrev,'< KLIP','#1378cc'));c.append(button('nextclip',(843,206,145,38),ClipNext,'KLIP >','#1378cc'))
c.append(button('loop',(996,206,122,38),SongLoop,'PĘTLA','#aa7818'));c.append(button('song-mute',(1126,206,130,38),TrackMute,'WYCISZ','#c73742'))
w,h=128,51
strip=Image.new('RGBA',(w,h*81));ds=ImageDraw.Draw(strip)
for frame in range(81):
    n=frame;y=frame*h
    for q in range(4):
        st=n%3;n//=3
        if st:ds.rectangle((q*w//4,y+2,(q+1)*w//4-1,y+h-3),fill='#e8a82d' if st==2 else '#167d88',outline='#fff2ae' if st==2 else '#70d4bf')
strip.save(out/'clips014.png');data=g.obj(('version',2),('imageType','FilmStrip'),('colour','0'),('image','clips014.png'),('numFrames',81),('handleName','Data'))
for col in range(8):c.append(led((234+col*128,249,124,9),SongLED+col))
for row in range(4):
    y=261+row*54;c.append(button('song-row',(18,y,204,51),TrackSelectBase+row,'','#16865e'));c.append(val((20,y,200,51),18,RouteLabel+row));c.append(hit('song-row-hit',(18,y,204,51),TrackSelectBase+row))
    for col in range(8):
        x=232+col*128;p=SongCell+row*8+col;d.rectangle((x,y,x+127,y+50),fill='#112e3c',outline='#326273')
        c.append(entry('clip','Image',data,(x,y,128,51),p=SongVisual+row*16+col));c.append(val((x,y,128,51),17,p))
        for sub in range(2):c.append(hit('clip-hit',(x+sub*64,y,64,51),SongPress+row*16+col*2+sub))
for j,(lab,p) in enumerate([('USUŃ',DeleteClip),('KOPIA ZA',DuplicateClip),('PRZESUŃ <',MoveBack),('PRZESUŃ >',MoveForward),('UTNIJ POCZ.',TrimLeft),('UTNIJ KON.',TrimRight),('WYDŁUŻ',ExtendRight),('PODZIEL',SplitClip)]):c.append(button('act'+str(p),(18+j*156,480,148,54),p,lab,'#c73742' if j==0 else '#1378cc'))
field(d,c,'Nazwa ścieżki',TrackAlias,18,540,304,75,14);readout(d,c,'WYBRANY KLIP / START / DŁUGOŚĆ',ClipInfo,330,540,580,75);readout(d,c,'STAN',Feedback,918,540,338,75)
finish(1,im,c,qs,[])
# Piano: touch empty = draw, touch note = select. Actual durations and sustained bars.
im,d=panel('PIANO  /  PATTERN');c=[];head(d,c,0)
qs={13:PianoSelect,9:PianoPort,5:PianoChannel,1:NameAlias,14:PianoBase,10:Duration,6:PianoVel,2:Grid}
for j,(lab,p,q) in enumerate([('Pattern',PianoSelect,13),('Port MIDI',PianoPort,9),('Kanał MIDI',PianoChannel,5),('Instrument (etykieta)',NameAlias,1)]):field(d,c,lab,p,18+j*310,72,304,68,q)
for j,(lab,p,q) in enumerate([('Najniższa nuta',PianoBase,14),('Długość nuty',Duration,10),('Velocity nuty',PianoVel,6),('Siatka',Grid,2)]):field(d,c,lab,p,18+j*310,143,304,67,q)
c.append(button('padd',(18,215,164,45),PianoAdd,'+ PATTERN','#16865e'))
c.append(button('pnew',(190,215,154,45),ClearNote,'NOWA NUTA','#1378cc'))
c.append(button('pdelete',(352,215,152,45),DeleteNote,'USUŃ NUTĘ','#bd3648'))
c.append(button('pp',(512,215,60,45),PianoPrev,'<','#1378cc'));readout(d,c,'CZAS',PianoPage,578,213,160,49);c.append(button('pn',(744,215,60,45),PianoNext,'>','#1378cc'))
readout(d,c,'WYBRANA NUTA',PianoFocusView,812,213,248,49);readout(d,c,'REALNA DŁUGOŚĆ',SelectedLength,1068,213,188,49)
w,h=140,35
pstrip=Image.new("RGBA",(w,h*32));ds=ImageDraw.Draw(pstrip)
for frame in range(32):
    y=frame*h
    if frame&2:ds.rectangle((0,y,w-1,y+h-1),fill="#193f67")
    if frame&1:
        left=3 if frame&8 else 0;right=w-4 if frame&16 else w-1
        col="#ffe443" if frame&2 else "#21ba83"
        ds.rectangle((left,y+4,right,y+h-5),fill=col)
        edge="#ff8d29" if frame&4 else "#9be9cb"
        ds.line((left,y+4,right,y+4),fill=edge,width=2)
        ds.line((left,y+h-5,right,y+h-5),fill=edge,width=2)
        if frame&8:ds.line((left,y+4,left,y+h-5),fill=edge,width=3)
        if frame&16:ds.line((right,y+4,right,y+h-5),fill=edge,width=3)
pstrip.save(out/'piano015.png')
data=g.obj(("version",2),("imageType","FilmStrip"),("colour","0"),("image","piano015.png"),("numFrames",32),("handleName","Data"))
for col in range(8):c.append(led((136+col*140,266,134,9),PianoLED+col))
for row in range(8):
    y=278+row*35;box(d,18,y,109,34,'#295663');c.append(val((18,y,109,34),20,PianoKey+row))
    for col in range(8):
        b=(134+col*140,y,140,35);k=row*8+col
        d.rectangle((b[0],y,b[0]+139,y+34),fill='#102f3c' if (row+col)%2==0 else '#123746',outline='#365864')
        c.append(entry('piano state','Image',data,b,p=PianoVisual+k));c.append(hit('piano touch',b,PianoPress+k))
field(d,c,'Kroki patternu',PianoBars,18,562,302,57)
c.append(button('plminus',(328,562,116,57),LengthBankDown,'−128','#1378cc'));c.append(button('plplus',(452,562,116,57),LengthBankUp,'+128','#1378cc'))
readout(d,c,'LICZBA KROKÓW',LengthView,576,562,190,57)
c.append(button('pselect',(774,562,166,57),PianoEdit,'TYLKO WYBÓR','#1378cc'))
txt(d,(950,581),"Dotknij: dodaj / wybierz",15,"#d4e7ed","lm");txt(d,(950,604),"Zielona = nuta",15,"#7ce6ce","lm")
finish(2,im,c,qs,[])
# Settings: musical options, pad input diagnostics, route counts and export.
im,d=panel('USTAWIENIA  /  MIDI');c=[];head(d,c,0)
qs={13:SongLengthFine,9:LoopStartFine,5:LoopEndFine,1:NameAlias,14:StepSwing,10:StepChance,6:DefaultVel,2:PadBase}
for j,(lab,p,q) in enumerate([('Długość utworu',SongLengthFine,13),('Początek pętli',LoopStartFine,9),('Koniec pętli',LoopEndFine,5),('Nazwa instrumentu',NameAlias,1)]):field(d,c,lab,p,18+j*310,72,304,66,q)
for j,(lab,p) in enumerate([('WŁASNY KONIEC',SongManual),('PĘTLA UTWORU',SongLoop),('WCZYTAJ NAZWY',LoadNames),('TEST MIDI',TestNote)]):c.append(button('set'+str(p),(18+j*310,143,304,45),p,lab,'#1378cc'))
for j,(lab,p,q) in enumerate([('Swing %',StepSwing,14),('Szansa %',StepChance,10),('Velocity nowych nut',DefaultVel,6),('Pierwszy pad MIDI',PadBase,2)]):field(d,c,lab,p,18+j*310,193,304,66,q)
c.append(button('pmode',(18,264,218,49),PadMode,'PADY: WYBÓR NUT','#1378cc'))
c.append(button('pbank',(244,264,188,49),PadBank,'PADY 17–32','#1378cc'))
c.append(button('pmute',(440,264,183,49),StepMute,'WYCISZ PATTERN','#bd3648'))
c.append(button('live',(631,264,202,49),Live,'MIDI NA ŻYWO','#16865e'))
readout(d,c,'OSTATNI PAD',PadLast,841,264,202,49);readout(d,c,'ODEBRANE NUTY',PadEvents,1051,264,205,49)
for j,(lab,p) in enumerate([('KONIEC +128',SongLenUp),('POCZĄTEK +128',LoopStartUp),('PĘTLA +128',LoopEndUp),('KOPIA PATTERNU',Copy)]):c.append(button('ext'+str(p),(18+j*310,318,304,43),p,lab,'#1378cc'))
c.append(button('song-export',(18,366,405,48),SaveSong,'EKSPORT UTWORU MIDI','#16865e'));c.append(button('pattern-export',(431,366,405,48),Save,'EKSPORT PATTERNU','#16865e'));readout(d,c,'STAN EKSPORTU',ExportStatusParam,844,366,412,48)
for j,(lab,p) in enumerate([('MIDI',Ready),('ZEGAR MPC',HostStatus),('PORTY MIDI',PortCount),('ODBIORCY PORTU',SelectedReceivers)]):readout(d,c,lab,p,18+j*310,420,304,53)
for j in range(8):readout(d,c,'PORT '+chr(65+j),SubA if j==0 else SubB if j==1 else PortSubC+j-2,18+j*155,478,148,54)
readout(d,c,'WYSŁANE NUTY',Sent,18,537,304,50);readout(d,c,'BŁĘDY MIDI',SendErrors,330,537,304,50);readout(d,c,'NAZWA UTWORU',SongTitle,642,537,614,50)
txt(d,(18,606),'Pady: domyślnie kroki wybranego rzędu. Wybierz pierwszy numer MIDI, jeśli mapa padów jest inna.',16,'#d4e7ed','lm')
finish(3,im,c,qs,[])
# Every mapped discrete parameter gets an exact choice count.
rep={}
def choices(p,labels):rep[p]=list(map(str,labels))
for p in (StepSelect,PianoSelect,SongSelect,ExportSelect):choices(p,[f'P{i}' for i in range(1,129)])
for p in (StepPort,PianoPort,LivePort):choices(p,['Jerzy '+chr(65+i) for i in range(8)])
for p in (StepChannel,PianoChannel,LiveChannel):choices(p,range(1,17))
for p in (StepVel,PianoVel,DefaultVel):choices(p,range(1,128))
for p in (StepLength,PianoBars,SongLengthFine,LoopStartFine,LoopEndFine):choices(p,range(1,129))
choices(StepSwing,range(51));choices(StepChance,range(101));choices(PadBase,range(113));choices(Grid,['1/4','1/8','1/16','1/32','1/4T','1/8T','1/16T','1/32T']);choices(SongGrid,['Bar']+rep[Grid]);choices(SongZoom,rep[SongGrid]);choices(Duration,["1/64T","1/64","1/32T","1/32","1/16T","1/32.","1/16","1/8T","1/16.","1/8","1/4T","1/8.","1/4","1/2T","1/4.","1/2","1/1T","1/2.","1/1","1/1.","2/1"]);choices(SongPort,[f'{i*4+1}-{i*4+4}' for i in range(8)]);choices(TrackMidi,[f'{chr(65+r//16)}:{r%16+1}' for r in range(128)]);choices(Mode,['Pattern','Song','Pattern'])
choices(NameAlias,['Własna / port','Kick','Snare','Hi-hat','Drums','Percussion','Bass','Sub Bass','Piano','Keys','Organ','Synth','Lead','Pad','Strings','Guitar','Acoustic','Brass','Vocal','FX','Sampler','DrumSynth','Hype','TubeSynth']);choices(TrackAlias,rep[NameAlias])
for p,n in [(RackBase,125),(PianoBase,121),(RowPitch,128)]:choices(p,[f'{["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"][i%12]}{i//12-1} / {i}' for i in range(n)])
choices(RackRow,range(1,5))
choices(RackZoom,['32','16']);choices(ClipTool,['Dodaj / wybierz','Dodaj','Przenieś','Kopiuj'])
put(pd,'replacementStrings',[g.obj(('key',f'Parameter {p}'),('value',v)) for p,v in rep.items()])
put(pd,'tabs',get(pd,'tabs')[:4])
(out/'TUI.json').write_text(g.dump_json(t)+'\n')
q={'version':4,'info':{'version':1,'type':'CompleteDescription'},'Screen Mode Q-Links':{'version':4,'map':maps},'Program Mode Q-Links':maps[0]['Q-Links']}
for name in ['Q-Links.json','Q-Links - 1by4.json']:(out/name).write_text(json.dumps(q,indent=2)+'\n')
for name in g.referenced_images(t,set()):assert (out/name).is_file(),name
print('Four MIDI pages: large rack, absolute durations, continuous note bars, pad diagnostics, explicit Q-Link map verified')
