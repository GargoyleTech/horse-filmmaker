#include "movieobjects/dmebookmark.h"

// Session bookmarks use movie time. A shot set follows that shot's source
// time through a move, trim, roll, slip or scale.
static int MarkTime(const QtMarkHost &h,int tick,bool inverse){
    auto film=static_cast<CDmeFilmClip*>(h.film),clip=static_cast<CDmeFilmClip*>(h.clip);
    if(!inverse){
        auto t=film->ToChildMediaTime(film->GetStartTime()+DmeTime_t(tick),false);
        return (clip==film?t:clip->ToChildMediaTime(t,false)).GetTenthsOfMS();
    }
    auto t=clip==film?DmeTime_t(tick):clip->FromChildMediaTime(DmeTime_t(tick),false);
    return (film->FromChildMediaTime(t,false)-film->GetStartTime()).GetTenthsOfMS();
}
template<class T> static T *MarkElement(CDmeFilmClip *owner,const unsigned char *guid,const char *name){
    DmObjectId_t id;memcpy(&id,guid,sizeof(id));
    auto handle=g_pDataModel->FindElement(id);
    auto element=GetElement<CDmElement>(handle);
    if(element)return element->GetFileId()==owner->GetFileId()?CastElement<T>(element):nullptr;
    return CreateElement<T>(name,owner->GetFileId(),&id);
}
static void WriteBookmarks(void *ptr,int active,int count,const QtMarkSet *sets){
    CDisableUndoScopeGuard guard;
    auto owner=static_cast<CDmeFilmClip*>(ptr);
    auto &array=owner->GetBookmarkSets();
    array.RemoveAll();
    for(int i=0;i<count;++i){
        const auto &src=sets[i];
        auto set=MarkElement<CDmeBookmarkSet>(owner,src.guid,src.name);if(!set)continue;
        array.AddToTail(set);set->SetName(src.name);
        auto &book=set->GetBookmarks();book.RemoveAll();
        for(int j=0;j<src.count;++j){
            auto &v=src.marks[j];
            auto mark=MarkElement<CDmeBookmark>(owner,v.guid,v.name);if(!mark)continue;
            mark->SetName(v.name);mark->SetNote(v.note);mark->SetTime(DmeTime_t(v.time));mark->SetDuration(DmeTime_t(v.duration));
            book.AddToTail(mark);
        }
    }
    owner->SetActiveBookmarkSetIndex(active);
}
static void ReadBookmarks(CDmeFilmClip *film,CDmeFilmClip *clip){
    if(!clip)return;
    const auto &sets=clip->GetBookmarkSets();
    std::vector<QtMarkSet> refs(sets.Count());
    std::vector<std::vector<QtMark>> storage(sets.Count());
    for(int i=0;i<sets.Count();++i){
        auto set=sets[i];if(!set)return;
        auto &r=refs[i];memcpy(r.guid,&set->GetId(),16);r.name=set->GetName();
        auto &items=set->GetBookmarks();
        for(int j=0;j<items.Count();++j){
            auto b=items[j];if(!b)return;
            QtMark m;memcpy(m.guid,&b->GetId(),16);m.note=b->GetNote();m.name=b->GetName();
            m.time=b->GetTime().GetTenthsOfMS();m.duration=b->GetDuration().GetTenthsOfMS();storage[i].push_back(m);
        }
        r.count=items.Count();r.marks=storage[i].data();
    }
    QtBookmarks({film,clip,MarkTime,WriteBookmarks},&clip->GetId(),clip->GetActiveBookmarkSetIndex(),sets.Count(),refs.data());
}
