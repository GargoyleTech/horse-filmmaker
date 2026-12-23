#pragma once

struct OptionsRuntime {
    // Mouse & Viewport
    bool invertPitch = false;
    bool invertYaw = false;
    bool invertWheelFov = false;
    float rotateSnapDegrees = 15.f;

    // Audio
    float monitorVolume = 1.f;
    QString outputDevice;

    // Editor
    int interfaceScale = 100;
    bool autoHideEngine = true;
    bool autoLoadShotMaps = true;
    QString stylesheetPreset = QStringLiteral("default");
    int autosaveMinutes = 5;
    int autosaveRetention = 3;
    int bookmarkRadius = 6;
    bool skipStartupWizard = false;
    bool disableStartupScripts = false;

    // Performance (live / next-export)
    int exportTargetMb = -1;
    int imageWorkers = 0; // 0 = auto
    int imageBudgetMb = 512;
    bool syncImages = false;
    int videoSlots = 4;
    int videoBudgetMb = 256;
    bool syncVideo = false;
    bool noExportPreview = false;
};

inline OptionsRuntime gOptions;

namespace OptionsStore {

static QString path() {
    const QString folder = qEnvironmentVariable("SFM_QT_HDR_JOB");
    return folder.isEmpty() ? QStringLiteral("../sfm-options.ini") : folder + QStringLiteral("/options.ini");
}

static QSettings open() {
    return QSettings(path(), QSettings::IniFormat);
}

static QStringList cliArgs() {
    QStringList out;
    int count = 0;
    if (auto argv = CommandLineToArgvW(GetCommandLineW(), &count)) {
        for (int i = 1; i < count; ++i)
            out << QString::fromWCharArray(argv[i]);
        LocalFree(argv);
    }
    return out;
}

static bool cliHasFlag(const QString &flag) {
    for (const auto &arg : cliArgs())
        if (!arg.compare(flag, Qt::CaseInsensitive))
            return true;
    return false;
}

static bool cliHasParm(const QString &parm, QString *value = nullptr) {
    const auto args = cliArgs();
    for (int i = 0; i < args.size(); ++i) {
        if (args[i].compare(parm, Qt::CaseInsensitive))
            continue;
        if (value) {
            if (i + 1 < args.size()) *value = args[i + 1];
            else value->clear();
        }
        return true;
    }
    return false;
}

static int sanitizeScale(int percent) {
    return (percent == 125 || percent == 150 || percent == 175 || percent == 200) ? percent : 100;
}

static QString sanitizeStylesheet(const QString &preset) {
    const QString low = preset.trimmed().toLower();
    if (low == "valve" || low == "small" || low == "none") return low;
    return QStringLiteral("default");
}

static void migrateFromLegacyOptionsIfNeeded() {
    if (!qEnvironmentVariable("SFM_QT_HDR_JOB").isEmpty())
        return;
    const QString modernPath = QStringLiteral("../sfm-options.ini");
    const QString legacyPath = QStringLiteral("../qt-options.ini");
    if (!QFileInfo::exists(modernPath) && QFileInfo::exists(legacyPath)) {
        QFile::copy(legacyPath, modernPath);
    }
}

static void migrateFromLayoutIfNeeded() {
    migrateFromLegacyOptionsIfNeeded();
    QSettings opts = open();
    if (opts.value("General/MigratedFromLayout", false).toBool())
        return;
    QSettings layout(QStringLiteral("../qt-layout.ini"), QSettings::IniFormat);
    auto copyIfPresent = [&](const char *oldKey, const char *newKey) {
        if (!opts.contains(newKey) && layout.contains(oldKey))
            opts.setValue(newKey, layout.value(oldKey));
    };
    copyIfPresent("interfaceScale", "Editor/InterfaceScale");
    copyIfPresent("AutosaveMinutes", "Editor/AutosaveMinutes");
    copyIfPresent("GraphEditor/AutoFlatten", "GraphEditor/AutoFlatten");
    copyIfPresent("AutoHideEngineWindow", "Editor/AutoHideEngineWindow");
    copyIfPresent("Narration/Input", "Audio/DefaultMicrophone");
    copyIfPresent("NewSessionWizard/Directory", "Editor/DefaultSessionDir");
    copyIfPresent("NewSessionWizard/FrameRate", "Editor/DefaultFrameRate");
    opts.setValue("General/MigratedFromLayout", true);
    opts.sync();
}

static void loadRuntimeFromDisk() {
    QSettings opts = open();
    gOptions.invertPitch = opts.value("Mouse/InvertPitch", false).toBool();
    gOptions.invertYaw = opts.value("Mouse/InvertYaw", false).toBool();
    gOptions.invertWheelFov = opts.value("Mouse/InvertWheelFov", false).toBool();
    gOptions.rotateSnapDegrees = float(qBound(1.0, opts.value("Mouse/RotateSnapDegrees", 15.0).toDouble(), 90.0));

    gOptions.monitorVolume = float(qBound(0.0, opts.value("Audio/MonitorVolume", 1.0).toDouble(), 1.0));
    gOptions.outputDevice = opts.value("Audio/OutputDevice", QString()).toString();

    gOptions.interfaceScale = sanitizeScale(opts.value("Editor/InterfaceScale", 100).toInt());
    gOptions.autoHideEngine = opts.value("Editor/AutoHideEngineWindow", true).toBool();
    gOptions.autoLoadShotMaps = opts.value("Editor/AutoLoadShotMaps", true).toBool();
    gOptions.stylesheetPreset = sanitizeStylesheet(opts.value("Editor/StylesheetPreset", QStringLiteral("default")).toString());
    gOptions.autosaveMinutes = opts.value("Editor/AutosaveMinutes", 5).toInt();
    gOptions.autosaveRetention = qBound(1, opts.value("Editor/AutosaveRetention", 3).toInt(), 50);

    int radius = qBound(1, opts.value("Editor/BookmarkRadius", 6).toInt(), 24);
    QString cliRadius;
    if (cliHasParm("-sfm_bookmark_radius", &cliRadius)) {
        bool ok = false;
        const int parsed = cliRadius.toInt(&ok);
        if (ok && parsed >= 1 && parsed <= 24) radius = parsed;
    }
    gOptions.bookmarkRadius = radius;
    gOptions.skipStartupWizard = opts.value("Editor/SkipStartupWizard", false).toBool();
    gOptions.disableStartupScripts = opts.value("Editor/DisableStartupScripts", false).toBool();

    gOptions.exportTargetMb = qBound(-1, opts.value("Performance/ExportTargetMb", -1).toInt(), 65536);
    gOptions.imageWorkers = qBound(0, opts.value("Performance/ImageWorkers", 0).toInt(), 32);
    gOptions.imageBudgetMb = qBound(1, opts.value("Performance/ImageBudgetMb", 512).toInt(), 16384);
    gOptions.syncImages = opts.value("Performance/SyncImages", false).toBool();
    gOptions.videoSlots = qBound(2, opts.value("Performance/VideoSlots", 4).toInt(), 8);
    gOptions.videoBudgetMb = qBound(32, opts.value("Performance/VideoBudgetMb", 256).toInt(), 4096);
    gOptions.syncVideo = opts.value("Performance/SyncVideo", false).toBool();
    gOptions.noExportPreview = opts.value("Performance/NoExportPreview", false).toBool();
}

static bool hasExplicitUserParm(const QString &parm) {
    return cliHasParm(parm);
}

static const char *const persistedConVars[] = {
    "sfm_movespeed",
    "sfm_rotatespeed",
    "sfm_orbitspeed",
    "sfm_panspeed",
    "sfm_txformsensitivity",
    "sfm_bone_display_right_color",
    "sfm_bone_display_left_color",
    "sfm_bone_display_center_color",
    "sfm_bone_display_misc_color",
    "sfm_bone_display_highlight_color",
    "sfm_bone_display_selection_color",
    "sfm_bone_display_radius",
    "sfm_bone_display_solid",
    "sfm_drawstereofrustrum",
    "sfm_showplotpointtriangle",
    "volume",
    "snd_musicvolume",
    "snd_mixahead",
    "snd_mix_async",
    "fps_max",
    "mat_picmip",
    "mat_forceaniso",
    "mat_antialias",
    "r_rootlod",
    "sfm_volumetric_cut_fix",
    "sfm_preloadmodels",
    "r_threaded_shadow_clip",
    "sfm_userootbonefororigin",
    "sfm_norescale"
};

static void applyStartupConVars() {
    static bool applied = false;
    if (applied) return;
    applied = true;

    QtSetExportTargetMbOverride(gOptions.exportTargetMb);

    QSettings opts = open();
    bool matChanged = false;
    for (const char *name : persistedConVars) {
        const QString key = QStringLiteral("ConVars/") + QLatin1String(name);
        if (!opts.contains(key)) continue;
        // Never overwrite an explicit user +fps_max or -sfm_async_mix/-sfm_serial_shadow_clip startup intent
        if (!qstrcmp(name, "fps_max") && cliHasParm("+fps_max")) continue;
        if (!qstrcmp(name, "snd_mix_async") && cliHasFlag("-sfm_async_mix")) continue;
        if (!qstrcmp(name, "r_threaded_shadow_clip") && cliHasFlag("-sfm_serial_shadow_clip")) continue;
        const QByteArray value = opts.value(key).toString().toUtf8();
        if (QtSetConVarString(name, value.constData())) {
            if (!qstrcmp(name, "mat_picmip") || !qstrcmp(name, "mat_forceaniso") || !qstrcmp(name, "mat_antialias"))
                matChanged = true;
        }
    }
    if (matChanged)
        QtApplyMaterialConVars();
}

static QString psQuote(QString text) {
    return QLatin1Char('\'') + text.replace(QLatin1Char('\''), QStringLiteral("''")) + QLatin1Char('\'');
}

static bool requestRestartSfm(QWidget *parent, const QString &sessionFile, int currentFrame) {
    const auto raw = cliArgs();
    static const QSet<QString> valueFlags = {
        QStringLiteral("-sfm_shadowmapres"),
        QStringLiteral("+mat_hdr_level"),
        QStringLiteral("-sfm_light_slope"),
        QStringLiteral("-sfm_light_depth"),
        QStringLiteral("-threads"),
        QStringLiteral("-sfm_prep_batch"),
        QStringLiteral("-sfm_bookmark_radius"),
        QStringLiteral("+fps_max"),
        QStringLiteral("-sfm_loadsession"),
        QStringLiteral("-sfm_frame")
    };
    static const QSet<QString> boolFlags = {
        QStringLiteral("-sfm_fast_ao"),
        QStringLiteral("-sfm_progressive_ao"),
        QStringLiteral("-sfm_single_pass_volumetrics"),
        QStringLiteral("-sfm_half_hdr"),
        QStringLiteral("-sfm_cpu_resolve"),
        QStringLiteral("-sfm_threaded_game"),
        QStringLiteral("-sfm_keep_game_sim"),
        QStringLiteral("-sfm_skip_hidden_present"),
        QStringLiteral("-sfm_sync_readback"),
        QStringLiteral("-sfm_single_sample"),
        QStringLiteral("-sfm_serial_prep"),
        QStringLiteral("-sfm_serial_poses"),
        QStringLiteral("-sfm_uncached_operators"),
        QStringLiteral("-sfm_separate_world_lists"),
        QStringLiteral("-sfm_keep_game_view"),
        QStringLiteral("-sfm_allow_game_shaders"),
        QStringLiteral("-sfm_allow_game_plugins"),
        QStringLiteral("-nostartwizard"),
        QStringLiteral("-qtstylesheet"),
        QStringLiteral("-sfm_home")
    };

    QStringList args;
    for (int i = 0; i < raw.size(); ++i) {
        const QString low = raw[i].toLower();
        if (valueFlags.contains(low)) {
            if (i + 1 < raw.size()) ++i;
            continue;
        }
        if (boolFlags.contains(low)) continue;
        args << raw[i];
    }

    QSettings opts = open();
    const int hdrLevel = opts.value("Launch/HdrLevel", 3).toInt() == 2 ? 2 : 3;
    args << QStringLiteral("+mat_hdr_level") << QString::number(hdrLevel);

    const int fpsMax = qBound(0, opts.value("Launch/FpsMax", 120).toInt(), 1000);
    args << QStringLiteral("+fps_max") << QString::number(fpsMax);

    const int shadowRes = opts.value("Launch/ShadowMapRes", 0).toInt();
    if (shadowRes > 0)
        args << QStringLiteral("-sfm_shadowmapres") << QString::number(shadowRes);

    const QString aoMode = opts.value("Launch/AoMode", QStringLiteral("horizon")).toString().toLower();
    if (aoMode == "fast") args << QStringLiteral("-sfm_fast_ao");
    else if (aoMode == "progressive") args << QStringLiteral("-sfm_progressive_ao");

    if (opts.value("Launch/SinglePassVolumetrics", false).toBool()) args << QStringLiteral("-sfm_single_pass_volumetrics");
    if (opts.value("Launch/HalfHdr", false).toBool()) args << QStringLiteral("-sfm_half_hdr");
    if (opts.value("Launch/CpuResolve", false).toBool()) args << QStringLiteral("-sfm_cpu_resolve");
    if (opts.value("Launch/OverrideLightSlope", false).toBool())
        args << QStringLiteral("-sfm_light_slope") << QString::number(opts.value("Launch/LightSlope", 0.0).toDouble(), 'g', 6);
    if (opts.value("Launch/OverrideLightDepth", false).toBool())
        args << QStringLiteral("-sfm_light_depth") << QString::number(opts.value("Launch/LightDepth", 0.0).toDouble(), 'g', 6);

    const int threads = opts.value("Launch/Threads", 0).toInt();
    if (threads >= 1 && threads <= 32)
        args << QStringLiteral("-threads") << QString::number(threads);

    if (opts.value("Launch/ThreadedGame", false).toBool()) args << QStringLiteral("-sfm_threaded_game");
    if (opts.value("Launch/KeepGameSim", false).toBool()) args << QStringLiteral("-sfm_keep_game_sim");
    if (opts.value("Launch/SkipHiddenPresent", true).toBool()) args << QStringLiteral("-sfm_skip_hidden_present");
    if (opts.value("Launch/SyncReadback", false).toBool()) args << QStringLiteral("-sfm_sync_readback");
    if (opts.value("Launch/SingleSample", false).toBool()) args << QStringLiteral("-sfm_single_sample");
    if (opts.value("Launch/SerialPrep", false).toBool()) args << QStringLiteral("-sfm_serial_prep");
    const int prepBatch = opts.value("Launch/PrepBatch", 0).toInt();
    if (prepBatch >= 32) args << QStringLiteral("-sfm_prep_batch") << QString::number(prepBatch);
    if (opts.value("Launch/SerialPoses", false).toBool()) args << QStringLiteral("-sfm_serial_poses");
    if (opts.value("Launch/UncachedOperators", false).toBool()) args << QStringLiteral("-sfm_uncached_operators");
    if (opts.value("Launch/SeparateWorldLists", false).toBool()) args << QStringLiteral("-sfm_separate_world_lists");
    if (opts.value("Launch/KeepGameView", false).toBool()) args << QStringLiteral("-sfm_keep_game_view");
    if (opts.value("Launch/AllowGameShaders", false).toBool()) args << QStringLiteral("-sfm_allow_game_shaders");
    if (opts.value("Launch/AllowGamePlugins", false).toBool()) args << QStringLiteral("-sfm_allow_game_plugins");

    if (opts.value("Editor/SkipStartupWizard", false).toBool()) args << QStringLiteral("-nostartwizard");
    if (sanitizeStylesheet(opts.value("Editor/StylesheetPreset", QStringLiteral("default")).toString()) == QLatin1String("valve"))
        args << QStringLiteral("-qtstylesheet");
    const int radius = qBound(1, opts.value("Editor/BookmarkRadius", 6).toInt(), 24);
    args << QStringLiteral("-sfm_bookmark_radius") << QString::number(radius);

    if (sessionFile.isEmpty()) {
        args << QStringLiteral("-sfm_home");
    } else {
        args << QStringLiteral("-sfm_loadsession") << QDir::toNativeSeparators(sessionFile)
             << QStringLiteral("-sfm_frame") << QString::number(qMax(0, currentFrame));
    }

    const int scale = sanitizeScale(opts.value("Editor/InterfaceScale", 100).toInt());
    const QString exe = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
    const QString cwd = QDir::toNativeSeparators(QDir::currentPath());
    const qint64 pid = QCoreApplication::applicationPid();

    QStringList psArgs;
    for (const auto &a : args) psArgs << psQuote(a);

    QString script;
    script += QStringLiteral("Wait-Process -Id %1 -ErrorAction SilentlyContinue; ").arg(pid);
    if (scale == 100) script += QStringLiteral("Remove-Item Env:QT_SCALE_FACTOR -ErrorAction SilentlyContinue; ");
    else script += QStringLiteral("$env:QT_SCALE_FACTOR='%1'; ").arg(QString::number(scale / 100.0));
    script += QStringLiteral("Start-Process -FilePath %1 -WorkingDirectory %2").arg(psQuote(exe), psQuote(cwd));
    if (!psArgs.isEmpty())
        script += QStringLiteral(" -ArgumentList @(%1)").arg(psArgs.join(QStringLiteral(",")));

    const QByteArray utf16(reinterpret_cast<const char *>(script.utf16()), script.size() * 2);
    const QString encoded = QString::fromLatin1(utf16.toBase64());
    if (!QProcess::startDetached(QStringLiteral("powershell.exe"),
                                 {QStringLiteral("-NoProfile"), QStringLiteral("-WindowStyle"),
                                  QStringLiteral("Hidden"), QStringLiteral("-EncodedCommand"), encoded},
                                 cwd)) {
        QMessageBox::warning(parent, QObject::tr("Restart SFM"),
            QObject::tr("Could not launch the restart helper. Please close and reopen SFM manually."));
        return false;
    }
    return true;
}

} // namespace OptionsStore
