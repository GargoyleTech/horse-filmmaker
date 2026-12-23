// Session defaults from the workspace blank session created with the File menu.
// The writer assigns fresh element IDs for every document.
static void defaultSession(DmxWriter &doc,const QString &name,const QString &map,float fps,int ticks){
    doc.add("DmElement","session"); // 0
    doc.add("DmElement","sessionSettings"); // 1
    doc.add("DmElement","sharedPresetGroupSettings"); // 2
    doc.add("DmElement","movieSettings"); // 3
    doc.add("DmElement","posterSettings"); // 4
    doc.add("DmElement","renderSettings"); // 5
    doc.add("DmElement","ProgressiveRefinementSettings"); // 6
    doc.add("DmeProceduralPresetSettings","proceduralPresets"); // 7
    doc.add("DmeGraphEditorState","graphEditorState"); // 8
    doc.add("DmeTimeSelection","timeSelection"); // 9
    doc.add("DmeFilmClip",name.toUtf8()); // 10
    doc.add("DmeTrackGroup","subClipTrackGroup"); // 11
    doc.add("DmeTrack","Film"); // 12
    doc.add("DmeFilmClip","shot1"); // 13
    doc.add("DmeBookmarkSet","Default Set"); // 14
    doc.add("DmeTimeFrame","unnamed"); // 15
    doc.add("DmeBookmarkSet","Default Set"); // 16
    doc.add("DmeTrackGroup","Sound"); // 17
    doc.add("DmeTrack","Dialog"); // 18
    doc.add("DmeTrack","Music"); // 19
    doc.add("DmeTrack","Effects"); // 20
    doc.add("DmeTrackGroup","Overlay"); // 21
    doc.add("DmeTrack","Effects"); // 22
    doc.add("DmeTimeFrame","unnamed"); // 23
    doc.set(0,"activeClip",1,word(10));
    doc.set(0,"miscBin",15,refs({}));
    doc.set(0,"cameraBin",15,refs({}));
    doc.set(0,"clipBin",15,refs({10}));
    doc.set(0,"settings",1,word(1));
    doc.set(1,"timeSelection",1,word(9));
    doc.set(1,"graphEditorState",1,word(8));
    doc.set(1,"proceduralPresets",1,word(7));
    doc.set(1,"renderSettings",1,word(5));
    doc.set(1,"posterSettings",1,word(4));
    doc.set(1,"movieSettings",1,word(3));
    doc.set(1,"sharedPresetGroupSettings",1,word(2));
    doc.set(2,"presetGroupInfos",15,refs({}));
    doc.set(3,"videoTarget",2,word(6));
    doc.set(3,"audioTarget",2,word(2));
    doc.set(3,"stereoscopic",4,flag(0));
    doc.set(3,"stereoSingleFile",4,flag(0));
    doc.set(3,"clearDecals",4,flag(0));
    doc.set(3,"width",2,word(1280));
    doc.set(3,"height",2,word(720));
    doc.set(3,"filename",5,doc.text(""));
    doc.set(4,"width",2,word(1920));
    doc.set(4,"height",2,word(1080));
    doc.set(4,"DPI",2,word(300));
    doc.set(4,"units",2,word(0));
    doc.set(4,"constrainAspect",4,flag(1));
    doc.set(4,"heightInPixels",4,flag(1));
    doc.set(4,"widthInPixels",4,flag(1));
    doc.set(5,"frameRate",3,real(fps));
    doc.set(5,"lightAverage",2,word(0));
    doc.set(5,"modelLod",2,word(0));
    doc.set(5,"engineCameraEffects",4,flag(0));
    doc.set(5,"ambientOcclusionMode",2,word(1));
    doc.set(5,"showAmbientOcclusion",2,word(0));
    doc.set(5,"drawGameRenderablesMask",2,word(216));
    doc.set(5,"drawToolRenderablesMask",2,word(15));
    doc.set(5,"toneMapScale",3,real(1));
    doc.set(5,"ProgressiveRefinement",1,word(6));
    doc.set(6,"on",4,flag(1));
    doc.set(6,"useDepthOfField",4,flag(1));
    doc.set(6,"overrideDepthOfFieldQuality",4,flag(0));
    doc.set(6,"overrideDepthOfFieldQualityValue",2,word(1));
    doc.set(6,"useMotionBlur",4,flag(1));
    doc.set(6,"overrideMotionBlurQuality",4,flag(0));
    doc.set(6,"overrideMotionBlurQualityValue",2,word(1));
    doc.set(6,"useAntialiasing",4,flag(1));
    doc.set(6,"overrideShutterSpeed",4,flag(0));
    doc.set(6,"overrideShutterSpeedValue",3,real(0.020833334));
    doc.set(7,"jitterscale",3,real(1));
    doc.set(7,"smoothscale",3,real(1));
    doc.set(7,"jitterscale_vector",3,real(2.5));
    doc.set(7,"smoothscale_vector",3,real(2.5));
    doc.set(7,"jitteriterations",2,word(5));
    doc.set(7,"smoothiterations",2,word(5));
    doc.set(7,"staggerinterval",7,word(833));
    doc.set(8,"displayGrid",4,flag(1));
    doc.set(9,"enabled",4,flag(0));
    doc.set(9,"relative",4,flag(0));
    doc.set(9,"falloff_left",7,word(-2147483647));
    doc.set(9,"falloff_right",7,word(2147483647));
    doc.set(9,"hold_left",7,word(-2147483647));
    doc.set(9,"hold_right",7,word(2147483647));
    doc.set(9,"interpolator_left",2,word(6));
    doc.set(9,"interpolator_right",2,word(6));
    doc.set(9,"threshold",3,real(0.000500000024));
    doc.set(9,"resampleinterval",7,word(100));
    doc.set(9,"recordingstate",2,word(3));
    doc.set(10,"timeFrame",1,word(23));
    doc.set(10,"color",8,word(0));
    doc.set(10,"text",5,doc.text(""));
    doc.set(10,"mute",4,flag(0));
    doc.set(10,"trackGroups",15,refs({17,21}));
    doc.set(10,"displayScale",3,real(1));
    doc.set(10,"materialOverlay",1,word(-1));
    doc.set(10,"mapname",5,doc.text(map.toUtf8()));
    doc.set(10,"camera",1,word(-1));
    doc.set(10,"monitorCameras",15,refs({}));
    doc.set(10,"activeMonitor",2,word(-1));
    doc.set(10,"scene",1,word(-1));
    doc.set(10,"aviFile",5,doc.text(""));
    doc.set(10,"fadeIn",7,word(0));
    doc.set(10,"fadeOut",7,word(0));
    doc.set(10,"inputs",15,refs({}));
    doc.set(10,"operators",15,refs({}));
    doc.set(10,"useAviFile",4,flag(0));
    doc.set(10,"animationSets",15,refs({}));
    doc.set(10,"bookmarkSets",15,refs({16}));
    doc.set(10,"activeBookmarkSet",2,word(0));
    doc.set(10,"subClipTrackGroup",1,word(11));
    doc.set(10,"volume",3,real(1));
    doc.set(10,"concommands",19,word(0));
    doc.set(10,"convars",19,word(0));
    doc.set(11,"tracks",15,refs({12}));
    doc.set(11,"visible",4,flag(1));
    doc.set(11,"mute",4,flag(0));
    doc.set(11,"displayScale",3,real(1));
    doc.set(11,"minimized",4,flag(0));
    doc.set(11,"volume",3,real(1));
    doc.set(11,"forcemultitrack",4,flag(0));
    doc.set(12,"children",15,refs({13}));
    doc.set(12,"collapsed",4,flag(0));
    doc.set(12,"mute",4,flag(0));
    doc.set(12,"synched",4,flag(1));
    doc.set(12,"clipType",2,word(3));
    doc.set(12,"volume",3,real(1));
    doc.set(12,"displayScale",3,real(1));
    doc.set(13,"timeFrame",1,word(15));
    doc.set(13,"color",8,word(0));
    doc.set(13,"text",5,doc.text(""));
    doc.set(13,"mute",4,flag(0));
    // Camera channels and animation set are linked by build().
    doc.set(13,"displayScale",3,real(1));
    doc.set(13,"materialOverlay",1,word(-1));
    doc.set(13,"mapname",5,doc.text(""));
    doc.set(13,"camera",1,word(26));
    doc.set(13,"monitorCameras",15,refs({}));
    doc.set(13,"activeMonitor",2,word(-1));
    doc.set(13,"scene",1,word(24));
    doc.set(13,"aviFile",5,doc.text(""));
    doc.set(13,"fadeIn",7,word(0));
    doc.set(13,"fadeOut",7,word(0));
    doc.set(13,"inputs",15,refs({}));
    doc.set(13,"operators",15,refs({}));
    doc.set(13,"useAviFile",4,flag(0));
    doc.set(13,"bookmarkSets",15,refs({14}));
    doc.set(13,"activeBookmarkSet",2,word(0));
    doc.set(13,"subClipTrackGroup",1,word(-1));
    doc.set(13,"volume",3,real(1));
    doc.set(13,"concommands",19,word(0));
    doc.set(13,"convars",19,word(0));
    doc.set(14,"bookmarks",15,refs({}));
    doc.set(15,"start",7,word(0));
    doc.set(15,"duration",7,word(ticks));
    doc.set(15,"offset",7,word(0));
    doc.set(15,"scale",3,real(1));
    doc.set(16,"bookmarks",15,refs({}));
    doc.set(17,"tracks",15,refs({18,19,20}));
    doc.set(17,"visible",4,flag(1));
    doc.set(17,"mute",4,flag(0));
    doc.set(17,"displayScale",3,real(1));
    doc.set(17,"minimized",4,flag(0));
    doc.set(17,"volume",3,real(1));
    doc.set(17,"forcemultitrack",4,flag(0));
    doc.set(18,"children",15,refs({}));
    doc.set(18,"collapsed",4,flag(0));
    doc.set(18,"mute",4,flag(0));
    doc.set(18,"synched",4,flag(1));
    doc.set(18,"clipType",2,word(1));
    doc.set(18,"volume",3,real(1));
    doc.set(18,"displayScale",3,real(1));
    doc.set(19,"children",15,refs({}));
    doc.set(19,"collapsed",4,flag(0));
    doc.set(19,"mute",4,flag(0));
    doc.set(19,"synched",4,flag(1));
    doc.set(19,"clipType",2,word(1));
    doc.set(19,"volume",3,real(1));
    doc.set(19,"displayScale",3,real(1));
    doc.set(20,"children",15,refs({}));
    doc.set(20,"collapsed",4,flag(0));
    doc.set(20,"mute",4,flag(0));
    doc.set(20,"synched",4,flag(1));
    doc.set(20,"clipType",2,word(1));
    doc.set(20,"volume",3,real(1));
    doc.set(20,"displayScale",3,real(1));
    doc.set(21,"tracks",15,refs({22}));
    doc.set(21,"visible",4,flag(1));
    doc.set(21,"mute",4,flag(0));
    doc.set(21,"displayScale",3,real(1));
    doc.set(21,"minimized",4,flag(0));
    doc.set(21,"volume",3,real(1));
    doc.set(21,"forcemultitrack",4,flag(0));
    doc.set(22,"children",15,refs({}));
    doc.set(22,"collapsed",4,flag(0));
    doc.set(22,"mute",4,flag(0));
    doc.set(22,"synched",4,flag(1));
    doc.set(22,"clipType",2,word(2));
    doc.set(22,"volume",3,real(1));
    doc.set(22,"displayScale",3,real(1));
    doc.set(23,"start",7,word(0));
    doc.set(23,"duration",7,word(ticks));
    doc.set(23,"offset",7,word(0));
    doc.set(23,"scale",3,real(1));
}
