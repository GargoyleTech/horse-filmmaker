// Bounded async Win32 pipe + worker thread for streaming raw frames to FFmpeg
// without QProcess pipe-event overhead or main-thread movieLinearPlanes stalls.
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class AsyncVideoPipe {
    struct Slot {
        void *lease=nullptr;
        std::vector<uchar> bgrCopy;
        std::vector<float> rgbCopy;
        const uchar *bgr=nullptr;
        const float *rgb=nullptr;
        bool swapped=false;
        ~Slot(){if(lease)QtFreeImageBuffers(lease);}
    };

    HANDLE hProcess=nullptr;
    HANDLE hStdinWrite=nullptr;
    HANDLE hStdoutRead=nullptr;
    HANDLE hStderrRead=nullptr;

    int width=0,height=0;
    bool hdr=false;
    bool active=false;
    qint64 frameBytes=0;

    std::vector<std::unique_ptr<Slot>> slotPool;
    std::vector<Slot*> freeSlots;
    std::deque<Slot*> workQueue;
    std::mutex mutex;
    std::condition_variable workReady,spaceReady;
    bool stopping=false;
    QString writerError;

    std::atomic<int> parsedFrames{-1};
    std::mutex stderrMutex;
    std::string stderrTail;

    std::thread writerThread,stdoutThread,stderrThread;
    std::vector<float> linearPlanes;

    static QString quoteWinArg(const QString &arg){
        if(!arg.isEmpty() && !arg.contains(' ') && !arg.contains('\t') &&
           !arg.contains('\n') && !arg.contains('\v') && !arg.contains('"'))
            return arg;
        QString out="\"";
        int bs=0;
        for(QChar ch:arg){
            if(ch=='\\'){
                ++bs;
            }else if(ch=='"'){
                out+=QString(bs*2+1,'\\');
                out+='"';
                bs=0;
            }else{
                if(bs){out+=QString(bs,'\\');bs=0;}
                out+=ch;
            }
        }
        if(bs)out+=QString(bs*2,'\\');
        out+='"';
        return out;
    }

    static bool writeAll(HANDLE pipe,const char *data,qint64 total){
        qint64 sent=0;
        while(sent<total){
            const DWORD chunk=DWORD(qMin<qint64>(4*1024*1024,total-sent));
            DWORD written=0;
            if(!WriteFile(pipe,data+sent,chunk,&written,nullptr) || !written)
                return false;
            sent+=written;
        }
        return true;
    }

    void readStdoutLoop(){
        char buf[4096];
        std::string line;
        DWORD readBytes=0;
        while(ReadFile(hStdoutRead,buf,sizeof(buf),&readBytes,nullptr) && readBytes>0){
            line.append(buf,readBytes);
            size_t pos=0;
            for(;;){
                size_t nl=line.find_first_of("\r\n",pos);
                if(nl==std::string::npos)break;
                if(nl>pos+6 && line.compare(pos,6,"frame=")==0){
                    std::string num=line.substr(pos+6,nl-(pos+6));
                    size_t first=num.find_first_not_of(" \t");
                    if(first!=std::string::npos){
                        char *end=nullptr;
                        long val=std::strtol(num.c_str()+first,&end,10);
                        if(end!=num.c_str()+first)
                            parsedFrames.store(int(val),std::memory_order_relaxed);
                    }
                }
                pos=nl+1;
            }
            if(pos)line.erase(0,pos);
            if(line.size()>4096)line.clear();
        }
    }

    void readStderrLoop(){
        char buf[4096];
        DWORD readBytes=0;
        while(ReadFile(hStderrRead,buf,sizeof(buf),&readBytes,nullptr) && readBytes>0){
            std::lock_guard<std::mutex> lock(stderrMutex);
            stderrTail.append(buf,readBytes);
            if(stderrTail.size()>8192)
                stderrTail.erase(0,stderrTail.size()-8192);
        }
    }

    QString readStderrDetail(){
        std::lock_guard<std::mutex> lock(stderrMutex);
        return QString::fromLocal8Bit(stderrTail.data(),int(stderrTail.size())).right(1200);
    }

    QString formatFail(const QString &reason){
        const QString detail=readStderrDetail();
        return detail.isEmpty()?reason:(reason+"\n"+detail);
    }

    void writerLoop(){
        for(;;){
            Slot *slot=nullptr;
            {
                std::unique_lock<std::mutex> lock(mutex);
                workReady.wait(lock,[&]{return stopping || !workQueue.empty();});
                if(workQueue.empty()){
                    if(stopping)break;
                    continue;
                }
                slot=workQueue.front();
                workQueue.pop_front();
            }
            bool ok=false;
            if(writerError.isEmpty()){
                if(hdr){
                    movieLinearPlanes(slot->rgb,size_t(width)*height,linearPlanes.data());
                    ok=writeAll(hStdinWrite,reinterpret_cast<const char*>(linearPlanes.data()),frameBytes);
                }else{
                    ok=writeAll(hStdinWrite,reinterpret_cast<const char*>(slot->bgr),frameBytes);
                }
            }
            {
                std::lock_guard<std::mutex> lock(mutex);
                freeSlots.push_back(slot);
                if(!ok && writerError.isEmpty()){
                    writerError=QObject::tr("Could not write a movie frame.");
                    while(!workQueue.empty()){
                        freeSlots.push_back(workQueue.front());
                        workQueue.pop_front();
                    }
                }
                spaceReady.notify_all();
            }
        }
    }

    void cleanupHandles(){
        if(hStdinWrite){CloseHandle(hStdinWrite);hStdinWrite=nullptr;}
        if(hStdoutRead){CloseHandle(hStdoutRead);hStdoutRead=nullptr;}
        if(hStderrRead){CloseHandle(hStderrRead);hStderrRead=nullptr;}
        if(hProcess){CloseHandle(hProcess);hProcess=nullptr;}
        slotPool.clear();
        freeSlots.clear();
        workQueue.clear();
        linearPlanes=std::vector<float>();
        stopping=false;
        active=false;
    }

public:
    ~AsyncVideoPipe(){
        if(active){
            QString ignored;
            closeProcessOnly(ignored);
        }
    }

    bool isActive()const{return active;}

    QString start(const QString &program,const QStringList &args,int w,int h,bool isHdr){
        if(active)return QObject::tr("Video pipe is already running.");
        width=w;height=h;hdr=isHdr;
        frameBytes=qint64(w)*h*3*(hdr?sizeof(float):1);
        parsedFrames.store(-1,std::memory_order_relaxed);
        {
            std::lock_guard<std::mutex> lock(stderrMutex);
            stderrTail.clear();
        }
        writerError.clear();
        stopping=false;
        if(hdr){
            // Allocated here, with the conversion table: the writer thread cannot report a failure.
            try{
                linearPlanes.resize(size_t(w)*h*3);
                movieLinearPlanes(nullptr,0,linearPlanes.data());
            }catch(const std::bad_alloc &){
                return QObject::tr("Not enough memory to convert HDR video frames.");
            }
        }

        SECURITY_ATTRIBUTES sa{};
        sa.nLength=sizeof(sa);
        sa.bInheritHandle=TRUE;
        HANDLE hStdinRead=nullptr,hStdoutWrite=nullptr,hStderrWrite=nullptr;
        auto closeTemp=[&]{
            if(hStdinRead)CloseHandle(hStdinRead);
            if(hStdinWrite){CloseHandle(hStdinWrite);hStdinWrite=nullptr;}
            if(hStdoutRead){CloseHandle(hStdoutRead);hStdoutRead=nullptr;}
            if(hStdoutWrite)CloseHandle(hStdoutWrite);
            if(hStderrRead){CloseHandle(hStderrRead);hStderrRead=nullptr;}
            if(hStderrWrite)CloseHandle(hStderrWrite);
        };
        if(!CreatePipe(&hStdinRead,&hStdinWrite,&sa,4*1024*1024) ||
           !CreatePipe(&hStdoutRead,&hStdoutWrite,&sa,65536) ||
           !CreatePipe(&hStderrRead,&hStderrWrite,&sa,65536)){
            closeTemp();
            return QObject::tr("Cannot create FFmpeg pipes.");
        }
        SetHandleInformation(hStdinWrite,HANDLE_FLAG_INHERIT,0);
        SetHandleInformation(hStdoutRead,HANDLE_FLAG_INHERIT,0);
        SetHandleInformation(hStderrRead,HANDLE_FLAG_INHERIT,0);

        QStringList full;
        full<<quoteWinArg(QDir::toNativeSeparators(program));
        for(const QString &a:args)full<<quoteWinArg(a);
        const std::wstring cmdLine=full.join(' ').toStdWString();
        std::vector<wchar_t> cmdBuf(cmdLine.begin(),cmdLine.end());
        cmdBuf.push_back(L'\0');

        HANDLE inheritList[3]={hStdinRead,hStdoutWrite,hStderrWrite};
        SIZE_T attrSize=0;
        InitializeProcThreadAttributeList(nullptr,1,0,&attrSize);
        std::vector<char> attrStorage(attrSize);
        STARTUPINFOEXW si{};
        si.StartupInfo.cb=sizeof(si);
        si.StartupInfo.dwFlags=STARTF_USESTDHANDLES;
        si.StartupInfo.hStdInput=hStdinRead;
        si.StartupInfo.hStdOutput=hStdoutWrite;
        si.StartupInfo.hStdError=hStderrWrite;
        si.lpAttributeList=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attrStorage.data());
        bool attrOk=InitializeProcThreadAttributeList(si.lpAttributeList,1,0,&attrSize)!=FALSE &&
                    UpdateProcThreadAttribute(si.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                              inheritList,sizeof(inheritList),nullptr,nullptr)!=FALSE;
        PROCESS_INFORMATION pi{};
        BOOL created=FALSE;
        if(attrOk){
            created=CreateProcessW(nullptr,cmdBuf.data(),nullptr,nullptr,TRUE,
                                   // Encoding gives way to the threads that feed the GPU.
                                   CREATE_NO_WINDOW|EXTENDED_STARTUPINFO_PRESENT|BELOW_NORMAL_PRIORITY_CLASS,
                                   nullptr,nullptr,&si.StartupInfo,&pi);
        }
        if(attrOk)DeleteProcThreadAttributeList(si.lpAttributeList);
        CloseHandle(hStdinRead);hStdinRead=nullptr;
        CloseHandle(hStdoutWrite);hStdoutWrite=nullptr;
        CloseHandle(hStderrWrite);hStderrWrite=nullptr;

        if(!created){
            const DWORD errCode=GetLastError();
            closeTemp();
            return QObject::tr("Cannot start FFmpeg. Win32 error %1").arg(errCode);
        }
        CloseHandle(pi.hThread);
        hProcess=pi.hProcess;
        active=true;

        stdoutThread=std::thread(&AsyncVideoPipe::readStdoutLoop,this);
        stderrThread=std::thread(&AsyncVideoPipe::readStderrLoop,this);

        int slotCount=0;
        const bool syncVideo=qEnvironmentVariableIsSet("SFM_SYNC_VIDEO")?true:gOptions.syncVideo;
        if(!syncVideo){
            const int reqSlots=qBound(2,qEnvironmentVariableIsSet("SFM_VIDEO_SLOTS")?qEnvironmentVariable("SFM_VIDEO_SLOTS").toInt():gOptions.videoSlots,8);
            const qint64 budget=qBound(32LL,qEnvironmentVariableIsSet("SFM_VIDEO_BUDGET_MB")?qEnvironmentVariable("SFM_VIDEO_BUDGET_MB").toLongLong():qint64(gOptions.videoBudgetMb),4096LL)*1048576LL;
            const int maxByBudget=int(budget/qMax<qint64>(1,frameBytes));
            slotCount=qBound(2,qMin(reqSlots,maxByBudget),8);
        }
        if(slotCount>0){
            slotPool.reserve(size_t(slotCount));
            freeSlots.reserve(size_t(slotCount));
            for(int i=0;i<slotCount;++i){
                auto s=std::make_unique<Slot>();
                freeSlots.push_back(s.get());
                slotPool.push_back(std::move(s));
            }
            writerThread=std::thread(&AsyncVideoPipe::writerLoop,this);
        }
        return {};
    }

    QString submit(const uchar *bgr,const float *rgb,int w,int h){
        if(!active || !hProcess)return QObject::tr("Encoder process is not running.");
        if(w!=width || h!=height)return QObject::tr("Frame dimensions changed during export.");
        if(hdr?!rgb:!bgr)return QObject::tr("Missing video frame data.");

        if(slotPool.empty()){
            bool ok=false;
            if(hdr){
                movieLinearPlanes(rgb,size_t(w)*h,linearPlanes.data());
                ok=writeAll(hStdinWrite,reinterpret_cast<const char*>(linearPlanes.data()),frameBytes);
            }else{
                ok=writeAll(hStdinWrite,reinterpret_cast<const char*>(bgr),frameBytes);
            }
            return ok?QString():formatFail(QObject::tr("Could not write a movie frame."));
        }

        Slot *slot=nullptr;
        {
            std::unique_lock<std::mutex> lock(mutex);
            spaceReady.wait_for(lock,std::chrono::milliseconds(15000),[&]{
                return !writerError.isEmpty() || !freeSlots.empty();
            });
            if(!writerError.isEmpty())return formatFail(writerError);
            if(freeSlots.empty())return formatFail(QObject::tr("Encoder stopped accepting frames."));
            slot=freeSlots.back();
            freeSlots.pop_back();
        }

        try{
            const uchar *swapBgr=hdr?nullptr:bgr;
            const float *swapRgb=hdr?rgb:nullptr;
            const float *noZ=nullptr,*noPasses=nullptr;
            slot->bgr=swapBgr;
            slot->rgb=swapRgb;
            slot->swapped=QtSwapImageBuffers(&slot->lease,swapBgr,swapRgb,noZ,noPasses,w,h,0);
            if(slot->swapped){
                slot->bgr=swapBgr;
                slot->rgb=swapRgb;
            }else{
                const size_t n=size_t(w)*h*3;
                if(hdr){
                    slot->rgbCopy.assign(rgb,rgb+n);
                    slot->rgb=slot->rgbCopy.data();
                }else{
                    slot->bgrCopy.assign(bgr,bgr+n);
                    slot->bgr=slot->bgrCopy.data();
                }
            }
        }catch(const std::bad_alloc &){
            std::lock_guard<std::mutex> lock(mutex);
            freeSlots.push_back(slot);
            spaceReady.notify_all();
            return QObject::tr("Not enough memory for a queued video frame.");
        }

        {
            std::lock_guard<std::mutex> lock(mutex);
            if(!writerError.isEmpty()){
                freeSlots.push_back(slot);
                spaceReady.notify_all();
                return formatFail(writerError);
            }
            workQueue.push_back(slot);
            workReady.notify_one();
        }
        return {};
    }

    QString closeProcessOnly(QString &stderrOut){
        if(!active)return {};
        {
            std::lock_guard<std::mutex> lock(mutex);
            stopping=true;
            workReady.notify_all();
        }
        if(writerThread.joinable())writerThread.join();
        if(hStdinWrite){CloseHandle(hStdinWrite);hStdinWrite=nullptr;}
        // A slow encoder still has frames to encode, and shares the processors
        // with the other parts of the export. Only give up when it stops working.
        DWORD waitRc=WAIT_TIMEOUT;
        ULONGLONG used=0;
        for(int idle=0;idle<60;){
            waitRc=WaitForSingleObject(hProcess,1000);
            if(waitRc!=WAIT_TIMEOUT)break;
            FILETIME made,ended,kernel,user;
            if(!GetProcessTimes(hProcess,&made,&ended,&kernel,&user)){++idle;continue;}
            const ULONGLONG now=(ULONGLONG(kernel.dwHighDateTime)<<32|kernel.dwLowDateTime)+
                                (ULONGLONG(user.dwHighDateTime)<<32|user.dwLowDateTime);
            if(now>used){used=now;idle=0;}
            else ++idle;
        }
        if(waitRc==WAIT_TIMEOUT){
            TerminateProcess(hProcess,1);
            WaitForSingleObject(hProcess,3000);
        }
        DWORD exitCode=1;
        GetExitCodeProcess(hProcess,&exitCode);
        if(stdoutThread.joinable())stdoutThread.join();
        if(stderrThread.joinable())stderrThread.join();
        stderrOut=readStderrDetail();
        QString writeErr=writerError;
        cleanupHandles();
        if(!writeErr.isEmpty())return writeErr;
        if(waitRc!=WAIT_OBJECT_0 || exitCode!=0)return QObject::tr("FFmpeg exited with code %1.").arg(exitCode);
        return {};
    }

    QString close(int expectedFrames,const QString &file){
        if(!active)return {};
        QString stderrOut;
        QString procErr=closeProcessOnly(stderrOut);
        const int frames=parsedFrames.load(std::memory_order_relaxed);
        const qint64 size=QFileInfo(file).size();
        if(!procErr.isEmpty() || frames!=expectedFrames || size<=0){
            const QString base=QObject::tr("FFmpeg could not finish the video. The next export will check for recoverable frames.");
            return stderrOut.isEmpty()?base:(base+"\n"+stderrOut);
        }
        return {};
    }
};
