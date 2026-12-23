#pragma once
#include "timeline_bindings.h"
// CQTimelineEditor::CreateActions 0x175e70. Keep the original gestures for
// dispatch to the same edit handlers used by the clip bin and Edit menu.
struct ClipBindings : TimelineBindings {
    enum Command { DeleteRight,DeleteLeft,Blade,BladeBake,SelectAll,Deselect,Preview,
                   Cut,Copy,Paste,Toggle,Duplicate,InsertBefore,InsertAfter,Ripple,AlternateMute,Camera,CreateGroup,
                   SetActiveMovie,SetClipName,
                   SetClipColor,
                   SetClipText,
                   SetTimeScale,
                   BakeTimeScale,
                   BakeTimeScaleRecursively,
                   SetTimeOffset,
                   BakeTimeOffset,
                   SetClipOverlayAlpha,
                   SetClipOverlay,
                   SetFadeTimes,
                   AuditionFile,
                   SetVolume,
                   ShowWaveformOnSelectedSoundClips,
                   HideWaveformOnSelectedSoundClips,
                   RecalculateWaveformOnSelectedSoundClips,
                   OpenInExplorer,ChangeSound,ExportFilm,ExportSound,ExportSequence,ExportTrack,ExportGroup,
                   // Retail 0x11a/0x11b (registered between SetFadeTimes and
                   // SetActiveMovie); appended so the index ranges above hold.
                   RebuildThumbnails,SetNewCamera,
                   // Retail 0xd1 and 0x101..0x103 (m_pAction104, 1dc, 1e0, 1e4, 1e8);
                   // appended so the ranges above hold. runClipCommand routes them.
                   ToggleExpandTrackGroup,ChangeCamera,MoveTrackGroupsToNewFile,UnloadTrackGroups,LoadTrackGroups,
                   // Retail 0x128..0x12a (m_pAction28c, 290, 294), bindable with no
                   // default key. runClipCommand routes them before the property range.
                   ReplaceWithNextShot,ReplaceWithGap,ReplaceWithBlack };
    QList<QKeyCombination> original;
    explicit ClipBindings(QWidget *owner){
        auto add=[&](const char *id,const char *name,const char *key){
            append(owner,"ClipEditor",id,name,key);
            actions.last()->setProperty("clipCommand",true);
            auto keySequence=actions.last()->shortcut();
            original.append(keySequence.isEmpty()?QKeyCombination():keySequence[0]);
        };
        add("RemoveSelectedClipsAndSelectToTheRight","Delete Clips and Select to Right","Del");
        add("RemoveSelectedClipsAndSelectToTheLeft","Delete Clips and Select to Left","Backspace");
        add("BladeClips","Blade Clips","Shift+B");
        add("BladeClipsAndBakeOffset","Blade Clips And Bake Offset","B");
        add("SelectAll","Select All","Ctrl+A");
        add("DeselectAll","Deselect All","Esc");
        add("PreviewSelectedSoundClips","Preview Sound Clips","L");
        add("Cut","Cut","Ctrl+X");
        add("Copy","Copy","Ctrl+C");
        add("Paste","Paste","Ctrl+V");
        add("HideTrackGroup","Mute or Unmute Selected Clips","V");
        add("DuplicateSelection","Duplicate Selected Clips","Ctrl+D");
        add("InsertShotBefore","Insert Shot Before","Shift+Ins");
        add("InsertShotAfter","Insert Shot After","Ins");
        add("RippleDeleteSelection","Ripple Delete Selection","Shift+Del");
        add("AlternateMute","Mute or Unmute Selected Clips (Alternate)","Shift+M");
        add("CreateCameraAtHead","Create Camera","C");
        add("CreateGroupFromSelectedClips","Create Group","G");
        add("SetActiveMovie","Set Active Movie","");
        add("SetClipName","Set Clip Name","");actions.last()->setData(QByteArray("name"));
        add("SetClipColor","Set Clip Color","");actions.last()->setData(QByteArray("color"));
        add("SetClipText","Set Clip Text","");actions.last()->setData(QByteArray("text"));
        add("SetTimeScale","Set Time Scale","");actions.last()->setData(QByteArray("scale"));
        add("BakeTimeScale","Bake Time Scale","");actions.last()->setData(QByteArray("bake"));
        add("BakeTimeScaleRecursively","Bake Time Scale Recursively","");actions.last()->setData(QByteArray("recursive"));
        add("SetTimeOffset","Set Time Offset","");actions.last()->setData(QByteArray("offset"));
        add("BakeTimeOffset","Bake Time Offset","");actions.last()->setData(QByteArray("bakeOffset"));
        add("SetClipOverlayAlpha","Set Clip Overlay Alpha","");actions.last()->setData(QByteArray("alpha"));
        add("SetClipOverlay","Set Clip Overlay","");actions.last()->setData(QByteArray("overlay"));
        add("SetFadeTimes","Set Fade Times","");actions.last()->setData(QByteArray("fade"));
        add("PlaySound","Play Sound","");actions.last()->setData(QByteArray("play"));
        add("SetVolume","Set Volume","");actions.last()->setData(QByteArray("volume"));
        add("ShowWaveformOnSelectedSoundClips","Show Waveform","");actions.last()->setData(QByteArray("show"));
        add("HideWaveformOnSelectedSoundClips","Hide Waveform","");actions.last()->setData(QByteArray("hide"));
        add("RecalculateWaveformOnSelectedSoundClips","Recalculate Waveform","");actions.last()->setData(QByteArray("recalculate"));
        add("OpenInExplorer","Open Sound File in Explorer","");actions.last()->setData(QByteArray("explorer"));
        add("ChangeSound","Change Sound","");actions.last()->setData(QByteArray("change"));
        add("ExportFilmClipsToFile","Export Film Clips to File","");
        add("ExportSoundClipsToFile","Export Sound Clips to File","");
        add("ExportSequenceToFile","Export Sequence to File","");
        add("ExportTrackToFile","Export Track to File","");
        add("ExportTrackGroupToFile","Export Track Group To File","");
        add("RebuildThumbnails","Rebuld Thumbnails","");     // sic, retail text
        add("SetNewCamera","Set New Camera","");             // retail: CreateNewCameraNoScene, same as Create Camera
        add("ToggleExpandTrackGroup","Toggle Track Group Expansion","");
        add("ChangeCamera","Change Camera","");
        add("MoveTrackGroupsToNewFile","Move Track Groups to New File","");
        add("UnloadTrackGroups","Unload Track Groups","");
        add("LoadTrackGroups","Load Track Groups","");
        add("RemoveSelectedClips","Replace with next Shot","");
        add("RemoveSelectedClipsAndLeaveGap","Replace with Gap","");
        add("RemoveSelectedClipsAndLeaveBlack","Replace with Black","");
    }
};
