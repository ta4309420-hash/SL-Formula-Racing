#include "raylib.h"
#include "raymath.h"
#include "game.hpp"
#include <cmath>
#include <algorithm>
#include "rlgl.h"
#include <cstdlib>

static Vector3 Forward(float a){return {std::sin(a),0,std::cos(a)};}
Game::Game(){tracks=BuildTracks();}

void Game::CreateProceduralTextures(){
    auto makeNoise = [](int w,int h,int seed,Color baseColor,int amplitude){
        Image img=GenImageColor(w,h,baseColor);
        std::srand(seed);
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            int n=(std::rand()%(amplitude*2+1))-amplitude;
            Color c=baseColor;
            c.r=(unsigned char)std::clamp((int)c.r+n,0,255);
            c.g=(unsigned char)std::clamp((int)c.g+n,0,255);
            c.b=(unsigned char)std::clamp((int)c.b+n,0,255);
            ImageDrawPixel(&img,x,y,c);
        }
        Texture2D tex=LoadTextureFromImage(img);
        UnloadImage(img);
        SetTextureFilter(tex,TEXTURE_FILTER_BILINEAR);
        return tex;
    };
    asphaltTexture=makeNoise(256,256,12,{48,49,52,255},13);
    grassTexture=makeNoise(128,128,27,{45,105,49,255},20);
    texturesReady=true;
}

void Game::ResetRace(){
    player=CarPhysics{};
    damageModel.Reset();
    player.position=TrackPoint(tracks[trackIndex],0);
    Vector3 t=TrackTangent(tracks[trackIndex],0);
    player.heading=std::atan2(t.x,t.z);
    opponents.clear();
    for(int i=0;i<5;i++){
        AIDriver d;
        d.progress=0.985f-i*0.012f;
        d.lane=(i%2?1.0f:-1.0f)*(2.2f+(i/2)*1.3f);
        d.skill=0.82f+(i%3)*0.07f;
        d.car.position=TrackPoint(tracks[trackIndex],d.progress);
        Vector3 tt=TrackTangent(tracks[trackIndex],d.progress);
        d.car.heading=std::atan2(tt.x,tt.z);
        opponents.push_back(d);
    }
    raceTime=0; laps=0; raceProgress=0.0f; lastRaceProgress=0.0f; impactCooldown=0.0f;
}
void Game::Run(){
    SetConfigFlags(FLAG_MSAA_4X_HINT|FLAG_VSYNC_HINT);
    InitWindow(1280,720,"SL Formula Racing");
    SetTargetFPS(120);
    CreateProceduralTextures();
    camera.position={0,25,32}; camera.target={0,0,0}; camera.up={0,1,0}; camera.fovy=55; camera.projection=CAMERA_PERSPECTIVE;
    while(!WindowShouldClose()){
        float dt=GetFrameTime();
        if(screen==Screen::Racing)Update(dt);
        if(screen==Screen::Paused&&IsKeyPressed(KEY_ESCAPE))screen=Screen::Racing;
        BeginDrawing();
        ClearBackground({105,157,196,255});
        DrawRectangleGradientV(0,0,GetScreenWidth(),GetScreenHeight()/2,{80,145,194,255},{190,213,225,255});
        if(screen==Screen::Racing||screen==Screen::Paused||screen==Screen::Results){
            DrawWorld(); DrawHUD();
            if(screen==Screen::Paused){DrawRectangle(0,0,GetScreenWidth(),GetScreenHeight(),{0,0,0,150});DrawText("PAUSED  -  ESC TO RESUME",GetScreenWidth()/2-180,GetScreenHeight()/2,28,RAYWHITE);}
            if(screen==Screen::Results){DrawRectangle(0,0,GetScreenWidth(),GetScreenHeight(),{0,0,0,170});DrawText(player.retired ? "CAR RETIRED" : "RACE FINISHED",GetScreenWidth()/2-145,GetScreenHeight()/2-40,36,GOLD);DrawText("Press ENTER for menu",GetScreenWidth()/2-125,GetScreenHeight()/2+20,20,RAYWHITE);}
        } else {
            DrawRectangleGradientV(0,0,GetScreenWidth(),GetScreenHeight(),{7,18,31,255},{15,44,63,255});
            MenuAction act=DrawMenu(screen,trackIndex,volume,showFps,quality,fullscreen,cameraDistance);
            if(act.quit)break;
            if(act.start){ResetRace();screen=Screen::Racing;}
        }
        if(screen==Screen::Racing&&IsKeyPressed(KEY_ESCAPE))screen=Screen::Paused;
        if(screen==Screen::Results&&IsKeyPressed(KEY_ENTER))screen=Screen::MainMenu;
        if(showFps)DrawFPS(15,15);
        EndDrawing();
    }
    if(texturesReady){ UnloadTexture(asphaltTexture); UnloadTexture(grassTexture); }
    CloseWindow();
}
void Game::Update(float dt){
    dt=std::min(dt,0.04f); raceTime+=dt; impactCooldown=std::max(0.0f,impactCooldown-dt);
    InputState in;
    in.throttle=(IsKeyDown(KEY_W)||IsKeyDown(KEY_UP))?1.0f:0.0f;
    in.brake=(IsKeyDown(KEY_S)||IsKeyDown(KEY_DOWN))?1.0f:0.0f;
    in.steering=((IsKeyDown(KEY_D)||IsKeyDown(KEY_RIGHT))?1.0f:0.0f)-((IsKeyDown(KEY_A)||IsKeyDown(KEY_LEFT))?1.0f:0.0f);
    in.handbrake=IsKeyDown(KEY_SPACE);
    UpdateCarPhysics(player,in,dt,true);
    damageModel.Update(dt);
    if(IsKeyPressed(KEY_R)){
        player.position=TrackPoint(tracks[trackIndex],0); player.speed=0; player.lateralSlip=0;
        player.punctured=false; player.bodyDamage=player.frontWingDamage=player.suspensionDamage=player.engineDamage=0;
        player.retired=false;
        damageModel.Reset();
    }
    // Impacts against the circuit boundary and other cars create component damage.
    float edgeDistance=DistanceToTrack(tracks[trackIndex],player.position);
    if(damageEnabled && impactCooldown<=0.0f &&
       edgeDistance>tracks[trackIndex].roadWidth*0.85f && std::abs(player.speed)>16.0f){
        float impact=std::clamp((std::abs(player.speed)-14.0f)/52.0f,0.10f,0.72f);
        ApplyImpactDamage(impact);
        impactCooldown=0.42f;
        player.speed*=0.94f;
    }
    if(damageEnabled){
        for(const auto& rival:opponents){
            float d=Vector3Distance(player.position,rival.car.position);
            if(d<2.8f && std::abs(player.speed)>12.0f && impactCooldown<=0.0f){
                float impact=std::clamp(std::abs(player.speed)/68.0f,0.12f,0.78f);
                ApplyImpactDamage(impact);
                impactCooldown=0.42f;
                player.lateralSlip += (player.position.x-rival.car.position.x)*0.08f;
                break;
            }
        }
    }
    UpdateAI(opponents,tracks[trackIndex],dt);
    // Find the closest point on the closed circuit and count real start-line crossings.
    float bestDistance=1.0e9f, closestProgress=raceProgress;
    for(int sample=0; sample<900; ++sample) {
        float t=sample/900.0f;
        float d=Vector3Distance(player.position,TrackPoint(tracks[trackIndex],t));
        if(d<bestDistance) { bestDistance=d; closestProgress=t; }
    }
    lastRaceProgress=raceProgress;
    raceProgress=closestProgress;
    if(lastRaceProgress>0.82f && raceProgress<0.18f && std::abs(player.speed)>4.0f) {
        ++laps;
        if(laps>=3) screen=Screen::Results;
    }
    const Track& tr=tracks[trackIndex];
    if(DistanceToTrack(tr,player.position)>tr.roadWidth*0.95f){player.speed*=0.985f;player.lateralSlip*=0.98f;}
    Vector3 f=Forward(player.heading);
    camera.target=Vector3Add(player.position,{0,1.0f,0});
    camera.position=Vector3Add(player.position,{-f.x*cameraDistance+f.z*2,7,-f.z*cameraDistance-f.x*2});
    if(player.position.y<0)player.position.y=0.55f;
    if(raceTime>480 || player.retired)screen=Screen::Results;
}
void Game::ApplyImpactDamage(float impactSpeed){
    if(impactSpeed<=0.0f)return;
    // Contact point is expressed in the car's local coordinate system.
    Vector3 localPoint{0.0f,0.58f,1.75f};
    Vector3 localDirection{0.0f,0.0f,-1.0f};
    if(player.lateralSlip > 0.08f) { localPoint={-0.58f,0.62f,-0.25f}; localDirection={1,0,0}; }
    else if(player.lateralSlip < -0.08f) { localPoint={0.58f,0.62f,-0.25f}; localDirection={-1,0,0}; }
    if(impactSpeed>0.62f) localPoint.z=-1.55f;
    damageModel.Impact(localPoint,localDirection,impactSpeed,player.position,player.heading);
    player.bodyDamage=std::min(1.0f,player.bodyDamage+impactSpeed*0.28f);
    player.frontWingDamage=std::min(1.0f,player.frontWingDamage+impactSpeed*0.55f);
    player.suspensionDamage=std::min(1.0f,player.suspensionDamage+impactSpeed*0.20f);
    player.engineDamage=std::min(1.0f,player.engineDamage+impactSpeed*0.08f);
    if(player.engineDamage>0.92f)player.retired=true;
}
void Game::DrawTrack(){
    const Track& tr=tracks[trackIndex];
    // Wide green infield and a closed ribbon road built from connected segments.
    if(texturesReady){
        DrawTexturePro(grassTexture,{0,0,(float)grassTexture.width,(float)grassTexture.height},
                       {0,0,600,600},{300,300},0,WHITE);
    } else DrawPlane({0,-0.15f,0},{600,1,600},{42,112,58,255});
    int segments=quality==0?100:(quality==1?160:(quality==2?230:300));
    for(int i=0;i<segments;i++){
        float t=i/(float)segments; Vector3 a=TrackPoint(tr,t),b=TrackPoint(tr,(i+1)/(float)segments);
        Vector3 mid=Vector3Scale(Vector3Add(a,b),0.5f);
        Vector3 d=Vector3Subtract(b,a); float len=Vector3Length(d);
        float yaw=std::atan2(d.x,d.z);
        rlPushMatrix();
        rlTranslatef(mid.x,0.0f,mid.z);
        rlRotatef(yaw*RAD2DEG,0,1,0);
        DrawCube({0,0.02f,0},tr.roadWidth+5,0.18f,len+1.4f,{205,205,202,255});
        DrawCube({0,0.12f,0},tr.roadWidth,0.20f,len+1.0f,{43,45,49,255});
        if(texturesReady){
            rlPushMatrix();
            rlTranslatef(0,0.225f,0);
            DrawTexturePro(asphaltTexture,{0,0,(float)asphaltTexture.width,(float)asphaltTexture.height},
                           {-tr.roadWidth*0.5f,-len*0.5f,tr.roadWidth,len},{0,0},0,WHITE);
            rlPopMatrix();
        }
        // Red/white kerbs are placed on both road edges, not across the road.
        Color kerb=(i%2)?tr.curbA:tr.curbB;
        DrawCube({-tr.roadWidth*0.49f,0.25f,0},1.05f,0.13f,len*0.78f,kerb);
        DrawCube({ tr.roadWidth*0.49f,0.25f,0},1.05f,0.13f,len*0.78f,kerb);
        if(i%5==0)DrawCube({0,0.235f,0},0.16f,0.025f,len*0.34f,{190,190,185,255});
        // Thin painted edge lines.
        DrawCube({-tr.roadWidth*0.43f,0.235f,0},0.09f,0.025f,len*0.90f,RAYWHITE);
        DrawCube({ tr.roadWidth*0.43f,0.235f,0},0.09f,0.025f,len*0.90f,RAYWHITE);
        rlPopMatrix();
    }
    // Trees and spectator stands around the circuit.
    for(int i=0;i<48;i++){
        float t=i/48.0f; Vector3 p=TrackPoint(tr,t); Vector3 tan=TrackTangent(tr,t);
        Vector3 side{tan.z,0,-tan.x};
        Vector3 tree=Vector3Add(p,Vector3Scale(side,(i%2?1:-1)*30.0f));
        DrawCylinder({tree.x,2.0f,tree.z},0.35f,0.25f,4,7,BROWN);
        DrawSphere({tree.x,5.0f,tree.z},2.4f,DARKGREEN);
        if(i%3==0){
            Vector3 stand=Vector3Add(p,Vector3Scale(side,24.0f));
            DrawCube({stand.x,2.2f,stand.z},18,4,7,tr.grandstand);
            for(int s=0;s<14;s++){
                Vector3 person={stand.x-9.5f+s*0.9f,4.7f+(s%3)*0.06f,stand.z};
                DrawSphere(person,0.32f,(s%2)?YELLOW:ORANGE);
                DrawCylinder({person.x,4.0f,person.z},0.12f,0.12f,1.0f,5,BLUE);
                // Crowd arm waving, animated by global time.
                float wave=std::sin((float)GetTime()*5+s)*0.35f;
                DrawCylinderEx({person.x,4.3f,person.z},{person.x+wave,4.9f,person.z},0.09f,0.04f,5,BEIGE);
            }
        }
    }
}

static void DrawEllipsoid(Vector3 center, Vector3 scale, Color color, int rings=12, int slices=20) {
    rlPushMatrix();
    rlTranslatef(center.x, center.y, center.z);
    rlScalef(scale.x, scale.y, scale.z);
    DrawSphereEx({0,0,0},1.0f,rings,slices,color);
    rlPopMatrix();
}
static void DrawBar(Vector3 a, Vector3 b, float radius, Color color) {
    DrawCylinderEx(a,b,radius,radius,10,color);
}
void Game::DrawCar(Vector3 p,float heading,Color body,bool playerCar){
    // Smooth procedural open-wheel race car. All dimensions are local to the car.
    rlPushMatrix();
    rlTranslatef(p.x,p.y,p.z);
    rlRotatef(heading*RAD2DEG,0,1,0);

    const float bodyDamage = playerCar ? player.bodyDamage : 0.0f;
    const float wingDamage = playerCar ? player.frontWingDamage : 0.0f;
    const float suspensionDamage = playerCar ? player.suspensionDamage : 0.0f;
    const Color carbon = {18,21,27,255};
    const Color darkBody = Color{(unsigned char)(body.r*0.72f),(unsigned char)(body.g*0.72f),(unsigned char)(body.b*0.72f),255};

    // Deformable shell panels sample the displaced control lattice.
    auto nodeOffset = [&](int x,int y,int z) {
        const auto& ns=damageModel.Nodes();
        int idx=x*9+y*3+z;
        if(!playerCar || idx<0 || idx>=(int)ns.size()) return Vector3{0,0,0};
        return Vector3Subtract(ns[idx].position,ns[idx].rest);
    };
    Vector3 midDent=nodeOffset(1,1,1), noseDent=nodeOffset(1,1,2);
    Vector3 tailDent=nodeOffset(1,1,0);
    DrawEllipsoid(Vector3Add({0,0.49f,-0.05f},midDent),{0.62f,0.31f,1.75f},body,16,24);
    DrawCylinderEx(Vector3Add({0,0.47f,0.45f},noseDent),Vector3Add({0,0.39f,2.40f},noseDent),0.52f,0.075f,20,body);
    DrawEllipsoid(Vector3Add({0,0.53f,1.00f},noseDent),{0.38f,0.19f,0.88f},body,12,20);
    // Rear shell follows its own node group, so impacts can leave a visible crumple. 
    DrawEllipsoid(Vector3Add({0,0.53f,-1.00f},tailDent),{0.46f,0.22f,0.70f},darkBody,10,18);

    // Sculpted sidepods, air intakes and floor.
    for(int side : {-1,1}) {
        if(!playerCar || !damageModel.IsDetached(side<0?2:3))
            DrawEllipsoid(Vector3Add({side*0.69f,0.48f,-0.30f},nodeOffset(side<0?0:2,1,1)),{0.43f,0.28f,0.88f},darkBody,12,20);
        DrawEllipsoid({side*0.70f,0.58f,0.18f},{0.23f,0.12f,0.30f},carbon,10,16);
        DrawCube({side*0.48f,0.24f,-0.05f},0.42f,0.10f,2.45f,carbon);
    }

    // Cockpit tub, seat, driver helmet and halo protection.
    DrawEllipsoid({0,0.77f,-0.34f},{0.43f,0.30f,0.68f},carbon,14,20);
    DrawEllipsoid({0,0.93f,-0.25f},{0.23f,0.24f,0.27f},YELLOW,12,18);
    DrawBar({-0.42f,1.03f,-0.72f},{0,1.20f,-0.56f},0.045f,carbon);
    DrawBar({0,1.20f,-0.56f},{0.42f,1.03f,-0.72f},0.045f,carbon);
    DrawBar({-0.42f,1.03f,-0.72f},{0.42f,1.03f,-0.72f},0.045f,carbon);
    DrawBar({0,1.20f,-0.56f},{0,1.08f,0.10f},0.035f,carbon);

    // Front and rear wings with endplates.
    if(!playerCar || !damageModel.IsDetached(0)) {
        DrawCube({0,0.29f,2.30f},2.55f*(1.0f-wingDamage*0.20f),0.11f,0.40f,carbon);
        DrawCube({-1.22f,0.40f,2.30f},0.10f,0.32f,0.44f,body);
        DrawCube({ 1.22f,0.40f,2.30f},0.10f,0.32f,0.44f,body);
    }
    if(!playerCar || !damageModel.IsDetached(1)) {
        DrawCube({0,1.02f,-1.92f},2.45f,0.12f,0.48f,carbon);
        DrawCube({0,0.79f,-1.87f},0.13f,0.48f,0.12f,carbon);
        DrawCube({-1.16f,0.93f,-1.91f},0.10f,0.44f,0.52f,body);
        DrawCube({ 1.16f,0.93f,-1.91f},0.10f,0.44f,0.52f,body);
    }

    // Four wide racing slicks, hubs and suspension arms.
    for(int side : {-1,1}) {
        for(int axle : {-1,1}) {
            const int wheelKind=(side<0?4:5)+(axle<0?2:0);
            if(playerCar && damageModel.IsDetached(wheelKind)) continue;
            float wx=side*(1.04f-suspensionDamage*0.12f);
            float wz=axle*1.40f;
            DrawCylinderEx({wx-0.24f,0.42f,wz},{wx+0.24f,0.42f,wz},0.40f,0.40f,24,BLACK);
            DrawCylinderEx({wx-0.255f,0.42f,wz},{wx-0.245f,0.42f,wz},0.23f,0.23f,16,GRAY);
            DrawCylinderEx({wx+0.245f,0.42f,wz},{wx+0.255f,0.42f,wz},0.23f,0.23f,16,GRAY);
            DrawBar({side*0.38f,0.53f,axle*0.70f},{wx,0.43f,wz},0.045f,carbon);
        }
    }

    // Mirrors are separate breakable components.
    if(!playerCar || !damageModel.IsDetached(8)) {
        DrawBar({-0.42f,0.82f,-0.68f},{-0.78f,0.94f,-0.76f},0.045f,carbon);
        DrawEllipsoid({-0.81f,0.95f,-0.76f},{0.12f,0.07f,0.10f},carbon,8,12);
    }
    if(!playerCar || !damageModel.IsDetached(9)) {
        DrawBar({0.42f,0.82f,-0.68f},{0.78f,0.94f,-0.76f},0.045f,carbon);
        DrawEllipsoid({0.81f,0.95f,-0.76f},{0.12f,0.07f,0.10f},carbon,8,12);
    }

    // Heat outlets and exhaust details.
    DrawCylinderEx({0,0.48f,-1.25f},{0,0.48f,-2.25f},0.15f,0.11f,12,carbon);
    DrawCube({0,0.50f,-2.30f},0.34f,0.15f,0.18f,RED);

    if(playerCar) {
        // Expose the soft-body control lattice as subtle dark seam/impact points.
        // The spring nodes deform under impact and remain displaced as permanent dents.
        const auto& deformNodes = damageModel.Nodes();
        for(size_t ni=0; ni<deformNodes.size(); ++ni) {
            const auto& node=deformNodes[ni];
            float displacement=Vector3Distance(node.position,node.rest);
            if(displacement>0.045f) {
                DrawSphere(node.position,0.035f+std::min(0.045f,displacement*0.07f),DARKGRAY);
                DrawSphere(Vector3Add(node.position,{0,0.018f,0}),0.018f,GRAY);
            }
        }
        if(wingDamage>0.20f) {
            DrawBar({-1.10f,0.20f,2.28f},{-1.48f,0.13f,2.18f},0.07f,DARKGRAY);
        }
        if(bodyDamage>0.12f) {
            DrawEllipsoid({0.79f,0.52f,0.25f},{0.12f,0.13f,0.45f},GRAY,8,12);
        }
        if(player.engineDamage>0.25f) {
            for(int i=0;i<3;i++) {
                float puff=(float)((int)(GetTime()*4+i)%3);
                DrawSphere({0.12f,1.03f+puff*0.24f,-2.35f-puff*0.18f},
                           0.13f+puff*0.035f,Fade(GRAY,0.48f));
            }
        }
        DrawSphere({0,1.28f,-0.25f},0.045f,GOLD);
    }
    rlPopMatrix();
}


void Game::DrawDetachedParts(){
    for(const auto& part:damageModel.Parts()) if(part.active) {
        rlPushMatrix();
        rlTranslatef(part.position.x,part.position.y,part.position.z);
        rlRotatef(part.rotation.y*RAD2DEG,0,1,0);
        rlRotatef(part.rotation.x*RAD2DEG,1,0,0);
        rlRotatef(part.rotation.z*RAD2DEG,0,0,1);
        if(part.kind>=4 && part.kind<=7) {
            DrawCylinderEx({-part.size.x*0.5f,0,0},{part.size.x*0.5f,0,0},part.size.y*0.5f,part.size.y*0.5f,18,BLACK);
            DrawCylinderEx({-part.size.x*0.51f,0,0},{-part.size.x*0.50f,0,0},part.size.y*0.28f,part.size.y*0.28f,16,GRAY);
        } else DrawCube({0,0,0},part.size.x,part.size.y,part.size.z,part.color);
        rlPopMatrix();
    }
}

void Game::DrawWorld(){
    BeginMode3D(camera);
    DrawTrack();
    for(int i=0;i<(int)opponents.size();i++){
        Vector3 q=opponents[i].car.position;
        DrawCylinder({q.x,0.235f,q.z},1.45f,1.45f,0.025f,20,Fade(BLACK,0.22f));
        DrawCar(q,opponents[i].car.heading,(i%2)?RED:BLUE,false);
    }
    DrawCylinder({player.position.x,0.24f,player.position.z},1.55f,1.55f,0.03f,24,Fade(BLACK,0.28f));
    DrawCar(player.position,player.heading,{25,180,90,255},true);
    DrawDetachedParts();
    EndMode3D();
}
void Game::DrawHUD(){
    DrawRectangle(15,GetScreenHeight()-125,310,108,{5,12,20,210});
    DrawText(TextFormat("%s  |  LAP %d/3",tracks[trackIndex].name.c_str(),std::min(laps+1,3)),28,GetScreenHeight()-113,20,RAYWHITE);
    DrawText(TextFormat("SPEED  %03d km/h",(int)(std::abs(player.speed)*3.6f)),28,GetScreenHeight()-82,22,GOLD);
    DrawText(TextFormat("TYRE  %d%%   %.1f PSI",(int)((1-player.tireWear)*100),player.tirePressure),28,GetScreenHeight()-52,17,RAYWHITE);
    DrawText(TextFormat("TEMP %.0f C  %s",player.tireTemperature,player.punctured?"PUNCTURE!":"OK"),28,GetScreenHeight()-29,16,player.punctured?RED:GREEN);
    DrawRectangle(15,15,250,104,{5,12,20,205});
    DrawText("VEHICLE CONDITION",28,25,16,SKYBLUE);
    DrawText(TextFormat("BODY %d%%  WING %d%%",(int)(player.bodyDamage*100),(int)(player.frontWingDamage*100)),28,49,15,RAYWHITE);
    DrawText(TextFormat("SUSPENSION %d%%  ENGINE %d%%",(int)(player.suspensionDamage*100),(int)(player.engineDamage*100)),28,71,14,RAYWHITE);
    DrawText(TextFormat("GEAR %d",1+(int)(std::abs(player.speed)/18.0f)),28,92,14,GOLD);
    int detachedCount=0; for(const auto& part:damageModel.Parts()) if(part.active) ++detachedCount;
    DrawText(TextFormat("SOFT BODY %.0f%%  PARTS %d",damageModel.OverallDeformation()*100,detachedCount),28,111,13,ORANGE);
    DrawRectangle(GetScreenWidth()-230,15,215,76,{5,12,20,190});
    DrawText("RACE CONTROL",GetScreenWidth()-215,25,16,SKYBLUE);
    DrawText("ESC  Pause     R  Reset",GetScreenWidth()-215,50,14,RAYWHITE);
}
