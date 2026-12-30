    struct TileMesh {
        SDL_GPUBuffer* buffer=nullptr;
        Uint32 count=0,waterStart=0;
        std::vector<Block> collision;
        std::vector<Rivers::Rock> rocks;
    };
    using TileKey=std::pair<int,int>;
    std::map<TileKey,TileMesh> tiles;
    TileKey focus{};
    std::vector<TileKey> pending;
    bool uploadTile(TileMesh& tile){
        tile.count=Uint32(sceneVertices.size());
        if(!tile.count)return true;
        Uint32 bytes=tile.count*sizeof(Vertex);
        SDL_GPUBufferCreateInfo b{};b.usage=SDL_GPU_BUFFERUSAGE_VERTEX;b.size=bytes;
        tile.buffer=SDL_CreateGPUBuffer(device,&b);
        if(!tile.buffer)return false;
        SDL_GPUTransferBufferCreateInfo t{};t.usage=SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;t.size=bytes;
        auto* staging=SDL_CreateGPUTransferBuffer(device,&t);
        if(!staging)return false;
        void* data=SDL_MapGPUTransferBuffer(device,staging,false);
        if(!data){SDL_ReleaseGPUTransferBuffer(device,staging);return false;}
        std::memcpy(data,sceneVertices.data(),bytes);
        SDL_UnmapGPUTransferBuffer(device,staging);
        auto* cmd=SDL_AcquireGPUCommandBuffer(device);
        if(!cmd){SDL_ReleaseGPUTransferBuffer(device,staging);return false;}
        auto* copy=SDL_BeginGPUCopyPass(cmd);
        SDL_GPUTransferBufferLocation src{};src.transfer_buffer=staging;
        SDL_GPUBufferRegion dst{};dst.buffer=tile.buffer;dst.size=bytes;
        SDL_UploadToGPUBuffer(copy,&src,&dst,false);
        SDL_EndGPUCopyPass(copy);
        bool ok=SDL_SubmitGPUCommandBuffer(cmd);
        SDL_ReleaseGPUTransferBuffer(device,staging);
        return ok;
    }
    void drawTerrainTiles(SDL_GPURenderPass* pass,V pos,float range,bool water=false){
        for(const auto& [key,tile]:tiles){
            if(!tile.buffer)continue;
            Uint32 first=water?tile.waterStart:0;
            Uint32 count=water?tile.count-first:tile.waterStart;
            if(!count)continue;
            float dx=std::max(0.f,std::abs(pos.x-(key.first+.5f)*Wild::size)-Wild::size*.5f);
            float dz=std::max(0.f,std::abs(pos.z-(key.second+.5f)*Wild::size)-Wild::size*.5f);
            if(dx*dx+dz*dz>range*range)continue;
            SDL_GPUBufferBinding b{};b.buffer=tile.buffer;
            SDL_BindGPUVertexBuffers(pass,0,&b,1);
            SDL_DrawGPUPrimitives(pass,count,1,first,0);
        }
    }
    bool buildTile(TileKey key){
        auto& tile=tiles[key];
        sceneVertices.clear();
        const auto first=house.size();
        Wild::generate(key.first,key.second,tile.rocks);
        tile.waterStart=Uint32(sceneVertices.size());
        Rivers::append(key.first,key.second);
        tile.collision.assign(house.begin()+first,house.end());
        house.resize(first);
        bool ok=uploadTile(tile);
        sceneVertices.clear();
        return ok;
    }
public:
    bool streamWorld(V pos,size_t fixedBlocks){
        TileKey next{Wild::tile(pos.x),Wild::tile(pos.z)};
        if(!tiles.empty()&&focus==next){
            if(pending.empty())return true;
            auto key=pending.back();
            pending.pop_back();
            return buildTile(key);
        }
        bool walking=!tiles.empty()&&std::abs(next.first-focus.first)<=1&&std::abs(next.second-focus.second)<=1;
        pending.clear();
        focus=next;
        constexpr int radius=4;
        for(auto it=tiles.begin();it!=tiles.end();){
            if(std::abs(it->first.first-focus.first)>radius||std::abs(it->first.second-focus.second)>radius){
                if(it->second.buffer)SDL_ReleaseGPUBuffer(device,it->second.buffer);
                it=tiles.erase(it);
            }else ++it;
        }
        // Static collider indices (animals, doors, etc.) must never move.
        house.resize(fixedBlocks);
        for(int i=-radius;i<=radius;++i)for(int j=-radius;j<=radius;++j){
            TileKey key{focus.first+i,focus.second+j};
            if(!tiles.count(key)){
                // The incoming strip starts beyond the fog limit. Upload one
                // tile per frame there, but fill the view immediately on jumps.
                if(walking&&(std::abs(i)==radius||std::abs(j)==radius)){
                    pending.push_back(key);
                    continue;
                }
                if(!buildTile(key))return false;
            }
            auto& tile=tiles.at(key);
            if(std::abs(i)<=2&&std::abs(j)<=2)
                house.insert(house.end(),tile.collision.begin(),tile.collision.end());
        }
        sceneVertices.clear();
        return true;
    }
