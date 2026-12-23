// Each eye owns a fixed number of reusable buffers. Only the owner thread
// leases or returns host storage. Workers see immutable views until done.
class SequenceQueue {
    struct Job {
        void *lease=nullptr;
        std::vector<uchar> bgrCopy;
        std::vector<float> rgbCopy,zCopy,passCopy;
        const uchar *bgr=nullptr;
        const float *rgb=nullptr,*z=nullptr,*passes=nullptr;
        bool busy=false,swapped=false;
        ~Job(){if(lease)QtFreeImageBuffers(lease);}
        template<class T> static void copy(std::vector<T> &buf,const T *&p,size_t count){
            if(p){buf.assign(p,p+count);p=buf.data();}
        }
        void retain(int w,int h,unsigned mask){
            swapped=QtSwapImageBuffers(&lease,bgr,rgb,z,passes,w,h,mask);
            if(swapped)return;
            size_t n=size_t(w)*h;
            copy(bgrCopy,bgr,3*n);copy(rgbCopy,rgb,3*n);
            copy(zCopy,z,n);copy(passCopy,passes,n*Exr::channels(mask));
        }
        QString save(const ImageSequence &seq,const MovieEncoding &options,int w,int h,int frame,unsigned mask,int helpers)const{
            const QString path=seq.name(frame);
            auto result=seq.suffix==".exr"?ImageSequence::saveEXR(path,rgb,z,w,h,mask,passes,options.exrHalf,options.exrZip,helpers,seq.replaces(path)):
                rgb?ImageSequence::savePFM(path,rgb,w,h,false,seq.replaces(path)):seq.save(bgr,w,h,frame,options.pngCompression);
            if(result.isEmpty() && z && seq.suffix!=".exr")
                result=ImageSequence::savePFM(seq.depthName(frame),z,w,h,true,seq.replaces(seq.depthName(frame)));
            return result.isEmpty()?QString():path+": "+result;
        }
    };
    std::mutex mutex;
    std::condition_variable ready;
    QThreadPool workers;
    std::vector<std::unique_ptr<Job>> jobs;
    bool configured=false;
    int helpers=0;
    QString error,profile;
    void configure(const ImageSequence &seq,const MovieEncoding &opt,int w,int h,int channels,bool floating,bool depth){
        configured=true;
        const int cores=qMax(1,QThread::idealThreadCount());
        profile=qEnvironmentVariable("SFM_RENDER_PROFILE");
        const bool sync=qEnvironmentVariableIsSet("SFM_SYNC_IMAGES")?true:gOptions.syncImages;
        const int defaultWorkers=gOptions.imageWorkers>0?gOptions.imageWorkers:qBound(1,cores/4,4);
        int limit=qBound(1,qEnvironmentVariableIsSet("SFM_IMAGE_WORKERS")?qEnvironmentVariable("SFM_IMAGE_WORKERS").toInt():defaultWorkers,32);
        const int defaultBudget=gOptions.imageBudgetMb>0?gOptions.imageBudgetMb:512;
        const qint64 budget=qBound(1,qEnvironmentVariableIsSet("SFM_IMAGE_BUDGET_MB")?qEnvironmentVariable("SFM_IMAGE_BUDGET_MB").toInt():defaultBudget,16384)*1048576LL;
        qint64 bytes=qint64(w)*h*(floating?channels*4:3+int(depth)*4);
        if(seq.suffix==".png")bytes+=qint64(7)*w*h+h;
        if(seq.suffix==".exr"){
            auto stripe=16*(8+qsizetype(w)*exrPixelBytes(depth,opt.exrPasses,opt.exrHalf));
            bytes+=stripe*exrBatch(stripe)*(opt.exrZip?4:1);
        }
        int count=seq.poster || sync?0:int(qMin<qint64>(limit+1,budget/bytes));
        for(int i=0;i<count;++i)jobs.emplace_back(new Job);
        workers.setMaxThreadCount(qMax(1,qMin(limit,count)));
        workers.setExpiryTimeout(-1);
        helpers=sync?0:qBound(0,cores/workers.maxThreadCount()-1,3);
    }
    void log(const ImageSequence &seq,int frame,const char *storage,qint64 wait,qint64 retain,qint64 save,bool depth){
        if(profile.isEmpty())return;
        static std::mutex logMutex;
        std::lock_guard<std::mutex> lock(logMutex);
        QFile file(profile+".images.csv");
        if(!file.open(QIODevice::WriteOnly|QIODevice::Append))return;
        if(!file.size())file.write("frame,format,storage,workers,slots,wait_ms,retain_ms,save_ms,bytes\n");
        qint64 bytes=QFileInfo(seq.name(frame)).size();
        if(depth && seq.suffix!=".exr")bytes+=QFileInfo(seq.depthName(frame)).size();
        file.write(QString("%1,%2,%3,%4,%5,%6,%7,%8,%9\n").arg(frame).arg(seq.suffix.mid(1)).arg(storage)
            .arg(jobs.empty()?0:workers.maxThreadCount()).arg(jobs.size()).arg(wait/1e6,0,'f',4)
            .arg(retain/1e6,0,'f',4).arg(save/1e6,0,'f',4).arg(bytes).toUtf8());
    }
public:
    ~SequenceQueue(){workers.waitForDone();}
    QString drain(){
        workers.waitForDone();
        std::lock_guard<std::mutex> lock(mutex);
        return error;
    }
    QString submit(const ImageSequence &seq,const MovieEncoding &opt,int w,int h,int frame,unsigned mask,
                   const uchar *bgr,const float *rgb,const float *z,const float *passes){
        QElapsedTimer timer;timer.start();
        try{
            if(!configured)configure(seq,opt,w,h,3+int(z!=nullptr)+Exr::channels(mask),rgb!=nullptr,z!=nullptr);
            Job direct;
            Job *job=&direct;
            if(!jobs.empty()){
                std::unique_lock<std::mutex> lock(mutex);
                ready.wait(lock,[&]{
                    if(!error.isEmpty())return true;
                    for(auto &item:jobs)if(!item->busy){job=item.get();return true;}
                    return false;
                });
                if(!error.isEmpty())return error;
                job->busy=true;
            }
            const auto wait=timer.nsecsElapsed();
            job->bgr=bgr;job->rgb=rgb;job->z=z;job->passes=passes;
            if(job!=&direct)job->retain(w,h,mask);
            const auto retain=timer.nsecsElapsed()-wait;
            auto encode=[=]{
                QString result;
                try{
                    QElapsedTimer clock;clock.start();
                    result=job->save(seq,opt,w,h,frame,mask,helpers);
                    log(seq,frame,jobs.empty()?"sync":job->swapped?"swap":"copy",wait,retain,clock.nsecsElapsed(),z!=nullptr);
                }catch(...){result=QObject::tr("Image encoding failed for frame %1.").arg(frame);}
                std::lock_guard<std::mutex> lock(mutex);
                if(error.isEmpty())error=result;
                job->busy=false;
                ready.notify_one();
            };
            if(jobs.empty()){encode();return error;}
            workers.start(std::move(encode));
            return {};
        }catch(...){return QObject::tr("Could not allocate an image buffer for frame %1.").arg(frame);}
    }
};
