#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <limits>

namespace fs = std::filesystem;

struct FileEntry {
    fs::path source;
    std::string name;
    uint64_t size=0;
    uint64_t offset=0;
};

static void writeU16(std::ostream& out,uint16_t v) {
    const char b[2]={char(v&255),char((v>>8)&255)};out.write(b,2);
}
static void writeU32(std::ostream& out,uint32_t v) {
    const char b[4]={char(v&255),char((v>>8)&255),char((v>>16)&255),char((v>>24)&255)};out.write(b,4);
}
static void writeU64(std::ostream& out,uint64_t v) {
    for(int i=0;i<8;++i)out.put(char((v>>(i*8))&255));
}
static bool copyPayload(std::ostream& out,const FileEntry& entry) {
    std::ifstream in(entry.source,std::ios::binary);
    if(!in)return false;
    std::array<char,1024*1024> buffer{};
    uint64_t remaining=entry.size;
    while(remaining){
        const auto chunk=static_cast<std::streamsize>(std::min<uint64_t>(remaining,buffer.size()));
        if(!in.read(buffer.data(),chunk))return false;
        out.write(buffer.data(),chunk);
        if(!out)return false;
        remaining-=uint64_t(chunk);
    }
    return true;
}

int main(int argc,char** argv) {
    if(argc!=3){
        std::cerr<<"Usage: asset_packer <assets-directory> <output-game.pak>\n";
        return 2;
    }
    const fs::path root=fs::u8path(argv[1]);
    const fs::path output=fs::u8path(argv[2]);
    std::vector<FileEntry> files;
    std::error_code ec;
    if(fs::exists(root,ec)&&fs::is_directory(root,ec)){
        for(fs::recursive_directory_iterator it(root,fs::directory_options::skip_permission_denied,ec),end;
            it!=end;it.increment(ec)){
            if(ec){std::cerr<<"Warning: "<<ec.message()<<"\n";ec.clear();continue;}
            if(!it->is_regular_file(ec)||ec){ec.clear();continue;}
            const fs::path relative=it->path().lexically_relative(root);
            const std::string name=relative.generic_u8string();
            if(name.empty()||name.size()>65535){
                std::cerr<<"Skipping invalid/long asset path.\n";continue;
            }
            const uint64_t size=it->file_size(ec);
            if(ec){std::cerr<<"Skipping unreadable asset.\n";ec.clear();continue;}
            files.push_back({it->path(),name,size,0});
        }
    }else{
        std::cerr<<"Warning: assets directory does not exist; writing an empty archive.\n";
    }
    std::sort(files.begin(),files.end(),[](const FileEntry& a,const FileEntry& b){return a.name<b.name;});
    if(files.size()>std::numeric_limits<uint32_t>::max()){std::cerr<<"Too many assets.\n";return 3;}

    uint64_t payloadOffset=16;
    for(const auto& f:files){
        const uint64_t recordSize=20+uint64_t(f.name.size());
        if(std::numeric_limits<uint64_t>::max()-payloadOffset<recordSize){std::cerr<<"Archive index overflow.\n";return 3;}
        payloadOffset+=recordSize;
    }
    for(auto& f:files){
        f.offset=payloadOffset;
        if(std::numeric_limits<uint64_t>::max()-payloadOffset<f.size){std::cerr<<"Archive size overflow.\n";return 3;}
        payloadOffset+=f.size;
    }

    fs::create_directories(output.parent_path().empty()?fs::path("."):output.parent_path(),ec);
    const fs::path temporary=fs::path(output.string()+".tmp");
    fs::remove(temporary,ec);ec.clear();
    std::ofstream out(temporary,std::ios::binary|std::ios::trunc);
    if(!out){std::cerr<<"Cannot create temporary archive.\n";return 4;}
    out.write("3DPAK001",8);
    writeU32(out,1);
    writeU32(out,static_cast<uint32_t>(files.size()));
    for(const auto& f:files){
        writeU16(out,static_cast<uint16_t>(f.name.size()));
        writeU16(out,0);
        writeU64(out,f.offset);
        writeU64(out,f.size);
        out.write(f.name.data(),static_cast<std::streamsize>(f.name.size()));
    }
    uint64_t total=0;
    for(const auto& f:files){
        if(!copyPayload(out,f)){
            out.close();fs::remove(temporary,ec);
            std::cerr<<"Failed while packing an asset file.\n";return 5;
        }
        total+=f.size;
    }
    out.flush();
    if(!out){out.close();fs::remove(temporary,ec);std::cerr<<"Failed writing archive.\n";return 6;}
    out.close();
    fs::remove(output,ec);ec.clear();
    fs::rename(temporary,output,ec);
    if(ec){fs::remove(temporary,ec);std::cerr<<"Cannot finalize archive.\n";return 7;}
    std::cout<<"Packed "<<files.size()<<" files ("<<total<<" bytes) into "<<output.u8string()<<"\n";
    return 0;
}
