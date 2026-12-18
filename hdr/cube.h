#pragma once
#ifndef CUBE_H
#define CUBE_H
#include "raylib.h"
#include "hold.h"
#include "route.h"
#include<vector>
#include "chunk.h"
#include "rockformation.h"
#include "json.hpp"
#include "filesystem"
#include<fstream>

class Hold;
class Route;

class Rockformation;

class Cube{
public:
    
    Vector3 position, rappPosition, playerPosition;

    Model wallModel;
    
    std::vector<Rockformation> rockFormations;

    float width, height, length;
    Color color;
    Vector3 dim = {width, height, length};
    std::vector<Route> routes;
    
    std::vector<Hold> holds, allHolds, additionalHolds;

    int hovered = 0;

    std::vector<Chunk> chunks;

    void generateRoute();
    
    void generateRoutesFromFile(std::string map_file);
    
    int heightV, lengthV;

    void draw();
    void addTexture();
    BoundingBox getBoundingBox();
    BoundingBox getBoundingBoxComp(Vector3 currPosition);

    bool setChunks();
    void generateHolds();
    void StandMeshUp(Mesh& mesh);
    
    BoundingBox heightBB;
         
    int nVec = 0;
};

#endif
