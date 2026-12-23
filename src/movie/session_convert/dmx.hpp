#pragma once
// SFM binary 5 format. See portal2/datamodel/dmserializerbinary.cpp.
// Keep on-disk indices separate from pointers. Views live as long as their Document.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <fstream>
#include <stdexcept>
#include <string_view>
#include <vector>
#include <utility>
namespace dmx {
using View=std::string_view;
using Id=int32_t;
using Bytes=std::vector<uint8_t>;
using Vec=std::array<float,4>;
struct Attr {
    View name;
    uint8_t kind;
    size_t count;
    size_t data;
    std::vector<View> strings;
    std::vector<Id> refs;
    int base() const { return kind>14 ? kind-14 : kind; }
};
struct Element {
    View type,name,guid;
    std::vector<Attr> attrs;
    size_t begin=0,end=0; // serialized attribute block including count
    const Attr* find(View key) const {
        for(auto& a:attrs) if(a.name==key) return &a;
        return nullptr;
    }
    const std::vector<Id>& refs(View key) const {
        static const std::vector<Id> empty;
        auto a=find(key);
        return a?a->refs:empty;
    }
    Id ref(View key) const { auto& r=refs(key); return r.empty()?-1:r[0]; }
    View str(View key) const { auto a=find(key); return a && !a->strings.empty()?a->strings.front():View{}; }
};
class Document {
    Bytes bytes;
    size_t pos=0;
    static constexpr int widths[]={0,0,4,4,1,0,0,4,4,8,12,16,12,16,64};
    void fail(const char* s) const { throw std::runtime_error(std::string(s)+" at byte "+std::to_string(pos)); }
    size_t take(size_t n) {
        if(n>bytes.size()-pos) fail("truncated");
        pos+=n;
        return pos-n;
    }
    template<class T> T read(size_t p) const { T t; std::memcpy(&t,bytes.data()+p,sizeof(t));return t; }
    int32_t get() {return read<int32_t>(take(4));}
    size_t count(size_t minSize=1) {
        size_t n=get();
        if(n>(bytes.size()-pos)/minSize) fail("invalid count");
        return n;
    }
    View zstr() {
        size_t start=pos;
        while(bytes[take(1)]) {}
        return {reinterpret_cast<const char*>(bytes.data()+start),pos-start-1};
    }
public:
    View header;
    size_t tableEnd=0;
    std::vector<Element> nodes;
    Document(const Document&)=delete;
    Document& operator=(const Document&)=delete;
    explicit Document(const char* path) {
        std::ifstream f(path,std::ios::binary|std::ios::ate);
        if(!f) throw std::runtime_error("cannot open DMX");
        bytes.resize(size_t(f.tellg()));
        if(!f.seekg(0).read(reinterpret_cast<char*>(bytes.data()),bytes.size())) fail("read failed");
        parse();
    }
    explicit Document(Bytes input) : bytes(std::move(input)) {parse();}
private:
    void parse(){
        header=zstr();
        if(header.find("<!-- dmx encoding binary 5 format ")!=0) fail("expected binary 5");
        std::vector<View> table(count());
        for(auto& s:table) s=zstr();
        tableEnd=pos;
        auto symbol=[&](){ size_t i=get(); if(i>=table.size()) fail("invalid symbol"); return table[i]; };
        nodes.resize(count(28));
        for(auto& e:nodes) {
            e.type=symbol();e.name=symbol();
            e.guid=View(reinterpret_cast<const char*>(bytes.data()+take(16)),16);
        }
        for(auto& e:nodes) {
            e.begin=pos;
            e.attrs.resize(count(5));
            for(auto& a:e.attrs) {
                a.name=symbol(); a.kind=bytes[take(1)];
                if(!a.kind || a.kind>28) fail("invalid type");
                a.count=a.kind>14?count():1;
                a.data=pos;
                switch(a.base()) {
                case 1:
                    for(size_t i=0;i<a.count;i++) {
                        Id r=get();
                        if(r<-2 || r>=Id(nodes.size())) fail("invalid element");
                        if(r==-2) a.strings.push_back(zstr());
                        a.refs.push_back(r);
                    }
                    break;
                case 5:
                    for(size_t i=0;i<a.count;i++) a.strings.push_back(a.kind==5?symbol():zstr());
                    break;
                case 6:
                    for(size_t i=0;i<a.count;i++) take(count());
                    break;
                default: take(widths[a.base()]*a.count);
                }
            }
            e.end=pos;
        }
        if(pos!=bytes.size()) fail("trailing data");
    }
public:
    const Element& operator[](Id id) const {return nodes.at(id);}
    View binary(const Attr& a) const {
        if(a.kind!=6 || a.data+4>bytes.size()) fail("expected binary blob");
        size_t n=read<uint32_t>(a.data);
        if(n>bytes.size()-a.data-4) fail("bad blob size");
        return View(reinterpret_cast<const char*>(bytes.data()+a.data+4),n);
    }
    double number(const Attr& a,size_t index=0,size_t axis=0) const {
        int type=a.base();
        size_t stride=widths[type];
        if(index>=a.count || !stride || axis>=std::max<size_t>(1,stride/4)) throw std::out_of_range("bad numeric access");
        auto p=a.data+stride*index+4*axis;
        if(type==4) return bytes.at(p);
        if(type==2 || type==7 || type==8) return read<int32_t>(p);
        return read<float>(p);
    }
    double num(Id id,View key,double fallback=0) const {
        auto a=(*this)[id].find(key);
        return a && a->count?number(*a):fallback;
    }
};
}


