#pragma once
#include "includes.h"
#include "rbx/classes.hpp"
namespace globals
{
    inline std::string username = "minion";
    inline bool focused = false;
    inline rbx::rinstance datamodel;
    inline rbx::rinstance mouse_service;
    inline rbx::rinstance visualengine;
    inline rbx::rinstance players;
    inline rbx::rinstance workspace;
    inline rbx::rvector3 cameraposition;
    inline uint64_t gameid;
    inline rbx::rvector3 aimbotbodypart;
    inline ID3D11Device* overlaydevice = nullptr;

    inline bool hitlogse = true;
    inline bool hitsound = false;
    inline int selectedhitsound = 0;
    namespace auth
    {
        inline std::string key;
        inline bool authenticated = true;
    }

    inline int menukey = VK_INSERT;

    namespace esp
    {
        inline bool watermark = false;
        inline int font = 0;
        inline int watermarktype = 0;
        inline bool playerlist = false;
        inline bool explorer = true;
        inline bool enabled = false;
        inline bool knifeboiesp = false;
        inline bool selfesp = false;
        inline bool box = false;
        inline bool boxfilled = false;
        inline bool health = false;
        inline bool name = false;
        inline bool distance = false;
        inline bool tool = false;
        inline bool chams = false;
        inline bool glow = false;
        inline bool chamsoutline = false;
        inline bool tracers = false;
        inline bool headdot = false;
        inline bool headdotfilled = false;
        inline bool fovfilled = false;
        inline bool teamcheck = false;
        inline bool skeleton = false;
        inline bool aimbottracer = false;
        inline int maxdistance = 1000;
        namespace colors
        {
            inline float box[3] = { 255,255,255 };
            inline float aimbottracer[3] = { 255,255,255 };
            inline float tracers[3] = { 255,255,255 };
            inline float boxfilled[4] = { 1.0f,1.0f,1.0f,0.5f };
            inline float healthbar[3] = { 255,255,255 };
            inline float name[3] = { 255,255,255 };
            inline float distance[3] = { 255,255,255 };
            inline float tool[3] = { 255,255,255 };
            inline float headdot[3] = { 255,255,255 };
            inline float skeleton[3] = { 255,255,255 };
            inline float chams[4] = { 255,255,255, 255 };
            inline float chamsoutline[3] = { 255,255,255 };
            inline float fov[3] = { 255,255,255 };
            inline float fovsilent[3] = { 255,255,255 };
            inline float fovfilled[4] = { 1.0f,1.0f,1.0f,0.5f };
            inline float fovfilledsilent[4] = { 1.0f,1.0f,1.0f,0.5f };
            inline float headdotfilled[4] = { 1.0f,1.0f,1.0f,0.5f };
        }

    }
    namespace aimbot
    {
        inline int aimbotkey = 0;
        inline int minimumdsitacne = 1000;
        inline bool togglekey = 0;
        inline bool teamcheck = 0;
        inline bool enabled = false;
        inline bool disableoutoffov = false;
        inline bool prediction = false;
        inline int aimtype = 0;
        inline int aimpart = 0;
        inline bool drawfov = false;
        inline int fov = 10;
        inline int predx = 15;
        inline int predy = 15;
        inline int smoth = 1;
        inline int smothx = 1;
        inline int smothy = 1;
    }
    namespace silentaim
    {
        inline int aimbotkey = 0;
        inline bool togglekey = 0;
        inline bool teamcheck = 0;
        inline bool enabled = false;
        inline bool disableoutoffov = false;
        inline bool prediction = false;
        inline int aimpart = 0;
        inline bool drawfov = false;
        inline bool filledfov = false;
        inline int fov = 10;
        inline int predx = 1;
        inline int predy = 1;
    }
    namespace triggerbot
    {
        inline int triggerbotkey = 0;
        inline bool togglekey = 0;
        inline bool teamcheck = 0;
        inline bool enabled = false;
    }
    namespace HVH
    {
        inline bool enabled = false;
        inline bool rapidfire = false;
        inline bool antistomp = false;
        inline bool spamtp = false;
        inline bool antiaim = false;
    }
    namespace movement
    {
        inline bool cframe = false;
        inline int cspeed = 16;
        inline int caimbotkey = 0;
        inline bool ctogglekey = 0;

        inline bool fly = false;
        inline float fspeed = 1.0f;
        inline int faimbotkey = 0;
        inline bool ftogglekey = 0;

    }
    inline bool streamproof = false;


}
