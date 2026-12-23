#pragma once
#include "timeline_bindings.h"
// CQMotionEditor::SetController 0x117410, followed by x64 menu commands.
struct MotionBindings : TimelineBindings {
    enum Command {
        SelectAllTime,
        CutSamples,
        CopySamples,
        PasteSamples,
        DeleteSamples,
        AddBookmarkAtHead,
        AddBookmarkAtTimeSelection,
        SetFalloffInterpolationLinear,
        SetFalloffInterpolationEaseIn,
        SetFalloffInterpolationEaseOut,
        SetFalloffInterpolationEaseInOut,
        FrameSelection,
        AutofallOffToBookmarksMode,
        ToggleFloatingModificationLayer,
        ToggleDeleteAddsSamplesAtEdges,
        ToggleBookmarksAttachedToLogs,
        SelectCurrentShot,
        AttachTimeSelection,
        EditTimeSelection,
        ShowSamplePoints,
        ShowWaveform,
        SetTransformMode,
        SetOverwriteMode,
        SetOffsetMode,
        FrameTimeSelection,
        Count
    };
    explicit MotionBindings(QWidget *owner){
        auto add=[&](const char *id,const char *label,const char *binding){
            append(owner,"MotionEditor",id,label,binding);
            actions.last()->setProperty("motionCommand",true);
        };
        add("SelectAllTime","Select All Time","Ctrl+A");
        add("CutSamples","Cut Samples","Ctrl+X");
        add("CopySamples","Copy Samples","Ctrl+C");
        add("PasteSamples","Paste Samples","Ctrl+V");
        add("DeleteSamples","Delete Samples","Del");
        add("AddBookmarkAtHead","Add Bookmark at Head","M");
        add("AddBookmarkAtTimeSelection","Add Bookmarks at Time Selection Edges","Alt+M");
        add("SetFalloffInterpolationLinear","Set Falloff Interpolation Linear","1");
        add("SetFalloffInterpolationEaseIn","Set Falloff Interpolation Ease In","2");
        add("SetFalloffInterpolationEaseOut","Set Falloff Interpolation Ease Out","3");
        add("SetFalloffInterpolationEaseInOut","Set Falloff Interpolation Ease InOut","4");
        add("FrameSelection","Frame Selection","F");
        add("AutofallOffToBookmarksMode","Autofalloff to Bookmarks Enabled","");
        add("ToggleFloatingModificationLayer","Floating Modification Layer Enabled","");
        add("ToggleDeleteAddsSamplesAtEdges","Delete Adds Samples At Edges","");
        add("ToggleBookmarksAttachedToLogs","Bookmarks Attached To Log Data","");
        add("SelectCurrentShot","Select Current Shot","");
        add("AttachTimeSelection","Attach Time Selection to Playhead","");
        add("EditTimeSelection","Edit Time Selection...","");
        add("ShowSamplePoints","Show Sample Points","");
        add("ShowWaveform","Show Waveform","");
        add("SetTransformMode","Transform","");
        add("SetOverwriteMode","Overwrite","");
        add("SetOffsetMode","Offset","");
        add("FrameTimeSelection","Frame Time Selection","");
        Q_ASSERT(actions.size()==Count);
    }
};
