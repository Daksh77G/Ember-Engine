#include "Engine.h"
#include <algorithm>
#include <cmath>

namespace {
void Box(SDL_Renderer* r,int x,int y,int w,int h,SDL_Color c){
    SDL_Rect rect={x,y,w,h};SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);
}
void Branch(SDL_Renderer* r,int ax,int ay,int bx,int by,int thickness,SDL_Color color){
    SDL_SetRenderDrawColor(r,color.r,color.g,color.b,color.a);
    for(int i=-thickness/2;i<=thickness/2;++i)SDL_RenderDrawLine(r,ax+i,ay,bx+i,by);
}
void Grave(SDL_Renderer* r,int x,int floor,int width,int height,int lean,SDL_Color color){
    SDL_SetRenderDrawColor(r,color.r,color.g,color.b,color.a);
    const int radius=width/2;
    for(int row=0;row<height;row+=2){
        int half=radius;
        if(row<radius){
            const int dy=radius-row;
            half=static_cast<int>(std::sqrt(static_cast<float>(std::max(0,radius*radius-dy*dy))));
        }
        const int shift=lean*(height-row)/height;
        SDL_Rect band={x+shift-half,floor-height+row,half*2+1,2};SDL_RenderFillRect(r,&band);
    }
    Box(r,x-width/2-5,floor-4,width+10,7,color);
    const SDL_Color engraving={static_cast<Uint8>(color.r>12?color.r-12:0),
        static_cast<Uint8>(color.g>12?color.g-12:0),static_cast<Uint8>(color.b>12?color.b-12:0),255};
    const int crossX=x+lean/2;
    Box(r,crossX-1,floor-height+18,3,std::max(8,height/4),engraving);
    Box(r,crossX-7,floor-height+24,15,3,engraving);
}
}

void Engine::RenderGraveyardBackdrop(){
    const float time=frontend.clock;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    for(int y=0;y<720;y+=4){
        const float t=y/720.0f;
        Box(renderer,0,y,1280,4,{static_cast<Uint8>(35+27*t),
            static_cast<Uint8>(39+27*t),static_cast<Uint8>(55+26*t),255});
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    const int moonX=1020-static_cast<int>(camera.GetX()*.035f);
    for(int y=-26;y<=26;y+=2){
        const int half=static_cast<int>(std::sqrt(static_cast<float>(26*26-y*y)));
        Box(renderer,moonX-half,125+y,half*2+1,2,{181,180,197,105});
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    for(int layer=0;layer<2;++layer){
        for(int x=0;x<1280;x+=8){
            const float world=x+camera.GetX()*(.07f+layer*.06f);
            const int top=370+layer*90+static_cast<int>(std::sin(world*.006f+layer)*24+
                std::sin(world*.014f)*11);
            Box(renderer,x,top,8,720-top,{static_cast<Uint8>(48-layer*7),
                static_cast<Uint8>(51-layer*7),static_cast<Uint8>(66-layer*8),255});
        }
    }
    for(int layer=0;layer<2;++layer){
        const float factor=layer==0?.28f:.57f;
        const SDL_Color color=layer==0?SDL_Color{39,42,54,255}:SDL_Color{30,34,44,255};
        for(int i=0;i<18;++i){
            const int x=i*230+70+(i%3)*19-static_cast<int>(camera.GetX()*factor);
            if(x < -140||x>1420)continue;
            const int base=640,height=160+(i%4)*29;
            const int direction=i%2?1:-1;
            const int topX=x+direction*16;
            Branch(renderer,x,base,topX,base-height,layer==0?6:9,color);
            Branch(renderer,x+direction*7,base-height/2,x-48,base-height/2-56,4,color);
            Branch(renderer,x-48,base-height/2-56,x-64,base-height/2-83,2,color);
            Branch(renderer,x-48,base-height/2-56,x-73,base-height/2-61,2,color);
            Branch(renderer,topX-direction*4,base-height+45,x+56,base-height+4,4,color);
            Branch(renderer,x+56,base-height+4,x+68,base-height-25,2,color);
            Branch(renderer,x+56,base-height+4,x+84,base-height-2,2,color);
        }
    }
    for(int i=0;i<28;++i){
        const int x=90+i*142-static_cast<int>(camera.GetX()*.72f);
        if(x < -65||x>1345)continue;
        Grave(renderer,x,630,26+(i%3)*5,51+(i%4)*12,
              (i%2?1:-1)*(5+i%5)+(IsGraveyardIntroActive()&&i%3==0?static_cast<int>(std::sin(graveyardIntroTime*15+i)*4):0),{62,64,77,255});
    }
    // Physical lantern posts line up with the existing lit lantern props.
    for(const AreaProp& prop:room.props){
        if(prop.kind!="lantern")continue;
        const int x=static_cast<int>(prop.bounds.x+prop.bounds.w/2-camera.GetX());
        if(x < -100||x>1380)continue;
        const int top=prop.bounds.y-5;
        Box(renderer,x-32,top,6,620-top,{47,39,42,255});
        Box(renderer,x-32,top,36,5,{68,49,44,255});
        Branch(renderer,x-29,top+25,x-6,top+3,3,{53,42,42,255});
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    for(int i=0;i<4;++i){
        const int y=485+i*33+static_cast<int>(std::sin(time*.2f+i)*5);
        Box(renderer,0,y,1280,8,{125,128,147,static_cast<Uint8>(6+i%2*2)});
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
}

void Engine::RenderGraveyardGround(){
    if(currentRoom!=5)return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    for(const SDL_Rect& floor:room.solids){
        if(floor.w<128||floor.h<80)continue;
        const int screenX=static_cast<int>(floor.x-camera.GetX());
        Box(renderer,screenX,floor.y,floor.w,floor.h,{34,34,44,255});
        for(int row=0;row<4;++row){
            const int y=floor.y+row*27;
            if(y>=floor.y+floor.h)break;
            const int offset=row%2?48:0;
            const int first=std::max(0,static_cast<int>((camera.GetX()-floor.x-offset)/96)-1);
            for(int i=first;;++i){
                const int worldX=floor.x+i*96+offset;
                if(worldX>=floor.x+floor.w||worldX-camera.GetX()>1290)break;
                const int x=static_cast<int>(worldX-camera.GetX());
                if(x+96 < -5)continue;
                const int w=std::min(93,floor.x+floor.w-worldX);
                const int h=std::min(24,floor.y+floor.h-y);
                const int variation=(i*17+row*11)%13;
                Box(renderer,x,y,w,h,{static_cast<Uint8>(72+variation),
                    static_cast<Uint8>(71+variation),static_cast<Uint8>(83+variation),255});
                Box(renderer,x,y,w,2,{105,102,117,255});
                Box(renderer,x,y+h-2,w,2,{47,46,57,255});
                if((i+row)%3==0){
                    const int c=x+20+(i*7)%38;
                    Branch(renderer,c,y+2,c+7,y+10,1,{35,34,45,255});
                    Branch(renderer,c+7,y+10,c+3,y+h-1,1,{35,34,45,255});
                }
            }
            // Fill the left edge of staggered rows, avoiding an exposed rectangular gap.
            if(offset)Box(renderer,screenX,y,std::min(offset-3,floor.w),std::min(24,floor.y+floor.h-y),{76,74,88,255});
        }
        Box(renderer,screenX,floor.y,floor.w,2,{112,107,119,255});
        const int start=std::max(0,static_cast<int>((camera.GetX()-floor.x)/79)-1);
        for(int i=start;floor.x+i*79<floor.x+floor.w&&floor.x+i*79-camera.GetX()<1290;++i){
            const int x=static_cast<int>(floor.x+i*79-camera.GetX());
            Branch(renderer,x,floor.y,x-3,floor.y-6,1,{91,79,66,255});
            Branch(renderer,x,floor.y,x+4,floor.y-4,1,{91,79,66,255});
        }
    }
}
