#include "cube.h"
#include "hold.h"
#include "chunk.h"
#include<iostream>
#include<random>
#include<vector>
#include<algorithm>
#include "raymath.h"
#include<utility>
#include<memory>
#include "json.hpp"
#include "filesystem"
#include<fstream>
#include<cmath>
#include "modelmanipulation.h"
#include "raymath.h"
#include "obb.h"

using json = nlohmann::json;
namespace fs = std::filesystem;

BoundingBox Cube::getBoundingBox(Vector3 currPosition){
    /*
    std::cout << "wall pos x: " << position.x << '\n';
    return{ 
        {position.x - length/2 + pposition.x - 0.5f, position.y - height/2 + pposition.y - 0.9f, position.z - width/2 + pposition.z - 0.5f}, 
        {position.x - length/2 + pposition.x + 0.5f, position.y - height/2 + pposition.y + 0.9f, position.z - width/2 + pposition.z + 0.5f}};
    */
    
    if(playerPosition != currPosition){
        std::vector<float> coords;
        nVec = 0;
        playerPosition = currPosition;
        
        Mesh collisionMesh, face = wallModel.meshes[0];
        
        //if(nVec == 0){
            for(int i = 0; i < face.vertexCount; i++){
                Vector3 vertPos {face.vertices[i*3], face.vertices[i*3+1], face.vertices[i*3+2]}; 
                if(Vector3Distance(vertPos, playerPosition) > 5.0f){
                    continue;
                }
                
                bool checkY = face.vertices[i*3+1] <= playerPosition.y + 0.9f && face.vertices[i*3+1] > playerPosition.y - 1.8f;
                bool checkX = face.vertices[i*3] <= playerPosition.x + 1.7f && face.vertices[i*3] >= playerPosition.x - 1.7f;
                bool checkZ = face.vertices[i*3+2] <= playerPosition.z + 1.7f && face.vertices[i*3+2] >= playerPosition.z - 1.7f;
                
                if(checkY && checkX && checkZ){         
                    nVec++;
                    coords.push_back(face.vertices[i*3]);
                    coords.push_back(face.vertices[i*3 + 1]);
                    coords.push_back(face.vertices[i*3 + 2]);

                    std::cout << "Added smth" << '\n';        
                }
            }
            collisionMesh.vertexCount = nVec;
            collisionMesh.vertices = (float*)MemAlloc(nVec*3 * sizeof(float));
            
            for(int i = 0; i < nVec; i++){
                collisionMesh.vertices[i*3] = coords[i*3];
                collisionMesh.vertices[i*3+1] = coords[i*3+1];
                collisionMesh.vertices[i*3+2] = coords[i*3+2];
            }

            /*
            for(int i = 0; i < face.vertexCount; i++){
                bool checkY = face.vertices[i*3+1] <= playerPosition.y && face.vertices[i*3+1] > playerPosition.y - 0.8f;
                if(checkY){
                    collisionMesh.vertices[i*3] = face.vertices[i*3];
                    collisionMesh.vertices[i*3+1] = face.vertices[i*3+1];
                    collisionMesh.vertices[i*3+2] = face.vertices[i*3+2];
                }
            }
            */    
        //}
        heightBB = GetMeshBoundingBox(collisionMesh);
        /*
        heightBB = {
            {position.x - width/2 + playerPosition.x - 0.7f, position.y - height/2 + playerPosition.y - 0.9f, position.z - length/2 + playerPosition.z - 0.7f},
            {position.x - width/2 + playerPosition.x + 0.7f, position.y - height/2 + playerPosition.y + 0.9f, position.z - length/2 + playerPosition.z + 0.7f}
        };
        */
        return heightBB;
    }else{
        return heightBB;
    }
    //std::cout << "heightmesh vertexCount: " << collisionMesh.vertexCount << '\n';
    
}

void Cube::generateHolds(){
    
    Mesh face = wallModel.meshes[0];
    int widthV = lengthV;
    if (face.colors == nullptr) {
        face.colors = (unsigned char*)MemAlloc(face.vertexCount * 4 * sizeof(unsigned char));
    }    
    for(int i = 0; i < face.vertexCount-1; i+= 1){
        if(i > widthV && i < face.vertexCount - widthV && i % widthV != 0 && i % (widthV+1) != 0){
            float zavg = (face.vertices[(i + 1) * 3 + 2] + face.vertices[(i - 1) * 3 + 2] + face.vertices[(i + widthV) * 3 + 2] + face.vertices[(i - widthV) * 3 + 2]) / 4.0f;
            float x = face.vertices[i*3], y = face.vertices[i*3+1], z = face.vertices[i*3+2];
            if(z > zavg){
                Hold hold(position, Vector3{x,y,z}, GRAY);
                allHolds.push_back(hold);
            }
        }
        
    } 
}

void Cube::draw(){
    //BeginShaderMode(shader);
    DrawModel(wallModel, position, 1.0f, BROWN);
   //EndShaderMode();
    /*
    for(int i = 0; i < allHolds.size(); i++){
        allHolds[i].draw();
    }
    */
    std::cout << allHolds.size() << '\n';
}

void Cube::addTexture(){
    
    Mesh face = wallModel.meshes[0];

    int parts = 10;
    std::random_device rd;
    std::mt19937 gen(rd());
    
    std::uniform_real_distribution<float> distf(-8.0f, 8.0f), disth(-height/2, height/2), distl(-length/2, length/2);
    std::uniform_real_distribution<> distr(-1, 2);
    std::uniform_real_distribution<float> distd(-0.1f, 0.1f), distdis(40, 55);

    std::uniform_int_distribution<> disti(1, 3), dist_parts(25, 75);
    
    parts = 2*dist_parts(gen);
    
    for(int j = 0; j < 20; j++){
    
        float x = distl(gen), z = disth(gen);
    
        float dis = distdis(gen);

        for(int k = 0; k < parts-1; k++){
        
            float ang = 360.0f / parts;
        
            float min_angle = k * ang * 3.14159265f / 180.0f;
            float max_angle = (k+1) * ang * 3.14159265f / 180.0f;
            
            //std::cout << max_angle << '\n';

            float disp = distd(gen);
            
            for(int i = 0; i < face.vertexCount; i++){
            
                float dx1 = x - face.vertices[i * 3];
                float dz1 = z - face.vertices[i * 3 + 2];
                
                float angle = std::atan2(dx1, dz1);

                if(angle < 0) angle += 2 * 3.14159265f;

                if(dx1 * dx1 + dz1 * dz1 <= dis * dis){
                    if(angle >= min_angle && angle < max_angle){
                        face.vertices[i * 3 + 1] -= 0.5f + disp;
                    }
                }
            }
        
            if(dis <= 0.0f){
                dis += std::abs(distf(gen));
            }else{
                dis += distf(gen);
            }
        }
        
        if(disti(gen) % 2 == 0){ 
            MeshSmoothen(face, 4, 0.35f, lengthV);
        }
    }
    
    MeshSmoothen(face, 4, 0.35f, lengthV);
    
    std::cout << "Actual:" << lengthV << '\n';
    
    float rad = 90 * (PI / 180.0f);
    float cosTheta = cosf(rad);
    float sinTheta = sinf(rad);
    
    for (int i = 0; i < face.vertexCount; i++){
        float newY = face.vertices[i * 3 + 1] * cosTheta - face.vertices[i * 3 + 2] * sinTheta;
        float newZ = face.vertices[i * 3 + 1] * sinTheta + face.vertices[i * 3 + 2] * cosTheta;
        face.vertices[i * 3 + 1] = newY;
        face.vertices[i * 3 + 2] = newZ;
    }
    
    /*
    for(int i = 0; i < face.vertexCount; i++){
        float newY = position.y - (face.vertices[i * 3] - position.x);
        float newX = position.x - (face.vertices[i * 3 + 1] - position.y);
    
        face.vertices[i*3+1] = newY;
        face.vertices[i*3] = newX;
    }
    */
    
    //MeshNormalizePosition(face, position, dim);

    MeshUpdateNormals(face);
    
    generateHolds();
    
    getBoundingBox(position);

    UpdateMeshBuffer(face, 0, face.vertices, face.vertexCount * 3 * sizeof(float), 0);
    UpdateMeshBuffer(face, 2, face.normals, face.vertexCount * 3 * sizeof(float), 0);
    wallModel = LoadModelFromMesh(face);
    
}



void Cube::generateRoutesFromFile(std::string map_file){
    std::ifstream file(map_file);

    if(!file.is_open()){std::cerr << "Couldn't open file" << '\n';}
    
    std::vector<Hold> holds;
    json data = json::parse(file);

    try{
    
        for(const auto& routefile : data["routes"]){
            if(holds.size() > 0){
                holds.clear();
            }
            for(const auto& hold : routefile["route"]["holds"]){
                Hold h = Hold(position, (Vector3){(float)hold["holdX"], (float)hold["holdY"] - position.y, (float)hold["holdZ"] - position.z}, LIGHTGRAY);
                holds.push_back(h);
            }

            Route route(holds);
            route.grade = routefile["route"]["grade"];
            routes.push_back(route);
    
            for(int i = 0; i < holds.size(); i++){
                holds[i].parentRoute = std::make_shared<Route>(route);
            }
        }

        if(additionalHolds.size() > 0){
            additionalHolds.clear();
        }
 
        for(const auto& hold : data["AdditionalHolds"]){
            Hold h = Hold(position, (Vector3){(float)hold["holdX"], (float)hold["holdY"] - position.y, (float)hold["holdZ"] - position.z}, LIGHTGRAY);
            additionalHolds.push_back(h);
        }

    }catch(const json::parse_error& e){
        std::cerr << "Could not parse the file" << e.what() << '\n';
    }

}

void Cube::generateRoute(){
    
    int outOfBound = 0;

    float maxDist = 0.0f;

    std::vector<Hold> holds;

    std::random_device rd;
    std::mt19937 gen(rd());

    float margin = 0.5f;

    std::uniform_real_distribution<float> distZ(-1.3f, 1.3f);
    std::uniform_real_distribution<float> distY(0.5f, 1.3f);
   
    std::uniform_real_distribution<float> distAddY(-0.5f, 1.3f);

    std::uniform_real_distribution<float> distR(-1.3f, 1.3f);
    
    std::uniform_real_distribution<float> distW(-length/2.0f, length/2.0f);

    std::uniform_int_distribution<int> distS(1,2);
    

    Vector3 lastPos = {position.x - width/2, -height/2, position.z + distW(gen)};
    
    while(lastPos.y < height/2){        
        Vector3 newPos = {position.x - width/2, lastPos.y + distY(gen), lastPos.z + distZ(gen)};
        
        float disp = distR(gen);
        int diss = distS(gen);

        if(maxDist < Vector3Distance(newPos, lastPos)){
            maxDist = Vector3Distance(newPos, lastPos);
        }

        lastPos = newPos;
        Color col;        

        if(lastPos.y + 0.2f <= height/2){

            if(lastPos.z >= length/2 - 0.1f){
                lastPos.z -= 2*(lastPos.z - length/2) + 0.2f;
            }
            
            if(lastPos.z <= -length/2 + 0.1f){
                lastPos.z += 2*(-length/2 - lastPos.z) + 0.2f;
            }
            

            Hold h = Hold(position, lastPos, LIGHTGRAY);
            
            for(int i = 0; i < rockFormations.size(); i++){
                h.position = rockFormations[i].getHoldPosition(h.position); 
            }

            holds.push_back(h);
        }

        Vector3 addPos = {lastPos.x, lastPos.y + distAddY(gen), lastPos.z + distZ(gen)};

        if(addPos.y + 0.2f <= height/2){
            if(addPos.z >= length/2 - 0.1f){
                addPos.z -= 2*(addPos.z - length/2) + 0.2f;
            }
            
            if(addPos.z <= -length/2 + 0.1f){
                addPos.z += 2*(-length/2 - addPos.z) + 0.2f;
            }
            Hold h = Hold(position, addPos, LIGHTGRAY);
            additionalHolds.push_back(h);
        }
    }
    
    //std::cout << "all good" << '\n';

    Route route(holds);
    route.grade = maxDist;
    
    //std::cout << "weeell " << route.grade << '\n';
    //std::cout << outOfBound << '\n';

    routes.push_back(route);
    
    for(int i = 0; i < holds.size(); i++){
        holds[i].parentRoute = std::make_shared<Route>(route);
    }
    
    //std::cout << "cooked" << '\n';
        
}

bool Cube::setChunks(){
    chunks.clear();
    
    /*
    for(int k = 1; k < 1+height/10; k++){
        std::vector<Hold> temp;
        for(int i = 0; i < routes.size(); i++){
            for(int j = 0; j < routes[i].holds_route.size(); j++){
                if(routes[i].holds_route[j].position.y >= 10.0f*(k-1) && routes[i].holds_route[j].position.y < 10.0f*k){
                    temp.push_back(routes[i].holds_route[j]);
                }
            }
        }
        for(int i = 0; i < additionalHolds.size(); i++){
            if(additionalHolds[i].position.y >= 10.0f*(k-1) && additionalHolds[i].position.y < 10.0f*k){
                temp.push_back(additionalHolds[i]);
            }
        }
        Chunk chunk;
        chunk.holds_chunk = std::move(temp);
        chunks.push_back(chunk);
    }
    */

    for(int i = 0; i < 1+height/10; i++){
        std::vector<Hold> temp;
        for(int k = 0; k < allHolds.size(); k++){
            if(allHolds[k].position.y >= 10.0f*(i-1) && allHolds[k].position.y < 10.0f*i){
                temp.push_back(allHolds[k]);
            }
        }
        Chunk chunk;
        chunk.holds_chunk = std::move(temp);
        chunks.push_back(chunk);
    }
    return true;
}

BoundingBox Cube::getBoundingBox(){
    return { 
        { position.x - length/2, position.y - height/2, position.z - width/2 },
        { position.x + length/2, position.y + height/2, position.z + width/2 }
    };
}

/*
BoundingBox Cube::getBoundingBox(int a){
    return { 
        { position.x - length/2, position.y - height/2, position.z - width/2 },
        { position.x + length/2, position.y + height/2, position.z + width/2 }
    };
}
*/

