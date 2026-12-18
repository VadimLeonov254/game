#pragma once
#ifndef MODELMANIPULATION_H
#define MODELMANIPULATION_H
#include "raylib.h"

inline void MeshSmoothen(Mesh& face, int smoothFactor, double smoothCoeff, int widthV){
    
    std::cout << "From the library: " << widthV << '\n';

    std::vector<float> newHeights, tempHeights;
    
    for(int i = 0; i < face.vertexCount*3; i++){
        newHeights.push_back(face.vertices[i]);
    }
    
    for(int k = 0; k < smoothFactor; k++){
        tempHeights = newHeights;
        for(int i = 0; i < face.vertexCount - 1; i++){
            //inner
            if(i > widthV && i < face.vertexCount - widthV && i % widthV != 0 && i % (widthV+1) != 0){
                float yavg = (tempHeights[(i + 1) * 3 + 1] + tempHeights[(i - 1) * 3 + 1] + tempHeights[(i + widthV) * 3 + 1] + tempHeights[(i - widthV) * 3 + 1]) / 4.0f;
                newHeights[i * 3 + 1] += smoothCoeff * (yavg - tempHeights[i * 3 + 1]);
            } 
            
            //top
            if(i < widthV+1 && i > 0){
                float yavg = (tempHeights[(i + 1) * 3 + 1] + tempHeights[(i - 1) * 3 + 1] + tempHeights[(i + widthV) * 3 + 1]) / 3.0f;
                newHeights[i * 3 + 1] += smoothCoeff * (yavg - tempHeights[i * 3 + 1]);
            }
            
            //top-left corner
            if(i == 0){
                float yavg = (tempHeights[(i + 1) * 3 + 1] + tempHeights[(i + widthV) * 3 + 1]) / 2.0f;
                newHeights[i * 3 + 1] += smoothCoeff * (yavg - tempHeights[i * 3 + 1]);
            }
            
            //top-right corner
            if(i == widthV){
                float yavg = (tempHeights[(i - 1) * 3 + 1] + tempHeights[(i + widthV) * 3 + 1]) / 2.0f;
                newHeights[i * 3 + 1] += smoothCoeff * (yavg - tempHeights[i * 3 + 1]);
            }
            
            //right
            if(i > widthV && i % widthV == 0 && i < face.vertexCount){
                float yavg = (tempHeights[(i - 1) * 3 + 1] + tempHeights[(i + widthV) * 3 + 1] + tempHeights[(i - widthV) * 3 + 1]) / 3.0f;
                newHeights[i * 3 + 1] += smoothCoeff * (yavg - tempHeights[i * 3 + 1]);
            }
            
            //left
            if(i % (widthV+1) == 0 && i > widthV){
                float yavg = (tempHeights[(i + 1) * 3 + 1] + tempHeights[(i + widthV) * 3 + 1] + tempHeights[(i - widthV) * 3 + 1]) / 3.0f;
                newHeights[i * 3 + 1] += smoothCoeff * (yavg - tempHeights[i * 3 + 1]);
            }
        }
    }
    
    for(int i = 0; i < face.vertexCount*3; i++){
        face.vertices[i] = newHeights[i];
    }

    UpdateMeshBuffer(face, 0, face.vertices, face.vertexCount * 3 * sizeof(float), 0);

}

inline void MeshUpdateNormals(Mesh& face){
    
    float *vertices = (float *)face.vertices;
    for (int i = 0; i < face.triangleCount; i++) {
        int a = face.indices[i * 3];
        int b = face.indices[i * 3 + 1];
        int c = face.indices[i * 3 + 2];

        Vector3 A = {vertices[a * 3], vertices[a * 3 + 1], vertices[a * 3 + 2]};
        Vector3 B = {vertices[b * 3], vertices[b * 3 + 1], vertices[b * 3 + 2]};
        Vector3 C = {vertices[c * 3], vertices[c * 3 + 1], vertices[c * 3 + 2]};

        Vector3 normal = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(B, A), Vector3Subtract(C, A)));

        for(int v : {a, b, c}) {
            face.normals[v * 3] = normal.x;
            face.normals[v * 3 + 1] = normal.y;
            face.normals[v * 3 + 2] = normal.z;
        }
    }
    
    UpdateMeshBuffer(face, 2, face.normals, face.vertexCount * 3 * sizeof(float), 0);

}

inline void MeshNormalizePosition(Mesh& face, Vector3 position, Vector3 dim){


    for(int i = 0; i < face.vertexCount; i++){
        float v = face.vertices[i*3+2];
        float z1 = std::abs(v) - dim.z/2.0f;
        if(v >= dim.z/2.0f){
            face.vertices[i*3+2] = position.z + z1;
        }else{
            face.vertices[i*3+2] = position.z-z1;
        }
    }
    
    UpdateMeshBuffer(face, 0, face.vertices, face.vertexCount * 3 * sizeof(float), 0);
    MeshUpdateNormals(face);

}

inline BoundingBox GetMeshBoundingBoxEx(Mesh& face, Vector3 position){
    
    Vector3 min = {INFINITY,INFINITY,INFINITY}, max = {-INFINITY,-INFINITY,-INFINITY};
    
    position.y = 0;

    for(int i = 0; i < face.vertexCount; i++){
        Vector3 v = {face.vertices[i*3] + position.x, face.vertices[i*3+1] + position.y, face.vertices[i*3+2] + position.z};

        min.x = std::min(min.x, v.x);
        min.y = std::min(min.y, v.y);
        min.z = std::min(min.z, v.z);

        max.x = std::max(max.x, v.x);
        max.y = std::max(max.y, v.y);
        max.z = std::max(max.z, v.z);
    }

    return {min, max};
}
#endif
