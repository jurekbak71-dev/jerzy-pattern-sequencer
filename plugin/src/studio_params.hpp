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
 StepLED=292, PianoLED=324, SongLED=332, FocusStep=340, FocusPitch=341, BarsMinus=342, BarsPlus=343, SendErrors=344, SongGrid=345,Repeats,Source,SampleFile,ReloadWav,Gain,Pan,TrimStart,TrimEnd,FitWav,AudioStatus,FocusVel,AdjustBase,WaveBase=AdjustBase+74,ParamCount=WaveBase+32
};
constexpr int AdjustTargets[]={StepSelect,StepPort,StepChannel,StepLength,StepVel,StepSwing,StepChance,FocusStep,FocusPitch,PianoSelect,PianoPort,PianoChannel,PianoBars,PianoVel,Grid,Duration,Octave,SongSelect,SongPort,SongGroup,Transpose,LivePort,LiveChannel,PadBase,NameRoute,NameAlias,ExportSelect,ExportBars,SongGrid,Repeats,Source,SampleFile,Gain,Pan,TrimStart,TrimEnd,FocusVel};
}
