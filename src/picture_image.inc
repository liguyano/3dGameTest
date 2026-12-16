#pragma once
#include <SDL3_image/SDL_image.h>
#include <windows.h>
#include <commdlg.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstring>

// Native Windows file picker. The returned path is converted to UTF-8 for SDL_image.
bool choosePictureFile(std::string& utf8Path){
    wchar_t selected[32768]{};
    const wchar_t filter[]=
        L"Image files (*.png;*.jpg;*.jpeg;*.bmp;*.webp;*.tif;*.tiff)\0"
        L"*.png;*.jpg;*.jpeg;*.bmp;*.webp;*.tif;*.tiff\0"
        L"All files (*.*)\0*.*\0\0";
    OPENFILENAMEW dialog{};
    dialog.lStructSize=sizeof(dialog);
    dialog.lpstrFilter=filter;
    dialog.lpstrFile=selected;
    dialog.nMaxFile=DWORD(sizeof(selected)/sizeof(selected[0]));
    dialog.lpstrTitle=L"Choose an image for the picture frame";
    dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_EXPLORER;
    if(!GetOpenFileNameW(&dialog))return false;
    int bytes=WideCharToMultiByte(CP_UTF8,0,selected,-1,nullptr,0,nullptr,nullptr);
    if(bytes<=1)return false;
    utf8Path.assign(size_t(bytes), '\0');
    WideCharToMultiByte(CP_UTF8,0,selected,-1,utf8Path.data(),bytes,nullptr,nullptr);
    if(!utf8Path.empty()&&utf8Path.back()=='\0')utf8Path.pop_back();
    return !utf8Path.empty();
}

// Turn the chosen image into a compact, color-per-vertex mesh for the SDL_GPU
// renderer. The image is fitted (not stretched) into the painting's inner canvas.
bool buildPictureImageMesh(const char* path,float centerX,float bottomY,float centerZ,
                           float yaw,std::vector<Vertex>& out){
    SDL_Surface* loaded=IMG_Load(path);
    if(!loaded){SDL_Log("IMG_Load failed: %s",SDL_GetError());return false;}
    SDL_Surface* image=SDL_ConvertSurface(loaded,SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(loaded);
    if(!image){SDL_Log("Image conversion failed: %s",SDL_GetError());return false;}
    if(image->w<=0||image->h<=0){SDL_DestroySurface(image);return false;}

    constexpr int maxDimension=192;
    const float aspect=float(image->w)/float(image->h);
    int gridW=1,gridH=1;
    if(aspect>=1.f){gridW=maxDimension;gridH=std::max(1,int(std::lround(maxDimension/aspect)));}
    else{gridH=maxDimension;gridW=std::max(1,int(std::lround(maxDimension*aspect)));}
    constexpr float canvasW=.70f,canvasH=.50f,canvasCenterOffsetY=.34f,canvasBackZ=.093f,canvasFrontZ=.096f;
    const float cell=std::min(canvasW/float(gridW),canvasH/float(gridH));
    const float drawW=cell*gridW,drawH=cell*gridH;
    const float left=-drawW*.5f,centerY=bottomY+canvasCenterOffsetY;
    const float cz=std::cos(yaw),sz=std::sin(yaw);
    const V normal{sz,0,cz};
    auto point=[&](float u,float y,float zOffset)->V{
        return {centerX+cz*u+sz*zOffset,y,centerZ-sz*u+cz*zOffset};
    };
    out.clear();
    out.reserve(size_t(gridW)*size_t(gridH)*6+6);
    // Cover the original sample artwork first, leaving clean warm margins
    // when the selected image has a different aspect ratio.
    const V paper{.90f,.87f,.79f};
    const float halfW=canvasW*.5f,halfH=canvasH*.5f;
    V bg0=point(-halfW,centerY-halfH,canvasBackZ);
    V bg1=point( halfW,centerY-halfH,canvasBackZ);
    V bg2=point( halfW,centerY+halfH,canvasBackZ);
    V bg3=point(-halfW,centerY+halfH,canvasBackZ);
    out.push_back({bg0,normal,paper,0});out.push_back({bg1,normal,paper,0});out.push_back({bg2,normal,paper,0});
    out.push_back({bg0,normal,paper,0});out.push_back({bg2,normal,paper,0});out.push_back({bg3,normal,paper,0});
    const SDL_PixelFormatDetails* formatDetails=SDL_GetPixelFormatDetails(image->format);
    if(!formatDetails||!SDL_LockSurface(image)){SDL_DestroySurface(image);return false;}
    for(int row=0;row<gridH;++row){
        const int sy=std::min(image->h-1,(row*image->h)/gridH);
        const auto* pixels=static_cast<const Uint8*>(image->pixels)+size_t(sy)*size_t(image->pitch);
        const float yTop=centerY+drawH*.5f-float(row)*cell;
        const float yBottom=yTop-cell;
        for(int col=0;col<gridW;++col){
            const int sx=std::min(image->w-1,(col*image->w)/gridW);
            Uint32 pixel=0;std::memcpy(&pixel,pixels+size_t(sx)*4,sizeof(pixel));
            Uint8 r=0,g=0,b=0,a=0;SDL_GetRGBA(pixel,formatDetails,image->palette,&r,&g,&b,&a);
            if(a<8)continue;
            const float alpha=float(a)/255.f;
            // Composite transparent pixels against the warm canvas color.
            V color{
                (float(r)*alpha+238.f*(1.f-alpha))/255.f,
                (float(g)*alpha+230.f*(1.f-alpha))/255.f,
                (float(b)*alpha+210.f*(1.f-alpha))/255.f
            };
            const float x0=left+float(col)*cell,x1=x0+cell;
            V p0=point(x0,yBottom,canvasFrontZ),p1=point(x1,yBottom,canvasFrontZ);
            V p2=point(x1,yTop,canvasFrontZ),p3=point(x0,yTop,canvasFrontZ);
            out.push_back({p0,normal,color,0});
            out.push_back({p1,normal,color,0});
            out.push_back({p2,normal,color,0});
            out.push_back({p0,normal,color,0});
            out.push_back({p2,normal,color,0});
            out.push_back({p3,normal,color,0});
        }
    }
    SDL_UnlockSurface(image);
    SDL_DestroySurface(image);
    return !out.empty();
}
