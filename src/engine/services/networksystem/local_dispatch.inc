    int SendPacket(INetChannel *channel,int id,const netadr_t &to,const unsigned char *data,int length,bf_write*,bool,uint32 delay) {
        if (!valid(id) || !localOnly(to) || !data || length<1 || length>2*1024*1024) return 0;
        int target=sockets[id].peer;
        if (to.type==NA_IP && portOf(to)) {
            target=-1;
            for(size_t j=0;j<sockets.size();++j)
                if (j!=size_t(id) && sockets[j].port==int(portOf(to))) {target=int(j); break;}
        }
        if (!valid(target) || target==id || pending.size()>=4096 || queuedBytes+length>32*1024*1024) {
            traceLocal("drop local %d -> port %u peer %d",id,portOf(to),target);
            return 0;
        }
        LocalPacket p;
        p.from=netadr_t(0x7f000001,(unsigned short)sockets[id].port);
        if (to.type==NA_LOOPBACK) p.from.type=NA_LOOPBACK;
        p.dest=target;
        p.ready=time+delay*.001;
        p.connected=channel!=NULL;
        p.size=length;
        p.bytes.resize(length+4,0);
        memcpy(&p.bytes[0],data,length);
        pending.push_back(p);
        queuedBytes+=length;
        traceLocal("queue %d -> %d bytes=%d connected=%d type=%02x",id,target,length,p.connected,length>4?data[4]:0);
        return length;
    }
    void ProcessSocket(int id,IConnectionlessPacketHandler* handler) {
        if (!valid(id)) return;
        ++depth;
        // A callback can enqueue, remove a channel or shut down its socket.
        // Extract one packet at a time and hold no iterator across the callback.
        for (size_t budget=pending.size();budget && valid(id);--budget) {
            std::deque<LocalPacket>::iterator it=pending.begin();
            while(it!=pending.end() && (it->dest!=id || it->ready>time)) ++it;
            if (it==pending.end()) break;
            LocalPacket packet=*it;
            pending.erase(it);
            queuedBytes-=packet.size;
            netpacket_t view;
            view.source=id; view.from=packet.from; view.received=time;
            view.data=&packet.bytes[0]; view.size=view.wiresize=packet.size;
            view.pNext=NULL;
            view.message.StartReading(view.data,view.size);
            if (!packet.connected && view.size>=4 && view.message.ReadLong()==-1) {
                if (handler) handler->ProcessConnectionlessPacket(&view);
                continue;
            }
            view.message.StartReading(view.data,view.size);
            for(size_t i=0;i<channels.size();++i) {
                INetChannel *c=channels[i];
                if(c->GetSocket()!=id) continue;
                const netadr_t &remote=c->GetRemoteAddress();
                if(remote.type==NA_NULL)continue;
                if(remote.type!=NA_LOOPBACK && portOf(remote)!=portOf(view.from)) continue;
                c->ProcessPacket(&view,true);
                break;
            }
        }
        --depth;
        collect();
    }
    INetChannel *CreateNetChannel(int id,netadr_t *adr,const char *name,INetChannelHandler *handler,bool force) {
        traceLocal("create %d %s port=%u force=%d",id,name?name:"",adr?portOf(*adr):0,force);
        // Source plays demos on an addressless channel. Its messages
        // come directly from the demo player, never from a remote peer.
        if (!valid(id) || !handler || (adr ? !localOnly(*adr) : !name || strcmp(name,"DEMO"))) return NULL;
        INetChannel *c=NewLocalChannel(this,id,adr,name,handler);
        if (c) channels.push_back(c);
        return c;
    }
    void RemoveNetChannel(INetChannel *c,bool) {
        std::vector<INetChannel*>::iterator pos=std::find(channels.begin(),channels.end(),c);
        if (pos!=channels.end()) {
            int endpoint=c->GetSocket();
            for(std::deque<LocalPacket>::iterator it=pending.begin();it!=pending.end();) {
                if(it->connected && it->dest==endpoint && portOf(it->from)==portOf(c->GetRemoteAddress())) {
                    queuedBytes-=it->size;
                    it=pending.erase(it);
                } else ++it;
            }
            retired.push_back(c);
            channels.erase(pos);
        }
    }
    void ListenSocket(int,bool) {}
    void Unknown26(int,int) {}
    void Unknown27(int,int) {}
    void outOfBand(int id,const netadr_t &to,uint32 delay,const char *fmt,va_list args) {
        unsigned char buf[4096];
        memset(buf,255,4);
        int count=_vsnprintf_s((char*)buf+4,sizeof(buf)-4,_TRUNCATE,fmt,args);
        if (count>=0) SendPacket(NULL,id,to,buf,count+5,NULL,false,delay);
    }
    void OutOfBandPrintf(int id,const netadr_t &to,const char *fmt,...) {
        va_list args; va_start(args,fmt); outOfBand(id,to,0,fmt,args); va_end(args);
    }
    void OutOfBandDelayedPrintf(int id,const netadr_t &to,uint32 delay,const char *fmt,...) {
        va_list args; va_start(args,fmt); outOfBand(id,to,delay,fmt,args); va_end(args);
    }
