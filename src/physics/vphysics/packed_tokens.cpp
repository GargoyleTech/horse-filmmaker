#include "packed_tokens.h"
#include "sfm_packed_dictionary.inc"
#include <cstring>
#include <stdexcept>

namespace {
uint16_t u16(const unsigned char *p) { return uint16_t(p[0] | (unsigned(p[1]) << 8)); }
uint32_t u32(const unsigned char *p) { return uint32_t(u16(p)) | (uint32_t(u16(p + 2)) << 16); }
float f32(const unsigned char *p) { uint32_t bits=u32(p); float value; std::memcpy(&value,&bits,4); return value; }
}
std::vector<SfmPackedToken> SfmDecodePacked(const void *data, size_t size)
{
    auto *p=static_cast<const unsigned char *>(data);
    if (!p || size < 12 || u32(p) != 0x100) throw std::runtime_error("invalid packed header");
    size_t tokenCount=u16(p+4), stringCount=u16(p+6), binaryOffset=u16(p+10);
    size_t offsets=12+tokenCount*8, strings=offsets+stringCount*2;
    if (strings > size || binaryOffset < strings || binaryOffset > size) throw std::runtime_error("invalid packed table ranges");
    auto stringAt = [&](unsigned index) -> std::string {
        if (index>=stringCount) throw std::runtime_error("bad packed string index");
        size_t start=strings+u16(p+offsets+2*index);
        if (start>=binaryOffset) throw std::runtime_error("bad packed string offset");
        const void *end=std::memchr(p+start,0,binaryOffset-start);
        if (!end) throw std::runtime_error("unterminated packed string");
        return std::string(reinterpret_cast<const char *>(p+start), static_cast<const unsigned char *>(end)-(p+start));
    };
    auto valueAt = [&](unsigned offset, size_t length) -> const unsigned char * {
        if (offset>size-binaryOffset || length>size-binaryOffset-offset) throw std::runtime_error("bad packed value offset");
        return p+binaryOffset+offset;
    };
    std::vector<SfmPackedToken> out; out.reserve(tokenCount);
    int depth=0;
    for (size_t i=0; i<tokenCount; ++i) {
        const unsigned char *q=p+12+i*8;
        SfmPackedToken token = SfmPackedToken(); token.kind=u16(q); token.group=u16(q+2); token.fieldIndex=u16(q+4);
        unsigned value=u16(q+6);
        if (token.kind>2) throw std::runtime_error("unknown packed token kind");
        if (token.kind==2) { if (--depth < 0) throw std::runtime_error("unbalanced packed block"); out.push_back(token); continue; }
        bool known=token.group < sizeof(packedGroups)/sizeof(packedGroups[0]);
        if (token.kind==1) {
            token.name=known ? packedGroups[token.group].name : stringAt(token.fieldIndex);
            ++depth; out.push_back(token); continue;
        }
        if (!known) { token.name=stringAt(token.fieldIndex); token.text=stringAt(value); token.type=4; out.push_back(token); continue; }
        const auto &group=packedGroups[token.group];
        if (token.fieldIndex >= group.size) throw std::runtime_error("bad packed field index");
        const auto &field=group.fields[token.fieldIndex]; token.name=field.name; token.type=field.type; token.flags=field.flags; token.offset=field.offset; token.length=field.length;
        if ((field.flags & 3) || field.type==4) token.text=stringAt(value);
        else if (field.type==1) token.integer=int32_t(u32(valueAt(value,4)));
        else if (field.type==2) token.vector[0]=f32(valueAt(value,4));
        else if (field.type==3 || field.type==6) {
            unsigned count=field.type==3 ? 3 : 4; auto *bytes=valueAt(value,count*4);
            for (unsigned n=0; n<count; ++n) token.vector[n]=f32(bytes+n*4);
        } else if (field.type==5) {
            auto *bytes=valueAt(value,4); token.pair[0]=int16_t(u16(bytes)); token.pair[1]=int16_t(u16(bytes+2));
        } else throw std::runtime_error("unknown packed field type");
        out.push_back(token);
    }
    if (depth) throw std::runtime_error("unbalanced packed block");
    return out;
}
