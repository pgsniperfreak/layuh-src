#pragma once
#include <iostream>
#include <string>
#include <windows.h>
#include <thread>
#include <cmath>
#include <d3d11.h>
#include <d3dx11.h>
#include "globals.hpp"
#include <chrono>
#include <algorithm>
#include <filesystem>
#include "overlay/overlay.h"
#define IMGUI_DEFINE_MATH_OPERATORS
#include "../ext/imgui/imgui.h"
#include "../ext/imgui/imgui_internal.h"
#include "../ext/imgui/imgui_impl_dx11.h"
#include "../ext/imgui/imgui_impl_win32.h"
#include "memory/memify.h"
#include <cstdlib>   
#include <ctime>    
#include <array>
#include "xorstr.hpp"
#include "rbx/offsets.hpp"
#include "rbx/classes.hpp"
#include "cache/cache.h"
#include <D3DX11tex.h>
#include "hacks/aimbot/aimbot.h"
#include "hacks/esp/esp.h"
#include "hacks/movement/movement.h"
#include "hacks/explorer/explorer.h"
#include "hacks/lua/lua.h"
#include "vmprotect/VMProtect.h"
#include <curl/curl.h>
#include "overlay/json.hpp"
#include "mapcache/mapcache.h"
#define vmmutation VMProtectBeginMutation(("_Mutation_"));
#define vmvirt VMProtectBeginVirtualization(("_Virtualization_"));
#define vmultra VMProtectBeginUltra(("_Ultra_"));
#define vmend VMProtectEnd();

#define _(str) VMProtectDecryptStringA(str)
#define __(str) VMProtectDecryptStringW(str)

#define VMPIsDebuggerPresent() VMProtectIsDebuggerPresent(TRUE)
#define VMPIsVirtualMachine() VMProtectIsVirtualMachinePresent()
#define VMPIsValidCRC() VMProtectIsValidImageCRC()