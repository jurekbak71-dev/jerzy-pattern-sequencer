#pragma once
namespace jerzy {
enum P {
 Ready=0,Enable,Mode,Panic,Transpose,
 StepSelect,StepAdd,StepPort,StepChannel,StepLength,StepVel,StepSwing,StepChance,StepMute,
 PianoSelect,PianoAdd,PianoPort,PianoChannel,PianoBars,PianoVel,Grid,Duration,Octave,PianoPage,
 SongSelect,SongPort,SongGroup,SongPage,
 ExportBars,Save,ExportStatusParam,Live,LivePort,LiveChannel,Feedback,Copy,ExportSelect,PlayPosition,
 StepOn=38,StepPitch=70,SongCell=102,PianoCell=166,RouteLabel=262,
 StepPage=270,PadEdit,PadBank,PadBase,TestNote,SubA,SubB,Sent,HostStatus,PatternTarget,SongTitle,
 NameRoute,NameAlias,LoadNames,StepPrev,StepNext,PianoPrev,PianoNext,SongPrev,SongNext,PatternPrev,PatternNext,
 StepLED=292, PianoLED=324, SongLED=332, FocusStep=340, FocusPitch=341, BarsMinus=342, BarsPlus=343, SendErrors=344, SongGrid=345,Repeats,Source,SampleFile,ReloadWav,Gain,Pan,TrimStart,TrimEnd,FitWav,AudioStatus,FocusVel,AdjustBase,WaveBase=AdjustBase+74,DefaultVel=WaveBase+32,LengthBankDown,LengthBankUp,LengthView,PianoEdit,PianoFocusView,
 SongManual,SongLengthFine,SongLengthRead,SongLenDown,SongLenUp,SongLoop,LoopStartFine,LoopEndFine,LoopStartRead,LoopEndRead,LoopStartDown,LoopStartUp,LoopEndDown,LoopEndUp,SongStatus,
 TrackFocus,TrackAudio,TrackMidi,TrackMute,TrackSolo,TrackAlias,AppendClip,
 BrowserEntry,BrowserOpen,BrowserUp,BrowserLoad,BrowserPreview,BrowserDir,BrowserStatus,BrowserPage,BrowserPrev,BrowserNext,BrowserRoot,
 TrackSelectBase,StepVelBase=TrackSelectBase+8,ExtraAdjustBase=StepVelBase+32,SongZoom=ExtraAdjustBase+16,ClipTool,BrowserUse,DeleteClip,DuplicateClip,MoveBack,MoveForward,TrimLeft,TrimRight,ExtendRight,SplitClip,ClipInfo,SongWav,CursorInfo,ZoomMinus,ZoomPlus,SongHit2,SongVisual=SongHit2+64,SongLED2=SongVisual+128,RecArm=SongLED2+8,RecStop,InputMonitor,InputPeak,RecState,BrowserSystem,BrowserFileBase,BrowserPickBase=BrowserFileBase+8,PatternSampleName=BrowserPickBase+8,RackBase,RackRow,RackEdit,RackZoom,RowPrev,RowNext,RowPitch,PianoBase,SaveSong,RackNote=SaveSong+1,RackTouch=RackNote+4,RackHit=RackTouch+128,RackVisual=RackHit+4,RackAdjust=RackVisual+128,PatternRoute=RackAdjust+12,RouteMinus,RoutePlus,MatchRoute,AfterClip,ClipPrev,ClipNext,SongPress, RackPress=SongPress+64, PianoPress=RackPress+128, PianoVisual=PianoPress+64, PortSubC=PianoVisual+64, PortCount=PortSubC+6, SelectedReceivers, PadMode, PadLast, PadEvents, DeleteNote, ClearNote, SelectedLength, PianoKey, ParamCount=PianoKey+8
};
constexpr int AdjustTargets[]={StepSelect,StepPort,StepChannel,StepLength,StepVel,StepSwing,StepChance,FocusStep,FocusPitch,PianoSelect,PianoPort,PianoChannel,PianoBars,PianoVel,Grid,Duration,Octave,SongSelect,SongPort,SongGroup,Transpose,LivePort,LiveChannel,PadBase,NameRoute,NameAlias,ExportSelect,ExportBars,SongGrid,Repeats,Source,SampleFile,Gain,Pan,TrimStart,TrimEnd,FocusVel};
constexpr int ExtraAdjustTargets[]={DefaultVel,SongLengthFine,LoopStartFine,LoopEndFine,TrackFocus,TrackMidi,TrackAlias,BrowserEntry};
}
