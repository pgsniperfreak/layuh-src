#include "../../includes.h"
#include "movement.h"



void cframe()
{
    bool firstEnable = true;
    // Constants for smoother movement
    const float MIN_VELOCITY_THRESHOLD = 0.01f;
    const int MIN_UPDATE_DELAY = 2;  // Minimum delay for performance reasons

    while (true)
    {
        if (globals::movement::cframe)
        {
            // Handle toggle functionality
            static bool speedToggled = false;
            static bool keyPressed = false;
            if (globals::movement::ctogglekey)
            {
                if (GetAsyncKeyState(globals::movement::caimbotkey) & 0x8000)
                {
                    if (!keyPressed)
                    {
                        speedToggled = !speedToggled;
                        keyPressed = true;
                    }
                }
                else
                {
                    keyPressed = false;
                }
                if (!speedToggled)
                {
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    continue;
                }
            }
            else
            {
                if (!(GetAsyncKeyState(globals::movement::caimbotkey) & 0x8000))
                {
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    continue;
                }
            }

           

            rbx::cache::localplayer.Humanoid.SetWalkSpeed(static_cast<float>(globals::movement::cspeed));
            
        }
        else
        {
            firstEnable = true;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }
}

rbx::rvector3 looknigga(const rbx::rmatrix3& rotationMatrix) {
    return { rotationMatrix.data[2], rotationMatrix.data[2 + 3], rotationMatrix.data[2 + 6] };
}

rbx::rvector3 looknigga1(const rbx::rmatrix3& rotationMatrix) {
    return { rotationMatrix.data[0], rotationMatrix.data[0 + 3], rotationMatrix.data[0 + 6] };
}
rbx::rvector3 CalculateMovementDirection(const rbx::rvector3& look_vector, const rbx::rvector3& right_vector) {
    rbx::rvector3 direction = { 0.0f, 0.0f, 0.0f };

    if (GetAsyncKeyState('W') & 0x8000) {
        direction = direction - look_vector;
    }
    if (GetAsyncKeyState('S') & 0x8000) {
        direction = direction + look_vector;
    }

    if (GetAsyncKeyState('A') & 0x8000) {
        direction = direction - right_vector;
    }
    if (GetAsyncKeyState('D') & 0x8000) {
        direction = direction + right_vector;
    }

    if (GetAsyncKeyState(VK_SPACE) & 0x8000) {
        direction.y += 1.0f;
    }
    if (GetAsyncKeyState(VK_CONTROL) & 0x8000) {
        direction.y -= 1.0f;
    }

    return direction;
}
void fly()
{
    while (true)
    {
        if (globals::movement::fly)
        {
            static bool flyToggled = false;
            static bool keyPressed = false;
            // Handle toggle/hold functionality
            if (globals::movement::ftogglekey)
            {
                if (GetAsyncKeyState(globals::movement::faimbotkey) & 0x8000)
                {
                    if (!keyPressed)
                    {
                        flyToggled = !flyToggled;
                        keyPressed = true;
                    }
                }
                else
                {
                    keyPressed = false;
                }
                if (!flyToggled)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                    continue;
                }
            }
            else
            {
                if (!(GetAsyncKeyState(globals::movement::faimbotkey) & 0x8000))
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                    continue;
                }
            }

            
            auto character = globals::players.GetLocalPlayer().GetCharacter();
            auto hrp = character.FindFirstChild("HumanoidRootPart");

            if (!hrp.self) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                continue;
            }

            rbx::rinstance camera = globals::workspace.GetCamera();
            rbx::rmatrix3 rotation_matrix = camera.GetCameraRotation();
            rbx::rvector3 look_vector = looknigga(rotation_matrix);
            rbx::rvector3 right_vector = looknigga1(rotation_matrix);

            rbx::rvector3 direction = CalculateMovementDirection(look_vector, right_vector);

            if (direction.magnitude() > 0) {
                direction = direction.normalize();
                hrp.SetPartVelocity(direction * globals::movement::fspeed * 10.0f);
            }
            else {
                hrp.SetPartVelocity({ 0.0f, 0.0f, 0.0f });
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        else {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }
}
void hacks::movement::thread()
{
    std::thread(cframe).detach();
    std::thread(fly).detach();
}