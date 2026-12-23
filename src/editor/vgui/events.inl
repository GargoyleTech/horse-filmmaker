// The recovered Win32 event loop treated a clip pointer as an int.
// Use each document event's native argument and the corresponding listener slot.
namespace {
struct TimeListener { virtual void changed(DmeTime_t time, int reason) = 0; };
struct RateListener { virtual void changed(DmeFramerate_t rate) = 0; };
struct PlayListener { virtual void changed() = 0; };
template<class T> struct StartEndListener {
    virtual void started(T arg) = 0;
    virtual void ended(T arg) = 0;
};
}
void CIFMTool::NotifyTimeChanged(DmeTime_t time, int reason)
{
    FOR_EACH_VEC(m_SFMListeners370, i)
        static_cast<TimeListener *>(m_SFMListeners370[i])->changed(time, reason);
}
void CIFMTool::FireListeners398_2befd0(DmeFramerate_t rate)
{
    FOR_EACH_VEC(m_SFMListeners398, i)
        static_cast<RateListener *>(m_SFMListeners398[i])->changed(rate);
}
void CIFMTool::FireListeners3c0_2bf060()
{
    FOR_EACH_VEC(m_SFMListeners3c0, i)
        static_cast<PlayListener *>(m_SFMListeners3c0[i])->changed();
}
void CIFMTool::FireListeners384_1_2bef90(DmeTime_t time)
{
    FOR_EACH_VEC(m_SFMListeners384, i)
        static_cast<StartEndListener<DmeTime_t> *>(m_SFMListeners384[i])->ended(time);
}
void CIFMTool::FireListeners3d4_0_2bf090(CDmeFilmClip *clip)
{
    FOR_EACH_VEC(m_SFMListeners3d4, i)
        static_cast<StartEndListener<CDmeFilmClip *> *>(m_SFMListeners3d4[i])->started(clip);
}
void CIFMTool::FireListeners3d4_1_2bf0d0(CDmeFilmClip *clip)
{
    FOR_EACH_VEC(m_SFMListeners3d4, i)
        static_cast<StartEndListener<CDmeFilmClip *> *>(m_SFMListeners3d4[i])->ended(clip);
}

RecordingState_t CIFMTool::GetSessionRecordingState()
{
    const CDmeTimeSelection *selection = GetTimeSelection();
    return selection ? selection->GetRecordingState() : AS_OFF;
}
