#ifndef COLLISION_H
#define COLLISION_H

class Collision {
public:
    static bool Check(
        float x1, float y1, int w1, int h1,
        float x2, float y2, int w2, int h2
    );
};

#endif
