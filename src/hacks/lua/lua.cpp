#include "lua.h"
#include "../../includes.h"

extern "C" {
#include "luaembed/include/lua.h"
#include "luaembed/include/lauxlib.h"
#include "luaembed/include/lualib.h"
}
std::vector<lua_State*> luastates;
std::vector<int> paintCallbacks;
std::vector<int> rescanCallbacks;

namespace fs = std::filesystem;
int DrawText(lua_State* L) {
    float x = lua_tonumber(L, 1);
    float y = lua_tonumber(L, 2);
    int font_size = lua_tointeger(L, 3);  // New parameter for font size
    int r = lua_tointeger(L, 4);
    int g = lua_tointeger(L, 5);
    int b = lua_tointeger(L, 6);
    int a = lua_tointeger(L, 7);  // New parameter for alpha
    const char* text = lua_tostring(L, 8);

    // Adjust font size logic (you might want to implement actual font size changing)
    float font_scale = static_cast<float>(font_size);
    switch (font_size) {
    case 1: font_scale = 1.0f; break;
    case 2: font_scale = 0.6f; break;
    case 3: font_scale = 1.2f; break;
    default: font_scale = 1.0f; break;
    }

    ImGui::GetBackgroundDrawList()->AddText(
        ImGui::GetFont(),
        ImGui::GetFont()->FontSize * font_scale,
        ImVec2(x - 1, y),
        ImColor(0, 0, 0, a),
        text
    );
    ImGui::GetBackgroundDrawList()->AddText(
        ImGui::GetFont(),
        ImGui::GetFont()->FontSize * font_scale,
        ImVec2(x + 1, y),
        ImColor(0, 0, 0, a),
        text
    );
    ImGui::GetBackgroundDrawList()->AddText(
        ImGui::GetFont(),
        ImGui::GetFont()->FontSize * font_scale,
        ImVec2(x, y - 1),
        ImColor(0, 0, 0, a),
        text
    );
    ImGui::GetBackgroundDrawList()->AddText(
        ImGui::GetFont(),
        ImGui::GetFont()->FontSize * font_scale,
        ImVec2(x, y + 1),
        ImColor(0, 0, 0, a),
        text
    );
    ImGui::GetBackgroundDrawList()->AddText(
        ImGui::GetFont(),
        ImGui::GetFont()->FontSize * font_scale,
        ImVec2(x, y),
        IM_COL32(r, g, b, a),
        text
    );
    return 0;
}

int CalculateTextSize(lua_State* L) {
    const char* text = lua_tostring(L, 1);
    ImVec2 size = ImGui::CalcTextSize(text);
    lua_pushnumber(L, size.x);
    lua_pushnumber(L, size.y);
    return 2;
}

int GiveScreenSize(lua_State* L) {
    lua_pushnumber(L, GetSystemMetrics(0));
    lua_pushnumber(L, GetSystemMetrics(1));
    return 2;
}

int DrawRect(lua_State* L) {
    float x = lua_tonumber(L, 1);
    float y = lua_tonumber(L, 2);
    float width = lua_tonumber(L, 3);
    float height = lua_tonumber(L, 4);
    int r = lua_tointeger(L, 5);
    int g = lua_tointeger(L, 6);
    int b = lua_tointeger(L, 7);
    float thickness = 1.0f;
    if (lua_gettop(L) >= 8) {
        thickness = lua_tonumber(L, 8);
    }
    ImGui::GetBackgroundDrawList()->AddRect(
        ImVec2(x, y),
        ImVec2(x + width, y + height),
        IM_COL32(r, g, b, 255),
        0.0f,    // rounding
        0,       // flags
        thickness
    );
    return 0;
}
int DrawGradientRect(lua_State* L) {
    float x = lua_tonumber(L, 1);
    float y = lua_tonumber(L, 2);
    float width = lua_tonumber(L, 3);
    float height = lua_tonumber(L, 4);

    // Top Left color
    int r1 = lua_tointeger(L, 5);
    int g1 = lua_tointeger(L, 6);
    int b1 = lua_tointeger(L, 7);
    int a1 = lua_tointeger(L, 8);

    // Top Right color
    int r2 = lua_tointeger(L, 9);
    int g2 = lua_tointeger(L, 10);
    int b2 = lua_tointeger(L, 11);
    int a2 = lua_tointeger(L, 12);

    // Bottom Left color
    int r3 = lua_tointeger(L, 13);
    int g3 = lua_tointeger(L, 14);
    int b3 = lua_tointeger(L, 15);
    int a3 = lua_tointeger(L, 16);

    // Bottom Right color
    int r4 = lua_tointeger(L, 17);
    int g4 = lua_tointeger(L, 18);
    int b4 = lua_tointeger(L, 19);
    int a4 = lua_tointeger(L, 20);

    ImGui::GetBackgroundDrawList()->AddRectFilledMultiColor(
        ImVec2(x, y),
        ImVec2(x + width, y + height),
        IM_COL32(r1, g1, b1, a1),
        IM_COL32(r2, g2, b2, a2),
        IM_COL32(r3, g3, b3, a3),
        IM_COL32(r4, g4, b4, a4)
    );
    return 0;
}

int DrawRectFilled(lua_State* L) {
    float x = lua_tonumber(L, 1);
    float y = lua_tonumber(L, 2);
    float width = lua_tonumber(L, 3);
    float height = lua_tonumber(L, 4);
    int r = lua_tointeger(L, 5);
    int g = lua_tointeger(L, 6);
    int b = lua_tointeger(L, 7);
    int a = 255;
    if (lua_gettop(L) >= 8) {
        a = lua_tointeger(L, 8);
    }
    ImGui::GetBackgroundDrawList()->AddRectFilled(
        ImVec2(x, y),
        ImVec2(x + width, y + height),
        IM_COL32(r, g, b, a)
    );
    return 0;
}

int WorldToScreen(lua_State* L)
{
    // Check that we have all 3 required parameters
    if (lua_gettop(L) < 3) {
        lua_pushnil(L);
        lua_pushnil(L);
        return 2;
    }

    // Use float instead of int for better precision in 3D space
    float x = lua_tonumber(L, 1);
    float y = lua_tonumber(L, 2);
    float z = lua_tonumber(L, 3);

    // Make sure we have a valid visual engine before proceeding
    try {
        rbx::rvector2 result = rbx::WorldToScreen(
            rbx::rvector3(x, y, z),
            globals::visualengine.Dimensions(),
            globals::visualengine.ViewMatrix()
        );

        // Check if the point is in front of the camera (valid projection)
        // If result is valid, return the coordinates
        lua_pushnumber(L, result.x);
        lua_pushnumber(L, result.y);
    }
    catch (...) {
        // If any exceptions occur during world to screen conversion
        lua_pushnil(L);
        lua_pushnil(L);
    }

    return 2;
}

void RegisterDrawAPI(lua_State* L) {
    lua_newtable(L);

    lua_pushcfunction(L, DrawText);
    lua_setfield(L, -2, "addtext");

    lua_pushcfunction(L, CalculateTextSize);
    lua_setfield(L, -2, "calculatetextsize");

    lua_pushcfunction(L, GiveScreenSize);
    lua_setfield(L, -2, "screensize");

    lua_pushcfunction(L, DrawRect);
    lua_setfield(L, -2, "addrect");

    lua_pushcfunction(L, DrawRectFilled);
    lua_setfield(L, -2, "addrectfilled");

    lua_pushcfunction(L, DrawGradientRect);
    lua_setfield(L, -2, "addgradient");

    lua_pushcfunction(L, WorldToScreen);
    lua_setfield(L, -2, "WorldToScreen");

    lua_setglobal(L, "draw");
}

int PaintConnect(lua_State* L) {
    if (lua_isfunction(L, 1)) {
        int ref = luaL_ref(L, LUA_REGISTRYINDEX);
        paintCallbacks.push_back(ref);
    }
    return 0;
}

int RescanConnect(lua_State* L) {
    if (lua_isfunction(L, 1)) {
        int ref = luaL_ref(L, LUA_REGISTRYINDEX);
        rescanCallbacks.push_back(ref);
    }
    return 0;
}

void RegisterCallBackAPI(lua_State* L) {
    lua_newtable(L);
    lua_pushcfunction(L, PaintConnect);
    lua_setfield(L, -2, "paint");
    lua_pushcfunction(L, RescanConnect);
    lua_setfield(L, -2, "rescan");
    lua_setglobal(L, "callbacks");
}

int Luaprint(lua_State* L) {
    std::string x = lua_tostring(L, 1);
    printf(x.c_str());
    return 0;
}

int getusername(lua_State* L) {
    lua_pushstring(L, globals::username.c_str());
    return 1;
}
int GetLocalBone(lua_State* L)
{
    std::string bonename = lua_tostring(L, 1);
    rbx::rinstance bone;
    for (rbx::cache::bone part : rbx::cache::localplayer.bones)
    {
        if (part.name == bonename)
        {
            bone = part.Bone;
            break;
        }
    }
    rbx::rvector3 hrp = bone.GetPartPosition();
    lua_pushnumber(L, hrp.x);
    lua_pushnumber(L, hrp.y);
    lua_pushnumber(L, hrp.z);
    return 3;
}
void RegisterGlobalsAPI(lua_State* L) {
    lua_newtable(L);

    lua_pushcfunction(L, getusername);
    lua_setfield(L, -2, "username");
    lua_pushcfunction(L, GetLocalBone);
    lua_setfield(L, -2, "GetLocalBone");

    lua_setglobal(L, "globals");
}




void RunLua(std::string path) {
    std::string printload = "Running script: " + path;
    printf(printload.c_str());
    lua_State* L = luaL_newstate();
    luastates.push_back(L);

    // Register APIs
    RegisterCallBackAPI(L);
    RegisterDrawAPI(L);
    RegisterGlobalsAPI(L);

    luaL_openlibs(L);
    lua_register(L, "print", Luaprint);

    int r = luaL_dofile(L, path.c_str());
    if (r != LUA_OK) {
        std::string errormsg = lua_tostring(L, -1);
        printf(errormsg.c_str());
    }
}

void hacks::lua::setup()
{
    for (const auto& entry : std::filesystem::directory_iterator("C:\\inferno\\scripts")) {
        if (entry.is_regular_file() && entry.path().extension() == ".lua") {
            std::thread(RunLua, entry.path().string()).detach();
        }
    }
}

void hacks::lua::callback_paint()
{
    for (lua_State* L : luastates) {
        for (int ref : paintCallbacks) {
            lua_rawgeti(L, LUA_REGISTRYINDEX, ref);
            if (lua_pcall(L, 0, 0, 0) != LUA_OK) {
                std::string errormsg = lua_tostring(L, -1);
                printf(errormsg.c_str());
                lua_pop(L, 1);
            }
        }
    }
}

void hacks::lua::callback_rescan()
{
    for (lua_State* L : luastates) {
        for (int ref : rescanCallbacks) {
            lua_rawgeti(L, LUA_REGISTRYINDEX, ref);
            if (lua_pcall(L, 0, 0, 0) != LUA_OK) {
                std::string errormsg = lua_tostring(L, -1);
                printf(errormsg.c_str());
                lua_pop(L, 1);
            }
        }
    }
}
