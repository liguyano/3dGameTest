#pragma once
#include <SDL3/SDL.h>
#include <array>
#include <utility>

class Television {
    // Pelican, friendship and ghost story. Avoid repeats across shuffles.
    static constexpr std::array<float,3> duration{16,24,28};
    std::array<int,duration.size()> playlist{0,1,2};
    size_t next=playlist.size();
    int episode=-1;
    float elapsed=-1;

    void tuneNext(){
        if(next==playlist.size()){
            for(int i=int(playlist.size())-1;i>0;--i)
                std::swap(playlist[i],playlist[SDL_rand(i+1)]);
            if(playlist.front()==episode)
                std::swap(playlist.front(),playlist[1+SDL_rand(int(playlist.size())-1)]);
            next=0;
        }
        episode=playlist[next++];
    }

public:
    void update(bool watching,float dt){
        if(!watching){
            elapsed=-1;
        }else if(elapsed<0){
            next=playlist.size();
            tuneNext();
            elapsed=0;
        }else{
            elapsed+=dt;
            while(elapsed>=duration[episode]){
                elapsed-=duration[episode];
                tuneNext();
            }
        }
    }
    int channel() const { return episode; }
    float time() const { return elapsed; }
};
