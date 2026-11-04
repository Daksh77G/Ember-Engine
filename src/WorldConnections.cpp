#include "WorldConnections.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <utility>

bool LoadWorldConnections(int sourceRoom,int sourceWidth,std::vector<WorldConnection>& result){
    std::ifstream registry("assets/areas/world.txt");
    if(!registry){std::cerr<<"Cannot read world registry\n";return false;}
    std::map<int,int> widths;std::string line;
    while(std::getline(registry,line)){
        line=line.substr(0,line.find('#'));std::istringstream row(line);row>>std::ws;
        if(row.eof())continue;
        int id;std::string filename,extra;
        if(!(row>>id>>filename)||id<0||(row>>extra)||widths.count(id)||
            filename.find("..")!=std::string::npos||filename.find('/')!=std::string::npos)return false;
        std::ifstream area("assets/areas/"+filename);if(!area)return false;
        int width=-1;std::string areaLine;
        while(std::getline(area,areaLine)){
            areaLine=areaLine.substr(0,areaLine.find('#'));std::istringstream fields(areaLine);std::string key;
            if(fields>>key&&key=="width"){
                if(width!=-1||!(fields>>width)||width<1280)return false;
            }
        }
        if(width<1280)return false;widths[id]=width;
    }
    if(!widths.count(sourceRoom)||widths[sourceRoom]!=sourceWidth)return false;
    std::ifstream input("assets/areas/connections.txt");
    if(!input){std::cerr<<"Cannot read assets/areas/connections.txt\n";return false;}
    std::vector<WorldConnection> selected;std::set<std::string> ids;int number=0;
    while(std::getline(input,line)){
        ++number;line=line.substr(0,line.find('#'));std::istringstream row(line);row>>std::ws;if(row.eof())continue;
        WorldConnection c;std::string tag,activation,requirement,transition,marker,extra;
        auto fail=[&](){std::cerr<<"Invalid world connection at line "<<number<<'\n';return false;};
        if(!(row>>tag>>c.id>>c.sourceRoom>>c.targetRoom>>c.hitbox.x>>c.hitbox.y>>c.hitbox.w>>c.hitbox.h>>
            c.spawnX>>c.spawnY>>activation>>requirement>>transition>>marker)||tag!="link"||(row>>extra))return fail();
        if(c.id.empty()||c.id.size()>64||!ids.insert(c.id).second)return fail();
        for(char ch:c.id)if(!((ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')||ch=='_'))return fail();
        if(!widths.count(c.sourceRoom)||!widths.count(c.targetRoom)||c.sourceRoom==c.targetRoom)return fail();
        if(c.hitbox.x<0||c.hitbox.y<0||c.hitbox.w<=0||c.hitbox.h<=0||
            static_cast<long long>(c.hitbox.x)+c.hitbox.w>widths[c.sourceRoom]||
            static_cast<long long>(c.hitbox.y)+c.hitbox.h>720)return fail();
        if(!std::isfinite(c.spawnX)||!std::isfinite(c.spawnY)||c.spawnX<0||c.spawnY<0||
            c.spawnX+64>widths[c.targetRoom]||c.spawnY+64>720)return fail();
        if(activation=="auto")c.activation=WorldActivation::AUTOMATIC;
        else if(activation=="up")c.activation=WorldActivation::INTERACT_UP;else return fail();
        if(requirement=="none")c.requirement=WorldGate::NONE;
        else if(requirement=="prison")c.requirement=WorldGate::PRISON_BROKEN;
        else if(requirement=="gravebound")c.requirement=WorldGate::GRAVEBOUND_DEFEATED;else return fail();
        if(transition=="instant")c.transition=WorldTransition::INSTANT;
        else if(transition=="fade")c.transition=WorldTransition::FADE;else return fail();
        if(marker=="portal")c.drawMarker=true;else if(marker=="hidden")c.drawMarker=false;else return fail();
        if(c.sourceRoom==sourceRoom)selected.push_back(c);
    }
    if(ids.empty()){std::cerr<<"World connection table is empty\n";return false;}
    static bool reported=false;
    if(!reported){std::cout<<"World connections ready: "<<ids.size()<<" fixed routes\n";reported=true;}
    result=std::move(selected);return true;
}
