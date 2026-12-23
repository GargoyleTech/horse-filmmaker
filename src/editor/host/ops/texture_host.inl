#include "tier1/utlbuffer.h"
#include "vtf/vtf.h"
#include <memory>
static bool TexturePath(const std::string &name){
    return name.size()<240 && (name.empty() || name.front()!='/') && name.find("..")==std::string::npos &&
           name.find_first_of(":*?\\")==std::string::npos;
}
bool QtLooseTexturePath(const char *path,char *out,int capacity){
    if(!g_pFullFileSystem || !path || !*path || !TexturePath(path))return false;
    const auto file=std::string("materials/")+path+".vtf";
    PathTypeQuery_t kind=0;
    auto full=g_pFullFileSystem->RelativePathToFullPath(file.c_str(),"GAME",out,capacity,FILTER_NONE,&kind);
    return full && !IS_PACKFILE(kind) && *out;
}
#include "overlays.h"
bool QtOverlayPreview(const char *name,int frame,void *context,void(*send)(void*,const unsigned char*,int,int,bool,int,int,float,bool)){
    return name && TexturePath(name) && PreviewOverlayMaterial(name,frame,context,send);
}
void QtBrowseTextures(const char *folder,void *context,void(*send)(void*,const char*,bool),bool materials){
    if(!g_pFullFileSystem || !folder || !TexturePath(folder))return;
    auto pattern=std::string("materials/")+folder+"*";
    FileFindHandle_t h=FILESYSTEM_INVALID_FIND_HANDLE;
    for(auto file=g_pFullFileSystem->FindFirstEx(pattern.c_str(),"GAME",&h);file;file=g_pFullFileSystem->FindNext(h)){
        if(!*file || *file=='.')continue;
        bool dir=g_pFullFileSystem->FindIsDirectory(h);
        size_t len=strlen(file);
        if(dir || (len>4 && !stricmp(file+len-4,materials?".vmt":".vtf")))send(context,file,dir);
    }
    if(h!=FILESYSTEM_INVALID_FIND_HANDLE)g_pFullFileSystem->FindClose(h);
}
bool QtTexturePreview(const char *path,int frame,void *ctx,void(*send)(void*,const unsigned char*,int,int,int,int,int)){
    if(!g_pFullFileSystem || !path || !*path || !TexturePath(path))return false;
    auto file=std::string("materials/")+path+".vtf";
    auto size=g_pFullFileSystem->Size(file.c_str(),"GAME");
    if(!size || size>128*1024*1024)return false;
    CUtlBuffer bytes;
    if(!g_pFullFileSystem->ReadFile(file.c_str(),"GAME",bytes))return false;
    std::unique_ptr<IVTFTexture,decltype(&DestroyVTFTexture)> tex(CreateVTFTexture(),DestroyVTFTexture);
    if(!tex || !tex->Unserialize(bytes,true))return false;
    // CVTFPicker (vtfpreviewpanel.cpp) accepts every VTF: cube maps spin as an
    // $envmap sphere and volume textures paint the clear colour. Qt shows the
    // six cube faces in VTF order (3 x 2) and the first volume slice instead.
    const bool cube=tex->IsCubeMap();
    int w=tex->Width(),h=tex->Height(),frames=tex->FrameCount(),depth=tex->Depth();
    int faces=cube?(tex->FaceCount()<6?0:6):tex->FaceCount();
    if(w<1 || h<1 || w>8192 || h>8192 || frame<0 || frame>=frames || depth<1 || depth>8192 ||
       faces<1 || (!cube && faces!=1) || tex->MipCount()<1 ||
       (long long)w*h*frames*faces*depth>134217728)return false;
    const int limit=cube?256:512;
    int x=w,y=h,z=depth,skip=0;
    while((x>limit || y>limit) && skip+1<tex->MipCount())tex->ComputeMipLevelDimensions(++skip,&x,&y,&z);
    bytes.SeekGet(CUtlBuffer::SEEK_HEAD,0);
    if(!tex->Unserialize(bytes,false,skip) || tex->Width()!=x || tex->Height()!=y ||
       tex->FrameCount()!=frames || (cube && tex->FaceCount()<faces))return false;
    const int columns=cube?3:1,rows=cube?2:1;
    std::vector<unsigned char> rgba(size_t(x)*y*4*faces),face(cube?size_t(x)*y*4:0);
    for(int f=0;f<faces;++f){
        auto src=tex->ImageData(frame,f,0);
        auto dst=cube?face.data():rgba.data();
        if(!src || !ImageLoader::ConvertImageFormat(src,tex->Format(),dst,IMAGE_FORMAT_BGRA8888,x,y))return false;
        if(!cube)break;
        const size_t left=size_t(f%columns)*x*4,top=size_t(f/columns)*y,stride=size_t(x)*columns*4;
        for(int row=0;row<y;++row)
            memcpy(rgba.data()+(top+row)*stride+left,face.data()+size_t(row)*x*4,size_t(x)*4);
    }
    send(ctx,rgba.data(),x*columns,y*rows,w,h,frames);return true;
}
// CSheetSequencePanel::SetFromMaterialName (sheetsequencepanel.cpp:128) and
// CSheetExtended (psheet.cpp:217-240) read the sheet from the VTF SHT resource
// of the material's $basetexture, parsed as CSheet::CSheet (psheet.cpp:27).
// Sends the top mip (at most 512 px, BGRA; a larger top mip of a sheet with
// no smaller mips is downscaled), then for each sequence index its
// SEQ_FLAG bits (-1 when the sheet skips the index) and its frames as
// duration,u0,v0,u1,v1 (first image of each frame; starts has count+1 entries).
// The last argument is 1 for $DUALSEQUENCE, plus 2 when $SEQUENCE_BLEND_MODE
// is 1 (IsMaterialSeparateAlphaColorMaterial).
bool QtParticleSheet(const char *material,void *ctx,
                     void(*send)(void*,const unsigned char*,int,int,int,const int*,const int*,const float*,int)){
    if(!g_pFullFileSystem || !material || !*material || !send)return false;
    auto relative=[](std::string name,const char *suffix){
        for(char &c:name)if(c=='\\')c='/';
        if(name.size()>=4 && !stricmp(name.c_str()+name.size()-4,suffix))name.resize(name.size()-4);
        if(name.rfind("materials/",0)==0)name.erase(0,10);
        return name;
    };
    auto vmt=relative(material,".vmt");
    if(vmt.empty() || !TexturePath(vmt))return false;
    KeyValues::AutoDelete kv(new KeyValues("material"));
    if(!kv->LoadFromFile(g_pFullFileSystem,("materials/"+vmt+".vmt").c_str(),"GAME"))return false;
    // A patch material overrides keys of the one it includes.
    struct Release {void operator()(KeyValues *p)const{if(p)p->deleteThis();}};
    std::unique_ptr<KeyValues,Release> base;
    KeyValues *overrides[2]={};
    if(!stricmp(kv->GetName(),"patch")){
        overrides[0]=kv->FindKey("replace");overrides[1]=kv->FindKey("insert");
        auto include=relative(kv->GetString("include"),".vmt");
        if(!include.empty() && TexturePath(include)){
            base.reset(new KeyValues("material"));
            if(!base->LoadFromFile(g_pFullFileSystem,("materials/"+include+".vmt").c_str(),"GAME"))base.reset();
        }
    }
    auto value=[&](const char *key)->const char*{
        for(auto o:overrides)if(o && o->FindKey(key))return o->GetString(key);
        return base?base->GetString(key):kv->GetString(key);
    };
    auto texture=relative(value("$basetexture"),".vtf");
    if(texture.empty() || !TexturePath(texture))return false;
    const int mode=(atoi(value("$dualsequence"))?1:0)|(atoi(value("$dualsequence")) && atoi(value("$sequence_blend_mode"))==1?2:0);
    auto file="materials/"+texture+".vtf";
    auto size=g_pFullFileSystem->Size(file.c_str(),"GAME");
    if(!size || size>128*1024*1024)return false;
    CUtlBuffer bytes;
    if(!g_pFullFileSystem->ReadFile(file.c_str(),"GAME",bytes))return false;
    std::unique_ptr<IVTFTexture,decltype(&DestroyVTFTexture)> tex(CreateVTFTexture(),DestroyVTFTexture);
    if(!tex || !tex->Unserialize(bytes,true))return false;
    int w=tex->Width(),h=tex->Height();
    if(w<1 || h<1 || w>8192 || h>8192 || tex->FrameCount()<1 || tex->Depth()!=1 || tex->FaceCount()!=1 || tex->IsCubeMap() || tex->MipCount()<1)return false;
    int x=w,y=h,z=1,skip=0;
    while((x>512 || y>512) && skip+1<tex->MipCount())tex->ComputeMipLevelDimensions(++skip,&x,&y,&z);
    // Retail reads the SHT resource whatever the texture size: a large
    // single-mip sheet is shrunk below instead of reporting no sheet.
    bytes.SeekGet(CUtlBuffer::SEEK_HEAD,0);
    if(!tex->Unserialize(bytes,false,skip) || tex->Width()!=x || tex->Height()!=y)return false;
    size_t length=0;
    auto sheet=static_cast<const unsigned char*>(tex->GetResourceData(VTF_RSRC_SHEET,&length));
    if(!sheet || length<8 || length>16*1024*1024)return false;
    size_t at=0;
    auto read=[&](void *out)->bool{
        if(at+4>length)return false;
        memcpy(out,sheet+at,4);at+=4;return true;
    };
    int version=0,count=0;
    if(!read(&version) || !read(&count) || count<0 || count>1024)return false;
    const int images=version?4:1;
    std::vector<int> flags;
    std::vector<std::vector<float>> frames;
    while(count--){
        int index=0,bits=0,frameCount=0;float total=0;
        if(!read(&index) || index<0 || index>=1024)break;
        if(!read(&bits) || !read(&frameCount) || frameCount<0 || frameCount>512 || !read(&total))return false;
        if(index>=int(flags.size())){flags.resize(index+1,-1);frames.resize(index+1);}
        flags[index]=bits&0xff;
        auto &list=frames[index];list.clear();
        for(int f=0;f<frameCount;++f){
            float entry[5];
            for(float &v:entry)if(!read(&v))return false;
            if(at+size_t(images-1)*16>length)return false;
            at+=size_t(images-1)*16;
            list.insert(list.end(),entry,entry+5);
        }
    }
    if(flags.empty())return false;
    std::vector<int> starts(1,0);
    std::vector<float> packed;
    for(const auto &list:frames){packed.insert(packed.end(),list.begin(),list.end());starts.push_back(int(packed.size()/5));}
    std::vector<unsigned char> bgra;
    int sw=x,sh=y;
    if(x<=4096 && y<=4096){
        bgra.resize(size_t(x)*y*4);
        auto src=tex->ImageData(0,0,0);
        if(!src || !ImageLoader::ConvertImageFormat(src,tex->Format(),bgra.data(),IMAGE_FORMAT_BGRA8888,x,y))return false;
        if(x>1024 || y>1024){
            // Nearest-neighbour shrink to at most 512 px.
            const int big=x>y?x:y;
            sw=int((long long)(x)*512/big);sh=int((long long)(y)*512/big);
            if(sw<1)sw=1;
            if(sh<1)sh=1;
            std::vector<unsigned char> shrunk(size_t(sw)*sh*4);
            for(int r=0;r<sh;++r){
                const size_t sy=size_t((long long)(r)*y/sh);
                for(int c=0;c<sw;++c){
                    const size_t sx=size_t((long long)(c)*x/sw);
                    memcpy(shrunk.data()+(size_t(r)*sw+c)*4,bgra.data()+(sy*x+sx)*4,4);
                }
            }
            bgra.swap(shrunk);
        }
    }else{
        // Too large to decode here: a grey stand-in keeps the numbered grid.
        sw=sh=1;bgra={0x80,0x80,0x80,0xff};
    }
    send(ctx,bgra.data(),sw,sh,int(flags.size()),flags.data(),starts.data(),packed.empty()?nullptr:packed.data(),mode);
    return true;
}
