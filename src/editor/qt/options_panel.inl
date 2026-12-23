#pragma once

void QtFlushSoundSampleCache();
void QtConsoleStyleSheet(int mode);

struct OptionsHostCallbacks {
    QSettings *layoutSettings = nullptr;
    bool hasSession = false;
    QWidget *keyboardWidget = nullptr;

    std::function<bool()> keyboardDirty;
    std::function<void()> keyboardApply;
    std::function<void()> keyboardRevert;
    std::function<void()> keyboardDefaults;

    std::function<void(const QString &)> showStatus;
    std::function<void()> onResetAllSettings;
    std::function<bool()> beforeRestart;
    std::function<QPair<QString, int>()> sessionInfo;

    std::function<void(int)> setAutosaveMinutes;
    std::function<int()> getTimeDisplayMode;
    std::function<void(int)> setTimeDisplayMode;
    std::function<bool(int)> getViewportControls;
    std::function<void(int, bool)> setViewportControls;
    std::function<bool()> getAutoFlatten;
    std::function<void(bool)> setAutoFlatten;
    std::function<int()> getGraphNewKeyMode;
    std::function<void(int)> setGraphNewKeyMode;
    std::function<bool(const QString &)> getTimelineFlag;
    std::function<void(const QString &, bool)> setTimelineFlag;
    std::function<void()> onRunConsoleCommand;
    std::function<void()> onRefreshAfterApply;
};

class OptionsPanel : public QWidget {
public:
    QTabWidget *tabs = nullptr;

    explicit OptionsPanel(OptionsHostCallbacks callbacks, QWidget *parent = nullptr)
        : QWidget(parent), host(std::move(callbacks)) {
        setObjectName(QStringLiteral("OptionsPanel"));
        setWindowTitle(tr("Options"));

        auto root = new QVBoxLayout(this);
        root->setContentsMargins(2, 2, 2, 2);
        root->setSpacing(4);

        tabs = new QTabWidget(this);
        tabs->setDocumentMode(true);
        root->addWidget(tabs, 1);

        buildKeyboardTab();
        buildMouseTab();
        buildAudioTab();
        buildVideoTab();
        buildEditorTab();
        buildPerformanceTab();
        buildDebugTab();

        restartBanner = new QFrame(this);
        restartBanner->setFrameShape(QFrame::StyledPanel);
        restartBanner->setStyleSheet(QStringLiteral(
            "QFrame { background: #3b2f17; border: 1px solid #b58428; border-radius: 3px; }"
            "QLabel { color: #f6dfaa; background: transparent; border: none; }"));
        auto bannerLayout = new QHBoxLayout(restartBanner);
        bannerLayout->setContentsMargins(8, 5, 8, 5);
        auto bannerLabel = new QLabel(tr("Some applied changes require restarting SFM to take effect."), restartBanner);
        bannerLabel->setWordWrap(true);
        auto restartBtn = new QPushButton(tr("Restart SFM"), restartBanner);
        restartBtn->setAutoDefault(false);
        connect(restartBtn, &QPushButton::clicked, this, [this] { triggerRestart(); });
        bannerLayout->addWidget(bannerLabel, 1);
        bannerLayout->addWidget(restartBtn);
        restartBanner->hide();
        root->addWidget(restartBanner);

        auto lowerBar = new EditorLowerBar(this);
        auto lowerLayout = new QHBoxLayout(lowerBar);
        lowerLayout->setContentsMargins(4, 6, 4, 6);
        lowerLayout->setSpacing(6);

        defaultsBtn = new QPushButton(tr("Reset Tab Defaults"), lowerBar);
        revertBtn = new QPushButton(tr("Revert"), lowerBar);
        applyBtn = new QPushButton(tr("Apply"), lowerBar);
        for (auto b : {defaultsBtn, revertBtn, applyBtn})
            b->setAutoDefault(false);

        lowerLayout->addWidget(defaultsBtn);
        lowerLayout->addStretch(1);
        lowerLayout->addWidget(revertBtn);
        lowerLayout->addWidget(applyBtn);
        root->addWidget(lowerBar);

        connect(defaultsBtn, &QPushButton::clicked, this, [this] { resetCurrentTabDefaults(); });
        connect(revertBtn, &QPushButton::clicked, this, [this] { revertChanges(); });
        connect(applyBtn, &QPushButton::clicked, this, [this] { applyChanges(); });

        loadFromState();
        captureStartupBaselineIfNeeded();
        updateRestartBanner();
        updateDirtyState();
    }

    bool isDirty() const {
        if (dirtyFields) return true;
        return host.keyboardDirty && host.keyboardDirty();
    }

    void notifyExternalKeyboardDirty() {
        updateDirtyState();
    }

    void openTab(int index) {
        if (tabs && index >= 0 && index < tabs->count())
            tabs->setCurrentIndex(index);
        if (!isDirty())
            loadFromState();
    }

    void refreshLiveIfClean() {
        if (!isDirty())
            loadFromState();
    }

    bool confirmClose() {
        if (!isDirty()) return true;
        QMessageBox box(this);
        box.setWindowTitle(tr("Options"));
        box.setIcon(QMessageBox::Question);
        box.setText(tr("You have unapplied option changes."));
        box.setInformativeText(tr("Do you want to apply your changes before closing Options?"));
        auto applyButton = box.addButton(tr("Apply"), QMessageBox::AcceptRole);
        auto discardButton = box.addButton(tr("Discard"), QMessageBox::DestructiveRole);
        box.addButton(QMessageBox::Cancel);
        box.setDefaultButton(applyButton);
        box.exec();
        auto clicked = box.clickedButton();
        if (clicked == applyButton) {
            applyChanges();
            return true;
        }
        if (clicked == discardButton) {
            revertChanges();
            return true;
        }
        return false;
    }

protected:
    void closeEvent(QCloseEvent *e) override {
        if (!confirmClose()) {
            e->ignore();
            return;
        }
        QWidget::closeEvent(e);
    }

private:
    OptionsHostCallbacks host;
    bool loading = false;
    bool dirtyFields = false;

    QFrame *restartBanner = nullptr;
    QPushButton *defaultsBtn = nullptr;
    QPushButton *revertBtn = nullptr;
    QPushButton *applyBtn = nullptr;

    // Mouse & Viewport widgets
    QDoubleSpinBox *moveSpeed = nullptr, *rotateSpeed = nullptr, *orbitSpeed = nullptr, *panSpeed = nullptr;
    QCheckBox *invertPitch = nullptr, *invertYaw = nullptr, *invertWheelFov = nullptr;
    QDoubleSpinBox *txformSens = nullptr, *rotateSnapDeg = nullptr;
    QPushButton *boneColorBtns[6] = {};
    QColor boneColors[6];
    QDoubleSpinBox *boneRadius = nullptr;
    QCheckBox *boneSolid = nullptr, *drawStereoFrustum = nullptr;
    QComboBox *plotPointTri = nullptr;

    // Audio widgets
    QSlider *monitorVolSlider = nullptr, *gameVolSlider = nullptr, *musicVolSlider = nullptr;
    QLabel *monitorVolLabel = nullptr, *gameVolLabel = nullptr, *musicVolLabel = nullptr;
    QComboBox *outputDeviceCombo = nullptr, *micDeviceCombo = nullptr;
    QDoubleSpinBox *mixAheadSpin = nullptr;
    QCheckBox *asyncMixCheck = nullptr;

    // Video widgets
    QLabel *gpuInfoLabel = nullptr, *driverInfoLabel = nullptr, *dxInfoLabel = nullptr, *hdrInfoLabel = nullptr;
    QSpinBox *fpsMaxSpin = nullptr;
    QComboBox *picmipCombo = nullptr, *anisoCombo = nullptr, *msaaCombo = nullptr, *modelLodCombo = nullptr;
    QCheckBox *volCutFixCheck = nullptr;
    QComboBox *shadowResCombo = nullptr, *hdrLevelCombo = nullptr, *aoModeCombo = nullptr;
    QCheckBox *singlePassVolCheck = nullptr, *halfHdrCheck = nullptr, *cpuResolveCheck = nullptr;
    QCheckBox *overrideSlopeCheck = nullptr, *overrideDepthCheck = nullptr;
    QDoubleSpinBox *slopeSpin = nullptr, *depthSpin = nullptr;

    // Editor widgets
    QComboBox *scaleCombo = nullptr, *stylesheetCombo = nullptr;
    QCheckBox *autoHideEngineCheck = nullptr, *primaryControlsCheck = nullptr, *secondaryControlsCheck = nullptr;
    QCheckBox *autoLoadShotMapsCheck = nullptr;
    QComboBox *autosaveCombo = nullptr;
    QSpinBox *autosaveRetentionSpin = nullptr;
    QLineEdit *defaultSessionDirEdit = nullptr;
    QComboBox *defaultFpsCombo = nullptr;
    QCheckBox *skipWizardCheck = nullptr, *disableStartupScriptsCheck = nullptr;
    QCheckBox *autoFlattenCheck = nullptr;
    QComboBox *newKeyModeCombo = nullptr, *timeDisplayCombo = nullptr;
    QCheckBox *snapClipsCheck = nullptr, *snapFramesCheck = nullptr, *snapMarkerCheck = nullptr;
    QCheckBox *toolTipsCheck = nullptr, *offFrameWarnCheck = nullptr, *waveSelectCheck = nullptr;
    QSpinBox *bookmarkRadiusSpin = nullptr;

    // Performance widgets
    QCheckBox *preloadModelsCheck = nullptr, *threadedShadowClipCheck = nullptr;
    QComboBox *exportTargetModeCombo = nullptr;
    QSpinBox *exportTargetMbSpin = nullptr, *imageWorkersSpin = nullptr, *imageBudgetSpin = nullptr;
    QCheckBox *syncImagesCheck = nullptr;
    QSpinBox *videoSlotsSpin = nullptr, *videoBudgetSpin = nullptr;
    QCheckBox *syncVideoCheck = nullptr, *noExportPreviewCheck = nullptr;

    // Debug widgets
    QCheckBox *drawPuppetModelsCheck = nullptr, *drawPuppetBonesCheck = nullptr, *drawPuppetBboxCheck = nullptr;
    QCheckBox *drawPuppetWireCheck = nullptr, *drawViewTargetCheck = nullptr, *drawParticleBboxCheck = nullptr;
    QComboBox *fullbrightCombo = nullptr;
    QCheckBox *rootOriginCheck = nullptr, *noRescaleCheck = nullptr;
    QSpinBox *threadsSpin = nullptr, *prepBatchSpin = nullptr;
    QCheckBox *threadedGameCheck = nullptr, *keepGameSimCheck = nullptr, *skipHiddenPresentCheck = nullptr;
    QCheckBox *syncReadbackCheck = nullptr, *singleSampleCheck = nullptr, *serialPrepCheck = nullptr;
    QCheckBox *serialPosesCheck = nullptr, *uncachedOpsCheck = nullptr, *separateWorldCheck = nullptr;
    QCheckBox *keepGameViewCheck = nullptr;
    QCheckBox *allowGameShadersCheck = nullptr, *allowGamePluginsCheck = nullptr;

    struct StartupBaseline {
        bool initialized = false;
        int scale = 100;
        bool valveSheet = false;
        int shadowRes = 0;
        int hdrLevel = 3;
        QString aoMode = QStringLiteral("horizon");
        bool singlePassVol = false, halfHdr = false, cpuResolve = false;
        bool overrideSlope = false, overrideDepth = false;
        double slope = 0.0, depth = 0.0;
        int threads = 0, prepBatch = 0;
        bool threadedGame = false, keepGameSim = false, skipHiddenPresent = true;
        bool syncReadback = false, singleSample = false, serialPrep = false;
        bool serialPoses = false, uncachedOps = false, separateWorld = false, keepGameView = false;
        bool allowShaders = false, allowPlugins = false;
        bool skipWizard = false;
    };
    inline static StartupBaseline startupBaseline;

    static QWidget *makeScrollTab(QTabWidget *tabWidget, const QString &title, QFormLayout *&formOut) {
        auto scroll = new QScrollArea(tabWidget);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidgetResizable(true);
        auto inner = new QWidget(scroll);
        auto outer = new QVBoxLayout(inner);
        outer->setContentsMargins(10, 10, 10, 10);
        outer->setSpacing(10);
        formOut = new QFormLayout;
        formOut->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        outer->addLayout(formOut);
        outer->addStretch(1);
        scroll->setWidget(inner);
        tabWidget->addTab(scroll, title);
        return inner;
    }

    static QGroupBox *makeGroup(QWidget *parent, QFormLayout *parentForm, const QString &title, QFormLayout *&groupForm) {
        auto box = new QGroupBox(title, parent);
        groupForm = new QFormLayout(box);
        groupForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        parentForm->addRow(box);
        return box;
    }

    void markDirty() {
        if (loading) return;
        dirtyFields = true;
        updateDirtyState();
    }

    void updateDirtyState() {
        const bool dirty = isDirty();
        if (applyBtn) applyBtn->setEnabled(dirty);
        if (revertBtn) revertBtn->setEnabled(dirty);
    }

    void watch(QCheckBox *cb) {
        connect(cb, &QCheckBox::toggled, this, [this] { markDirty(); });
    }
    void watch(QSpinBox *sb) {
        connect(sb, &QSpinBox::valueChanged, this, [this] { markDirty(); });
    }
    void watch(QDoubleSpinBox *sb) {
        connect(sb, &QDoubleSpinBox::valueChanged, this, [this] { markDirty(); });
    }
    void watch(QComboBox *cb) {
        connect(cb, &QComboBox::currentIndexChanged, this, [this] { markDirty(); });
    }
    void watch(QLineEdit *le) {
        connect(le, &QLineEdit::textChanged, this, [this] { markDirty(); });
    }

    void buildKeyboardTab() {
        if (host.keyboardWidget) {
            tabs->addTab(host.keyboardWidget, tr("Keyboard"));
            return;
        }
        auto page = new QWidget(tabs);
        auto layout = new QVBoxLayout(page);
        layout->setContentsMargins(16, 16, 16, 16);
        auto label = new QLabel(tr("Open or create a session to view and edit all editor keyboard shortcuts."), page);
        label->setWordWrap(true);
        layout->addWidget(label);
        layout->addStretch(1);
        tabs->addTab(page, tr("Keyboard"));
    }

    void updateColorButton(int idx) {
        if (idx < 0 || idx >= 6 || !boneColorBtns[idx]) return;
        boneColorBtns[idx]->setIcon(ElementColors::sample(boneColors[idx], 36, 14));
        boneColorBtns[idx]->setIconSize(QSize(36, 14));
        boneColorBtns[idx]->setText(ElementColors::bytes(boneColors[idx]));
    }

    void buildMouseTab() {
        QFormLayout *rootForm = nullptr;
        auto container = makeScrollTab(tabs, tr("Mouse && Viewport"), rootForm);

        QFormLayout *navForm = nullptr;
        makeGroup(container, rootForm, tr("Camera Navigation"), navForm);
        auto makeDouble = [&](double lo, double hi, int dec, double step) {
            auto s = new QDoubleSpinBox(container);
            s->setRange(lo, hi); s->setDecimals(dec); s->setSingleStep(step);
            watch(s);
            return s;
        };
        moveSpeed = makeDouble(1.0, 5000.0, 2, 10.0);
        rotateSpeed = makeDouble(0.01, 10.0, 3, 0.02);
        orbitSpeed = makeDouble(0.01, 10.0, 3, 0.05);
        panSpeed = makeDouble(0.01, 10.0, 3, 0.02);
        navForm->addRow(tr("Fly movement speed (sfm_movespeed)"), moveSpeed);
        navForm->addRow(tr("Fly look sensitivity (sfm_rotatespeed)"), rotateSpeed);
        navForm->addRow(tr("Orbit sensitivity (sfm_orbitspeed)"), orbitSpeed);
        navForm->addRow(tr("Pan / dolly speed (sfm_panspeed)"), panSpeed);

        invertPitch = new QCheckBox(tr("Invert camera pitch (Y axis)"), container);
        invertYaw = new QCheckBox(tr("Invert camera yaw (X axis)"), container);
        invertWheelFov = new QCheckBox(tr("Invert mouse-wheel FOV zoom"), container);
        for (auto cb : {invertPitch, invertYaw, invertWheelFov}) {
            watch(cb);
            navForm->addRow(QString(), cb);
        }

        QFormLayout *gizmoForm = nullptr;
        makeGroup(container, rootForm, tr("Manipulator && Snapping"), gizmoForm);
        txformSens = makeDouble(0.01, 10.0, 3, 0.05);
        rotateSnapDeg = makeDouble(1.0, 90.0, 1, 1.0);
        rotateSnapDeg->setSuffix(QStringLiteral("°"));
        gizmoForm->addRow(tr("Rotation gizmo sensitivity (sfm_txformsensitivity)"), txformSens);
        gizmoForm->addRow(tr("Ctrl rotation snap increment"), rotateSnapDeg);

        QFormLayout *boneForm = nullptr;
        makeGroup(container, rootForm, tr("Skeleton Display"), boneForm);
        const char *colorLabels[6] = {
            "Right side color", "Left side color", "Center bones color",
            "Misc bones color", "Highlight color", "Selection color"
        };
        for (int i = 0; i < 6; ++i) {
            auto btn = boneColorBtns[i] = new QPushButton(container);
            btn->setAutoDefault(false);
            connect(btn, &QPushButton::clicked, this, [this, i, label = tr(colorLabels[i])] {
                QColor chosen = ElementColors::choose(boneColors[i], this, label, true);
                if (chosen.isValid()) {
                    boneColors[i] = chosen;
                    updateColorButton(i);
                    markDirty();
                }
            });
            boneForm->addRow(tr(colorLabels[i]), btn);
        }
        boneRadius = makeDouble(0.1, 64.0, 2, 0.25);
        boneSolid = new QCheckBox(tr("Solid bone shapes (unchecked = outline)"), container);
        watch(boneSolid);
        boneForm->addRow(tr("Bone display radius"), boneRadius);
        boneForm->addRow(QString(), boneSolid);

        QFormLayout *helperForm = nullptr;
        makeGroup(container, rootForm, tr("Viewport Overlays"), helperForm);
        drawStereoFrustum = new QCheckBox(tr("Draw left/right stereo rays on camera frustum"), container);
        watch(drawStereoFrustum);
        plotPointTri = new QComboBox(container);
        plotPointTri->addItem(tr("Off"), 0);
        plotPointTri->addItem(tr("Hit triangle only"), 1);
        plotPointTri->addItem(tr("Full puppet wireframe"), 2);
        watch(plotPointTri);
        helperForm->addRow(QString(), drawStereoFrustum);
        helperForm->addRow(tr("Plot-point hover overlay"), plotPointTri);
    }

    void buildAudioTab() {
        QFormLayout *rootForm = nullptr;
        auto container = makeScrollTab(tabs, tr("Audio"), rootForm);

        QFormLayout *previewForm = nullptr;
        makeGroup(container, rootForm, tr("Timeline Preview (Monitoring Only)"), previewForm);
        auto makeSliderRow = [&](QSlider *&slider, QLabel *&label, const QString &title, QFormLayout *form) {
            auto row = new QHBoxLayout;
            slider = new QSlider(Qt::Horizontal, container);
            slider->setRange(0, 100);
            label = new QLabel(QStringLiteral("100%"), container);
            label->setMinimumWidth(40);
            label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            connect(slider, &QSlider::valueChanged, this, [this, label](int v) {
                label->setText(QStringLiteral("%1%").arg(v));
                markDirty();
            });
            row->addWidget(slider, 1);
            row->addWidget(label);
            form->addRow(title, row);
        };
        makeSliderRow(monitorVolSlider, monitorVolLabel, tr("Master monitoring volume"), previewForm);
        auto monitorNote = new QLabel(tr("Monitoring only — adjusts preview playback in the editor without affecting exported audio or movie mixes."), container);
        monitorNote->setWordWrap(true);
        previewForm->addRow(QString(), monitorNote);

        outputDeviceCombo = new QComboBox(container);
        watch(outputDeviceCombo);
        previewForm->addRow(tr("Preview output device (WinMM)"), outputDeviceCombo);

        QFormLayout *recForm = nullptr;
        makeGroup(container, rootForm, tr("Recording"), recForm);
        micDeviceCombo = new QComboBox(container);
        watch(micDeviceCombo);
        recForm->addRow(tr("Default microphone"), micDeviceCombo);

        QFormLayout *gameForm = nullptr;
        makeGroup(container, rootForm, tr("Game Mode Engine Audio"), gameForm);
        makeSliderRow(gameVolSlider, gameVolLabel, tr("Game master volume (volume)"), gameForm);
        makeSliderRow(musicVolSlider, musicVolLabel, tr("Game music volume (snd_musicvolume)"), gameForm);
        mixAheadSpin = new QDoubleSpinBox(container);
        mixAheadSpin->setRange(0.02, 0.50); mixAheadSpin->setDecimals(3); mixAheadSpin->setSingleStep(0.01);
        mixAheadSpin->setSuffix(tr(" s"));
        watch(mixAheadSpin);
        gameForm->addRow(tr("Mix-ahead buffer (snd_mixahead)"), mixAheadSpin);
        asyncMixCheck = new QCheckBox(tr("Experimental async live audio mixing (snd_mix_async)"), container);
        watch(asyncMixCheck);
        gameForm->addRow(QString(), asyncMixCheck);

        QFormLayout *cacheForm = nullptr;
        makeGroup(container, rootForm, tr("Audio Cache"), cacheForm);
        auto flushBtn = new QPushButton(tr("Flush Sound Sample Cache"), container);
        flushBtn->setAutoDefault(false);
        connect(flushBtn, &QPushButton::clicked, this, [this] {
            QtFlushSoundSampleCache();
            if (host.showStatus) host.showStatus(tr("Flushed preview sound sample cache."));
        });
        cacheForm->addRow(QString(), flushBtn);
    }

    void buildVideoTab() {
        QFormLayout *rootForm = nullptr;
        auto container = makeScrollTab(tabs, tr("Video"), rootForm);

        QFormLayout *infoForm = nullptr;
        makeGroup(container, rootForm, tr("Graphics Adapter && Runtime Info"), infoForm);
        auto roLabel = [&]() {
            auto l = new QLabel(container);
            l->setTextFormat(Qt::PlainText);
            l->setTextInteractionFlags(Qt::TextSelectableByMouse);
            return l;
        };
        gpuInfoLabel = roLabel(); driverInfoLabel = roLabel();
        dxInfoLabel = roLabel(); hdrInfoLabel = roLabel();
        infoForm->addRow(tr("Adapter"), gpuInfoLabel);
        infoForm->addRow(tr("Driver version"), driverInfoLabel);
        infoForm->addRow(tr("DirectX level"), dxInfoLabel);
        infoForm->addRow(tr("Active HDR pipeline"), hdrInfoLabel);

        QFormLayout *liveForm = nullptr;
        makeGroup(container, rootForm, tr("Engine Graphics (Live)"), liveForm);
        fpsMaxSpin = new QSpinBox(container);
        fpsMaxSpin->setRange(0, 1000);
        fpsMaxSpin->setSpecialValueText(tr("Unlimited (0)"));
        watch(fpsMaxSpin);
        liveForm->addRow(tr("Frame rate cap (fps_max)"), fpsMaxSpin);

        picmipCombo = new QComboBox(container);
        picmipCombo->addItem(tr("Maximum (-10)"), -10);
        for (int v = -9; v <= -2; ++v)
            picmipCombo->addItem(QString::number(v), v);
        picmipCombo->addItem(tr("Very High (-1)"), -1);
        picmipCombo->addItem(tr("High (0 — Default)"), 0);
        picmipCombo->addItem(tr("Medium (1)"), 1);
        picmipCombo->addItem(tr("Low (2)"), 2);
        picmipCombo->addItem(QStringLiteral("3"), 3);
        picmipCombo->addItem(tr("Very Low (4)"), 4);
        watch(picmipCombo);
        liveForm->addRow(tr("Texture quality (mat_picmip)"), picmipCombo);

        anisoCombo = new QComboBox(container);
        anisoCombo->addItem(tr("Bilinear (0)"), 0);
        anisoCombo->addItem(tr("Trilinear (1)"), 1);
        anisoCombo->addItem(tr("Anisotropic 2x"), 2);
        anisoCombo->addItem(tr("Anisotropic 4x"), 4);
        anisoCombo->addItem(tr("Anisotropic 8x"), 8);
        anisoCombo->addItem(tr("Anisotropic 16x"), 16);
        watch(anisoCombo);
        liveForm->addRow(tr("Texture filtering (mat_forceaniso)"), anisoCombo);

        msaaCombo = new QComboBox(container);
        msaaCombo->addItem(tr("Off (0)"), 0);
        msaaCombo->addItem(tr("2x MSAA"), 2);
        msaaCombo->addItem(tr("4x MSAA"), 4);
        msaaCombo->addItem(tr("8x MSAA"), 8);
        watch(msaaCombo);
        liveForm->addRow(tr("Antialiasing (mat_antialias)"), msaaCombo);
        auto msaaNote = new QLabel(tr("Note: MSAA is incompatible with Single-Pass INTZ Volumetrics."), container);
        msaaNote->setWordWrap(true);
        liveForm->addRow(QString(), msaaNote);

        modelLodCombo = new QComboBox(container);
        modelLodCombo->addItem(tr("High (0)"), 0);
        modelLodCombo->addItem(tr("Medium (1)"), 1);
        modelLodCombo->addItem(tr("Low (2)"), 2);
        watch(modelLodCombo);
        liveForm->addRow(tr("Model detail LOD (r_rootlod)"), modelLodCombo);

        volCutFixCheck = new QCheckBox(tr("Exclude deferred-destroyed lights at shot cuts (sfm_volumetric_cut_fix)"), container);
        watch(volCutFixCheck);
        liveForm->addRow(QString(), volCutFixCheck);

        QFormLayout *bootForm = nullptr;
        makeGroup(container, rootForm, tr("Renderer && Shadow Overrides (Restart Required)"), bootForm);
        shadowResCombo = new QComboBox(container);
        shadowResCombo->addItem(tr("Default"), 0);
        for (int res : {512, 1024, 2048, 4096, 8192})
            shadowResCombo->addItem(QStringLiteral("%1 x %1").arg(res), res);
        watch(shadowResCombo);
        bootForm->addRow(tr("Shadow map resolution (-sfm_shadowmapres)"), shadowResCombo);

        hdrLevelCombo = new QComboBox(container);
        hdrLevelCombo->addItem(tr("Level 3 — Float HDR + AO (Default)"), 3);
        hdrLevelCombo->addItem(tr("Level 2 — Integer HDR (Disables AO)"), 2);
        watch(hdrLevelCombo);
        bootForm->addRow(tr("HDR rendering level (+mat_hdr_level)"), hdrLevelCombo);

        aoModeCombo = new QComboBox(container);
        aoModeCombo->addItem(tr("Horizon AO (Default)"), QStringLiteral("horizon"));
        aoModeCombo->addItem(tr("Fast 6-Sample Hemisphere (-sfm_fast_ao)"), QStringLiteral("fast"));
        aoModeCombo->addItem(tr("Progressive Export AO (-sfm_progressive_ao)"), QStringLiteral("progressive"));
        watch(aoModeCombo);
        bootForm->addRow(tr("Ambient occlusion path"), aoModeCombo);

        singlePassVolCheck = new QCheckBox(tr("Single-pass INTZ volumetrics (-sfm_single_pass_volumetrics)"), container);
        halfHdrCheck = new QCheckBox(tr("FP16 scene/bloom on SDR exports (-sfm_half_hdr)"), container);
        cpuResolveCheck = new QCheckBox(tr("Force CPU film resolve fallback (-sfm_cpu_resolve)"), container);
        for (auto cb : {singlePassVolCheck, halfHdrCheck, cpuResolveCheck}) {
            watch(cb);
            bootForm->addRow(QString(), cb);
        }

        overrideSlopeCheck = new QCheckBox(tr("Override light shadow slope bias (-sfm_light_slope)"), container);
        slopeSpin = new QDoubleSpinBox(container);
        slopeSpin->setRange(-10.0, 10.0); slopeSpin->setDecimals(4); slopeSpin->setSingleStep(0.05);
        connect(overrideSlopeCheck, &QCheckBox::toggled, slopeSpin, &QWidget::setEnabled);
        watch(overrideSlopeCheck); watch(slopeSpin);
        bootForm->addRow(overrideSlopeCheck, slopeSpin);

        overrideDepthCheck = new QCheckBox(tr("Override light shadow depth bias (-sfm_light_depth)"), container);
        depthSpin = new QDoubleSpinBox(container);
        depthSpin->setRange(-1.0, 1.0); depthSpin->setDecimals(6); depthSpin->setSingleStep(0.0001);
        connect(overrideDepthCheck, &QCheckBox::toggled, depthSpin, &QWidget::setEnabled);
        watch(overrideDepthCheck); watch(depthSpin);
        bootForm->addRow(overrideDepthCheck, depthSpin);
    }

    void buildEditorTab() {
        QFormLayout *rootForm = nullptr;
        auto container = makeScrollTab(tabs, tr("Editor"), rootForm);

        QFormLayout *uiForm = nullptr;
        makeGroup(container, rootForm, tr("Interface"), uiForm);
        scaleCombo = new QComboBox(container);
        scaleCombo->addItem(tr("System default (100%)"), 100);
        for (int p : {125, 150, 175, 200})
            scaleCombo->addItem(tr("%1% of system scale").arg(p), p);
        watch(scaleCombo);
        uiForm->addRow(tr("Interface scale (Restart Required)"), scaleCombo);

        stylesheetCombo = new QComboBox(container);
        stylesheetCombo->addItem(tr("Default (Built-in Valve style)"), QStringLiteral("default"));
        stylesheetCombo->addItem(tr("Valve QSS (-qtstylesheet, restart for full swap)"), QStringLiteral("valve"));
        stylesheetCombo->addItem(tr("Small QSS (compact)"), QStringLiteral("small"));
        stylesheetCombo->addItem(tr("None (Plain Qt)"), QStringLiteral("none"));
        watch(stylesheetCombo);
        uiForm->addRow(tr("Qt stylesheet"), stylesheetCombo);

        autoHideEngineCheck = new QCheckBox(tr("Auto-hide underlying engine window"), container);
        primaryControlsCheck = new QCheckBox(tr("Show Primary Viewport transport controls"), container);
        secondaryControlsCheck = new QCheckBox(tr("Show Secondary Viewport transport controls"), container);
        for (auto cb : {autoHideEngineCheck, primaryControlsCheck, secondaryControlsCheck}) {
            watch(cb);
            uiForm->addRow(QString(), cb);
        }
        autoLoadShotMapsCheck = new QCheckBox(tr("Automatically load the level assigned to each shot"), container);
        autoLoadShotMapsCheck->setToolTip(tr("Uses the level set with right-click > Change Shot Level; "
            "other shots use the session level. Playback, scrubbing and export wait on the prior frame while the level loads."));
        watch(autoLoadShotMapsCheck);
        uiForm->addRow(QString(), autoLoadShotMapsCheck);

        QFormLayout *saveForm = nullptr;
        makeGroup(container, rootForm, tr("Autosave && Startup"), saveForm);
        autosaveCombo = new QComboBox(container);
        for (int m : {0, 2, 5, 10, 15, 30})
            autosaveCombo->addItem(m ? tr("Every %1 minutes").arg(m) : tr("Off"), m);
        watch(autosaveCombo);
        if (SessionRecovery::disabled()) {
            autosaveCombo->setEnabled(false);
            autosaveCombo->setToolTip(tr("Timed autosave is disabled by -sfm_noautosave."));
        }
        saveForm->addRow(tr("Autosave interval"), autosaveCombo);

        autosaveRetentionSpin = new QSpinBox(container);
        autosaveRetentionSpin->setRange(1, 50);
        watch(autosaveRetentionSpin);
        saveForm->addRow(tr("Autosave snapshots kept per session"), autosaveRetentionSpin);

        auto dirRow = new QHBoxLayout;
        defaultSessionDirEdit = new QLineEdit(container);
        defaultSessionDirEdit->setPlaceholderText(tr("(Use active mod elements/sessions folder)"));
        watch(defaultSessionDirEdit);
        auto browseDirBtn = new QPushButton(tr("Browse..."), container);
        browseDirBtn->setAutoDefault(false);
        connect(browseDirBtn, &QPushButton::clicked, this, [this] {
            const QString start = defaultSessionDirEdit->text().trimmed();
            const QString picked = QFileDialog::getExistingDirectory(this, tr("Default New-Session Directory"), start);
            if (!picked.isEmpty()) defaultSessionDirEdit->setText(QDir::toNativeSeparators(picked));
        });
        dirRow->addWidget(defaultSessionDirEdit, 1);
        dirRow->addWidget(browseDirBtn);
        saveForm->addRow(tr("Default new-session directory"), dirRow);

        defaultFpsCombo = new QComboBox(container);
        defaultFpsCombo->addItems({QStringLiteral("23.976"), QStringLiteral("29.97"), QStringLiteral("59.94"),
                                   QStringLiteral("3"), QStringLiteral("6"), QStringLiteral("12"), QStringLiteral("15"),
                                   QStringLiteral("24"), QStringLiteral("25"), QStringLiteral("30"), QStringLiteral("48"),
                                   QStringLiteral("60"), QStringLiteral("72")});
        watch(defaultFpsCombo);
        saveForm->addRow(tr("Default new-session frame rate"), defaultFpsCombo);

        skipWizardCheck = new QCheckBox(tr("Skip New Session startup wizard (-nostartwizard, next launch)"), container);
        disableStartupScriptsCheck = new QCheckBox(tr("Disable startup Python scripts (sfm_init.py / sfm_init_local.py)"), container);
        watch(skipWizardCheck); watch(disableStartupScriptsCheck);
        saveForm->addRow(QString(), skipWizardCheck);
        saveForm->addRow(QString(), disableStartupScriptsCheck);

        QFormLayout *tlForm = nullptr;
        makeGroup(container, rootForm, tr("Timeline && Graph Defaults"), tlForm);
        autoFlattenCheck = new QCheckBox(tr("Automatically flatten layers in Graph Editor"), container);
        watch(autoFlattenCheck);
        tlForm->addRow(QString(), autoFlattenCheck);

        newKeyModeCombo = new QComboBox(container);
        newKeyModeCombo->addItems({tr("Curve Fit"), tr("Linear"), tr("Spline"), tr("Stepped")});
        watch(newKeyModeCombo);
        tlForm->addRow(tr("Graph Editor new-key interpolation"), newKeyModeCombo);

        timeDisplayCombo = new QComboBox(container);
        timeDisplayCombo->addItems({tr("Total Seconds"), tr("Total Frames"), tr("Timecode:Seconds"), tr("Timecode:Frames")});
        watch(timeDisplayCombo);
        tlForm->addRow(tr("Time display format"), timeDisplayCombo);

        snapClipsCheck = new QCheckBox(tr("Snap to clips"), container);
        snapFramesCheck = new QCheckBox(tr("Snap to frame"), container);
        snapMarkerCheck = new QCheckBox(tr("Show snap marker"), container);
        toolTipsCheck = new QCheckBox(tr("Show timeline tooltips"), container);
        offFrameWarnCheck = new QCheckBox(tr("Show off-frame warning"), container);
        waveSelectCheck = new QCheckBox(tr("Show audio waveform on select"), container);
        for (auto cb : {snapClipsCheck, snapFramesCheck, snapMarkerCheck, toolTipsCheck, offFrameWarnCheck, waveSelectCheck}) {
            watch(cb);
            tlForm->addRow(QString(), cb);
        }

        bookmarkRadiusSpin = new QSpinBox(container);
        bookmarkRadiusSpin->setRange(1, 24);
        bookmarkRadiusSpin->setSuffix(tr(" px"));
        watch(bookmarkRadiusSpin);
        tlForm->addRow(tr("Bookmark hit radius"), bookmarkRadiusSpin);

        QFormLayout *maintForm = nullptr;
        makeGroup(container, rootForm, tr("Maintenance"), maintForm);
        auto resetAllBtn = new QPushButton(tr("Reset All Settings..."), container);
        resetAllBtn->setAutoDefault(false);
        connect(resetAllBtn, &QPushButton::clicked, this, [this] {
            if (host.onResetAllSettings) {
                host.onResetAllSettings();
                loadFromState();
            }
        });
        maintForm->addRow(QString(), resetAllBtn);
    }

    void buildPerformanceTab() {
        QFormLayout *rootForm = nullptr;
        auto container = makeScrollTab(tabs, tr("Performance"), rootForm);

        auto note = new QLabel(tr("All settings on this tab apply live or on the next export without restarting SFM."), container);
        note->setWordWrap(true);
        rootForm->addRow(note);

        QFormLayout *sceneForm = nullptr;
        makeGroup(container, rootForm, tr("Scene && Shadow Threading"), sceneForm);
        preloadModelsCheck = new QCheckBox(tr("Preload session .mdl files on map load (sfm_preloadmodels)"), container);
        threadedShadowClipCheck = new QCheckBox(tr("Parallel displacement shadow clipping (r_threaded_shadow_clip)"), container);
        watch(preloadModelsCheck); watch(threadedShadowClipCheck);
        sceneForm->addRow(QString(), preloadModelsCheck);
        sceneForm->addRow(QString(), threadedShadowClipCheck);

        QFormLayout *exportForm = nullptr;
        makeGroup(container, rootForm, tr("Export GPU && Worker Budgets (Next Export)"), exportForm);
        auto capRow = new QHBoxLayout;
        exportTargetModeCombo = new QComboBox(container);
        exportTargetModeCombo->addItem(tr("Auto (75% VRAM / 768 MiB fallback)"), -1);
        exportTargetModeCombo->addItem(tr("Backbuffer tile size (0 MiB)"), 0);
        exportTargetModeCombo->addItem(tr("Custom cap (MiB)"), 1);
        exportTargetMbSpin = new QSpinBox(container);
        exportTargetMbSpin->setRange(64, 65536);
        exportTargetMbSpin->setSuffix(tr(" MiB"));
        connect(exportTargetModeCombo, &QComboBox::currentIndexChanged, this, [this] {
            exportTargetMbSpin->setEnabled(exportTargetModeCombo->currentData().toInt() > 0);
            markDirty();
        });
        watch(exportTargetMbSpin);
        capRow->addWidget(exportTargetModeCombo, 1);
        capRow->addWidget(exportTargetMbSpin);
        exportForm->addRow(tr("Extra export GPU surface cap"), capRow);

        imageWorkersSpin = new QSpinBox(container);
        imageWorkersSpin->setRange(0, 32);
        imageWorkersSpin->setSpecialValueText(tr("Auto"));
        watch(imageWorkersSpin);
        exportForm->addRow(tr("Image sequence writers per eye"), imageWorkersSpin);

        imageBudgetSpin = new QSpinBox(container);
        imageBudgetSpin->setRange(1, 16384);
        imageBudgetSpin->setSuffix(tr(" MiB"));
        watch(imageBudgetSpin);
        exportForm->addRow(tr("Image sequence queue budget"), imageBudgetSpin);

        syncImagesCheck = new QCheckBox(tr("Write image sequences synchronously on Qt thread"), container);
        watch(syncImagesCheck);
        exportForm->addRow(QString(), syncImagesCheck);

        videoSlotsSpin = new QSpinBox(container);
        videoSlotsSpin->setRange(2, 8);
        watch(videoSlotsSpin);
        exportForm->addRow(tr("Video pipe buffer slots"), videoSlotsSpin);

        videoBudgetSpin = new QSpinBox(container);
        videoBudgetSpin->setRange(32, 4096);
        videoBudgetSpin->setSuffix(tr(" MiB"));
        watch(videoBudgetSpin);
        exportForm->addRow(tr("Video pipe buffer budget"), videoBudgetSpin);

        syncVideoCheck = new QCheckBox(tr("Write video frames synchronously (disable pipe queue)"), container);
        noExportPreviewCheck = new QCheckBox(tr("Disable viewport preview updates during export"), container);
        watch(syncVideoCheck); watch(noExportPreviewCheck);
        exportForm->addRow(QString(), syncVideoCheck);
        exportForm->addRow(QString(), noExportPreviewCheck);
    }

    void buildDebugTab() {
        QFormLayout *rootForm = nullptr;
        auto container = makeScrollTab(tabs, tr("Debug"), rootForm);

        QFormLayout *drawForm = nullptr;
        makeGroup(container, rootForm, tr("Debug Draw Overlays (Session-Only)"), drawForm);
        auto warn = new QLabel(tr("Session-only: these overlays are NOT saved across restarts, and active overlays also render into movie and poster exports."), container);
        warn->setWordWrap(true);
        warn->setStyleSheet(QStringLiteral("color: #f6c46d;"));
        drawForm->addRow(warn);

        drawPuppetModelsCheck = new QCheckBox(tr("Draw puppet models (sfm_drawpuppetmodels)"), container);
        drawPuppetBonesCheck = new QCheckBox(tr("Draw puppet bone axes (sfm_drawpuppetbones)"), container);
        drawPuppetBboxCheck = new QCheckBox(tr("Draw puppet bounding boxes (sfm_drawpuppetbbox)"), container);
        drawPuppetWireCheck = new QCheckBox(tr("Draw puppet wireframe (sfm_drawpuppetwireframe)"), container);
        drawViewTargetCheck = new QCheckBox(tr("Draw eye view targets (sfm_drawviewtarget)"), container);
        drawParticleBboxCheck = new QCheckBox(tr("Draw particle system bounds (sfm_draw_particlesystem_bbox)"), container);
        for (auto cb : {drawPuppetModelsCheck, drawPuppetBonesCheck, drawPuppetBboxCheck, drawPuppetWireCheck, drawViewTargetCheck, drawParticleBboxCheck}) {
            watch(cb);
            drawForm->addRow(QString(), cb);
        }
        fullbrightCombo = new QComboBox(container);
        fullbrightCombo->addItem(tr("Off (0)"), 0);
        fullbrightCombo->addItem(tr("Fullbright (1)"), 1);
        fullbrightCombo->addItem(tr("Diffuse Only (2)"), 2);
        watch(fullbrightCombo);
        drawForm->addRow(tr("Lighting debug (mat_fullbright)"), fullbrightCombo);

        QFormLayout *compatForm = nullptr;
        makeGroup(container, rootForm, tr("Puppet Compatibility (Live)"), compatForm);
        rootOriginCheck = new QCheckBox(tr("Use root bone for origin/culling/shadows (sfm_userootbonefororigin)"), container);
        noRescaleCheck = new QCheckBox(tr("Disable flex controller rescaling — legacy hack (sfm_norescale)"), container);
        watch(rootOriginCheck); watch(noRescaleCheck);
        compatForm->addRow(QString(), rootOriginCheck);
        compatForm->addRow(QString(), noRescaleCheck);

        QFormLayout *threadForm = nullptr;
        makeGroup(container, rootForm, tr("Engine Threading && Pipeline Fallbacks (Restart Required)"), threadForm);
        threadsSpin = new QSpinBox(container);
        threadsSpin->setRange(0, 32);
        threadsSpin->setSpecialValueText(tr("Auto"));
        watch(threadsSpin);
        threadForm->addRow(tr("Worker threads (-threads)"), threadsSpin);

        threadedGameCheck = new QCheckBox(tr("Experimental threaded game server (-sfm_threaded_game)"), container);
        keepGameSimCheck = new QCheckBox(tr("Keep ticking local game server outside Game Mode (-sfm_keep_game_sim)"), container);
        skipHiddenPresentCheck = new QCheckBox(tr("Skip hidden engine window swap (-sfm_skip_hidden_present)"), container);
        syncReadbackCheck = new QCheckBox(tr("Synchronous GPU frame readback (-sfm_sync_readback)"), container);
        singleSampleCheck = new QCheckBox(tr("One refinement sample per engine tick (-sfm_single_sample)"), container);
        serialPrepCheck = new QCheckBox(tr("Serial export draw preparation (-sfm_serial_prep)"), container);
        prepBatchSpin = new QSpinBox(container);
        prepBatchSpin->setRange(0, 4096);
        prepBatchSpin->setSpecialValueText(tr("Default"));
        watch(prepBatchSpin);
        serialPosesCheck = new QCheckBox(tr("Serial pose evaluation (-sfm_serial_poses)"), container);
        uncachedOpsCheck = new QCheckBox(tr("Rebuild shot operator order every sample (-sfm_uncached_operators)"), container);
        separateWorldCheck = new QCheckBox(tr("Rebuild world lists separately for AO && color (-sfm_separate_world_lists)"), container);
        keepGameViewCheck = new QCheckBox(tr("Keep drawing hidden game world during export (-sfm_keep_game_view)"), container);

        for (auto cb : {threadedGameCheck, keepGameSimCheck, skipHiddenPresentCheck, syncReadbackCheck,
                        singleSampleCheck, serialPrepCheck}) {
            watch(cb);
            threadForm->addRow(QString(), cb);
        }
        threadForm->addRow(tr("Parallel prep batch threshold (-sfm_prep_batch)"), prepBatchSpin);
        for (auto cb : {serialPosesCheck, uncachedOpsCheck, separateWorldCheck, keepGameViewCheck}) {
            watch(cb);
            threadForm->addRow(QString(), cb);
        }

        QFormLayout *trustForm = nullptr;
        makeGroup(container, rootForm, tr("Content Trust Opt-Ins (Restart Required)"), trustForm);
        auto trustNote = new QLabel(tr("Caution: enabling native game/Workshop plugins allows mounted DLLs to execute arbitrary native code with your Windows account permissions."), container);
        trustNote->setWordWrap(true);
        trustNote->setStyleSheet(QStringLiteral("color: #f38f8f;"));
        trustForm->addRow(trustNote);

        allowGameShadersCheck = new QCheckBox(tr("Trust compiled VCS shaders from mounted games && Workshop (-sfm_allow_game_shaders)"), container);
        allowGamePluginsCheck = new QCheckBox(tr("Trust native server plugins from mounted games && Workshop (-sfm_allow_game_plugins)"), container);
        auto bindTrustPrompt = [this](QCheckBox *cb, const QString &title, const QString &body) {
            connect(cb, &QCheckBox::toggled, this, [this, cb, title, body](bool checked) {
                if (loading) return;
                if (checked) {
                    auto ans = QMessageBox::warning(this, title, body, QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
                    if (ans != QMessageBox::Yes) {
                        QSignalBlocker blocker(cb);
                        cb->setChecked(false);
                        return;
                    }
                }
                markDirty();
            });
        };
        bindTrustPrompt(allowGameShadersCheck, tr("Enable Game & Workshop Shaders"),
            tr("Only enable compiled VCS shader loading if you trust every mounted game folder and Workshop addon.\n\nEnable -sfm_allow_game_shaders on next restart?"));
        bindTrustPrompt(allowGamePluginsCheck, tr("Enable Native Server Plugins"),
            tr("Native server plugins (addons/*.vdf) load native x64 DLLs that execute arbitrary code with your account permissions.\n\nOnly enable this for trusted content. Enable -sfm_allow_game_plugins on next restart?"));
        trustForm->addRow(QString(), allowGameShadersCheck);
        trustForm->addRow(QString(), allowGamePluginsCheck);

        QFormLayout *diagForm = nullptr;
        makeGroup(container, rootForm, tr("Diagnostic Commands"), diagForm);
        auto btnRow = new QHBoxLayout;
        auto addDiagBtn = [&](const QString &label, const char *cmd, bool openConsole) {
            auto b = new QPushButton(label, container);
            b->setAutoDefault(false);
            connect(b, &QPushButton::clicked, this, [this, cmd, openConsole] {
                if (consoleService.submit) consoleService.submit(cmd);
                if (openConsole && host.onRunConsoleCommand) host.onRunConsoleCommand();
            });
            btnRow->addWidget(b);
        };
        addDiagBtn(tr("Diagnostics"), "sfm_diagnostics", true);
        addDiagBtn(tr("Dependencies"), "sfm_printDependencies", true);
        addDiagBtn(tr("Memory"), "sfm_memory", true);
        addDiagBtn(tr("Memory (Shots)"), "sfm_memory shots", true);
        addDiagBtn(tr("Release Mouse"), "ifm_releasemousecapture", false);
        btnRow->addStretch(1);
        diagForm->addRow(btnRow);
    }

    static float readCvarF(const char *name, float fallback) {
        float v = fallback;
        return QtGetConVarFloat(name, v) ? v : fallback;
    }
    static int readCvarI(const char *name, int fallback) {
        int v = fallback;
        return QtGetConVarInt(name, v) ? v : fallback;
    }
    static QColor readCvarColor(const char *name, QColor fallback) {
        char buf[128] = {};
        if (!QtGetConVarString(name, buf, sizeof buf)) return fallback;
        int r = 0, g = 0, b = 0, a = 255;
        if (sscanf(buf, "%d %d %d %d", &r, &g, &b, &a) >= 3)
            return QColor(qBound(0, r, 255), qBound(0, g, 255), qBound(0, b, 255), qBound(0, a, 255));
        return fallback;
    }
    static void setComboByData(QComboBox *combo, const QVariant &data, int fallbackIdx = 0) {
        const int idx = combo->findData(data);
        combo->setCurrentIndex(idx >= 0 ? idx : fallbackIdx);
    }

    void loadFromState() {
        loading = true;
        QSettings opts = OptionsStore::open();

        // Mouse & Viewport
        moveSpeed->setValue(readCvarF("sfm_movespeed", 100.f));
        rotateSpeed->setValue(readCvarF("sfm_rotatespeed", 0.1f));
        orbitSpeed->setValue(readCvarF("sfm_orbitspeed", 0.333f));
        panSpeed->setValue(readCvarF("sfm_panspeed", 0.1f));
        invertPitch->setChecked(gOptions.invertPitch);
        invertYaw->setChecked(gOptions.invertYaw);
        invertWheelFov->setChecked(gOptions.invertWheelFov);
        txformSens->setValue(readCvarF("sfm_txformsensitivity", 0.25f));
        rotateSnapDeg->setValue(gOptions.rotateSnapDegrees);

        const char *boneColorVars[6] = {
            "sfm_bone_display_right_color", "sfm_bone_display_left_color", "sfm_bone_display_center_color",
            "sfm_bone_display_misc_color", "sfm_bone_display_highlight_color", "sfm_bone_display_selection_color"
        };
        const QColor boneDefaults[6] = {
            QColor(255, 96, 96, 255), QColor(128, 255, 128, 255), QColor(255, 224, 128, 255),
            QColor(192, 96, 192, 255), QColor(0, 192, 255, 255), QColor(255, 255, 255, 255)
        };
        for (int i = 0; i < 6; ++i) {
            boneColors[i] = readCvarColor(boneColorVars[i], boneDefaults[i]);
            updateColorButton(i);
        }
        boneRadius->setValue(readCvarF("sfm_bone_display_radius", 2.f));
        boneSolid->setChecked(readCvarI("sfm_bone_display_solid", 1) != 0);
        drawStereoFrustum->setChecked(readCvarI("sfm_drawstereofrustrum", 0) != 0);
        setComboByData(plotPointTri, qBound(0, readCvarI("sfm_showplotpointtriangle", 0), 2), 0);

        // Audio
        const int monPct = qBound(0, qRound(gOptions.monitorVolume * 100.f), 100);
        monitorVolSlider->setValue(monPct);
        monitorVolLabel->setText(QStringLiteral("%1%").arg(monPct));
        outputDeviceCombo->clear();
        outputDeviceCombo->addItems(PreviewMix::outputDevices());
        const int outIdx = gOptions.outputDevice.isEmpty() ? 0 : outputDeviceCombo->findText(gOptions.outputDevice, Qt::MatchFixedString);
        outputDeviceCombo->setCurrentIndex(qMax(0, outIdx));

        micDeviceCombo->clear();
        micDeviceCombo->addItems(NarrationInput::devices());
        const QString savedMic = opts.value("Audio/DefaultMicrophone",
            host.layoutSettings ? host.layoutSettings->value("Narration/Input") : QString()).toString();
        micDeviceCombo->setCurrentIndex(qMax(0, micDeviceCombo->findText(savedMic)));

        const int gamePct = qBound(0, qRound(readCvarF("volume", 1.f) * 100.f), 100);
        gameVolSlider->setValue(gamePct);
        gameVolLabel->setText(QStringLiteral("%1%").arg(gamePct));
        const int musicPct = qBound(0, qRound(readCvarF("snd_musicvolume", 1.f) * 100.f), 100);
        musicVolSlider->setValue(musicPct);
        musicVolLabel->setText(QStringLiteral("%1%").arg(musicPct));
        mixAheadSpin->setValue(qBound(0.02, double(readCvarF("snd_mixahead", 0.1f)), 0.50));
        asyncMixCheck->setChecked(readCvarI("snd_mix_async", 0) != 0);

        // Video
        char gpuName[512] = {}; unsigned drvHi = 0, drvLo = 0;
        if (QtGraphicsAdapter(gpuName, sizeof gpuName, drvHi, drvLo)) {
            gpuInfoLabel->setText(QString::fromLocal8Bit(gpuName));
            driverInfoLabel->setText((drvHi || drvLo)
                ? QString("%1.%2.%3.%4").arg(drvHi >> 16).arg(drvHi & 0xffff).arg(drvLo >> 16).arg(drvLo & 0xffff)
                : tr("Unavailable"));
        } else {
            gpuInfoLabel->setText(tr("Unavailable"));
            driverInfoLabel->setText(tr("Unavailable"));
        }
        char dxBuf[128] = {}, hdrBuf[128] = {}; int activeHdrLevel = 0;
        QtGraphicsDiagnostics(dxBuf, sizeof dxBuf, hdrBuf, sizeof hdrBuf, activeHdrLevel);
        dxInfoLabel->setText(*dxBuf ? QString::fromLatin1(dxBuf) : tr("Unknown"));
        hdrInfoLabel->setText(QString("%1 (mat_hdr_level %2)").arg(*hdrBuf ? QString::fromLatin1(hdrBuf) : tr("Unknown")).arg(activeHdrLevel));

        fpsMaxSpin->setValue(qBound(0, readCvarI("fps_max", opts.value("Launch/FpsMax", 120).toInt()), 1000));
        setComboByData(picmipCombo, qBound(-10, readCvarI("mat_picmip", 0), 4), qMax(0, picmipCombo->findData(0)));
        setComboByData(anisoCombo, readCvarI("mat_forceaniso", 1), 1);
        setComboByData(msaaCombo, readCvarI("mat_antialias", 0), 0);
        setComboByData(modelLodCombo, qBound(0, readCvarI("r_rootlod", 0), 2), 0);
        volCutFixCheck->setChecked(readCvarI("sfm_volumetric_cut_fix", 1) != 0);

        setComboByData(shadowResCombo, opts.value("Launch/ShadowMapRes", 0).toInt(), 0);
        setComboByData(hdrLevelCombo, opts.value("Launch/HdrLevel", 3).toInt() == 2 ? 2 : 3, 0);
        setComboByData(aoModeCombo, opts.value("Launch/AoMode", QStringLiteral("horizon")).toString().toLower(), 0);
        singlePassVolCheck->setChecked(opts.value("Launch/SinglePassVolumetrics", false).toBool());
        halfHdrCheck->setChecked(opts.value("Launch/HalfHdr", false).toBool());
        cpuResolveCheck->setChecked(opts.value("Launch/CpuResolve", false).toBool());
        overrideSlopeCheck->setChecked(opts.value("Launch/OverrideLightSlope", false).toBool());
        slopeSpin->setValue(opts.value("Launch/LightSlope", 0.0).toDouble());
        slopeSpin->setEnabled(overrideSlopeCheck->isChecked());
        overrideDepthCheck->setChecked(opts.value("Launch/OverrideLightDepth", false).toBool());
        depthSpin->setValue(opts.value("Launch/LightDepth", 0.0).toDouble());
        depthSpin->setEnabled(overrideDepthCheck->isChecked());

        // Editor
        setComboByData(scaleCombo, gOptions.interfaceScale, 0);
        setComboByData(stylesheetCombo, gOptions.stylesheetPreset, 0);
        autoHideEngineCheck->setChecked(gOptions.autoHideEngine);
        autoLoadShotMapsCheck->setChecked(gOptions.autoLoadShotMaps);
        primaryControlsCheck->setChecked(host.getViewportControls ? host.getViewportControls(0)
            : (host.layoutSettings ? host.layoutSettings->value("PrimaryViewport/showControls", true).toBool() : true));
        secondaryControlsCheck->setChecked(host.getViewportControls ? host.getViewportControls(1)
            : (host.layoutSettings ? host.layoutSettings->value("SecondaryViewport/showControls", true).toBool() : true));

        setComboByData(autosaveCombo, gOptions.autosaveMinutes, 2);
        autosaveRetentionSpin->setValue(gOptions.autosaveRetention);
        defaultSessionDirEdit->setText(opts.value("Editor/DefaultSessionDir",
            host.layoutSettings ? host.layoutSettings->value("NewSessionWizard/Directory") : QString()).toString());
        const QString savedRate = opts.value("Editor/DefaultFrameRate",
            host.layoutSettings ? host.layoutSettings->value("NewSessionWizard/FrameRate", QStringLiteral("24")) : QStringLiteral("24")).toString();
        const int rateIdx = defaultFpsCombo->findText(savedRate);
        defaultFpsCombo->setCurrentIndex(rateIdx >= 0 ? rateIdx : defaultFpsCombo->findText(QStringLiteral("24")));
        skipWizardCheck->setChecked(gOptions.skipStartupWizard);
        disableStartupScriptsCheck->setChecked(gOptions.disableStartupScripts);

        autoFlattenCheck->setChecked(host.getAutoFlatten ? host.getAutoFlatten()
            : opts.value("GraphEditor/AutoFlatten", true).toBool());
        newKeyModeCombo->setCurrentIndex(host.getGraphNewKeyMode ? qBound(0, host.getGraphNewKeyMode(), 3)
            : (host.layoutSettings ? qBound(0, host.layoutSettings->value("GraphNewKeyMode", 0).toInt(), 3) : 0));
        timeDisplayCombo->setCurrentIndex(host.getTimeDisplayMode ? qBound(0, host.getTimeDisplayMode(), 3) : TimeDisplay::globalMode);

        auto readTlFlag = [&](const char *key, bool fallback) {
            if (host.getTimelineFlag) return host.getTimelineFlag(QLatin1String(key));
            return host.layoutSettings ? host.layoutSettings->value(QLatin1String(key), fallback).toBool() : fallback;
        };
        snapClipsCheck->setChecked(readTlFlag("snapping", true));
        snapFramesCheck->setChecked(readTlFlag("Timeline/SnapToFrame", true));
        snapMarkerCheck->setChecked(readTlFlag("ShowSnapMarker", false));
        toolTipsCheck->setChecked(readTlFlag("ShowToolTips", true));
        offFrameWarnCheck->setChecked(readTlFlag("ShowOffFrameWarning", true));
        waveSelectCheck->setChecked(readTlFlag("ShowWaveformOnSelect", true));
        bookmarkRadiusSpin->setValue(gOptions.bookmarkRadius);

        // Performance
        preloadModelsCheck->setChecked(readCvarI("sfm_preloadmodels", 1) != 0);
        threadedShadowClipCheck->setChecked(readCvarI("r_threaded_shadow_clip", 1) != 0);
        if (gOptions.exportTargetMb < 0) {
            setComboByData(exportTargetModeCombo, -1, 0);
            exportTargetMbSpin->setValue(768);
            exportTargetMbSpin->setEnabled(false);
        } else if (gOptions.exportTargetMb == 0) {
            setComboByData(exportTargetModeCombo, 0, 1);
            exportTargetMbSpin->setValue(768);
            exportTargetMbSpin->setEnabled(false);
        } else {
            setComboByData(exportTargetModeCombo, 1, 2);
            exportTargetMbSpin->setValue(gOptions.exportTargetMb);
            exportTargetMbSpin->setEnabled(true);
        }
        imageWorkersSpin->setValue(gOptions.imageWorkers);
        imageBudgetSpin->setValue(gOptions.imageBudgetMb);
        syncImagesCheck->setChecked(gOptions.syncImages);
        videoSlotsSpin->setValue(gOptions.videoSlots);
        videoBudgetSpin->setValue(gOptions.videoBudgetMb);
        syncVideoCheck->setChecked(gOptions.syncVideo);
        noExportPreviewCheck->setChecked(gOptions.noExportPreview);

        // Debug
        drawPuppetModelsCheck->setChecked(readCvarI("sfm_drawpuppetmodels", 1) != 0);
        drawPuppetBonesCheck->setChecked(readCvarI("sfm_drawpuppetbones", 0) != 0);
        drawPuppetBboxCheck->setChecked(readCvarI("sfm_drawpuppetbbox", 0) != 0);
        drawPuppetWireCheck->setChecked(readCvarI("sfm_drawpuppetwireframe", 0) != 0);
        drawViewTargetCheck->setChecked(readCvarI("sfm_drawviewtarget", 0) != 0);
        drawParticleBboxCheck->setChecked(readCvarI("sfm_draw_particlesystem_bbox", 0) != 0);
        setComboByData(fullbrightCombo, qBound(0, readCvarI("mat_fullbright", 0), 2), 0);
        rootOriginCheck->setChecked(readCvarI("sfm_userootbonefororigin", 1) != 0);
        noRescaleCheck->setChecked(readCvarI("sfm_norescale", 0) != 0);

        threadsSpin->setValue(qBound(0, opts.value("Launch/Threads", 0).toInt(), 32));
        threadedGameCheck->setChecked(opts.value("Launch/ThreadedGame", false).toBool());
        keepGameSimCheck->setChecked(opts.value("Launch/KeepGameSim", false).toBool());
        skipHiddenPresentCheck->setChecked(opts.value("Launch/SkipHiddenPresent", true).toBool());
        syncReadbackCheck->setChecked(opts.value("Launch/SyncReadback", false).toBool());
        singleSampleCheck->setChecked(opts.value("Launch/SingleSample", false).toBool());
        serialPrepCheck->setChecked(opts.value("Launch/SerialPrep", false).toBool());
        prepBatchSpin->setValue(opts.value("Launch/PrepBatch", 0).toInt());
        serialPosesCheck->setChecked(opts.value("Launch/SerialPoses", false).toBool());
        uncachedOpsCheck->setChecked(opts.value("Launch/UncachedOperators", false).toBool());
        separateWorldCheck->setChecked(opts.value("Launch/SeparateWorldLists", false).toBool());
        keepGameViewCheck->setChecked(opts.value("Launch/KeepGameView", false).toBool());
        allowGameShadersCheck->setChecked(opts.value("Launch/AllowGameShaders", false).toBool());
        allowGamePluginsCheck->setChecked(opts.value("Launch/AllowGamePlugins", false).toBool());

        dirtyFields = false;
        loading = false;
        updateDirtyState();
    }

    void captureStartupBaselineIfNeeded() {
        if (startupBaseline.initialized) return;
        startupBaseline.initialized = true;
        startupBaseline.scale = scaleCombo->currentData().toInt();
        startupBaseline.valveSheet = (stylesheetCombo->currentData().toString() == QLatin1String("valve"));
        startupBaseline.shadowRes = shadowResCombo->currentData().toInt();
        startupBaseline.hdrLevel = hdrLevelCombo->currentData().toInt();
        startupBaseline.aoMode = aoModeCombo->currentData().toString();
        startupBaseline.singlePassVol = singlePassVolCheck->isChecked();
        startupBaseline.halfHdr = halfHdrCheck->isChecked();
        startupBaseline.cpuResolve = cpuResolveCheck->isChecked();
        startupBaseline.overrideSlope = overrideSlopeCheck->isChecked();
        startupBaseline.slope = slopeSpin->value();
        startupBaseline.overrideDepth = overrideDepthCheck->isChecked();
        startupBaseline.depth = depthSpin->value();
        startupBaseline.threads = threadsSpin->value();
        startupBaseline.threadedGame = threadedGameCheck->isChecked();
        startupBaseline.keepGameSim = keepGameSimCheck->isChecked();
        startupBaseline.skipHiddenPresent = skipHiddenPresentCheck->isChecked();
        startupBaseline.syncReadback = syncReadbackCheck->isChecked();
        startupBaseline.singleSample = singleSampleCheck->isChecked();
        startupBaseline.serialPrep = serialPrepCheck->isChecked();
        startupBaseline.prepBatch = prepBatchSpin->value();
        startupBaseline.serialPoses = serialPosesCheck->isChecked();
        startupBaseline.uncachedOps = uncachedOpsCheck->isChecked();
        startupBaseline.separateWorld = separateWorldCheck->isChecked();
        startupBaseline.keepGameView = keepGameViewCheck->isChecked();
        startupBaseline.allowShaders = allowGameShadersCheck->isChecked();
        startupBaseline.allowPlugins = allowGamePluginsCheck->isChecked();
        startupBaseline.skipWizard = skipWizardCheck->isChecked();
    }

    bool restartRequiredNow() const {
        if (!startupBaseline.initialized) return false;
        QSettings opts = OptionsStore::open();
        const auto &b = startupBaseline;
        if (OptionsStore::sanitizeScale(opts.value("Editor/InterfaceScale", 100).toInt()) != b.scale) return true;
        const bool wantValve = (OptionsStore::sanitizeStylesheet(opts.value("Editor/StylesheetPreset", QStringLiteral("default")).toString()) == QLatin1String("valve"));
        if (wantValve != b.valveSheet) return true;
        if (opts.value("Launch/ShadowMapRes", 0).toInt() != b.shadowRes) return true;
        if ((opts.value("Launch/HdrLevel", 3).toInt() == 2 ? 2 : 3) != b.hdrLevel) return true;
        if (opts.value("Launch/AoMode", QStringLiteral("horizon")).toString().toLower() != b.aoMode) return true;
        if (opts.value("Launch/SinglePassVolumetrics", false).toBool() != b.singlePassVol) return true;
        if (opts.value("Launch/HalfHdr", false).toBool() != b.halfHdr) return true;
        if (opts.value("Launch/CpuResolve", false).toBool() != b.cpuResolve) return true;
        if (opts.value("Launch/OverrideLightSlope", false).toBool() != b.overrideSlope) return true;
        if (b.overrideSlope && !qFuzzyCompare(opts.value("Launch/LightSlope", 0.0).toDouble() + 1.0, b.slope + 1.0)) return true;
        if (opts.value("Launch/OverrideLightDepth", false).toBool() != b.overrideDepth) return true;
        if (b.overrideDepth && !qFuzzyCompare(opts.value("Launch/LightDepth", 0.0).toDouble() + 1.0, b.depth + 1.0)) return true;
        if (opts.value("Launch/Threads", 0).toInt() != b.threads) return true;
        if (opts.value("Launch/ThreadedGame", false).toBool() != b.threadedGame) return true;
        if (opts.value("Launch/KeepGameSim", false).toBool() != b.keepGameSim) return true;
        if (opts.value("Launch/SkipHiddenPresent", true).toBool() != b.skipHiddenPresent) return true;
        if (opts.value("Launch/SyncReadback", false).toBool() != b.syncReadback) return true;
        if (opts.value("Launch/SingleSample", false).toBool() != b.singleSample) return true;
        if (opts.value("Launch/SerialPrep", false).toBool() != b.serialPrep) return true;
        if (opts.value("Launch/PrepBatch", 0).toInt() != b.prepBatch) return true;
        if (opts.value("Launch/SerialPoses", false).toBool() != b.serialPoses) return true;
        if (opts.value("Launch/UncachedOperators", false).toBool() != b.uncachedOps) return true;
        if (opts.value("Launch/SeparateWorldLists", false).toBool() != b.separateWorld) return true;
        if (opts.value("Launch/KeepGameView", false).toBool() != b.keepGameView) return true;
        if (opts.value("Launch/AllowGameShaders", false).toBool() != b.allowShaders) return true;
        if (opts.value("Launch/AllowGamePlugins", false).toBool() != b.allowPlugins) return true;
        if (opts.value("Editor/SkipStartupWizard", false).toBool() != b.skipWizard) return true;
        return false;
    }

    void updateRestartBanner() {
        if (restartBanner)
            restartBanner->setVisible(restartRequiredNow());
    }

    void applyChanges() {
        if (host.keyboardApply) host.keyboardApply();

        QSettings opts = OptionsStore::open();
        auto writeCvarF = [&](const char *name, double val, bool persist = true) {
            QtSetConVarFloat(name, float(val));
            if (persist) opts.setValue(QStringLiteral("ConVars/") + QLatin1String(name), QString::number(val, 'g', 7));
        };
        auto writeCvarI = [&](const char *name, int val, bool persist = true) {
            QtSetConVarInt(name, val);
            if (persist) opts.setValue(QStringLiteral("ConVars/") + QLatin1String(name), val);
        };
        auto writeCvarS = [&](const char *name, const QString &val, bool persist = true) {
            const QByteArray raw = val.toUtf8();
            QtSetConVarString(name, raw.constData());
            if (persist) opts.setValue(QStringLiteral("ConVars/") + QLatin1String(name), val);
        };

        // Mouse & Viewport
        writeCvarF("sfm_movespeed", moveSpeed->value());
        writeCvarF("sfm_rotatespeed", rotateSpeed->value());
        writeCvarF("sfm_orbitspeed", orbitSpeed->value());
        writeCvarF("sfm_panspeed", panSpeed->value());
        gOptions.invertPitch = invertPitch->isChecked();
        gOptions.invertYaw = invertYaw->isChecked();
        gOptions.invertWheelFov = invertWheelFov->isChecked();
        gOptions.rotateSnapDegrees = float(rotateSnapDeg->value());
        opts.setValue("Mouse/InvertPitch", gOptions.invertPitch);
        opts.setValue("Mouse/InvertYaw", gOptions.invertYaw);
        opts.setValue("Mouse/InvertWheelFov", gOptions.invertWheelFov);
        opts.setValue("Mouse/RotateSnapDegrees", double(gOptions.rotateSnapDegrees));

        writeCvarF("sfm_txformsensitivity", txformSens->value());
        const char *boneColorVars[6] = {
            "sfm_bone_display_right_color", "sfm_bone_display_left_color", "sfm_bone_display_center_color",
            "sfm_bone_display_misc_color", "sfm_bone_display_highlight_color", "sfm_bone_display_selection_color"
        };
        for (int i = 0; i < 6; ++i)
            writeCvarS(boneColorVars[i], ElementColors::bytes(boneColors[i]));
        writeCvarF("sfm_bone_display_radius", boneRadius->value());
        writeCvarI("sfm_bone_display_solid", boneSolid->isChecked() ? 1 : 0);
        writeCvarI("sfm_drawstereofrustrum", drawStereoFrustum->isChecked() ? 1 : 0);
        writeCvarI("sfm_showplotpointtriangle", plotPointTri->currentData().toInt());

        // Audio
        gOptions.monitorVolume = float(monitorVolSlider->value()) / 100.f;
        gOptions.outputDevice = outputDeviceCombo->currentIndex() <= 0 ? QString() : outputDeviceCombo->currentText();
        opts.setValue("Audio/MonitorVolume", double(gOptions.monitorVolume));
        opts.setValue("Audio/OutputDevice", gOptions.outputDevice);

        const QString micName = micDeviceCombo->currentText();
        opts.setValue("Audio/DefaultMicrophone", micName);
        if (host.layoutSettings) host.layoutSettings->setValue("Narration/Input", micName);

        writeCvarF("volume", double(gameVolSlider->value()) / 100.0);
        writeCvarF("snd_musicvolume", double(musicVolSlider->value()) / 100.0);
        writeCvarF("snd_mixahead", mixAheadSpin->value());
        writeCvarI("snd_mix_async", asyncMixCheck->isChecked() ? 1 : 0);

        // Video
        const int oldPicmip = readCvarI("mat_picmip", 0);
        const int oldAniso = readCvarI("mat_forceaniso", 1);
        const int oldMsaa = readCvarI("mat_antialias", 0);
        const int newPicmip = picmipCombo->currentData().toInt();
        const int newAniso = anisoCombo->currentData().toInt();
        const int newMsaa = msaaCombo->currentData().toInt();

        writeCvarI("fps_max", fpsMaxSpin->value());
        opts.setValue("Launch/FpsMax", fpsMaxSpin->value());
        writeCvarI("mat_picmip", newPicmip);
        writeCvarI("mat_forceaniso", newAniso);
        writeCvarI("mat_antialias", newMsaa);
        if (newPicmip != oldPicmip || newAniso != oldAniso || newMsaa != oldMsaa)
            QtApplyMaterialConVars();
        writeCvarI("r_rootlod", modelLodCombo->currentData().toInt());
        writeCvarI("sfm_volumetric_cut_fix", volCutFixCheck->isChecked() ? 1 : 0);

        opts.setValue("Launch/ShadowMapRes", shadowResCombo->currentData().toInt());
        opts.setValue("Launch/HdrLevel", hdrLevelCombo->currentData().toInt());
        opts.setValue("Launch/AoMode", aoModeCombo->currentData().toString());
        opts.setValue("Launch/SinglePassVolumetrics", singlePassVolCheck->isChecked());
        opts.setValue("Launch/HalfHdr", halfHdrCheck->isChecked());
        opts.setValue("Launch/CpuResolve", cpuResolveCheck->isChecked());
        opts.setValue("Launch/OverrideLightSlope", overrideSlopeCheck->isChecked());
        opts.setValue("Launch/LightSlope", slopeSpin->value());
        opts.setValue("Launch/OverrideLightDepth", overrideDepthCheck->isChecked());
        opts.setValue("Launch/LightDepth", depthSpin->value());

        // Editor
        gOptions.interfaceScale = scaleCombo->currentData().toInt();
        opts.setValue("Editor/InterfaceScale", gOptions.interfaceScale);
        if (host.layoutSettings) host.layoutSettings->setValue("interfaceScale", gOptions.interfaceScale);

        const QString prevSheet = gOptions.stylesheetPreset;
        gOptions.stylesheetPreset = stylesheetCombo->currentData().toString();
        opts.setValue("Editor/StylesheetPreset", gOptions.stylesheetPreset);
        if (gOptions.stylesheetPreset != prevSheet) {
            if (gOptions.stylesheetPreset == QLatin1String("valve")) {
                QtConsoleStyleSheet(0);
            } else if (gOptions.stylesheetPreset == QLatin1String("small")) {
                QtConsoleStyleSheet(1);
            } else {
                QtConsoleStyleSheet(2);
            }
        }

        gOptions.autoLoadShotMaps = autoLoadShotMapsCheck->isChecked();
        opts.setValue("Editor/AutoLoadShotMaps", gOptions.autoLoadShotMaps);

        gOptions.autoHideEngine = autoHideEngineCheck->isChecked();
        opts.setValue("Editor/AutoHideEngineWindow", gOptions.autoHideEngine);
        if (host.layoutSettings) host.layoutSettings->setValue("AutoHideEngineWindow", gOptions.autoHideEngine);

        if (host.setViewportControls) {
            host.setViewportControls(0, primaryControlsCheck->isChecked());
            host.setViewportControls(1, secondaryControlsCheck->isChecked());
        } else if (host.layoutSettings) {
            host.layoutSettings->setValue("PrimaryViewport/showControls", primaryControlsCheck->isChecked());
            host.layoutSettings->setValue("SecondaryViewport/showControls", secondaryControlsCheck->isChecked());
        }

        gOptions.autosaveMinutes = autosaveCombo->currentData().toInt();
        gOptions.autosaveRetention = autosaveRetentionSpin->value();
        opts.setValue("Editor/AutosaveMinutes", gOptions.autosaveMinutes);
        opts.setValue("Editor/AutosaveRetention", gOptions.autosaveRetention);
        if (host.layoutSettings) host.layoutSettings->setValue("AutosaveMinutes", gOptions.autosaveMinutes);
        if (host.setAutosaveMinutes) host.setAutosaveMinutes(gOptions.autosaveMinutes);

        const QString defDir = defaultSessionDirEdit->text().trimmed();
        const QString defFps = defaultFpsCombo->currentText();
        opts.setValue("Editor/DefaultSessionDir", defDir);
        opts.setValue("Editor/DefaultFrameRate", defFps);
        if (host.layoutSettings) {
            host.layoutSettings->setValue("NewSessionWizard/Directory", defDir);
            host.layoutSettings->setValue("NewSessionWizard/FrameRate", defFps);
        }

        gOptions.skipStartupWizard = skipWizardCheck->isChecked();
        gOptions.disableStartupScripts = disableStartupScriptsCheck->isChecked();
        opts.setValue("Editor/SkipStartupWizard", gOptions.skipStartupWizard);
        opts.setValue("Editor/DisableStartupScripts", gOptions.disableStartupScripts);

        opts.setValue("GraphEditor/AutoFlatten", autoFlattenCheck->isChecked());
        if (host.setAutoFlatten) host.setAutoFlatten(autoFlattenCheck->isChecked());
        else if (host.layoutSettings) host.layoutSettings->setValue("GraphEditor/AutoFlatten", autoFlattenCheck->isChecked());

        if (host.setGraphNewKeyMode) host.setGraphNewKeyMode(newKeyModeCombo->currentIndex());
        else if (host.layoutSettings) host.layoutSettings->setValue("GraphNewKeyMode", newKeyModeCombo->currentIndex());

        if (host.setTimeDisplayMode) host.setTimeDisplayMode(timeDisplayCombo->currentIndex());
        else TimeDisplay::globalMode = timeDisplayCombo->currentIndex();

        auto writeTlFlag = [&](const char *key, bool val) {
            if (host.setTimelineFlag) host.setTimelineFlag(QLatin1String(key), val);
            else if (host.layoutSettings) host.layoutSettings->setValue(QLatin1String(key), val);
        };
        writeTlFlag("snapping", snapClipsCheck->isChecked());
        writeTlFlag("Timeline/SnapToFrame", snapFramesCheck->isChecked());
        writeTlFlag("ShowSnapMarker", snapMarkerCheck->isChecked());
        writeTlFlag("ShowToolTips", toolTipsCheck->isChecked());
        writeTlFlag("ShowOffFrameWarning", offFrameWarnCheck->isChecked());
        writeTlFlag("ShowWaveformOnSelect", waveSelectCheck->isChecked());

        gOptions.bookmarkRadius = bookmarkRadiusSpin->value();
        opts.setValue("Editor/BookmarkRadius", gOptions.bookmarkRadius);

        // Performance
        writeCvarI("sfm_preloadmodels", preloadModelsCheck->isChecked() ? 1 : 0);
        writeCvarI("r_threaded_shadow_clip", threadedShadowClipCheck->isChecked() ? 1 : 0);

        const int capMode = exportTargetModeCombo->currentData().toInt();
        gOptions.exportTargetMb = capMode < 0 ? -1 : capMode == 0 ? 0 : exportTargetMbSpin->value();
        QtSetExportTargetMbOverride(gOptions.exportTargetMb);
        gOptions.imageWorkers = imageWorkersSpin->value();
        gOptions.imageBudgetMb = imageBudgetSpin->value();
        gOptions.syncImages = syncImagesCheck->isChecked();
        gOptions.videoSlots = videoSlotsSpin->value();
        gOptions.videoBudgetMb = videoBudgetSpin->value();
        gOptions.syncVideo = syncVideoCheck->isChecked();
        gOptions.noExportPreview = noExportPreviewCheck->isChecked();

        opts.setValue("Performance/ExportTargetMb", gOptions.exportTargetMb);
        opts.setValue("Performance/ImageWorkers", gOptions.imageWorkers);
        opts.setValue("Performance/ImageBudgetMb", gOptions.imageBudgetMb);
        opts.setValue("Performance/SyncImages", gOptions.syncImages);
        opts.setValue("Performance/VideoSlots", gOptions.videoSlots);
        opts.setValue("Performance/VideoBudgetMb", gOptions.videoBudgetMb);
        opts.setValue("Performance/SyncVideo", gOptions.syncVideo);
        opts.setValue("Performance/NoExportPreview", gOptions.noExportPreview);

        // Debug (Draw overlays are session-only: persist=false!)
        writeCvarI("sfm_drawpuppetmodels", drawPuppetModelsCheck->isChecked() ? 1 : 0, false);
        writeCvarI("sfm_drawpuppetbones", drawPuppetBonesCheck->isChecked() ? 1 : 0, false);
        writeCvarI("sfm_drawpuppetbbox", drawPuppetBboxCheck->isChecked() ? 1 : 0, false);
        writeCvarI("sfm_drawpuppetwireframe", drawPuppetWireCheck->isChecked() ? 1 : 0, false);
        writeCvarI("sfm_drawviewtarget", drawViewTargetCheck->isChecked() ? 1 : 0, false);
        writeCvarI("sfm_draw_particlesystem_bbox", drawParticleBboxCheck->isChecked() ? 1 : 0, false);
        writeCvarI("mat_fullbright", fullbrightCombo->currentData().toInt(), false);

        writeCvarI("sfm_userootbonefororigin", rootOriginCheck->isChecked() ? 1 : 0);
        writeCvarI("sfm_norescale", noRescaleCheck->isChecked() ? 1 : 0);

        opts.setValue("Launch/Threads", threadsSpin->value());
        opts.setValue("Launch/ThreadedGame", threadedGameCheck->isChecked());
        opts.setValue("Launch/KeepGameSim", keepGameSimCheck->isChecked());
        opts.setValue("Launch/SkipHiddenPresent", skipHiddenPresentCheck->isChecked());
        opts.setValue("Launch/SyncReadback", syncReadbackCheck->isChecked());
        opts.setValue("Launch/SingleSample", singleSampleCheck->isChecked());
        opts.setValue("Launch/SerialPrep", serialPrepCheck->isChecked());
        const int batchVal = prepBatchSpin->value();
        opts.setValue("Launch/PrepBatch", batchVal >= 32 ? batchVal : 0);
        opts.setValue("Launch/SerialPoses", serialPosesCheck->isChecked());
        opts.setValue("Launch/UncachedOperators", uncachedOpsCheck->isChecked());
        opts.setValue("Launch/SeparateWorldLists", separateWorldCheck->isChecked());
        opts.setValue("Launch/KeepGameView", keepGameViewCheck->isChecked());
        opts.setValue("Launch/AllowGameShaders", allowGameShadersCheck->isChecked());
        opts.setValue("Launch/AllowGamePlugins", allowGamePluginsCheck->isChecked());

        opts.sync();
        if (host.layoutSettings) host.layoutSettings->sync();

        dirtyFields = false;
        updateDirtyState();
        updateRestartBanner();
        if (host.onRefreshAfterApply) host.onRefreshAfterApply();
        if (host.showStatus) host.showStatus(tr("Options applied."));
    }

    void revertChanges() {
        if (host.keyboardRevert) host.keyboardRevert();
        loadFromState();
        updateDirtyState();
    }

    void resetCurrentTabDefaults() {
        const int tab = tabs->currentIndex();
        if (tab == 0) {
            if (host.keyboardDefaults) host.keyboardDefaults();
            updateDirtyState();
            return;
        }
        loading = true;
        if (tab == 1) { // Mouse & Viewport
            moveSpeed->setValue(100.0);
            rotateSpeed->setValue(0.1);
            orbitSpeed->setValue(0.333);
            panSpeed->setValue(0.1);
            invertPitch->setChecked(false);
            invertYaw->setChecked(false);
            invertWheelFov->setChecked(false);
            txformSens->setValue(0.25);
            rotateSnapDeg->setValue(15.0);
            const QColor boneDefaults[6] = {
                QColor(255, 96, 96, 255), QColor(128, 255, 128, 255), QColor(255, 224, 128, 255),
                QColor(192, 96, 192, 255), QColor(0, 192, 255, 255), QColor(255, 255, 255, 255)
            };
            for (int i = 0; i < 6; ++i) {
                boneColors[i] = boneDefaults[i];
                updateColorButton(i);
            }
            boneRadius->setValue(2.0);
            boneSolid->setChecked(true);
            drawStereoFrustum->setChecked(false);
            setComboByData(plotPointTri, 0, 0);
        } else if (tab == 2) { // Audio
            monitorVolSlider->setValue(100);
            monitorVolLabel->setText(QStringLiteral("100%"));
            outputDeviceCombo->setCurrentIndex(0);
            micDeviceCombo->setCurrentIndex(0);
            gameVolSlider->setValue(100);
            gameVolLabel->setText(QStringLiteral("100%"));
            musicVolSlider->setValue(100);
            musicVolLabel->setText(QStringLiteral("100%"));
            mixAheadSpin->setValue(0.100);
            asyncMixCheck->setChecked(false);
        } else if (tab == 3) { // Video
            fpsMaxSpin->setValue(120);
            setComboByData(picmipCombo, 0, qMax(0, picmipCombo->findData(0)));
            setComboByData(anisoCombo, 1, 1);
            setComboByData(msaaCombo, 0, 0);
            setComboByData(modelLodCombo, 0, 0);
            volCutFixCheck->setChecked(true);
            setComboByData(shadowResCombo, 0, 0);
            setComboByData(hdrLevelCombo, 3, 0);
            setComboByData(aoModeCombo, QStringLiteral("horizon"), 0);
            singlePassVolCheck->setChecked(false);
            halfHdrCheck->setChecked(false);
            cpuResolveCheck->setChecked(false);
            overrideSlopeCheck->setChecked(false);
            slopeSpin->setValue(0.0);
            slopeSpin->setEnabled(false);
            overrideDepthCheck->setChecked(false);
            depthSpin->setValue(0.0);
            depthSpin->setEnabled(false);
        } else if (tab == 4) { // Editor
            setComboByData(scaleCombo, 100, 0);
            setComboByData(stylesheetCombo, QStringLiteral("default"), 0);
            autoHideEngineCheck->setChecked(true);
            autoLoadShotMapsCheck->setChecked(true);
            primaryControlsCheck->setChecked(true);
            secondaryControlsCheck->setChecked(true);
            setComboByData(autosaveCombo, 5, 2);
            autosaveRetentionSpin->setValue(3);
            defaultSessionDirEdit->clear();
            defaultFpsCombo->setCurrentIndex(qMax(0, defaultFpsCombo->findText(QStringLiteral("24"))));
            skipWizardCheck->setChecked(false);
            disableStartupScriptsCheck->setChecked(false);
            autoFlattenCheck->setChecked(true);
            newKeyModeCombo->setCurrentIndex(0);
            timeDisplayCombo->setCurrentIndex(TimeDisplay::Timecode);
            snapClipsCheck->setChecked(true);
            snapFramesCheck->setChecked(true);
            snapMarkerCheck->setChecked(false);
            toolTipsCheck->setChecked(true);
            offFrameWarnCheck->setChecked(true);
            waveSelectCheck->setChecked(true);
            bookmarkRadiusSpin->setValue(6);
        } else if (tab == 5) { // Performance
            preloadModelsCheck->setChecked(true);
            threadedShadowClipCheck->setChecked(true);
            setComboByData(exportTargetModeCombo, -1, 0);
            exportTargetMbSpin->setValue(768);
            exportTargetMbSpin->setEnabled(false);
            imageWorkersSpin->setValue(0);
            imageBudgetSpin->setValue(512);
            syncImagesCheck->setChecked(false);
            videoSlotsSpin->setValue(4);
            videoBudgetSpin->setValue(256);
            syncVideoCheck->setChecked(false);
            noExportPreviewCheck->setChecked(false);
        } else if (tab == 6) { // Debug
            drawPuppetModelsCheck->setChecked(true);
            drawPuppetBonesCheck->setChecked(false);
            drawPuppetBboxCheck->setChecked(false);
            drawPuppetWireCheck->setChecked(false);
            drawViewTargetCheck->setChecked(false);
            drawParticleBboxCheck->setChecked(false);
            setComboByData(fullbrightCombo, 0, 0);
            rootOriginCheck->setChecked(true);
            noRescaleCheck->setChecked(false);
            threadsSpin->setValue(0);
            threadedGameCheck->setChecked(false);
            keepGameSimCheck->setChecked(false);
            skipHiddenPresentCheck->setChecked(true);
            syncReadbackCheck->setChecked(false);
            singleSampleCheck->setChecked(false);
            serialPrepCheck->setChecked(false);
            prepBatchSpin->setValue(0);
            serialPosesCheck->setChecked(false);
            uncachedOpsCheck->setChecked(false);
            separateWorldCheck->setChecked(false);
            keepGameViewCheck->setChecked(false);
            allowGameShadersCheck->setChecked(false);
            allowGamePluginsCheck->setChecked(false);
        }
        loading = false;
        dirtyFields = true;
        updateDirtyState();
    }

    void triggerRestart() {
        if (isDirty()) {
            auto ans = QMessageBox::question(this, tr("Restart SFM"),
                tr("Apply pending option changes before restarting?"),
                QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel, QMessageBox::Yes);
            if (ans == QMessageBox::Cancel) return;
            if (ans == QMessageBox::Yes) applyChanges();
            else revertChanges();
        }
        if (host.beforeRestart && !host.beforeRestart()) return;
        const QPair<QString, int> info = host.sessionInfo ? host.sessionInfo() : qMakePair(QString(), 0);
        if (OptionsStore::requestRestartSfm(this, info.first, info.second)) {
            if (editorFrame) editorFrame->close();
        }
    }
};
