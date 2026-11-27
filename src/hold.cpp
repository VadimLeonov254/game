#include<iostream>
#include "hold.h"
#include "cube.h"
#include<random>

Hold::Hold(Vector3 wallPos, Vector3 offset, Color color): position(wallPos), offset(offset), color(color), isVisible(true){
    wallPosition = offset;
    position.x = position.x + offset.x;
    position.y = position.y + offset.y;
    position.z = position.z + offset.z;
}

Hold::Hold(Vector3 pos, Color color) : position(pos), color(color) {}

void Hold::draw(){
    DrawCube(position, width, height, length, color);
}

BoundingBox Hold::getBoundingBox(){
    Vector3 pos = position;

    return {
        {pos.x - width/2, pos.y - height/2, pos.z - length/2},
        {pos.x + width/2, pos.y + height/2, pos.z + length/2}
    };
}
