// VCollide streams produced by SFM use an indexed binary dictionary.
// Reuse the reconstruction's range-checked token decoder, then store fields
// at SFM offsets. No transport through lossy string conversion.
#include "../vphysics/packed_tokens.h"
#include <exception>
struct PackedParser : Parser {
    std::vector<SfmPackedToken> tokens;
    size_t pos;
    PackedParser(const void *data,unsigned size) : Parser(),pos(0) {
        try {tokens=SfmDecodePacked(data,size); advance();}
        catch(const std::exception &) {OutputDebugStringA("SFM: invalid packed collision metadata\n");tokens.clear();}
    }
    void advance() {while(pos<tokens.size() && tokens[pos].kind!=1) ++pos;}
    virtual const char *Name() { return Finished()?NULL:tokens[pos].name.c_str(); }
    virtual bool Finished() {return pos==tokens.size();}
    virtual void SkipBlock() {if(!Finished()){++pos;advance();}}
    void record(void *out,Handler *h,unsigned group,size_t size) {
        if(Finished()) return;
        if(!out || (tokens[pos].group!=group && !(group==0 && tokens[pos].group==5))) {SkipBlock();return;}
        if(h) h->Defaults(out); else if(group!=4 && size) memset(out,0,size);
        if(group==0) ((SfmSolid *)out)->params.enabled=0;
        if(group==2) ((unsigned char *)out)[178]=1;
        for(++pos;pos<tokens.size() && tokens[pos].kind==0;++pos) {
            const SfmPackedToken &t=tokens[pos];
            if(t.group>=6 || (t.flags&3)) {
                if(h) h->Key(out,t.name.c_str(),t.text.c_str());
                continue;
            }
            // Stock packed rules decode the known fields into scratch only.
            if(group==4 || (t.group!=group && !(group==0 && t.group==5))) continue;
            
            size_t offset=t.offset;
            if(group==0 && offset>=1560) offset+=offset>=1588 ? 20 : 8;
            if(group==1 && offset>=516) offset+=offset>=564 ? 8 : 4;
            if(!t.length || offset>size || t.length>size-offset) continue;
            char *p=(char *)out+offset;
            if(t.type==4) {
                size_t n=t.text.size()<t.length?t.text.size():t.length-1;
                memcpy(p,t.text.data(),n); p[n]=0;
            } else if(t.type==1 && t.length==4) memcpy(p,&t.integer,4);
            else if((t.type==2 || t.type==3 || t.type==6) && t.length<=sizeof(t.vector)) memcpy(p,t.vector,t.length);
        }
        advance();
    }
    virtual void ParseSolid(SfmSolid *o,Handler *h) {record(o,h,0,sizeof(*o));}
    virtual void ParseFluid(void *o,Handler *h) {record(o,h,1,576);}
    virtual void ParseRagdoll(void *o,Handler *h) {record(o,h,2,180);}
    virtual void ParseSurfaceTable(void *o,Handler *) {
        if(Finished()) return;
        void *props=donor("VPhysicsSurfaceProps001",NULL);
        for(++pos;pos<tokens.size() && tokens[pos].kind==0;++pos) {
            const SfmPackedToken &t=tokens[pos];
            int index=atoi(t.text.c_str());
            if(o && props && index>=0 && index<128 && t.group==0xffff)
                ((int *)o)[index]=method<int (__thiscall *)(void *,const char *)>(props,3)(props,t.name.c_str());
        }
        advance();
    }
    virtual void ParseCustom(void *o,Handler *h) {record(o,h,0xffff,0);}
    virtual void ParseVehicle(void *,Handler *) {} // Packed slot is inert in the measured SFM binary.
    virtual void ParseRules(void *o,Handler *h) {record(o,h,4,0);}
    virtual void ParseFriction(void *o,Handler *h) {record(o,h,3,20);}
};
