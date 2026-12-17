// Small read-only PAK archive used for packaged game assets.
// Format: 8-byte magic "3DPAK001", u32 version, u32 file count,
// followed by (u16 path length, u16 flags, u64 data offset, u64 data size,
// UTF-8 path) records, then the uncompressed file payloads.
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <algorithm>
#include <cctype>
#include <limits>
#include <utility>

class ResourcePack {
    struct Entry { uint64_t offset=0,size=0; };
    std::vector<unsigned char> bytes;
    std::unordered_map<std::string,Entry> index;

    static uint16_t u16(const unsigned char* p) {
        return uint16_t(p[0]) | (uint16_t(p[1])<<8);
    }
    static uint32_t u32(const unsigned char* p) {
        return uint32_t(p[0]) | (uint32_t(p[1])<<8) |
               (uint32_t(p[2])<<16) | (uint32_t(p[3])<<24);
    }
    static uint64_t u64(const unsigned char* p) {
        uint64_t value=0;
        for(int i=7;i>=0;--i)value=(value<<8)|p[i];
        return value;
    }
    static std::string keyFor(const char* raw) {
        std::string key=raw?raw:"";
        std::replace(key.begin(),key.end(),'\\','/');
        for(char& ch:key)ch=char(std::tolower(static_cast<unsigned char>(ch)));
        while(key.rfind("./",0)==0)key.erase(0,2);
        const size_t marker=key.rfind("/assets/");
        if(marker!=std::string::npos)key=key.substr(marker+8);
        else if(key.rfind("assets/",0)==0)key.erase(0,7);
        while(!key.empty()&&key.front()=='/')key.erase(key.begin());
        return key;
    }
public:
    bool open(const std::string& path) {
        bytes.clear();index.clear();
        std::ifstream file(path,std::ios::binary);
        if(!file){SDL_Log("Resource pack not found: %s (loose-file fallback enabled)",path.c_str());return false;}
        file.seekg(0,std::ios::end);
        const std::streamoff length=file.tellg();
        if(length<16 || uint64_t(length)>uint64_t(std::numeric_limits<size_t>::max())){
            SDL_Log("Invalid resource pack size: %s",path.c_str());return false;
        }
        file.seekg(0,std::ios::beg);
        bytes.resize(static_cast<size_t>(length));
        if(!file.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(length))){
            bytes.clear();SDL_Log("Cannot read resource pack: %s",path.c_str());return false;
        }
        static const unsigned char magic[8]={'3','D','P','A','K','0','0','1'};
        if(std::memcmp(bytes.data(),magic,8)!=0||u32(bytes.data()+8)!=1){
            bytes.clear();SDL_Log("Unsupported resource pack header: %s",path.c_str());return false;
        }
        const uint32_t count=u32(bytes.data()+12);
        size_t cursor=16;
        for(uint32_t i=0;i<count;++i){
            if(cursor>bytes.size()||bytes.size()-cursor<20){
                bytes.clear();index.clear();SDL_Log("Truncated resource pack index: %s",path.c_str());return false;
            }
            const uint16_t pathLength=u16(bytes.data()+cursor);
            const uint64_t offset=u64(bytes.data()+cursor+4);
            const uint64_t size=u64(bytes.data()+cursor+12);
            cursor+=20;
            if(pathLength==0||pathLength>bytes.size()-cursor||
               offset>bytes.size()||size>uint64_t(bytes.size())-offset){
                bytes.clear();index.clear();SDL_Log("Invalid resource pack entry: %s",path.c_str());return false;
            }
            std::string name(reinterpret_cast<const char*>(bytes.data()+cursor),pathLength);
            cursor+=pathLength;
            name=keyFor(name.c_str());
            if(name.empty()||index.find(name)!=index.end()){
                bytes.clear();index.clear();SDL_Log("Duplicate/empty resource pack path: %s",path.c_str());return false;
            }
            index.emplace(std::move(name),Entry{offset,size});
        }
        for(const auto& item:index){
            if(item.second.offset<cursor){
                bytes.clear();index.clear();SDL_Log("Resource pack entry overlaps its index: %s",path.c_str());return false;
            }
        }
        SDL_Log("Resource pack loaded: %s (%u files, %zu bytes)",path.c_str(),count,bytes.size());
        return true;
    }

    bool get(const char* path,const unsigned char*& data,size_t& size) const {
        const auto it=index.find(keyFor(path));
        if(it==index.end())return false;
        data=bytes.data()+static_cast<size_t>(it->second.offset);
        size=static_cast<size_t>(it->second.size);
        return true;
    }
    size_t fileCount() const { return index.size(); }
};

ResourcePack gameResources;
