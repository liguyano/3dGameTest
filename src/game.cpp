#include "game.h"
#include "combat.h"
#include "livestock.h"
#include "player.h"
#include "television.h"
#include "grass_interaction.h"
#include "game_clock.h"
#include "picture_image.inc"
#include "gpu_renderer.h"
#include "inventory.inc"
#include <memory>

namespace {
class Game {
    // Reverse destruction order: UI fonts, GPU resources, then the window.
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window{nullptr,SDL_DestroyWindow};
    GpuRenderer renderer;
    Inventory inventory;
    Scene scene;
    Combat combat{scene};
    Player player;
    Livestock animals;
    Television television;
    GrassInteraction grassInteraction;
    GameClock clock;
    float elapsed=0;
    unsigned trip=0;
    bool running=true,locked=true,wire=false,flashlightOn=true;
    enum class Menu { Closed, Settings, World };
    Menu menu=Menu::Closed;
    bool chatting=false;
    std::string chatInput,chatReply;
    Uint64 replyUntil=0;
    struct SitSpot { float x,z,yaw; const char* label; bool watchesTV; };
    // All usable seats: living-room sofa, four dining stools, and the desk chair.
    static constexpr SitSpot sitSpots[]={
        {HX+1.80f,HZ+.14f,1.6f,"sofa",true},
        {HX-3.35f,HZ-1.48f,pi,"dining stool",false},
        {HX-2.35f,HZ-1.48f,pi,"dining stool",false},
        {HX-3.35f,HZ+.18f,0.0f,"dining stool",false},
        {HX-2.35f,HZ+.18f,0.0f,"dining stool",false},
        {HX-3.30f,HZ+3.22f,-pi*.5f,"desk chair",false}
    };
    enum class Action { None, Stand, Picture, Sit, Door, WaitTrain, Board, Alight };
    struct Interaction {
        Action action;
        const char* prompt;
        const SitSpot* seat=nullptr;
    };

    void setMenu(Menu next){
        menu=next;
        locked=menu==Menu::Closed;
        SDL_SetWindowRelativeMouseMode(window.get(),locked);
    }
    void toggleInventory(){
        if(inventory.open){if(!inventory.close())return;locked=true;}
        else{inventory.open=true;locked=false;}
        SDL_SetWindowRelativeMouseMode(window.get(),locked);
    }
    bool lookingAtPicture(){
        if(!scene.pictureFrameLoaded)return false;
        const auto angles=combat.sight(player.yaw,player.pitch);
        V dir=aimDirection(angles.yaw,angles.pitch);
        const float planeZ=scene.pictureZ+.096f;
        if(dir.z>=-.05f)return false;
        const float t=(planeZ-player.pos.z)/dir.z;
        if(t<0.f||t>3.8f)return false;
        const float hitX=player.pos.x+dir.x*t,hitY=player.pos.y+dir.y*t;
        return std::abs(hitX-scene.pictureX)<=.42f&&
               hitY>=scene.pictureY+.05f&&hitY<=scene.pictureY+.63f;
    }
    Interaction interaction(){
        if(player.seatTransition)return {Action::None,nullptr};
        if(player.seated)return {Action::Stand,"STAND UP"};
        auto& train=scene.train;
        if(train.riding)return train.ready(train.stop)?Interaction{Action::Alight,"GET OFF"}:Interaction{Action::None,nullptr};
        int station=train.stationAt(player.pos);
        if(!player.fly && station>=0){
            if(train.ready(station))return {Action::Board,"BOARD TRAIN"};
            if(train.stop==station && train.stopped())return {Action::None,nullptr};
            return {Action::WaitTrain,"WAIT FOR TRAIN"};
        }
        if(lookingAtPicture())return {Action::Picture,"CHANGE PICTURE"};
        if(!player.fly && player.pos.y<3){
            const SitSpot* nearest=nullptr;
            float best=1.45f;
            for(const auto& seat:sitSpots){
                float d=std::hypot(player.pos.x-seat.x,player.pos.z-seat.z);
                if(d<best){best=d;nearest=&seat;}
            }
            if(nearest)return {Action::Sit,"SIT DOWN",nearest};
            if(std::hypot(player.pos.x-HX,player.pos.z-(HZ+4.8f))<3)
                return {Action::Door,doorOpen?"CLOSE DOOR":"OPEN DOOR"};
        }
        return {Action::None,nullptr};
    }
    void chooseAndLoadPicture(){
        const bool restoreMouse=locked;
        if(restoreMouse){SDL_SetWindowRelativeMouseMode(window.get(),false);locked=false;}
        std::string path;
        if(choosePictureFile(path)){
            std::vector<Vertex> imageMesh;
            if(buildPictureImageMesh(path.c_str(),scene.pictureX,scene.pictureY,scene.pictureZ,scene.pictureYaw,imageMesh)){
                if(!renderer.uploadPicture(imageMesh))
                    SDL_Log("Could not upload selected picture to SDL_GPU.");
                else SDL_Log("Picture frame image loaded: %s",path.c_str());
            }else SDL_Log("Could not build picture image mesh; previous picture remains.");
        }
        if(restoreMouse){SDL_SetWindowRelativeMouseMode(window.get(),true);locked=true;}
    }
    void closeChat(){
        SDL_StopTextInput(window.get());
        chatting=false;
        chatInput.clear();
    }

    void shoot(){
        if(combat.shoot(player.pos,player.yaw,player.pitch) && !renderer.uploadBulletHoles(combat.decals()))
            SDL_Log("Decal upload failed: %s",SDL_GetError());
    }

    int furnitureTurns=0;
    std::string furnitureMessage;
    Uint64 furnitureUntil=0;

    bool movingFurniture() const {
        return locked && !inventory.open && !chatting && menu==Menu::Closed &&
               !scene.train.riding && !player.seated && !player.seatTransition && !inventory.rifleEquipped() &&
               !inventory.flashlightEquipped() && !inventory.bowEquipped();
    }

    V lookDirection() const {
        auto angles=combat.sight(player.yaw,player.pitch);
        return aimDirection(angles.yaw,angles.pitch);
    }

    void furnitureNotice(std::string message){
        furnitureMessage=std::move(message);
        furnitureUntil=SDL_GetTicks()+1100;
    }

    static constexpr float pickupDuration=.45f;
    Furniture::Piece* pickupTarget=nullptr;
    float pickupTime=0;

    void updatePickup(float dt){
        if(!pickupTarget)return;
        auto& furniture=scene.furniture;
        if(!movingFurniture() || furniture.target(player.pos,lookDirection())!=pickupTarget){
            pickupTarget=nullptr;
            return;
        }
        pickupTime+=dt;
        if(pickupTime<pickupDuration)return;
        auto& piece=*pickupTarget;
        pickupTarget=nullptr;
        if(furniture.supporting(piece,player.pos)){
            furnitureNotice("CLEAR THE TOP FIRST");
        }else if(!inventory.storeFurniture(piece.id)){
            furnitureNotice("INVENTORY FULL");
        }else{
            furniture.remove(piece);
            furnitureNotice(std::string("PICKED UP  ")+Furniture::names[piece.id-Furniture::firstId]);
        }
    }

    bool furnitureClick(Uint8 button){
        auto& furniture=scene.furniture;
        if(button==SDL_BUTTON_LEFT){
            auto* p=furniture.target(player.pos,lookDirection());
            if(!p)return false;
            if(furniture.supporting(*p,player.pos)){
                furnitureNotice("CLEAR THE TOP FIRST");
            }else{
                pickupTarget=p;
                pickupTime=0;
                furnitureUntil=0;
            }
            return true;
        }
        int id=inventory.selectedId();
        if(button!=SDL_BUTTON_RIGHT || !Furniture::item(id))return false;
        auto plan=furniture.placement(id,furnitureTurns,player.pos,lookDirection());
        if(!plan)furnitureNotice("NEED CLEAR LEVEL SPACE");
        else{
            furniture.place(*plan);
            inventory.consumeFurniture();
            furnitureTurns=0;
            furnitureNotice("PLACED");
        }
        return true;
    }

    void drawFurnitureHint(){
        if(!movingFurniture())return;
        if(pickupTarget){
            inventory.pickupBar(pickupTime/pickupDuration);
            inventory.furnitureHint(std::string("PICKING UP  ")+Furniture::names[pickupTarget->id-Furniture::firstId]);
            return;
        }
        if(SDL_GetTicks()<furnitureUntil){
            inventory.furnitureHint(furnitureMessage);
            return;
        }
        int id=inventory.selectedId();
        if(Furniture::item(id)){
            bool ok=scene.furniture.placement(id,furnitureTurns,player.pos,lookDirection()).has_value();
            inventory.furnitureHint(std::string(ok?"RMB PLACE":"BLOCKED")+"   R ROTATE  "+std::to_string(furnitureTurns*90));
        }else if(auto* p=scene.furniture.target(player.pos,lookDirection())){
            inventory.furnitureHint(std::string("HOLD LMB TO PICK UP  ")+Furniture::names[p->id-Furniture::firstId]);
        }
    }

    bool bowReady() const {
        return !scene.train.riding && locked && !chatting && !inventory.open && menu==Menu::Closed && inventory.bowEquipped();
    }

    void pollEvents(){
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST || e.type==SDL_EVENT_MOUSE_WHEEL ||
               e.type==SDL_EVENT_MOUSE_BUTTON_DOWN ||
               (e.type==SDL_EVENT_MOUSE_BUTTON_UP && e.button.button==SDL_BUTTON_LEFT) ||
               (e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat &&
                e.key.scancode>=SDL_SCANCODE_1 && e.key.scancode<=SDL_SCANCODE_9))
                pickupTarget=nullptr;
            if(!bowReady() || e.type==SDL_EVENT_WINDOW_FOCUS_LOST)combat.cancelDraw();
            if(movingFurniture() && e.type==SDL_EVENT_MOUSE_BUTTON_DOWN && furnitureClick(e.button.button))continue;
            if(bowReady()){
                if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button==SDL_BUTTON_LEFT)
                    combat.beginDraw();
                if(e.type==SDL_EVENT_MOUSE_BUTTON_UP && e.button.button==SDL_BUTTON_LEFT)
                    combat.releaseArrow(player.pos,player.yaw,player.pitch);
                if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button==SDL_BUTTON_RIGHT)
                    combat.cancelDraw();
            }
            if((e.type==SDL_EVENT_MOUSE_BUTTON_UP&&e.button.button==SDL_BUTTON_LEFT)||
               e.type==SDL_EVENT_WINDOW_FOCUS_LOST)combat.holdTrigger(false);
            if((e.type==SDL_EVENT_MOUSE_BUTTON_UP&&e.button.button==SDL_BUTTON_RIGHT)||
               e.type==SDL_EVENT_WINDOW_FOCUS_LOST)combat.aim(false);
            if(e.type==SDL_EVENT_QUIT)running=false;
            const bool enter=e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat &&
                (e.key.scancode==SDL_SCANCODE_RETURN || e.key.scancode==SDL_SCANCODE_KP_ENTER);
            if(chatting){
                if(enter){
                    auto reply=clock.submit(chatInput);
                    if(!reply.empty()){
                        chatReply=reply;
                        replyUntil=SDL_GetTicks()+6500;
                    }
                    closeChat();
                }else if(e.type==SDL_EVENT_TEXT_INPUT){
                    // SDL commits complete UTF-8 sequences. Never truncate a character.
                    if(chatInput.size()+std::strlen(e.text.text)<=48)chatInput+=e.text.text;
                }else if(e.type==SDL_EVENT_KEY_DOWN){
                    if(e.key.scancode==SDL_SCANCODE_ESCAPE)closeChat();
                    else if(e.key.scancode==SDL_SCANCODE_BACKSPACE && !chatInput.empty()){
                        size_t i=chatInput.size()-1;
                        while(i && (chatInput[i]&0xc0)==0x80)--i;
                        chatInput.resize(i);
                    }
                }
                continue;
            }
            if(menu==Menu::World){
                if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat &&
                   (e.key.scancode==SDL_SCANCODE_P||e.key.scancode==SDL_SCANCODE_ESCAPE))
                    setMenu(Menu::Closed);
                const bool click=e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.button==SDL_BUTTON_LEFT;
                if(click||e.type==SDL_EVENT_MOUSE_MOTION){
                    int ww,hh;SDL_GetWindowSize(window.get(),&ww,&hh);
                    inventory.pointer(click?e.button.x:e.motion.x,click?e.button.y:e.motion.y,ww,hh);
                    if(click)if(const auto* button=inventory.worldHit()){
                        using A=Inventory::WorldAction;
                        if(button->action!=A::Close && button->action!=A::Preset && button->action!=A::Adjust)
                            scene.train.riding=false;
                        switch(button->action){
                        case A::Spawn:player.teleport(player.spawnPoint.x,player.spawnPoint.z);break;
                        case A::House:player.teleport(HX,HZ+8);break;
                        case A::Station:{
                            V p=Rail::point(0);
                            player.teleport(p.x+3,p.z-6,-90,0);
                            player.pos.y=p.y+Rail::platform+eye;
                            break;
                        }
                        case A::Town:player.teleport(TownRoute::origin.x,TownRoute::origin.z+10,180,0);break;
                        case A::Farm:player.teleport(20,4,69,-10);break;
                        case A::Explore:{
                            const V destination=exploreDestination(trip++);
                            player.teleport(destination.x,destination.z,85,-6);
                            break;
                        }
                        case A::Flight:
                            if(player.fly)player.teleport(HX,HZ+8);
                            else{player.seated=player.seatTransition=false;player.fly=true;player.vy=0;}
                            break;
                        case A::Preset:clock.setMinutes(button->minutes);continue;
                        case A::Adjust:clock.adjustMinutes(button->minutes);continue;
                        case A::Close:break;
                        }
                        setMenu(Menu::Closed);
                    }
                }
                continue;
            }
            if(enter && !inventory.open && menu==Menu::Closed){
                chatting=SDL_StartTextInput(window.get());
                if(!chatting)SDL_Log("Chat input: %s",SDL_GetError());
                continue;
            }
            if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat){
                auto sc=e.key.scancode;
                if(menu==Menu::Settings){if(sc==SDL_SCANCODE_ESCAPE)setMenu(Menu::Closed);continue;}
                if(sc==SDL_SCANCODE_B||(inventory.open&&sc==SDL_SCANCODE_ESCAPE)){toggleInventory();continue;}
                if(sc>=SDL_SCANCODE_1&&sc<=SDL_SCANCODE_9){inventory.select(int(sc-SDL_SCANCODE_1));continue;}
                if(inventory.open)continue;
                if(sc==SDL_SCANCODE_ESCAPE){setMenu(Menu::Settings);continue;}
                if(sc==SDL_SCANCODE_P){setMenu(Menu::World);continue;}
                if(sc==SDL_SCANCODE_R && movingFurniture() && Furniture::item(inventory.selectedId())){
                    furnitureTurns=(furnitureTurns+1)%4;
                    furnitureUntil=0;
                }
                if(e.key.scancode==SDL_SCANCODE_R&&inventory.rifleEquipped())combat.reload();
                if(sc==SDL_SCANCODE_F && inventory.flashlightEquipped())flashlightOn=!flashlightOn;
                if(sc==SDL_SCANCODE_H){scene.train.riding=false;player.teleport(HX,HZ+8);}
                if(sc==SDL_SCANCODE_E){
                    const auto target=interaction();
                    switch(target.action){
                    case Action::WaitTrain:
                        scene.train.wait(scene.train.stationAt(player.pos));
                        break;
                    case Action::Board:
                        combat.holdTrigger(false);combat.aim(false);combat.cancelDraw();
                        scene.train.car=player.pos.z>Rail::point(scene.train.stop*Rail::spacing).z?1:0;
                        scene.train.riding=true;
                        player.yaw=65;player.pitch=0;player.vy=0;player.grounded=false;
                        player.pos=scene.train.passenger();
                        break;
                    case Action::Alight:
                        player.pos=scene.train.exitPoint();
                        scene.train.riding=false;
                        player.grounded=true;player.vy=0;
                        break;
                    case Action::Stand:
                        player.stand();
                        break;
                    case Action::Picture:
                        chooseAndLoadPicture();
                        break;
                    case Action::Sit:
                        player.sit(target.seat->x,target.seat->z,target.seat->yaw,target.seat->watchesTV);
                        SDL_Log("Sitting on %s. Press E to stand.",target.seat->label);
                        break;
                    case Action::Door:
                        if(!doorOpen)doorOpenSign=player.pos.z>HZ+4.8f?1.f:-1.f;
                        doorOpen=!doorOpen;
                        break;
                    case Action::None:break;
                    }
                }
                if(e.key.scancode==SDL_SCANCODE_SPACE && !scene.train.riding && player.grounded && !player.fly){player.vy=5.0f;player.grounded=false;}
            }
            if(menu==Menu::Settings){
                if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.button==SDL_BUTTON_LEFT){
                    int ww=0,hh=0;SDL_GetWindowSize(window.get(),&ww,&hh);
                    switch(inventory.settingsClick(e.button.x,e.button.y,ww,hh)){
                        case 0:renderer.sunShadows=!renderer.sunShadows;break;
                        case 1:renderer.grassTexture=!renderer.grassTexture;break;
                        case 2:wire=!wire;break;
                        case 3:SDL_SetWindowFullscreen(window.get(),(SDL_GetWindowFlags(window.get())&SDL_WINDOW_FULLSCREEN)==0);break;
                        case 4:setMenu(Menu::Closed);break;
                    }
                }
                continue;
            }
            if(scene.train.riding && !inventory.open && e.type==SDL_EVENT_MOUSE_BUTTON_DOWN)continue;
            if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button==SDL_BUTTON_LEFT &&
               locked && !inventory.open && inventory.flashlightEquipped()){
                flashlightOn=!flashlightOn;
                continue;
            }
            if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.button==SDL_BUTTON_LEFT&&locked&&inventory.rifleEquipped()){
                combat.holdTrigger(true);shoot();
            }
            if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.button==SDL_BUTTON_RIGHT&&locked&&inventory.rifleEquipped()){
                combat.aim(true);
            }
            if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.button==SDL_BUTTON_LEFT&&locked&&!inventory.open&&inventory.swordEquipped()&&scene.swordCount){
                combat.attack();
            }
            if(e.type==SDL_EVENT_MOUSE_WHEEL && !inventory.open){if(e.wheel.y>0)inventory.scroll(1);else if(e.wheel.y<0)inventory.scroll(-1);}
            if(inventory.open&&(e.type==SDL_EVENT_MOUSE_MOTION||e.type==SDL_EVENT_MOUSE_BUTTON_DOWN)){
                int ww=0,hh=0;SDL_GetWindowSize(window.get(),&ww,&hh);
                float mx=0,my=0;SDL_GetMouseState(&mx,&my);inventory.pointer(mx,my,ww,hh);
                if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&(e.button.button==SDL_BUTTON_LEFT||e.button.button==SDL_BUTTON_RIGHT))inventory.click(e.button.button==SDL_BUTTON_RIGHT);
            }
            if(e.type==SDL_EVENT_MOUSE_MOTION&&locked&&!inventory.open&&!player.seatTransition){
                float sensitivity=.12f-.048f*combat.view().aimZoom;
                player.yaw+=e.motion.xrel*sensitivity;player.pitch=std::clamp(player.pitch-e.motion.yrel*sensitivity,-89.f,89.f);
            }
        }
    }

    void updateDoor(float dt){
        // Sweep the hinge in small angular steps; stop if the leaf would hit the player.
        float desiredDoor=doorOpen?doorOpenSign*pi*.5f:0.f;
        float deltaDoor=std::clamp(desiredDoor-doorAngle,-2.8f*dt,2.8f*dt);
        int doorSteps=std::max(1,int(std::ceil(std::abs(deltaDoor)/.025f)));
        for(int j=0;j<doorSteps;++j){
            float next=doorAngle+deltaDoor/doorSteps;
            if(!player.fly&&doorHits(player.pos.x,player.pos.y-eye,player.pos.z,next))break;
            doorAngle=next;
        }
    }

    void draw(float animationDt){
        int uiW=0,uiH=0;SDL_GetWindowSize(window.get(),&uiW,&uiH);
        if(inventory.open){float mx=0,my=0;SDL_GetMouseState(&mx,&my);inventory.pointer(mx,my,uiW,uiH);}
        const bool watching=scene.tvLoaded && player.seated && player.tvSeat && !player.seatTransition;
        television.update(watching,animationDt);
        const auto& weapon=combat.view();
        const auto& uiMesh=menu==Menu::World?inventory.drawWorld(uiW,uiH,clock.time(),player.fly):
            menu==Menu::Settings?inventory.drawSettings(uiW,uiH,renderer.sunShadows,renderer.grassTexture,wire,(SDL_GetWindowFlags(window.get())&SDL_WINDOW_FULLSCREEN)!=0):inventory.draw(uiW,uiH,weapon.rounds,weapon.reserve,weapon.reloadTime>0,weapon.hitEffect>0,flashlightOn,watching,weapon.killed,weapon.shotEffect/.14f,weapon.draw);
        if(menu==Menu::Closed && !inventory.open && (chatting || SDL_GetTicks()<replyUntil))
            inventory.drawChat(chatting,chatInput,chatReply);
        if(menu==Menu::Closed && !inventory.open && !chatting){
            if(scene.train.riding || (!player.fly && scene.train.stationAt(player.pos)>=0))
                inventory.furnitureHint(scene.train.status());
            else drawFurnitureHint();
            if(const char* prompt=interaction().prompt)inventory.drawInteraction(prompt,watching);
        }
        bool showRifle=!scene.train.riding&&menu==Menu::Closed&&!inventory.open&&inventory.rifleEquipped()&&scene.rifleCount>0;
        bool showSword=!scene.train.riding&&menu==Menu::Closed&&!inventory.open&&inventory.swordEquipped()&&scene.swordCount>0;
        bool showFlashlight=!scene.train.riding&&inventory.flashlightEquipped()&&menu==Menu::Closed&&!inventory.open;
        bool beamOn=!scene.train.riding&&inventory.flashlightEquipped()&&flashlightOn;
        bool grassTouching=!player.fly&&player.grounded&&std::abs(player.pos.y-eye-terrainHeight(player.pos.x,player.pos.z))<.23f;
        grassInteraction.update(player.pos,animationDt,grassTouching);
        scene.waterFX.step(player.pos,grassTouching,animationDt);
        const auto angles=combat.sight(player.yaw,player.pitch);
        const GpuRenderer::Frame frame{
            player.pos,angles.yaw,angles.pitch,player.gait(),player.seated,wire,
            animals,weapon,showSword,showRifle,showFlashlight,beamOn,bowReady(),
            television.time(),television.channel(),elapsed,clock.phase(),grassInteraction.contacts
        };
        if(!renderer.render(scene,frame,uiMesh)){
            SDL_Log("SDL_GPU rendering failed: %s",SDL_GetError());running=false;
        }
    }

    void frame(double seconds){
        if(menu!=Menu::World) clock.advance(seconds);
        // Clamp movement more tightly than animations on slow frames.
        const float dt=std::min(.05f,float(seconds));
        const float animationDt=std::min(.25f,float(seconds));
        elapsed+=animationDt;
        combat.update(animationDt,player.pos,player.yaw,player.pitch,!inventory.open && inventory.swordEquipped());
        animals.update(animationDt,scene.sheepCollider,scene.cowCollider);
        const bool wasPickingUp=pickupTarget!=nullptr;
        pollEvents();
        if(!bowReady())combat.cancelDraw();
        if(combat.updateAim(locked && !chatting && inventory.rifleEquipped(),dt)) shoot();
        updateDoor(dt);
        player.updateSeat(dt);
        if(menu==Menu::Closed && !inventory.open && !chatting)scene.train.advance(animationDt);
        scene.train.sync();
        if(scene.train.riding)player.pos=scene.train.passenger();
        if(!renderer.streamWorld(player.pos,scene.permanentBlocks)){
            SDL_Log("Terrain upload failed: %s",SDL_GetError());
            running=false;
            return;
        }
        if(!scene.train.riding)player.move(dt,!chatting && menu==Menu::Closed && !inventory.open);
        scene.monsters.update(animationDt,player.pos);
        scene.school.update(player.pos,elapsed);
        updatePickup(wasPickingUp?animationDt:0.f);
        draw(animationDt);
    }

public:
    int run(){
        scene.bake();
        window.reset(SDL_CreateWindow("3dGameTest | SDL_GPU",1280,720,
                                      SDL_WINDOW_RESIZABLE|SDL_WINDOW_HIGH_PIXEL_DENSITY));
        if(!window){
            SDL_Log("%s",SDL_GetError());
            return 1;
        }
        if(!renderer.init(window.get(),sceneVertices)){
            SDL_Log("SDL_GPU initialization failed: %s",SDL_GetError());
            return 1;
        }
        std::vector<Vertex>().swap(sceneVertices);
        SDL_SetWindowRelativeMouseMode(window.get(),true);
        player.spawn();
        Uint64 last=SDL_GetTicksNS();
        while(running){
            const Uint64 now=SDL_GetTicksNS();
            frame(double(now-last)*1e-9);
            last=now;
        }
        return 0;
    }
};
}

int runGame(){
    return Game{}.run();
}
