#include "menu.hpp"
#include <algorithm>

static void CenterText(const char* s,int y,int size,Color c){
    DrawText(s,GetScreenWidth()/2-MeasureText(s,size)/2,y,size,c);
}
static bool MenuButton(const char* s,int y){
    Rectangle r{GetScreenWidth()/2-165.0f,(float)y,330,50};
    bool hot=CheckCollisionPointRec(GetMousePosition(),r);
    DrawRectangleRounded(r,0.16f,12,hot?Color{36,105,145,255}:Color{22,43,61,255});
    DrawRectangleRoundedLines(r,0.16f,12,Color{75,190,220,255});
    DrawText(s,(int)r.x+22,(int)r.y+14,21,RAYWHITE);
    return hot&&IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}
MenuAction DrawMenu(Screen& screen,int& trackIndex,float& volume,bool& showFps,
                    int& quality,bool& fullscreen,float& cameraDistance){
    MenuAction a;
    if(screen==Screen::MainMenu){
        CenterText("SL FORMULA RACING",GetScreenHeight()/2-190,48,RAYWHITE);
        CenterText("THE RACE STARTS HERE",GetScreenHeight()/2-130,18,SKYBLUE);
        int y=GetScreenHeight()/2-65;
        if(MenuButton("PLAY",y))screen=Screen::TrackSelect;
        if(MenuButton("TUTORIAL",y+62))screen=Screen::Tutorial;
        if(MenuButton("SETTINGS",y+124))screen=Screen::Settings;
        if(MenuButton("EXIT",y+186))a.quit=true;
    } else if(screen==Screen::TrackSelect){
        CenterText("SELECT CIRCUIT",GetScreenHeight()/2-155,36,RAYWHITE);
        const char* names[]={"MONACO","MONZA","SILVERSTONE"};
        for(int i=0;i<3;i++) if(MenuButton(names[i],GetScreenHeight()/2-85+i*60))trackIndex=i;
        DrawRectangleLines(GetScreenWidth()/2-173,GetScreenHeight()/2-88+trackIndex*60,346,56,GOLD);
        if(MenuButton("START RACE",GetScreenHeight()-120))a.start=true;
        if(MenuButton("BACK",GetScreenHeight()-62))screen=Screen::MainMenu;
    } else if(screen==Screen::Settings){
        CenterText("GAME SETTINGS",65,38,RAYWHITE);
        CenterText("GRAPHICS",130,20,SKYBLUE);
        const char* q[]={"LOW","MEDIUM","HIGH","ULTRA"};
        for(int i=0;i<4;i++){
            int x=GetScreenWidth()/2-260+i*132;
            Rectangle r{(float)x,(float)170,120,44};
            bool hot=CheckCollisionPointRec(GetMousePosition(),r);
            DrawRectangleRounded(r,0.15f,8,quality==i?Color{20,135,105,255}:(hot?Color{45,75,95,255}:Color{25,42,58,255}));
            DrawText(q[i],x+22,183,18,RAYWHITE);
            if(hot&&IsMouseButtonPressed(MOUSE_LEFT_BUTTON))quality=i;
        }
        DrawText(TextFormat("MASTER VOLUME: %d%%",(int)(volume*100)),GetScreenWidth()/2-220,245,20,RAYWHITE);
        Rectangle bar{(float)(GetScreenWidth()/2-210),280,420,12};
        DrawRectangleRec(bar,DARKGRAY); DrawRectangle(bar.x,bar.y,bar.width*volume,bar.height,SKYBLUE);
        if(IsMouseButtonDown(MOUSE_LEFT_BUTTON)&&CheckCollisionPointRec(GetMousePosition(),{bar.x-8,bar.y-12,bar.width+16,36}))
            volume=std::clamp((GetMouseX()-bar.x)/bar.width,0.0f,1.0f);
        if(MenuButton(showFps?"FPS COUNTER: ON":"FPS COUNTER: OFF",330))showFps=!showFps;
        if(MenuButton(fullscreen?"FULLSCREEN: ON":"FULLSCREEN: OFF",390)){
            fullscreen=!fullscreen;
            if(fullscreen)ToggleFullscreen(); else ToggleFullscreen();
        }
        DrawText(TextFormat("CAMERA DISTANCE: %.0f",cameraDistance),GetScreenWidth()/2-165,465,18,RAYWHITE);
        if(MenuButton("CAMERA -",495))cameraDistance=std::max(8.0f,cameraDistance-2.0f);
        if(MenuButton("CAMERA +",553))cameraDistance=std::min(24.0f,cameraDistance+2.0f);
        if(MenuButton("BACK",GetScreenHeight()-65))screen=Screen::MainMenu;
    } else if(screen==Screen::Tutorial){
        CenterText("RACE SCHOOL",70,38,RAYWHITE);
        const char* lines[]={"W / UP ARROW  -  ACCELERATE","S / DOWN ARROW  -  BRAKE / REVERSE","A,D / LEFT,RIGHT  -  STEER","SPACE  -  HANDBRAKE","R  -  RESET CAR","Tyres heat up and wear while driving.","Hard impacts damage the body, wing, suspension and engine.","Damage reduces speed, grip and steering response."};
        for(int i=0;i<8;i++)CenterText(lines[i],145+i*38,20,i<5?SKYBLUE:LIGHTGRAY);
        if(MenuButton("BACK TO MENU",GetScreenHeight()-85))screen=Screen::MainMenu;
    }
    return a;
}
