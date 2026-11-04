#ifndef TOWN_RESIDENT_H
#define TOWN_RESIDENT_H
struct TownResident {
    float x,left,right,speed,idle,walkClock;
    int kind,direction,turns;
    bool moving;
};
#endif
