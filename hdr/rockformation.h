#pragma once
#ifndef ROCKFORMATION_H
#define ROCKFORMATION_H

#include "raylib.h"
#include "cube.h"

class Cube;

class Rockformation{

public:
   
    Rockformation(Cube& wall);

    Vector3 position;

    float width, height, length;

    bool canClimb;

    Model model;

    void draw();
    
    Vector3 getHoldPosition(Vector3& holdPos);
    
    BoundingBox getBoundingBox();

};

#endif
