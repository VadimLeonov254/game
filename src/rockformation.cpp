#include "rockformation.h"
#include "cube.h"
#include<random>
#include<iostream>

Rockformation::Rockformation(Cube& wall){
    
    std::random_device rd;
    std::mt19937 gen(rd());
    
    std::uniform_real_distribution<float> distl(1.0f, wall.length);

    std::uniform_real_distribution<float> disth(5.0f, 20.0f);

    float l = distl(gen);
    float h = disth(gen);

    std::uniform_real_distribution<float> distposz(wall.position.z - wall.length/2.0f + l, wall.position.z + wall.length/2.0f - l);
    
    std::uniform_real_distribution<float> distposy(wall.position.y - wall.height/2.0f + h, wall.position.y + wall.height/2.0f - h);


    position = (Vector3){wall.position.x - disth(gen)/35.0f, distposy(gen), distposz(gen)};
    width = wall.width;

    length = l;
    height = h;
    
    position.y = 15.0f;

    model = LoadModelFromMesh(GenMeshCube(width, height, length));

}


Vector3 Rockformation::getHoldPosition(Vector3& holdPos){
    
    if(holdPos.z > position.z - length/2.0f && holdPos.z < position.z + length/2.0f && holdPos.y > position.y - height/2.0f && holdPos.y < position.y + height/2.0f){
        holdPos.x = position.x - width/2.0f;
    }
    
    return holdPos;

}


void Rockformation::draw(){
    
    DrawModelEx(model, position, position, 12.0f, Vector3{1.0f, 1.0f, 1.0f}, GRAY);

}

BoundingBox Rockformation::getBoundingBox(){
    return {
        { position.x - width/2, position.y - height/2, position.z - length/2 },
        { position.x + width/2, position.y + height/2, position.z + length/2 }
    };
}
