    if(op=="bookmarkCreate" || op=="bookmarkActivate"){
        auto it=markTracks.find(arg(0));
        if(it==markTracks.end() || scriptRemoved.contains(arg(0)))
            return fail("Expected the movie or a shot with a bookmark track");
        auto &track=it.value();
        auto next=track.list;
        const bool create=op=="bookmarkCreate";
        if(create){
            auto name=arg(1);
            if(name.contains(QChar(0)))return fail("Embedded null character in bookmark set name");
            if(next.sets.size()>=4096)return fail("Too many bookmark sets on this clip");
            // CDmeFilmClip::CreateBookmarkSet appends without changing the active index.
            next.sets.append({QUuid::createUuid().toRfc4122(),name,{}});
        }else{
            bool ok=false;
            next.active=args.value(1).toInt(&ok);
            if(!ok)return fail("Expected an integer bookmark set index");
            if(next.active==track.list.active)return {};
        }
        // Match the bounds accepted on reload by loadBookmarks.
        if(next.active< -1 || next.active>=next.sets.size())
            return fail("Bookmark set index is outside this clip's bookmark sets");
        if(!scriptMacro){window->history.beginMacro(QObject::tr("Execute Script"));scriptMacro=true;}
        window->history.push(new MarkEdit(&track,next,create?QObject::tr("Create Bookmark Set"):QObject::tr("Set Active Bookmark Set")));
        window->timeline->update();
        if(!create)return {};
        if(!QtScriptValue(s.film,-1,next.sets.last().id.constData(),nullptr,-1,v))
            return fail("Could not resolve the new bookmark set");
        return scriptValue(v);
    }
