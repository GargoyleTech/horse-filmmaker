    QString makePhonemeGroup(UserPresets::Group &g,const FaceLibrary &lib){
        // Use the same standard phoneme table as PerformAddPhonemeGroup.
        if(!UserPresets::validName(g.name))return tr("Enter a valid preset group name.");
        if(!g.poses.isEmpty())return tr("Choose a new group for the phoneme presets.");
        if(lib.model<0 || lib.shot!=s.shotId)return tr("Select an editable character in the current shot.");

        QVector<UserPresets::Pose> poses;
        QtStandardPhonemes(&poses,[](void *context,const char *raw){
            auto name=utf(raw);
            UserPresets::Pose pose;
            pose.name="p_"+(name=="<sil>"?QStringLiteral("silence"):name);
            static_cast<QVector<UserPresets::Pose>*>(context)->append(pose);
        });
        if(poses.isEmpty())return tr("No standard phonemes are available.");
        g.poses=std::move(poses);
        return {};
    }
