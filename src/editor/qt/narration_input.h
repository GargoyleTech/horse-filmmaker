#pragma once
#include <memory>

// Poll WinMM from the editor thread. The driver owns only the prepared
// blocks, never pcm or a pointer to a Qt widget. A block lasts 40 ms.
class NarrationInput {
    static constexpr int blocks=100,maxRate=48000,limit=119*1024*1024;
    struct Block {
        WAVEHDR header={};
        qint16 samples[maxRate/25];
    };
    std::unique_ptr<Block[]> ring;
    HWAVEIN input=nullptr;
    int head=0,queued=0,prepared=0;
    bool recording=false;
    static QString message(MMRESULT code){
        if(!code)return {};
        wchar_t text[MAXERRORLENGTH]={};
        if(!waveInGetErrorTextW(code,text,MAXERRORLENGTH) && text[0])
            return QObject::tr("Audio input: %1").arg(QString::fromWCharArray(text));
        return QObject::tr("Audio input error %1.").arg(code);
    }
    bool done(int index)const{
        const volatile WAVEHDR &header=ring[index].header;
        return (header.dwFlags&WHDR_DONE)!=0;
    }
    MMRESULT enqueue(WAVEHDR &h){
        h.dwBytesRecorded=0;
        auto rc=waveInAddBuffer(input,&h,sizeof h);
        if(!rc)++queued;
        return rc;
    }
    QString collect(bool requeue){
        int high=0;
        // Read in submission order even when the ring wraps. Never spin
        // indefinitely if a disconnected device returns empty buffers.
        for(int count=queued;count && done(head);--count){
            auto &block=ring[head];
            auto &h=block.header;
            head=(head+1)%blocks;
            --queued;
            auto n=h.dwBytesRecorded;
            if(n>sizeof block.samples || n>h.dwBufferLength || (n&1) || (!n && requeue))
                return QObject::tr("The microphone returned an invalid audio buffer.");
            if(n){
                if(int(n)>limit-pcm.size())return QObject::tr("The narration recording reached its size limit.");
                if(pcm.capacity()<pcm.size()+int(n))
                    pcm.reserve(qMin(limit,pcm.size()+4*1024*1024));
                pcm.append(h.lpData,int(n));
                for(int i=0;i<int(n/2);++i)high=qMax(high,qAbs(int(block.samples[i])));
                peak=high/32768.f;
            }
            if(requeue)if(auto rc=enqueue(h))return message(rc);
        }
        return {};
    }
    bool starved()const{
        return recording && queued==blocks && done((head+blocks-1)%blocks);
    }
    QString finish(QString error){
        if(!input)return error;
        auto check=[&](MMRESULT code){if(code && error.isEmpty())error=message(code);};
        if(starved() && error.isEmpty())
            error=QObject::tr("Microphone buffers filled while the editor was busy. Recording stopped to avoid a timing gap.");
        if(recording)check(waveInStop(input));
        check(waveInReset(input));
        if(recording){
            // Stop returns the partially filled block. Reset returns the
            // remaining (usually empty) queued blocks.
            auto tail=collect(false);
            if(error.isEmpty())error=tail;
        }
        recording=false;
        for(int i=0;i<prepared;++i)
            check(waveInUnprepareHeader(input,&ring[i].header,sizeof(WAVEHDR)));
        auto closed=waveInClose(input);
        check(closed);
        if(closed==WAVERR_STILLPLAYING){
            // A broken driver may still hold the memory after a failed
            // reset. Retain it for a later stop attempt.
            return error;
        }
        input=nullptr;
        ring.reset();
        head=queued=prepared=0;
        return error;
    }
public:
    QByteArray pcm;
    int rate=44100;
    float peak=0;
    NarrationInput()=default;
    NarrationInput(const NarrationInput&)=delete;
    NarrationInput &operator=(const NarrationInput&)=delete;
    ~NarrationInput(){
        stop();
        if(input)ring.release(); // never free blocks still owned by the driver
    }
    static QStringList devices(){
        QStringList names;
        names<<QObject::tr("Default recording device");
        UINT count=waveInGetNumDevs();
        for(UINT i=0;i<count;++i){
            WAVEINCAPSW info={};
            if(!waveInGetDevCapsW(i,&info,sizeof info) && info.szPname[0])
                names<<QString::fromWCharArray(info.szPname);
            else names<<QObject::tr("Recording device %1").arg(i+1);
        }
        return names;
    }
    QString start(int index){
        if(input)return QObject::tr("Audio input is already open.");
        pcm.clear();peak=0;
        if(index<0 || (index && UINT(index-1)>=waveInGetNumDevs()))
            return QObject::tr("The selected recording device is unavailable.");
        const UINT device=index?UINT(index-1):WAVE_MAPPER;
        MMRESULT rc=WAVERR_BADFORMAT;
        for(int hz:{44100,48000,22050,16000,11025,8000}){
            WAVEFORMATEX fmt={WAVE_FORMAT_PCM,1,DWORD(hz),DWORD(hz*2),2,16,0};
            HWAVEIN handle=nullptr;
            rc=waveInOpen(&handle,device,&fmt,0,0,CALLBACK_NULL);
            if(!rc){input=handle;rate=hz;break;}
            if(rc!=WAVERR_BADFORMAT)return message(rc);
        }
        if(rc)return message(rc);
        ring.reset(new Block[blocks]);
        for(int i=0;i<blocks;++i){
            auto &h=ring[i].header;
            h.lpData=reinterpret_cast<LPSTR>(ring[i].samples);
            h.dwBufferLength=2*(rate/25);
            if((rc=waveInPrepareHeader(input,&h,sizeof h)))return finish(message(rc));
            ++prepared;
            if((rc=enqueue(h)))return finish(message(rc));
        }
        if((rc=waveInStart(input)))return finish(message(rc));
        recording=true;
        return {};
    }
    QString poll(){
        if(!recording)return {};
        if(starved())return stop();
        auto error=collect(true);
        return error.isEmpty()?error:finish(error);
    }
    QString stop(){return finish({});}
};
