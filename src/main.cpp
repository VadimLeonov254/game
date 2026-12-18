#include<iostream>
#include "raylib.h"
#include "raymath.h"
#include<cmath>
#include "cube.h"
#include "player.h" 
#include "hold.h"
#include "climbing.h"
#include<vector>
#include<random>
#include<filesystem>
#include "rlgl.h"
#include "environment.h"
#include<fstream>
#include "json.hpp"
#include "ui.h"
#include<string>
#include<vector>
#include "button.h"
#include "rlights.h"
#include "chrono"
#include "thread"
#include "modelmanipulation.h"

using json = nlohmann::json;


#define NANOSVG_IMPLEMENTATION         
#include "nanosvg.h"

#define NANOSVGRAST_IMPLEMENTATION
#include "nanosvgrast.h"


#if defined(PLATFORM_DESKTOP)
    #define GLSL_VERSION            330
#else   
    #define GLSL_VERSION            100
#endif


enum class Screen{
    
    MENU,
    GAME,
    PAUSE

};

enum class Menu{

    MAIN,
    MAPS

};


enum class Pause{

    SETTINGS

};

namespace fs = std::filesystem;
using namespace std::chrono_literals;


static Image LoadImageSVG(const char *fileName, int width, int height);
std::string generateMap(Player& player, Cube& wall, Climbing& climbing);
int main(void){
    
    fs::path maps_folder = "maps";
    
    std::vector<fs::directory_entry> map_files;
    
    std::vector<Button> mapButtons;
    
    std::vector<Button> mapCloseButtons;

    if(fs::exists("maps") && fs::is_directory("maps")){
        for(auto& entry : fs::directory_iterator("maps")){
            map_files.push_back(entry);
        }
    }else{
        std::cerr << "Directory does not exist." << std::endl;
    }
    

    SetConfigFlags(FLAG_WINDOW_TOPMOST | FLAG_WINDOW_UNDECORATED | FLAG_MSAA_4X_HINT);
    InitWindow(GetMonitorWidth(0), GetMonitorHeight(0), "the_climb"); 
    
    SetExitKey(0); 
    bool closeGame = false;

    Screen CurrentScreen = Screen::MENU;
    
    Menu CurrentMenu = Menu::MAIN;
    
    Pause CurrentPause = Pause::SETTINGS;

    Image imageLogo = LoadImageSVG("res/RCKCLMB.svg", 600, 300);

    Texture2D logo = LoadTextureFromImage(imageLogo);

    Button StartButton = Button(GetScreenWidth() * 0.1f, GetScreenHeight() * 0.05f, GetScreenWidth() * 0.45f, GetScreenHeight() * 0.3f, WHITE);
    
    Button GameButton = Button(GetScreenWidth() * 0.45f, GetScreenHeight() * 0.35f, GetScreenWidth() * 0.1f, GetScreenHeight() * 0.055f, WHITE);
    
    Button NewGameButton = Button(GetScreenWidth() * 0.1f, GetScreenHeight() * 0.05f, GetScreenWidth() * 0.45f, GetScreenHeight() * 0.3f, WHITE);
    
    Button BackButton = Button(GetScreenWidth() * 0.1f, GetScreenHeight() * 0.05f, GetScreenWidth() * 0.055f, GetScreenWidth() * 0.055f, WHITE);
    
    Button ContinueButton = Button(GetScreenWidth() * 0.1f, GetScreenHeight() * 0.05f, GetScreenWidth() * 0.45f, GetScreenHeight() * 0.3f, WHITE);
    
    Button SaveAndExitButton = Button(GetScreenWidth() * 0.1f, GetScreenHeight() * 0.05f, GetScreenWidth() * 0.45f, GetScreenHeight() * 0.3f, WHITE);

    
    for(int i = 0; i < map_files.size(); i++){
        Button button = Button(GetScreenWidth() * 0.1f, GetScreenHeight() * 0.05f, GetScreenWidth() * 0.45f, GetScreenHeight() * 0.4f + GetScreenHeight() * 0.06f*i, WHITE);
        Button closeButton = Button(GetScreenHeight() * 0.05f, GetScreenHeight() * 0.05f, button.width + GetScreenWidth() * 0.45f, GetScreenHeight() * 0.4f + GetScreenHeight() * 0.06f*i, (Color){179, 0, 0, 255});
        
        mapButtons.push_back(button);
        mapCloseButtons.push_back(closeButton);
    }
    
    int lastMapSize = map_files.size();

    int currSeed;    

    Font font = LoadFontEx("res/Naked Power Bd.otf", 100, NULL, 0);

    Player player;
    Climbing climbing;

    Ui ui;

    Environment env;

    Cube wall;
    
    Chunk ch;

    bool isSet;

    std::random_device rd;

    std::mt19937 gen(rd());

    std::vector<Hold> holds;

    std::vector<Hold> holds_map;

    int tot = 0;

    Vector2 lastPos;
    Vector2 nextPos;

    bool showMsg = false;

    player.camera.projection = CAMERA_PERSPECTIVE;

    Camera camera = player.camera;

    int cameraMode = CAMERA_FIRST_PERSON;
    
    
    env.LoadSkybox("res/skybox.png");

    DisableCursor();

    SetTargetFPS(85);
    
    Shader wallShader = LoadShader(TextFormat("res/shaders/granite.vs", GLSL_VERSION),
                                   TextFormat("res/shaders/granite.fs", GLSL_VERSION));

    Shader shader = LoadShader(TextFormat("res/shaders/normalmap.vs", GLSL_VERSION),
                               TextFormat("res/shaders/normalmap.fs", GLSL_VERSION));

    shader.locs[SHADER_LOC_MAP_NORMAL] = GetShaderLocation(shader, "normalMap");
    shader.locs[SHADER_LOC_VECTOR_VIEW] = GetShaderLocation(shader, "viewPos");

    
    env.LoadGround(shader);
    
    std::string currMap;

    Vector3 lightPosition = { -10.0f, 100.0f, 10.0f };
    int lightPosLoc = GetShaderLocation(shader, "lightPos");    

    float specularExponent = 1.0f;
    int specularExponentLoc = GetShaderLocation(shader, "specularExponent");

    int useNormalMap = 0;
    int useNormalMapLoc = GetShaderLocation(shader, "useNormalMap"); 

    Vector3 mapPosition = {0.0f, 0.0f, 0.0f};
    
    json jsonObj;
    
    bool justSwitched = false;

    while(!closeGame){
    
        if (IsKeyPressed(KEY_P)) {
            TakeScreenshot("screenshot.png");
        }

        if(IsKeyDown(KEY_LEFT_ALT) && IsKeyDown(KEY_F4)){
            closeGame = true;
        }

        switch(CurrentScreen){
            case Screen::MENU:{
                
                
                ShowCursor();
                switch(CurrentMenu){
                    case Menu::MAIN:{
                        if(GameButton.isClicked()){
                            CurrentMenu = Menu::MAPS;
                        }         
                    } break;
                    
                    case Menu::MAPS:{
                       /* 
                        if(fs::exists("maps") && fs::is_directory("maps") && !fs::is_empty("maps")){
                            for(auto& entry : fs::directory_iterator("maps")){
                                map_files.push_back(entry);
                            }
                        }else{
                            std::cerr << "Directory does not exist." << std::endl;
                        }
                       */
                       /* 
                        if(justSwitched == true){
                            std::this_thread::sleep_for(1000ms);
                        }
                
                        justSwitched = false;
                        */
                        
                        if(BackButton.isClicked()){
                            CurrentMenu = Menu::MAIN;
                        }

                        //std::cout << map_files.size() << '\n';
                        if(NewGameButton.isClicked()){
                            player.createMap = true;
                            currMap = generateMap(player, wall, climbing);
                            fs::directory_entry map_entry{"maps/" + currMap};
                            map_files.push_back(map_entry);
                            Button button = Button(GetScreenWidth() * 0.1f, GetScreenHeight() * 0.05f, GetScreenWidth() * 0.45f, GetScreenHeight() * 0.4f + GetScreenHeight() * 0.06f * (map_files.size()-1), WHITE);
                            Button closeButton = Button(GetScreenHeight() * 0.05f, GetScreenHeight() * 0.05f, button.width + GetScreenWidth() * 0.45f, GetScreenHeight() * 0.4f + GetScreenHeight() * 0.06f * (map_files.size() - 1), (Color){179, 0, 0, 255});
        
                            mapButtons.push_back(button);
                            mapCloseButtons.push_back(closeButton);

                            CurrentScreen = Screen::GAME;
                        }

                    } break;    
                }
            } break;
            
            case Screen::GAME:{
                
                if(IsKeyPressed(KEY_ESCAPE)){
                    CurrentScreen = Screen::PAUSE;            
                }

                if(IsKeyPressed(KEY_T)){
                    player.takeToTheTop(wall);
                }
                
                if(IsKeyPressed(KEY_F) && Vector3Distance(player.position, wall.rappPosition) <= 3.0f){
                    player.rappDown(wall);
                }

                float dt = GetFrameTime();
        
                Vector3 prevPos = player.position;
                Vector3 prevVel = player.velocity;
        
                if(ui.mapIsClosed == true){
                    
                    player.update(dt);
                    if(player.isRappelling == false){
                        player.applyMovement(dt);
                    }else{
                        player.applyMovementRappelling(dt);
                        /*
                        if(player.position.y == wall.height/2.0f){
                            generateWall(player, wall, climbing);
                        }
                        */
                    }
                    DisableCursor();
                    player.applyCollision(dt, wall);
                    //player.applyCollisionFormation(dt, wall);
                }else{
                    ShowCursor();
                } 
                climbing.update(player, wall.chunks);

                ch = wall.chunks[player.currChunk];
                
                //std::cout << "hold position to check: " << wall.routes[0].holds_route[0].position.x << '\n'; 
            } break;

            case Screen::PAUSE:{
                
                ShowCursor();
                if(IsKeyPressed(KEY_ESCAPE) || ContinueButton.isClicked()){
                    CurrentScreen = Screen::GAME;
                }
                
                if(SaveAndExitButton.isClicked()){
                    player.savePlayerToFile(currMap);
                    justSwitched = true;
                    ui.mapIsClosed = true;
                    CurrentScreen = Screen::MENU;
                }

            } break;
        }
        
        BeginDrawing();
        
            switch (CurrentScreen){
                
                case Screen::MENU:{
                    ClearBackground(BLACK);
                    
                    DrawTextureEx(logo, (Vector2){GetScreenWidth()*0.5f-logo.width*0.5f, GetScreenHeight()*0.15f-logo.height*0.5f}, 0.0f, 1.0f, WHITE);                

                    if(IsKeyDown(KEY_LEFT_CONTROL)){
                        DrawLineV((Vector2){GetScreenWidth()*0.5f, 0.0f}, (Vector2){GetScreenWidth()*0.5f, (float)GetScreenHeight()}, PINK);
                    }

                    switch(CurrentMenu){
                        case Menu::MAIN:{
                            StartButton.drawButtonText(50.0f, font, "Play", "center", "center", BLACK);
                        } break;

                        case Menu::MAPS:{
                            NewGameButton.drawButtonText(40.0f, font, "New Game", "center", "center", BLACK);

                            BackButton.drawButton();
                            if(fs::exists(maps_folder) && fs::is_directory(maps_folder)){
                                for(int i = 0; i < map_files.size(); i++){
                                    if(fs::is_regular_file(map_files[i])){
                                        mapButtons[i].drawButtonText(25.0f, font, map_files[i].path().filename().string().c_str(), "center", "center", BLACK);
                                        mapCloseButtons[i].drawButtonText(50.0f, font, "X", "center", "center", (Color){97, 16, 16, 255}); 

                                        if(mapButtons[i].isClicked()){
                                            //std::cout << map_files[i].path().filename().string().c_str() << '\n';
                                            currMap = map_files[i].path().filename().string().c_str();
                                            //player.loadPlayerFromFile(currMap);
                                            wall = climbing.generateWallFromFile(currMap);
                                            isSet = wall.setChunks();
                                            CurrentScreen = Screen::GAME;
                                        }

                                        if(mapCloseButtons[i].isClicked()){
                                            //std::cout << map_files[i].path().filename().string().c_str() << '\n';
                                            fs::remove("maps/"+map_files[i].path().filename().string());
                                            map_files.erase(map_files.begin() + i);
                                        }

                                        //DrawText(map_files[i].path().filename().string().c_str(), GetScreenWidth()/2, GetScreenHeight()/2 + i * 10, 5, WHITE);
                                        //std::cout << "File: " << map_files[i].path().filename() << "\n";
                                    }
                                }
                            }else{
                                std::cerr << "Path does not exist or is not a directory.\n";
                            }

                        } break;

                    }

                } break;
                
                case Screen::GAME:{
                    ClearBackground(WHITE);

                    float lightPos[3] = {lightPosition.x, lightPosition.y, lightPosition.z};
                    SetShaderValue(shader, lightPosLoc, lightPos, SHADER_UNIFORM_VEC3);
                    float camPos[3] = {camera.position.x, camera.position.y, camera.position.z};
                    SetShaderValue(shader, shader.locs[SHADER_LOC_VECTOR_VIEW], camPos, SHADER_UNIFORM_VEC3);

                    SetShaderValue(shader, specularExponentLoc, &specularExponent, SHADER_UNIFORM_FLOAT);

                    SetShaderValue(shader, useNormalMapLoc, &useNormalMap, SHADER_UNIFORM_INT);
                    
                    env.ApplySunlight(wall.wallModel, shader);

                    BeginMode3D(player.camera);
            
                    rlDisableBackfaceCulling();
                    rlDisableDepthMask();
                    DrawModel(env.skybox, (Vector3){0.0f, 0.0f, 0.0f}, 1.0f, WHITE);
                    rlEnableBackfaceCulling();
                    rlEnableDepthMask();
                    
                    DrawModelWires(wall.wallModel, wall.position, 1.0f, DARKGREEN);

                    DrawSphereWires(lightPosition, 0.2f, 8, 8, ORANGE);
                    DrawBoundingBox(wall.heightBB, RED); 
                    DrawBoundingBox(GetMeshBoundingBox(wall.wallModel.meshes[0]), BLUE);
                    DrawBoundingBox(wall.getBoundingBox(), GREEN);
                    DrawBoundingBox(GetMeshBoundingBoxEx(wall.wallModel.meshes[0], wall.position), PINK);
                    BeginShaderMode(shader);
                        wall.draw();
                        //DrawModel(env.ground, mapPosition, 1.0f, (Color) {0, 128, 0, 255});
                    EndShaderMode();
                    
                    DrawCube((Vector3){wall.position.x, 0.5f, wall.position.z}, 1.0f, 1.0f, 1.0f, RED);

                    //Model slabModel = LoadModelFromMesh(GenMeshCube(20.0f, 10.0f, 20.0f));
           
                    //DrawModelEx(slabModel, wall.position, (Vector3){ 0.5f, 1.0f, 0.0f }, 35.0f, (Vector3){ 1.0f, 1.0f, 1.0f }, PINK);

                    //std::cout << "routes: " << wall.routes.size() << '\n';
                    
                    /*
                    for(int i = 0; i < wall.routes.size(); i++){
                        //std::cout << "hold position to check 2: " << wall.routes[0].holds_route[0].position.x << '\n'; 
                        for(int k = 0; k < wall.routes[i].holds_route.size(); k++){
                            wall.routes[i].holds_route[k].draw();
                            //std::cout << "hold position: " << wall.routes[i].holds_route[k].position.x << '\n'; 
                        }
                    }
                    
                    for(int i = 0; i < wall.additionalHolds.size(); i++){
                        wall.additionalHolds[i].draw();
                    }
                    */

                    DrawCube(wall.rappPosition, 1.0f, 1.0f, 1.0f, PINK); 
                    climbing.drawLimbs(player);

                    EndMode3D();
                    
                    ui.drawDebug(player, wall, ch);

                    if(isSet){DrawText("Chunks has been generated!", 10, 190, 20, RED);}
                    ui.drawCrosshair(player);
                    ui.drawMap(wall, player);  
                } break;
                case Screen::PAUSE:{
                    ClearBackground(BLACK);
                    ContinueButton.drawButtonText(45.0f, font, "Continue", "center", "center", BLACK);                    
                    SaveAndExitButton.drawButtonText(35.0f, font, "Save & Exit", "center", "center", BLACK);
                } break;
            }
        EndDrawing();
    }
    CloseWindow();
}

std::string generateMap(Player& player, Cube& wall, Climbing& climbing){
    
    int currSeed;
        
    std::random_device rd;

    std::mt19937 gen(rd());
    
    json jsonObj;
    
    bool isSet;

    std::string currMap;

    if(player.createMap == true){
        //std::cout << "just spawned" << '\n';
        wall = climbing.generateWall();
        wall.addTexture();
        std::cout << "generated" << '\n';

        isSet = wall.setChunks();
        //std::cout << "well" << '\n';
        player.isTopped = false;
                    
        std::cout << wall.chunks.size() << '\n';
                    
        //std::cout << wall.routes.size() << '\n';
        jsonObj["wall"] = {
            {"width", wall.width},
            {"height", wall.height},
            {"length", wall.length},
            {"wallX", wall.position.x},
            {"wallY", wall.position.y},
            {"wallZ", wall.position.z}
        };
                    
        jsonObj["rapp"] = {
            {"rappX", wall.rappPosition.x},
            {"rappY", wall.rappPosition.y},
            {"rappZ", wall.rappPosition.z}
        };
        
        jsonObj["player"] = {
            
            {"x", player.position.x},
            {"y", player.position.y},
            {"z", player.position.z},
            
            {"onHoldLA", 0},
            {"xLA", 0.0f},
            {"yLA", 0.0f},
            {"zLA", 0.0f},

            {"onHoldRA", 0},
            {"xRA", 0.0f},
            {"yRA", 0.0f},
            {"zRA", 0.0f},

            {"onHoldLL", 0},
            {"xLL", 0.0f},
            {"yLL", 0.0f},
            {"zLL", 0.0f},

            {"onHoldRL", 0},
            {"xRL", 0.0f},
            {"yRL", 0.0f},
            {"zRL", 0.0f},

        };

        for (const auto& route : wall.routes) {
            json routeJson;

            routeJson["route"]["holds"] = json::array();

            for (const auto& hold : route.holds_route) {
                routeJson["route"]["holds"].push_back({
                    {"holdX", hold.position.x},
                    {"holdY", hold.position.y},
                    {"holdZ", hold.position.z}
                });
            }

            routeJson["route"]["grade"] = route.grade;

            jsonObj["routes"].push_back(routeJson);
        }

        jsonObj["AdditionalHolds"] = json::array();

        for(const auto& hold : wall.additionalHolds){
            jsonObj["AdditionalHolds"].push_back({
                {"holdX", hold.position.x},
                {"holdY", hold.position.y},
                {"holdZ", hold.position.z}
            });
        }

        player.createMap = false;         
                
        std::uniform_int_distribution<int> seed(1,10000);
                    
        currSeed = seed(gen);
        std::string currSeedStr = "maps/wall_" + std::to_string(currSeed) + ".json";
        
        currMap = "wall_" + std::to_string(currSeed) + ".json";


        std::ofstream file(currSeedStr);
        if(file.is_open()) {
            file << jsonObj.dump(4);
            file.close();
        }
    }

    return currMap;
}

static Image LoadImageSVG(const char *fileName, int width, int height)
{
    Image image = { 0 };

    if ((strcmp(GetFileExtension(fileName), ".svg") == 0) ||
        (strcmp(GetFileExtension(fileName), ".SVG") == 0))
    {
        int dataSize = 0;
        unsigned char *fileData = NULL;

        fileData = LoadFileData(fileName, &dataSize);

        // Make sure the file data contains an EOL character: '\0'
        if ((dataSize > 0) && (fileData[dataSize - 1] != '\0'))
        {
            fileData = static_cast<unsigned char*>(RL_REALLOC(fileData, dataSize + 1));
            fileData[dataSize] = '\0';
            dataSize += 1;
        }

        // Validate fileData as valid SVG string data
        //<svg xmlns="http://www.w3.org/2000/svg" width="2500" height="2484" viewBox="0 0 192.756 191.488">
        if ((fileData != NULL) &&
            (fileData[0] == '<') &&
            (fileData[1] == 's') &&
            (fileData[2] == 'v') &&
            (fileData[3] == 'g'))
        {
            
            struct NSVGimage *svgImage = nsvgParse(reinterpret_cast<char*>(fileData), "px", 96.0f); 
            unsigned char *imgData = static_cast<unsigned char*>(RL_MALLOC(svgImage->width * svgImage->height * 4));
            // NOTE: If required width or height is 0, using default SVG internal value
            if (width == 0) width = svgImage->width;
            if (height == 0) height = svgImage->height;

            // Calculate scales for both the width and the height
            float scaleWidth = width/svgImage->width;
            float scaleHeight = height/svgImage->height;

            // Set the largest of the 2 scales to be the scale to use
            float scale = (scaleHeight > scaleWidth)? scaleWidth : scaleHeight;

            int offsetX = 0;
            int offsetY = 0;

            if (scaleHeight > scaleWidth) offsetY = (height - svgImage->height*scale)/2;
            else offsetX = (width - svgImage->width*scale)/2;

            // Rasterize
            struct NSVGrasterizer *rast = nsvgCreateRasterizer();
            nsvgRasterize(rast, svgImage, offsetX, offsetY, scale, imgData, width, height, width*4);

            // Populate image struct with all data
            image.data = imgData;
            image.width = width;
            image.height = height;
            image.mipmaps = 1;
            image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;

            nsvgDelete(svgImage);
            nsvgDeleteRasterizer(rast);
        }

        UnloadFileData(fileData);
    }

    return image;
}
