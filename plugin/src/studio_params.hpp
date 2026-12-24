#pragma once
namespace jerzy {
enum P {
 Ready=0,Enable,Mode,Panic,Transpose,
 StepSelect,StepAdd,StepPort,StepChannel,StepLength,StepVel,StepSwing,StepChance,StepMute,
 PianoSelect,PianoAdd,PianoPort,PianoChannel,PianoBars,PianoVel,Grid,Duration,Octave,PianoPage,
 SongSelect,SongPort,SongGroup,SongPage,
 ExportBars,Save,ExportStatusParam,Live,LivePort,LiveChannel,Feedback,Copy,ExportSelect,PlayPosition,
 StepOn=38,StepPitch=70,SongCell=102,PianoCell=166,RouteLabel=262,ParamCount=270
};
}
