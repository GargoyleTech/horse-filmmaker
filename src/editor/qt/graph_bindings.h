#pragma once
#include "timeline_bindings.h"
// The first 41 commands follow CQGraphEditorWindow's action table in
// shared/softgewindowactions/body.inc. Keep settings IDs independent of UI text.
struct GraphBindings : TimelineBindings {
    enum Command {
        Cut,
        Copy,
        Paste,
        ToggleShowOutliner,
        TogglePreviewEditTime,
        TogglePasteConnectMode,
        SetPasteModeMerge,
        SetPasteModeInsert,
        SetPasteModeOverwrite,
        SetAddKeyModeCurveFit,
        SetAddKeyModeLinear,
        SetAddKeyModeSpline,
        SetAddKeyModeStepped,
        SetPrimaryOperationSelect,
        SetPrimaryOperationDragKeys,
        SetPrimaryOperationPan,
        SetPrimaryOperationScaleKeys,
        SetPrimaryOperationZoom,
        TangentsLinear,
        TangentsFlat,
        TangentsSpline,
        TangentsStep,
        TangentsUnified,
        TangentsIsometric,
        TangentsWeighted,
        TangentsUnweighted,
        TangentsLinearFree,
        TangentsFlatFree,
        TangentsSplineFree,
        TangentsStepFree,
        TangentsUnifiedFree,
        TangentsIsometricFree,
        Reevaluate,
        FrameSelection,
        DeleteSelectedKeys,
        RemoveSelectedKeys,
        AddKeyAtHead,
        ClearSelection,
        ToggleOffsetMode,
        ToggleAutoFrameMode,
        ToggleCurveNormalization,
        SelectAuthored,
        PreviousKey,
        NextKey,
        InsertAtHead,
        ToggleToolbar,
        ToggleDisplayGrid,
        AddRevolutions,
        Count
    };
    explicit GraphBindings(QWidget *owner){
        auto add=[&](const char *id,const char *label,const char *binding){
            append(owner,"GraphEditor",id,label,binding);
            actions.last()->setProperty("graphCommand",true);
        };
        add("Cut","Cut","Ctrl+X");
        add("Copy","Copy","Ctrl+C");
        add("Paste","Paste","Ctrl+V");
        add("ToggleShowOutliner","Show Outliner","");
        add("TogglePreviewEditTime","Preview Edit Time","");
        add("TogglePasteConnectMode","Paste Connect Mode","");
        add("SetPasteModeMerge","Merge","");
        add("SetPasteModeInsert","Insert","");
        add("SetPasteModeOverwrite","Overwrite","");
        add("SetAddKeyModeCurveFit","Curve Fit","");
        add("SetAddKeyModeLinear","Linear","");
        add("SetAddKeyModeSpline","Spline","");
        add("SetAddKeyModeStepped","Stepped","");
        add("SetPrimaryOperationSelect","Select","Q");
        add("SetPrimaryOperationDragKeys","Drag","W");
        add("SetPrimaryOperationPan","Pan","E");
        add("SetPrimaryOperationScaleKeys","Scale","R");
        add("SetPrimaryOperationZoom","Zoom","T");
        add("TangentsLinear","Tangents Linear","1");
        add("TangentsFlat","Tangents Flat","2");
        add("TangentsSpline","Tangents Spline","3");
        add("TangentsStep","Tangents Step","4");
        add("TangentsUnified","Tangents Unified","5");
        add("TangentsIsometric","Tangents Isometric","6");
        add("TangentsWeighted","Tangents Weighted","7");
        add("TangentsUnweighted","Tangents Unweighted","8");
        add("TangentsLinearFree","Tangents Linear Free","Ctrl+1");
        add("TangentsFlatFree","Tangents Flat Free","Ctrl+2");
        add("TangentsSplineFree","Tangents Spline Free","Ctrl+3");
        add("TangentsStepFree","Tangents Step Free","Ctrl+4");
        add("TangentsUnifiedFree","Tangents Unified Free","Ctrl+5");
        add("TangentsIsometricFree","Tangents Isometric Free","Ctrl+6");
        add("Reevaluate","Reevaluate","Enter");
        add("FrameSelection","Frame Selection","F");
        add("DeleteSelectedKeys","Delete Keys","Del");
        add("RemoveSelectedKeys","Remove Keys","Alt+Del");
        add("AddKeyAtHead","Add Key at Head","M");
        add("ClearSelection","Clear Selection","");
        add("ToggleOffsetMode","Toggle Offset","");
        add("ToggleAutoFrameMode","Toggle Auto Frame","");
        add("ToggleCurveNormalization","Toggle Curve Normalization","");
        add("SelectAuthored","Select Authored Keys","Ctrl+A");
        add("PreviousKey","Previous Key","[");
        add("NextKey","Next Key","]");
        add("InsertAtHead","Insert Key","Ins");
        add("ToggleToolbar","Show Toolbar","");
        add("ToggleDisplayGrid","Display Grid","");
        actions.last()->setCheckable(true);
        actions.last()->setChecked(true);
        add("AddRevolutions","Add Revolutions...","");
        Q_ASSERT(actions.size()==Count);
    }
};
