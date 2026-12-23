// RecordGameDialog updateUI and the per-dialog keys at 0x1025e0.
// Require a fresh choice before opening a microphone or playing a demo.
const QString prefix="RecordGameDialog/";
QMap<QString,QCheckBox*> flags={
    {"recordCameraPos",&position},{"recordCameraAng",&rotation},{"recordCameraFOV",&fov},
    {"recordPlayers",&players},{"recordCombatChars",&combat},{"recordProps",&props},
    {"recordMiscEnts",&misc},{"recordBrushModels",&brushes},{"recordEffects",&events},
    {"recordParticles",&particleSystems},{"recordSprites",&sprites},{"recordSounds",&sounds},
    {"TeleportPlayer",&snap},{"ViewPlayerCam",&viewPlayer},{"NoClip",&noclip}
};
for(auto it=flags.cbegin();it!=flags.cend();++it){
    auto box=it.value();
    box->setObjectName(it.key()+"CheckBox");
    if(box->isEnabled())box->setChecked(settings.value(prefix+it.key(),box->isChecked()).toBool());
}
viewPlayer.setObjectName("viewFromPlayerCheckBox");snap.setObjectName("snapPlayerCheckBox");
noclip.setObjectName("noclipCheckBox");stationary.setObjectName("skipStationaryEntsCheckBox");
narration.setObjectName("recordNarrationCheckBox");fromStart.setObjectName("recordStartOfSeqCheckBox");
firstPerson.setObjectName("firstPersonCameraRadioButton");thirdPerson.setObjectName("thirdPersonCameraRadioButton");
waitForStart.setChecked(settings.value(prefix+"WaitForStart",false).toBool());
bool canPlayCues=qgetenv("SFM_QT_SILENT").isEmpty();
cues.setChecked(canPlayCues && settings.value(prefix+"StatusSounds",true).toBool());
stationary.setChecked(!settings.value(prefix+"RecordStationary",true).toBool());
// setupUi checks thirdPersonCameraRadioButton until a saved choice exists.
thirdPerson.setChecked(settings.value(prefix+"UseThirdPersonCamera",true).toBool());
firstPerson.setChecked(!thirdPerson.isChecked());
lead.setValue(settings.value(prefix+"PreRoll",5).toInt());tail.setValue(settings.value(prefix+"PostRoll",5).toInt());
auto remember=[&]{
    for(auto it=flags.cbegin();it!=flags.cend();++it)
        if(it.value()!=&sounds || sounds.isEnabled())settings.setValue(prefix+it.key(),it.value()->isChecked());
    settings.setValue(prefix+"WaitForStart",waitForStart.isChecked());
    if(canPlayCues)settings.setValue(prefix+"StatusSounds",cues.isChecked());
    settings.setValue(prefix+"RecordStationary",!stationary.isChecked());
    settings.setValue(prefix+"UseThirdPersonCamera",thirdPerson.isChecked());
    settings.setValue(prefix+"PreRoll",lead.value());settings.setValue(prefix+"PostRoll",tail.value());
    if(narration.isChecked())settings.setValue("Narration/Input",mic.currentText());
};
auto anyEntities=[&]{return players.isChecked() || combat.isChecked() || props.isChecked() ||
    misc.isChecked() || brushes.isChecked() || sprites.isChecked();};
auto hasGame=[&]{return position.isChecked() || rotation.isChecked() || fov.isChecked() || anyEntities() ||
    particleSystems.isChecked() || events.isChecked() || sounds.isChecked();};
auto refresh=[&]{
    bool any=position.isChecked() || rotation.isChecked() || fov.isChecked();
    bool all=position.isChecked() && rotation.isChecked() && fov.isChecked();
    bool live=demo.text().trimmed().isEmpty();
    viewPlayer.setEnabled(!any);
    if(any)viewPlayer.setChecked(all);
    noclip.setEnabled(live && (viewPlayer.isChecked() || position.isChecked()));
    snap.setEnabled(live && viewport->available());
    firstPerson.setEnabled(live);thirdPerson.setEnabled(live);
    stationary.setEnabled(anyEntities());
    bool voiceOnly=narration.isChecked() && !hasGame();
    waitForStart.setEnabled(live && !voiceOnly);
    cues.setEnabled(canPlayCues && !voiceOnly);
    fromStart.setEnabled(voiceOnly);
    if(!voiceOnly)fromStart.setChecked(false);
    layout.setRowVisible(&mic,narration.isChecked());
    layout.setRowVisible(demoHint,!live);clearDemo.setEnabled(!live);
    tail.setEnabled(!target.currentData().toBool() && !voiceOnly);
    lead.setEnabled(!voiceOnly);name.setEnabled(!voiceOnly);target.setEnabled(!voiceOnly);
    start->setEnabled(hasGame() || voiceOnly);
    start->setText(voiceOnly?tr("Record Narration..."):narration.isChecked()?tr("Record Game and Microphone"):tr("Record"));
};
for(auto box:flags)connect(box,&QCheckBox::toggled,&dialog,refresh);
connect(&narration,&QCheckBox::toggled,&dialog,refresh);
connect(&target,&QComboBox::currentIndexChanged,&dialog,refresh);
connect(&demo,&QLineEdit::textChanged,&dialog,refresh);
refresh();
