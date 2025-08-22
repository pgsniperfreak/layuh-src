#include "esp.h"
#include "../../includes.h"
#include <unordered_map>

// ========================= Helper Functions =========================

inline ImColor ColorFromFloat(float* color) {
    return ImColor(color[0], color[1], color[2]);
}

inline ImColor ColorFromFloat4(float* color) {
    return ImColor(color[0], color[1], color[2], color[3]);
}

inline rbx::rvector3 vector_sub(rbx::rvector3 one, rbx::rvector3 two) {
    return { one.x - two.x, one.y - two.y, one.z - two.z };
}

inline rbx::rvector3 vector_add(rbx::rvector3 one, rbx::rvector3 two) {
    return { one.x + two.x, one.y + two.y, one.z + two.z };
}

ImVec2 GetBonePosition(rbx::cache::cachedplayer plr,std::string BoneName)
{
    ImVec2 Position(-1, -1);
    for (int i = 0; i < 7; ++i) {
        std::cout << "Loop iteration: " << i << std::endl;

        for (rbx::rinstance bone : plr.PlayerObject.GetCharacter().GetChildren())
        {
            if (bone.GetName() == BoneName)
            {
                //std::cout << "Found " << BoneName << std::endl;
                rbx::rvector2 SCREEN;
                SCREEN = rbx::WorldToScreen(bone.GetPartPosition(), globals::visualengine.Dimensions(), globals::visualengine.ViewMatrix());
                Position = { SCREEN.x, SCREEN.y };
                break;
            }
        }
    }
    return Position;
}

void drawskeleton(rbx::cache::cachedplayer plr, ImDrawList* draw)
{
    if (plr.r15)
    {

    }
    else
    {
        ImVec2 Head = GetBonePosition(plr, "Head");
        ImVec2 Torso = GetBonePosition(plr, "Torso");
        ImVec2 LeftArm = GetBonePosition(plr, "Left Arm");
        ImVec2 RightArm = GetBonePosition(plr, "Right Arm");
        ImVec2 LeftLeg = GetBonePosition(plr, "Left Leg");
        ImVec2 RightLeg = GetBonePosition(plr, "RightLeg");
        draw->AddLine(
            Head,
            Torso,
            ColorFromFloat(globals::esp::colors::skeleton)
        );
        
    }
}
void DrawTextWithOutline(ImDrawList* draw, const ImVec2& pos, ImColor color, const std::string& text) {
    
    draw->AddText(ImVec2(pos.x - 1, pos.y), ImColor(0, 0, 0), text.c_str());
    draw->AddText(ImVec2(pos.x + 1, pos.y), ImColor(0, 0, 0), text.c_str());
    draw->AddText(ImVec2(pos.x, pos.y - 1), ImColor(0, 0, 0), text.c_str());
    draw->AddText(ImVec2(pos.x, pos.y + 1), ImColor(0, 0, 0), text.c_str());

   
    draw->AddText(ImVec2(pos.x - 1, pos.y - 1), ImColor(0, 0, 0), text.c_str());
    draw->AddText(ImVec2(pos.x + 1, pos.y - 1), ImColor(0, 0, 0), text.c_str());
    draw->AddText(ImVec2(pos.x - 1, pos.y + 1), ImColor(0, 0, 0), text.c_str());
    draw->AddText(ImVec2(pos.x + 1, pos.y + 1), ImColor(0, 0, 0), text.c_str());

    
    draw->AddText(pos, color, text.c_str());
}
std::string lastaction = "Render";
rbx::rvector3 TransformPoint(const rbx::rvector3& point, const rbx::rmatrix3& rot, const rbx::rvector3& pos) {
    return {
        rot.data[0] * point.x + rot.data[1] * point.y + rot.data[2] * point.z + pos.x,
        rot.data[3] * point.x + rot.data[4] * point.y + rot.data[5] * point.z + pos.y,
        rot.data[6] * point.x + rot.data[7] * point.y + rot.data[8] * point.z + pos.z
    };
}
struct PlayerESPState {
    double smoothHealth = 0.0;
};

std::unordered_map<std::uintptr_t, PlayerESPState> playerESPStates;
void drawoutlinedline(ImDrawList* draw, ImVec2 p1, ImVec2 p2 , ImColor cl)
{

    draw->AddLine(ImVec2(p1.x - 1, p1.y - 1), ImVec2(p2.x - 1, p2.y - 1), ImColor(0, 0, 0), 1.0f); draw->AddLine(ImVec2(p1.x + 1, p1.y + 1), ImVec2(p2.x + 1, p2.y + 1), ImColor(0, 0, 0), 1.0f); draw->AddLine(p1, p2, cl, 1.0f);
}

void hacks::esp::render() {
    // Early exits for optimization
    if (!globals::esp::enabled) {
        return;
    }

    if (!globals::datamodel.FindFirstChildOfClass("Players").self) {
        return;
    }

    // Setup
    POINT cursor_point;
    GetCursorPos(&cursor_point);
    ScreenToClient(FindWindowA(0, "Roblox"), &cursor_point);

    auto dimensions = globals::visualengine.Dimensions();
    auto viewmatrix = globals::visualengine.ViewMatrix();
    auto localplayer = globals::players.GetLocalPlayer();
    auto draw = ImGui::GetBackgroundDrawList();
    draw->Flags = ImDrawListFlags_None;
   
    auto startTime = std::chrono::high_resolution_clock::now();
    const auto timeoutDuration = std::chrono::milliseconds(100);
    int playerCheckCount = 0;

 
    if (globals::aimbot::drawfov) {
        draw->AddCircle({ (float)cursor_point.x, (float)cursor_point.y }, globals::aimbot::fov + 1, ImColor(0, 0, 0));
        draw->AddCircle({ (float)cursor_point.x, (float)cursor_point.y }, globals::aimbot::fov, ColorFromFloat(globals::esp::colors::fov));
        draw->AddCircle({ (float)cursor_point.x, (float)cursor_point.y }, globals::aimbot::fov - 1, ImColor(0, 0, 0));

        if (globals::esp::fovfilled) {
            draw->AddCircleFilled({ (float)cursor_point.x, (float)cursor_point.y }, globals::aimbot::fov - 2, ColorFromFloat4(globals::esp::colors::fovfilled));
        }
    }
    if (globals::silentaim::drawfov) {
        draw->AddCircle({ (float)cursor_point.x, (float)cursor_point.y }, globals::silentaim::fov + 1, ImColor(0, 0, 0));
        draw->AddCircle({ (float)cursor_point.x, (float)cursor_point.y }, globals::silentaim::fov, ColorFromFloat(globals::esp::colors::fovsilent));
        draw->AddCircle({ (float)cursor_point.x, (float)cursor_point.y }, globals::silentaim::fov - 1, ImColor(0, 0, 0));

        if (globals::silentaim::filledfov) {
            draw->AddCircleFilled({ (float)cursor_point.x, (float)cursor_point.y }, globals::silentaim::fov - 2, ColorFromFloat4(globals::esp::colors::fovfilledsilent));
        }
    }

    if (globals::esp::aimbottracer)
    {
        if (globals::aimbotbodypart.x != -1)
        {
            rbx::rvector2 targetpos = rbx::WorldToScreen(globals::aimbotbodypart, dimensions, viewmatrix);
            
            if (targetpos.x != -1)
            {
                drawoutlinedline(draw, { targetpos.x, targetpos.y }, { (float)cursor_point.x, (float)cursor_point.y }, ColorFromFloat(globals::esp::colors::aimbottracer));
            }
        }
    }

    
    // Process each player
    for (rbx::cache::cachedplayer& player : rbx::cache::cachedplayers) {
        // Only check time every few players to reduce overhead
        if (++playerCheckCount % 3 == 0) {
            auto currentTime = std::chrono::high_resolution_clock::now();
            if (std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - startTime) > timeoutDuration) {
                std::cout << "[aimware] ESP timed out." << std::endl;
                std::cout << "[aimware] [timeout] last action - " << lastaction << std::endl;
                return;
            }
        }

        //Skip invalid players
        if (globals::gameid != 113491250 && globals::gameid != 1168263273 && globals::gameid != 4785126950 && globals::gameid != 4620241901 && globals::gameid != 2132866904 && globals::gameid != 913400159)
        {
            

            

            if (!globals::esp::selfesp && player.PlayerObject == localplayer) {
                continue;
            }
            
            if (player.distance > globals::esp::maxdistance) {
                continue;
            }
        }
        if (globals::gameid != 113491250 && globals::gameid != 4785126950 && globals::gameid != 4620241901 && globals::gameid != 2132866904)
        {
            if (player.health <= 0) {
                continue;
            }

        }
        if (globals::gameid != 1168263273 && globals::gameid != 4785126950 && globals::gameid != 4620241901 && globals::gameid != 2132866904 && globals::gameid != 913400159)
        {
            if (globals::esp::teamcheck && player.team.self == rbx::cache::localplayer.team.self) {
                continue;
            }

        }
       
        lastaction = "AfterCHECKS";
        // Get player root part
        auto hpr = player.HumanoidRootPart;
        if (!hpr.self) {
            continue;
        }

        // Calculate player positions on screen
        auto rootPartPos = hpr.GetPartPosition();
       // auto root2dpos = rbx::WorldToScreen(rootPartPos, dimensions, viewmatrix);
        
          //  if (root2dpos.x == -1)
           //     continue;
        


        bool cont = false;
        for (rbx::cache::bone bone : player.bones)
        {
            if (rbx::WorldToScreen(bone.Bone.GetPartPosition(), dimensions, viewmatrix).x == -1)
            {
                cont = true;
                break;
            }
        }

        if (cont)
            continue;

        // Calculate box dimensions
    
      
       
        ImVec2 box_min;
        ImVec2 box_max;
        float left = FLT_MAX, top = FLT_MAX, right = -FLT_MAX, bottom = -FLT_MAX;
       
        for (rbx::cache::bone& bodypart : player.bones) {
            if (!bodypart.Bone.self)
                continue;
            if (bodypart.name == "HumanoidRootPart")
                continue;

            const rbx::rvector3& size = bodypart.size;
            const rbx::rvector3& pos = bodypart.Bone.GetPartPosition();
           // const rbx::rmatrix3& rot = bodypart.Bone.GetPartRotation();

            const float hx = size.x * 0.5f;
            const float hy = size.y * 0.5f;
            const float hz = size.z * 0.5f;

            // 8 box corners in local space (static means allocated once)
            static const rbx::rvector3 local_corners[8] = {
                { -1, -1, -1 }, { 1, -1, -1 },
                { -1,  1, -1 }, { 1,  1, -1 },
                { -1, -1,  1 }, { 1, -1,  1 },
                { -1,  1,  1 }, { 1,  1,  1 }
            };

            bool part_visible = false;

            for (int i = 0; i < 8; ++i) {
                // Scale corner directly (avoids building full vector array)
                rbx::rvector3 corner = {
                    local_corners[i].x * hx,
                    local_corners[i].y * hy,
                    local_corners[i].z * hz
                };

                rbx::rvector3 world = corner + pos;
                rbx::rvector2 screen = rbx::WorldToScreen(world, dimensions, viewmatrix);

                if (screen.x != -1 && screen.y != -1) {
                    part_visible = true;

                    if (screen.x < left)     left = screen.x;
                    if (screen.y < top)      top = screen.y;
                    if (screen.x > right)    right = screen.x;
                    if (screen.y > bottom)   bottom = screen.y;
                }
            }

            if (!part_visible)
                continue;
        }


        if (left >= right || top >= bottom) {
            return;
        }
       
        lastaction = "Body Calculations";
        ImVec2 top_left(left, top - 7);
        ImVec2 bottom_right(right, bottom);

        ImVec2 pos = { top_left.x, top_left.y};
        ImVec2 size = { bottom_right.x - top_left.x, bottom_right.y - top_left.y };
        // Directly use the calculated points
        box_min = top_left;
        box_max = bottom_right;
        // Draw ESP box if enabled
        if (globals::esp::box) {
            // Outer black outline
            draw->AddRect(
                { box_min.x - 1.5f, box_min.y - 1.5f },
                { box_max.x + 1.5f, box_max.y + 1.5f },
                ImColor(0, 0, 0), 0.0f, ImDrawFlags_None, 1
            );

            // Main box
            draw->AddRect(
                box_min,
                box_max,
                ColorFromFloat(globals::esp::colors::box), 0.0f, ImDrawFlags_None, 1
            );

            // Inner black outline
            draw->AddRect(
                { box_min.x + 1.5f, box_min.y + 1.5f },
                { box_max.x - 1.5f, box_max.y - 1.5f },
                ImColor(0, 0, 0), 0.0f, ImDrawFlags_None, 1
            );

            // Filled box if enabled
            if (globals::esp::boxfilled) {
                draw->AddRectFilled(
                    { box_min.x + 2, box_min.y + 2 },
                    { box_max.x - 2, box_max.y - 2 },
                    ColorFromFloat4(globals::esp::colors::boxfilled)
                );
            }
        }
        if (globals::esp::headdot)
        {
            // Get world position of the head
            rbx::rvector3 headPos = player.Head.GetPartPosition();
            rbx::rvector3 cameraPos = globals::cameraposition;

            float distance = sqrtf(
                (headPos.x - cameraPos.x) * (headPos.x - cameraPos.x) +
                (headPos.y - cameraPos.y) * (headPos.y - cameraPos.y) +
                (headPos.z - cameraPos.z) * (headPos.z - cameraPos.z)
            );

            // Convert world position to screen position
            rbx::rvector2 screenpos = rbx::WorldToScreen(headPos, dimensions, viewmatrix);

            // Scale radius based on distance (tweak the formula to your liking)
            float radius = std::clamp(450.0f / distance, 3.0f, 200.0f); // avoid it getting too small or too big

            // Outline for glow effect
           // draw->AddCircle({ screenpos.x - 1, screenpos.y - 1 }, radius, ImColor(0, 0, 0), 5);
            //draw->AddCircle({ screenpos.x + 1, screenpos.y + 1 }, radius, ImColor(0, 0, 0), 5);

            // Main circle
            draw->AddCircle({ screenpos.x, screenpos.y }, radius, ImColor(0, 0, 0), 32, 2.0f); // 2.5f is outline thickness

            // Draw filled circle (optional)
            if (globals::esp::headdotfilled)
            {
                draw->AddCircleFilled({ screenpos.x, screenpos.y }, radius, ColorFromFloat4(globals::esp::colors::headdotfilled), 32);
            }

            // Draw main circle over it
            draw->AddCircle({ screenpos.x, screenpos.y }, radius, ColorFromFloat(globals::esp::colors::headdot), 32, 1.0f);
        }
      
        if (globals::esp::health) {
            double rawHealth = static_cast<double>(player.Humanoid.Health());
            double playerMaxHealth = static_cast<double>(player.Humanoid.MaxHealth());

            if (globals::gameid == 1168263273) {
                rawHealth = static_cast<double>(player.health);
                playerMaxHealth = static_cast<double>(player.maxhealth);
            }

            
            auto& state = playerESPStates[player.address];
          
            state.smoothHealth += (rawHealth - state.smoothHealth) * 0.01;
            state.smoothHealth = std::clamp(state.smoothHealth, 0.0, playerMaxHealth);


            double playerHealth = state.smoothHealth;

         
            double healthPercentage = (playerMaxHealth > 0.0) ? (playerHealth / playerMaxHealth) : 0.0;

           
            float healthBarHeight = static_cast<float>(box_max.y -  box_min.y);
            float filledHealthBarHeight = static_cast<float>(healthBarHeight * healthPercentage);
            float emptyBarHeight = healthBarHeight - filledHealthBarHeight;
            float filledHealthMaxY = box_min.y + emptyBarHeight;

            ImVec2 health_min = ImVec2(box_min.x - 6.0f, filledHealthMaxY);
            ImVec2 health_max = ImVec2(box_min.x - 4.0f, box_max.y);


           

            draw->AddRectFilled(
                { health_min.x - 1, box_min.y - 1 },
                { health_max.x + 1, health_max.y + 1 },
                ImColor(0, 0, 0)
            );


            // Health bar (colored)
            draw->AddRectFilled(
                health_min,
                health_max,
                ColorFromFloat(globals::esp::colors::healthbar)
            );
            if ((int)std::ceil(playerHealth) != playerMaxHealth)
            {

                DrawTextWithOutline(ImGui::GetForegroundDrawList(), health_min - ImVec2(6, 4), ImColor(255, 255, 255), std::to_string((int)std::ceil(playerHealth)));

            }
            // Health bar outline
            draw->AddRect(
                { health_min.x - 1, health_min.y - 1 },
                { health_max.x + 1, health_max.y + 1 },
                ImColor(0, 0, 0)
            );
        }

        // Draw player name if enabled
        if (globals::esp::name) {
            std::string name = player.PlayerName;
            ImVec2 textSize = ImGui::CalcTextSize(name.c_str());
            ImVec2 name_pos = ImVec2(box_min.x + (box_max.x - box_min.x) / 2 - textSize.x / 2, box_min.y - 15);

            DrawTextWithOutline(draw, name_pos, ColorFromFloat(globals::esp::colors::name), name);
        }

        // Draw distance if enabled
        if (globals::esp::distance) {
            std::string distanceText = "[" + std::to_string(player.distance) + " studs]";
            ImVec2 textSize = ImGui::CalcTextSize(distanceText.c_str());
            ImVec2 dist_pos = ImVec2(box_min.x + (box_max.x - box_min.x) / 2 - textSize.x / 2, box_max.y + 5);

            DrawTextWithOutline(draw, dist_pos, ColorFromFloat(globals::esp::colors::distance), distanceText);
        }

        // Draw tool/weapon if enabled
        if (globals::esp::tool && player.tool.self) {
            std::string toolName = player.tool.GetName();
            ImVec2 textSize = ImGui::CalcTextSize(toolName.c_str());
            ImVec2 tool_pos;

            if (globals::esp::distance) {
                tool_pos = ImVec2(box_min.x + (box_max.x - box_min.x) / 2 - textSize.x / 2, box_max.y + 20);
            }
            else {
                tool_pos = ImVec2(box_min.x + (box_max.x - box_min.x) / 2 - textSize.x / 2, box_max.y + 5);
            }

            DrawTextWithOutline(draw, tool_pos, ColorFromFloat(globals::esp::colors::tool), toolName);
        }

      
        if (globals::esp::tracers) {
            rbx::rvector2 toscreen;
            for (rbx::cache::bone bone : player.bones)
            {
                toscreen = rbx::WorldToScreen(bone.Bone.GetPartPosition(), dimensions, viewmatrix);
            }
            drawoutlinedline(draw, { toscreen.x, toscreen.y }, { (float)cursor_point.x, (float)cursor_point.y }, ColorFromFloat(globals::esp::colors::tracers));
        }
        // Skeleton bone links definition (keeping your original definitions)
        
        if (globals::esp::skeleton)
        {
            drawskeleton(player, draw);
        }

 
        // Draw chams if enabled - this is the most resource-intensive part
        if (globals::esp::chams) {
            // Limit number of bones processed per player to prevent timeout
            int processedBones = 0;
            int maxBonesToProcess = 15;

            for (rbx::cache::bone& part : player.bones) {
                // Check time more frequently during chams processing
                if (++playerCheckCount % 5 == 0) {
                    auto currentTime = std::chrono::high_resolution_clock::now();
                    if (std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - startTime) > timeoutDuration) {
                        std::cout << "[gs.vip] ESP chams timed out." << std::endl;
                        return;
                    }
                }

                // Limit bones processed per player
                if (processedBones++ > maxBonesToProcess) {
                    break;
                }

                // Skip the root part
                if (part.name == "HumanoidRootPart") {
                    continue;
                }

                auto partpos3d = part.Bone.GetPartPosition();

                // Skip bones that are too far from the root part
                rbx::rvector3 distVec = vector_sub(partpos3d, rootPartPos);
                float boneDist = sqrt(distVec.x * distVec.x + distVec.y * distVec.y + distVec.z * distVec.z);
                if (boneDist > 10.0f) {
                    continue;
                }

                auto partsize = part.size;
                auto partrot = part.Bone.GetPartRotation();

                // Define the 8 corners of the 3D box
                rbx::rvector3 half_size = { partsize.x / 2, partsize.y / 2, partsize.z / 2 };
                rbx::rvector3 local_corners[8] = {
                    { -half_size.x, -half_size.y, -half_size.z }, // Back bottom left
                    {  half_size.x, -half_size.y, -half_size.z }, // Back bottom right
                    {  half_size.x,  half_size.y, -half_size.z }, // Back top right
                    { -half_size.x,  half_size.y, -half_size.z }, // Back top left
                    { -half_size.x, -half_size.y,  half_size.z }, // Front bottom left
                    {  half_size.x, -half_size.y,  half_size.z }, // Front bottom right
                    {  half_size.x,  half_size.y,  half_size.z }, // Front top right
                    { -half_size.x,  half_size.y,  half_size.z }  // Front top left
                };

                // Transform corners to screen space
                bool anyInvisible = false;
                ImVec2 screen_corners[8];
                rbx::rvector3 world_corners[8];

                for (int i = 0; i < 8; i++) {
                    // Apply rotation
                    rbx::rvector3 rotated = {
                        partrot.data[0] * local_corners[i].x + partrot.data[1] * local_corners[i].y + partrot.data[2] * local_corners[i].z,
                        partrot.data[3] * local_corners[i].x + partrot.data[4] * local_corners[i].y + partrot.data[5] * local_corners[i].z,
                        partrot.data[6] * local_corners[i].x + partrot.data[7] * local_corners[i].y + partrot.data[8] * local_corners[i].z
                    };

                    // Translate to world position
                    world_corners[i] = {
                        partpos3d.x + rotated.x,
                        partpos3d.y + rotated.y,
                        partpos3d.z + rotated.z
                    };

                    // Project to screen space
                    rbx::rvector2 screen_pos = rbx::WorldToScreen(world_corners[i], dimensions, viewmatrix);
                    if (screen_pos.x == -1 || screen_pos.y == -1) {
                        anyInvisible = true;
                        break; // Early exit - at least one corner is off screen
                    }

                    screen_corners[i] = { screen_pos.x, screen_pos.y };
                }

                if (anyInvisible) {
                    continue; // Skip this bone if any corner is off screen
                }

                // Colors for the chams
                ImColor fill_color = ColorFromFloat4(globals::esp::colors::chams);
                ImColor outline_color = ColorFromFloat(globals::esp::colors::chamsoutline);

                // Define faces of the cube - use a simplified struct to reduce memory usage
                struct face_t {
                    int indices[4];
                    float avg_depth;
                };

                face_t faces[6] = {
                    {{0, 1, 2, 3}, 0.0f}, // Back
                    {{4, 5, 6, 7}, 0.0f}, // Front
                    {{0, 4, 7, 3}, 0.0f}, // Left
                    {{1, 5, 6, 2}, 0.0f}, // Right
                    {{3, 2, 6, 7}, 0.0f}, // Top
                    {{0, 1, 5, 4}, 0.0f}  // Bottom
                };

                // Calculate depth for each face (for painter's algorithm)
                for (int i = 0; i < 6; i++) {
                    float sum_z = 0.0f;
                    for (int j = 0; j < 4; j++) {
                        sum_z += world_corners[faces[i].indices[j]].z;
                    }
                    faces[i].avg_depth = sum_z / 4.0f;
                }

                // Sort faces from back to front
                std::sort(faces, faces + 6, [](const face_t& a, const face_t& b) {
                    return a.avg_depth < b.avg_depth;
                    });

                // Draw faces
                for (int i = 0; i < 6; i++) {
                    // Get the four corners for this face
                    ImVec2 quad[4] = {
                        screen_corners[faces[i].indices[0]],
                        screen_corners[faces[i].indices[1]],
                        screen_corners[faces[i].indices[2]],
                        screen_corners[faces[i].indices[3]]
                    };

                    
                    draw->AddConvexPolyFilled(quad, 4, fill_color);
                    
                    
                    if (globals::esp::chamsoutline) {
                        draw->AddLine(quad[0], quad[1], outline_color, 0.1f);
                        draw->AddLine(quad[1], quad[2], outline_color, 0.1f);
                        draw->AddLine(quad[2], quad[3], outline_color, 0.1f);
                        draw->AddLine(quad[3], quad[0], outline_color, 0.1f);

                    }
                    if (globals::esp::glow)
                    {
                       // draw->AddShadowConvexPoly(quad, 4, outline_color, 10, {0,0});
                        draw->AddShadowRect(quad[0], quad[1] + ImVec2(0, 1), outline_color, 0.1f, {0,0});
                        draw->AddShadowRect(quad[1], quad[2] + ImVec2(0,1), outline_color, 0.1f, { 0,0 });
                        draw->AddShadowRect(quad[2], quad[3] + ImVec2(0,1), outline_color, 0.1f, { 0,0 });
                        draw->AddShadowRect(quad[3], quad[0] + ImVec2(0,1), outline_color, 0.1f, { 0,0 });
                       
                    }
                        
                }
            
        }
        }
    }
}