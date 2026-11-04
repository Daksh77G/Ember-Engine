#ifndef CONNECTED_STONE_SURFACES_H
#define CONNECTED_STONE_SURFACES_H
#include <SDL2/SDL.h>
#include <algorithm>
#include <vector>
#include <utility>

struct StoneSurfaceBand {int left,right,y,height;};
inline std::vector<StoneSurfaceBand> BuildStoneSurfaceBands(
    const std::vector<SDL_Rect>& platforms,const std::vector<SDL_Rect>& solids){
    std::vector<StoneSurfaceBand> pieces;
    for(const SDL_Rect& rect:platforms){
        if(rect.w<=rect.h||rect.w<=0||rect.h<=0)continue;
        std::vector<StoneSurfaceBand> exposed={{rect.x,rect.x+rect.w,rect.y,std::min(8,rect.h)}};
        // A cap belongs only to an exposed top, not the floor buried inside a wall.
        for(const SDL_Rect& solid:solids){
            if(solid.w<=0||solid.h<=0||solid.y>=rect.y||solid.y+solid.h<rect.y)continue;
            std::vector<StoneSurfaceBand> next;
            for(const auto& band:exposed){
                const int left=std::max(band.left,solid.x),right=std::min(band.right,solid.x+solid.w);
                if(left>=right){next.push_back(band);continue;}
                if(band.left<left)next.push_back({band.left,left,band.y,band.height});
                if(right<band.right)next.push_back({right,band.right,band.y,band.height});
            }
            exposed=std::move(next);
            if(exposed.empty())break;
        }
        pieces.insert(pieces.end(),exposed.begin(),exposed.end());
    }
    std::sort(pieces.begin(),pieces.end(),[](const StoneSurfaceBand&a,const StoneSurfaceBand&b){
        if(a.y!=b.y)return a.y<b.y;
        if(a.height!=b.height)return a.height<b.height;
        if(a.left!=b.left)return a.left<b.left;
        return a.right<b.right;
    });
    std::vector<StoneSurfaceBand> joined;
    for(const auto& band:pieces){
        if(!joined.empty()&&joined.back().y==band.y&&joined.back().height==band.height&&band.left<=joined.back().right){
            joined.back().right=std::max(joined.back().right,band.right);
        }else joined.push_back(band);
    }
    return joined;
}
#endif
