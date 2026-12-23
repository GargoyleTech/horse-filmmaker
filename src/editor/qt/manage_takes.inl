namespace SessionFile {
namespace ManageTakes {
static int filmId(const dmx::Document &src, const QString &shot) {
    for (int i = 1; i < int(src.nodes.size()); ++i)
        if (src[i].type == "DmeFilmClip" && clipGuid(src[i].guid.data()) == shot)
            return i;
    return -1;
}

static bool sceneNode(dmx::View type) {
    return FrustumDelete::isDag(type) || type == "DmeSpotLight" || type == "DmeSkinnerJoint" ||
           type == "DmeSkinner" || type == "DmeProceduralBone" || type == "DmeMatSysRoot";
}

static int matchingGroup(const dmx::Document &src, int film, int child, const QSet<int> &removed) {
    const auto &groups = src[film].refs("trackGroups");
    for (auto it = groups.rbegin(); it != groups.rend(); ++it)
        if (*it > 0 && !removed.contains(*it) && src[*it].type == "DmeTrackGroup" &&
            src[*it].name == src[child].name)
            return *it;
    return -1;
}

static bool uniqueScenePlacement(const dmx::Document &src, int scene) {
    int placements = 0;
    for (const auto &node : src.nodes) {
        if (node.type == "DmeFilmClip" && node.ref("scene") == scene)
            ++placements;
        if (sceneNode(node.type)) {
            const auto &children = node.refs("children");
            placements += int(std::count(children.begin(), children.end(), scene));
        }
    }
    return placements == 1;
}

static bool clipType(dmx::View type) {
    return type == "DmeFilmClip" || type == "DmeChannelsClip" || type == "DmeSoundClip" ||
           type == "DmeFXClip" || type == "DmeMaterialOverlayFXClip";
}
}

static QList<QPair<QString,QString>> shotTakes(const QByteArray &before, const QString &shot) {
    const dmx::Document src(dmx::Bytes(before.begin(), before.end()));
    QList<QPair<QString,QString>> takes;
    const int film = ManageTakes::filmId(src, shot);
    const int scene = film > 0 ? src[film].ref("scene") : -1;
    if (scene <= 0 || !ManageTakes::sceneNode(src[scene].type))
        return takes;

    for (int child : src[scene].refs("children")) {
        if (child <= 0 || !ManageTakes::sceneNode(src[child].type) ||
            ManageTakes::matchingGroup(src, film, child, {}) < 0)
            continue;
        const auto name = src[child].name;
        takes.append(qMakePair(clipGuid(src[child].guid.data()), QString::fromUtf8(name.data(), int(name.size()))));
    }
    return takes;
}

static QByteArray deleteTakes(const QByteArray &before, const QString &shot,
                              const QStringList &chosen, QStringList &removed) {
    removed.clear();
    if (chosen.isEmpty())
        return before;
    const dmx::Document src(dmx::Bytes(before.begin(), before.end()));
    if (auto overrides = src[0].find(overlayName))
        if (overrides->kind != 6 || !src.binary(*overrides).empty())
            throw std::runtime_error("Cannot update the session's shot settings.");

    const int film = ManageTakes::filmId(src, shot);
    const int scene = film > 0 ? src[film].ref("scene") : -1;
    if (scene <= 0 || !ManageTakes::sceneNode(src[scene].type))
        throw std::runtime_error("Could not locate the selected shot's scene.");
    if (!ManageTakes::uniqueScenePlacement(src, scene))
        throw std::runtime_error("Cannot delete takes from a shared scene.");

    const auto children = src[scene].find("children");
    const auto groups = src[film].find("trackGroups");
    if (!children || !groups || children->kind != 15 || groups->kind != 15)
        throw std::runtime_error("The shot's take lists are missing or invalid.");

    QSet<QString> pending(chosen.cbegin(), chosen.cend());
    QSet<int> dropChildren, dropGroups;
    for (int child : children->refs) {
        if (child <= 0 || !ManageTakes::sceneNode(src[child].type) ||
            !pending.remove(clipGuid(src[child].guid.data())))
            continue;
        // The document removes the last matching group, once per selected child.
        const int group = ManageTakes::matchingGroup(src, film, child, dropGroups);
        if (group >= 0 && std::count(groups->refs.begin(), groups->refs.end(), group) != 1)
            throw std::runtime_error("The shot contains a repeated take track group.");
        dropChildren.insert(child);
        if (group >= 0)
            dropGroups.insert(group);
        else if (ManageTakes::matchingGroup(src, film, child, {}) < 0)
            throw std::runtime_error("A selected take no longer has a matching track group.");
    }
    if (!pending.isEmpty())
        throw std::runtime_error("A selected take is no longer part of this shot.");

    FrustumDelete::Cuts cuts(before);
    cuts.remove(*children, dropChildren);
    cuts.remove(*groups, dropGroups);
    const auto erased = FrustumDelete::detachedGraph(src, cuts);

    // Clips retained by a bin can still lose their only timeline placement.
    QSet<int> detachedClips, survivingClips;
    for (int i = 1; i < int(src.nodes.size()); ++i) {
        if (src[i].type != "DmeTrack")
            continue;
        auto &clips = erased.contains(i) ? detachedClips : survivingClips;
        for (int child : src[i].refs("children"))
            if (child > 0 && ManageTakes::clipType(src[child].type))
                clips.insert(child);
    }
    QStringList removedIds;
    for (int i = 1; i < int(src.nodes.size()); ++i) {
        if ((erased.contains(i) && (ManageTakes::sceneNode(src[i].type) || ManageTakes::clipType(src[i].type))) ||
            (detachedClips.contains(i) && !survivingClips.contains(i)))
            removedIds.append(clipGuid(src[i].guid.data()));
    }

    QByteArray next = cuts.apply();
    if (!erased.isEmpty()) {
        const dmx::Document changed(dmx::Bytes(next.begin(), next.end()));
        DmxWriter compact;
        compact.import(changed, next);
        compact.eraseElements(changed, erased);
        next = compact.encode();
    }
    removed = std::move(removedIds);
    return next;
}
}
