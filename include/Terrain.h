#ifndef TERRAIN_H
#define TERRAIN_H
#include <algorithm>
#include <cmath>
#include <vector>

struct TerrainSegment {
    int x0,y0,x1,y1,bottom;
    float HeightAt(float x) const {
        const float t=std::clamp((x-x0)/static_cast<float>(x1-x0),0.0f,1.0f);
        const float smooth=t*t*(3.0f-2.0f*t);
        return y0+(y1-y0)*smooth;
    }
};
inline bool TerrainSurfaceAt(const std::vector<TerrainSegment>& terrain,float x,float& y){
    bool found=false;
    for(const auto& s:terrain){
        if(x>=s.x0-.001f&&x<=s.x1+.001f){
            const float top=s.HeightAt(x);
            if(!found||top<y){y=top;found=true;}
        }
    }
    return found;
}
inline bool TerrainContinuousBetween(const std::vector<TerrainSegment>& terrain,float a,float b){
    if(a>b)std::swap(a,b);
    float cursor=a,last=0;
    if(!TerrainSurfaceAt(terrain,a,last))return false;
    if(b-a<.001f)return true;
    for(const auto& s:terrain){
        if(s.x1<=cursor+.001f)continue;
        if(s.x0>cursor+.001f)return false;
        if(std::abs(s.HeightAt(cursor)-last)>1.0f)return false;
        cursor=std::min(b,static_cast<float>(s.x1));last=s.HeightAt(cursor);
        if(cursor>=b-.001f)return true;
    }
    return false;
}
inline void ResolveTerrainFeet(const std::vector<TerrainSegment>& terrain,
    float x,float& y,float& velocityY,bool& grounded,int width,int height,
    float previousX,float previousY,bool wasGrounded){
    if(terrain.empty()||velocityY<0.0f)return;
    const float center=x+width/2.0f,oldCenter=previousX+width/2.0f;
    float surface=0,oldSurface=0;
    if(!TerrainSurfaceAt(terrain,center,surface))return;
    const float feet=y+height,oldFeet=previousY+height;
    const bool continuous=TerrainSurfaceAt(terrain,oldCenter,oldSurface)&&
        TerrainContinuousBetween(terrain,oldCenter,center);
    const bool follow=wasGrounded&&continuous&&std::abs(oldFeet-oldSurface)<3.0f&&
        std::abs(surface-oldSurface)<=std::abs(x-previousX)+4.0f;
    if(grounded&&feet<surface-.5f&&!follow)return;
    const bool crossed=(continuous?oldFeet<=oldSurface+.5f:oldFeet<=surface+.5f)&&feet>=surface-.5f;
    if(follow||crossed){y=surface-height;velocityY=0.0f;grounded=true;}
}
#endif
