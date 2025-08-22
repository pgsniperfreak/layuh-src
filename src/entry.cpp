#include "includes.h"
#include "keyauth/auth.hpp"
#include "keyauth/skStr.h"
memify mem(_("RobloxPlayerBeta.exe"));

using namespace KeyAuth;
std::string name = skCrypt("bobsense").decrypt(); // App name
std::string ownerid = skCrypt("q1iz8BSwbW").decrypt(); // Account ID
std::string secret = skCrypt("a868bc25964fbab26494cd23f410cd7a427fcfd78ad08c131fe1bd929deea846").decrypt(); // Application secret (not used in latest C++ example)
std::string version = skCrypt("1.0").decrypt(); // Application version. Used for automatic downloads see video here https://www.youtube.com/watch?v=kW195PLCBKs
std::string url = skCrypt("https://keyauth.win/api/1.3/").decrypt(); // change if using KeyAuth custom domains feature
std::string path = skCrypt("").decrypt(); // (OPTIONAL) see tutorial here https://www.youtube.com/watch?v=I9rxt821gMk&t=1s
api KeyAuthApp(name, ownerid, version, url, path);
std::string readstring(std::uint64_t address)
{
    std::string string;
    char character = 0;
    int char_size = sizeof(character);
    int offset = 0;
    string.reserve(204);

    while (offset < 200)
    {
        character = mem.Read<char>(address + offset);

        if (character == 0)
            break;

        offset += char_size;
        string.push_back(character);
    }

    return string;
}

std::string readstringAlt(std::uint64_t string)
{
    const auto length = mem.Read<int>(string + 0x18);

    if (length >= 16u)
    {
        const auto New = mem.Read<std::uint64_t>(string);
        return readstring(New);
    }
    else
    {
        const auto Name = readstring(string);
        return Name;
    }
}





void autorescan()
{
    while (true)
    {
        uintptr_t fakedatamodel = mem.Read<uintptr_t>(mem.GetBase(_("RobloxPlayerBeta.exe")) + 0x6726238);
        auto currentdtmodel = mem.Read<rbx::rinstance>(fakedatamodel + 0x1B8);
        if (currentdtmodel != globals::datamodel)
        {
            printf(_("[adornee] rescanning\n"));
            rbx::rescan();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
}
std::string getHWID() {
    vmultra
    HKEY hKey;
    char guid[256];
    DWORD guidSize = sizeof(guid);

    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
        _("SOFTWARE\\Microsoft\\Cryptography"),
        0,
        KEY_READ | KEY_WOW64_64KEY,
        &hKey) == ERROR_SUCCESS) {

        if (RegQueryValueExA(hKey, _("MachineGuid"), NULL, NULL, (LPBYTE)&guid, &guidSize) == ERROR_SUCCESS) {
            RegCloseKey(hKey);
            return std::string(guid);
        }
        RegCloseKey(hKey);
    }
    abort();
    return _("UNKNOWN_HWID");
    vmend
}


bool VerifyCodeIntegrety()
{
    vmultra
        if (!VMPIsDebuggerPresent() && !VMPIsVirtualMachine() && VMPIsValidCRC())
        {
            return true;
        }
    return false;
    vmend
}




int main()
{
    
    std::string licensekey;
    std::getline(std::cin, licensekey);
    //KeyAuthApp.init();
    //KeyAuthApp.license(licensekey);
    //if (!KeyAuthApp.response.success)
    {
        std::cout << _("Invalid License/Hwid");
          // Sleep(1500);
        //    abort();
    }
    //if (!auth::authenticate(key.c_str(), getHWID().c_str()))
    //{
    //    std::cout << _("Invalid License/Hwid");
    //    Sleep(1500);
    //    abort();
    //}
    //auth::setup(key.c_str());
    uintptr_t fakedatamodel = mem.Read<uintptr_t>(mem.GetBase(_("RobloxPlayerBeta.exe")) + 0x6726238);
    globals::datamodel = mem.Read<rbx::rinstance>(fakedatamodel + 0x1B8);
    globals::visualengine = mem.Read<rbx::rinstance>(mem.GetBase(_("RobloxPlayerBeta.exe")) + 0x65719A8);

    globals::players = globals::datamodel.FindFirstChildOfClass(_("Players"));
    globals::workspace = globals::datamodel.FindFirstChildOfClass(_("Workspace"));
    globals::mouse_service = globals::datamodel.FindFirstChild(_("MouseService"));



    std::thread(rbx::cache::thread).detach();
    std::thread(hacks::aimbot::thread).detach();
    std::thread(hacks::aimbot::sthread).detach();
    std::thread(hacks::movement::thread).detach();
    printf(_("[https://adornee.lol/] Done, Press Insert in game to open menu.\n"));
    std::cout << _("[https://adornee.lol/] globals::datamodel.GameId() -> ") << globals::datamodel.GameID() << std::endl;
    globals::gameid = globals::datamodel.GameID();
    std::thread(autorescan).detach();
    std::thread(overlay::thread).detach();
   // std::thread(mapcache::thread).detach();
    // std::thread(hacks::lua::setup).detach();





    while (true)
    {




        globals::focused = GetForegroundWindow() == FindWindowA(0, _("Roblox"));
        if (FindWindowA(0, _("Roblox")) == NULL) {
            exit(0);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
}





void rbx::rescan()
{

    hacks::lua::callback_rescan();
    uintptr_t fakedatamodel = mem.Read<uintptr_t>(mem.GetBase(_("RobloxPlayerBeta.exe")) + 0x6726238);
    globals::datamodel = mem.Read<rbx::rinstance>(fakedatamodel + 0x1B8);
    globals::visualengine = mem.Read<rbx::rinstance>(mem.GetBase(_("RobloxPlayerBeta.exe")) + 0x65719A8);

   
    globals::players = globals::datamodel.FindFirstChildOfClass(_("Players"));
    globals::workspace = globals::datamodel.FindFirstChildOfClass(_("Workspace"));
    globals::mouse_service = globals::datamodel.FindFirstChild(_("MouseService"));
    globals::gameid = globals::datamodel.GameID();

}

rbx::rvector2 rbx::WorldToScreen(rbx::rvector3 world, rbx::rvector2 dimensions, rbx::rmatrix4 viewmatrix)
{
    rbx::quaternion quaternion;

    quaternion.x = (world.x * viewmatrix.data[0]) + (world.y * viewmatrix.data[1]) + (world.z * viewmatrix.data[2]) + viewmatrix.data[3];
    quaternion.y = (world.x * viewmatrix.data[4]) + (world.y * viewmatrix.data[5]) + (world.z * viewmatrix.data[6]) + viewmatrix.data[7];
    quaternion.z = (world.x * viewmatrix.data[8]) + (world.y * viewmatrix.data[9]) + (world.z * viewmatrix.data[10]) + viewmatrix.data[11];
    quaternion.w = (world.x * viewmatrix.data[12]) + (world.y * viewmatrix.data[13]) + (world.z * viewmatrix.data[14]) + viewmatrix.data[15];

    if (quaternion.w < 0.1f)
        return { -1, -1 };

    rbx::rvector3 ndc{};

    ndc.x = quaternion.x / quaternion.w;
    ndc.y = quaternion.y / quaternion.w;
    ndc.z = quaternion.z / quaternion.w;

    rbx::rvector2 screenPos = {
        (dimensions.x / 2 * ndc.x) + (dimensions.x / 2),
        -(dimensions.y / 2 * ndc.y) + (dimensions.y / 2)
    };

    if (screenPos.x < 0 || screenPos.x > dimensions.x || screenPos.y < 0 || screenPos.y > dimensions.y)
        return { -1, -1 };

    return screenPos;
}

void rbx::freeaim(rbx::rvector2 pos)
{
    uintptr_t mouseServiceInput = mem.Read<uintptr_t>(globals::mouse_service.self + 0x118);
    mem.Write<rbx::rvector2>(mouseServiceInput + 0xf4, pos);
}
std::uint64_t get_current_input_object(std::uint64_t base_address) {
    return mem.Read<std::uint64_t>(base_address + rbx::offests::InputObject);
}
std::uint64_t cached_input_object = 0;
void Mosuse_Service(std::uint64_t address) {
    auto input_obj = get_current_input_object(address);
    cached_input_object = input_obj;

    if (!input_obj || input_obj == 0xFFFFFFFFFFFFFFFF) {
        return;
    }

    auto base_ptr = reinterpret_cast<const char*>(input_obj);

    auto mouse_pos_offset = rbx::offests::MousePosition;
    auto vector_size = sizeof(rbx::rvector2);

    _mm_prefetch(base_ptr + mouse_pos_offset, _MM_HINT_T0);
    //_mm_prefetch(base_ptr + mouse_pos_offset + vector_size, _MM_HINT_T0);
}
void rbx::ApplyFrame(rbx::rvector2 targetpos, rbx::rvector2 dimensions, const POINT& cursorpoint)
{

    uint64_t newpointx = static_cast<uint64_t>(cursorpoint.x);
    uint64_t newpointy = static_cast<uint64_t>(dimensions.y - std::abs(dimensions.y - cursorpoint.y) - 58);
    const std::array<rbx::rinstance*, 4> instances =
    {
        &rbx::cache::localplayer.aim,
        &rbx::cache::localplayer.hc_aim,
        &rbx::cache::localplayer.rh_aim,
        &rbx::cache::localplayer.kh_aim
    };
    for (rbx::rinstance* aim : instances)
    {
        if (aim->self)
        {
            aim->frameposX(newpointx);
            aim->frameposY(newpointy);
        }
    }

    if (globals::mouse_service.self)
    {
        Mosuse_Service(globals::mouse_service.self);
        rbx::freeaim(targetpos);
    }
}






std::string rbx::rinstance::GetName()
{
    if (!this->self)
        return _("RINSTANCE_NONAME");

    const auto nameptr = mem.Read<std::uint64_t>(this->self + rbx::offests::Name);
    if (nameptr)
        return readstringAlt(nameptr);
    return _("RINSTANCE_NONAME");
}

std::string rbx::rinstance::GetClass()
{
    if (!this->self)
        return _("RINSTANCE_NOCLASSNAME");

    auto A = mem.Read<std::uint64_t>(this->self + 0x18);
    if (!A)
        return _("RINSTANCE_NOCLASSNAME");

    auto B = mem.Read<std::uint64_t>(A + 0x8);
    if (B)
        return readstringAlt(B);
    return _("RINSTANCE_NOCLASSNAME");
}
std::vector<rbx::rinstance> rbx::rinstance::GetChildren()
{
    std::vector<rbx::rinstance> container;

    if (!this->self)
        return container;

    auto start = mem.Read<std::uint64_t>(this->self + rbx::offests::Children);
    if (!start)
        return container;

    auto end = mem.Read<std::uint64_t>(start + rbx::offests::ChildSize);
    if (!end)
        return container;

    for (auto instances = mem.Read<std::uint64_t>(start); instances != end; instances += 16) {
        if (instances > 1099511627776 && instances < 3298534883328) {
            container.emplace_back(mem.Read<rbx::rinstance>(instances));
        }
    }
    return container;
}

rbx::rinstance rbx::rinstance::FindFirstChild(const std::string& Name)
{
    if (!this->self || Name.empty())
        return rbx::rinstance();

    std::vector<rbx::rinstance> children = this->GetChildren();

    for (auto& object : children)
    {
        if (object.GetName() == Name)
        {
            return object;
        }
    }
    return rbx::rinstance();
}

rbx::rinstance rbx::rinstance::FindFirstChildOfClass(const std::string& Name)
{
    if (!this->self || Name.empty())
        return rbx::rinstance();

    std::vector<rbx::rinstance> children = this->GetChildren();

    for (auto& object : children)
    {
        if (object.GetClass() == Name)
        {
            return object;
        }
    }
    return rbx::rinstance();
}

rbx::rinstance rbx::rinstance::GetLocalPlayer()
{
    if (!this->self)
        return rbx::rinstance();

    auto local_player = mem.Read<rbx::rinstance>(this->self + rbx::offests::LocalPlayer);
    return local_player;
}

rbx::rinstance rbx::rinstance::GetCharacter()
{
    if (!this->self)
        return rbx::rinstance();

    auto character = mem.Read<rbx::rinstance>(this->self + rbx::offests::ModelInstance);
    return character;
}

void rbx::rinstance::SetPartCanCollide(bool value) {
    if (!this->self)
        return;

    mem.Write<bool>(this->self + rbx::offests::CanCollide, value);
}

void rbx::rinstance::SetPartTransperancy(float value) {
    if (!this->self)
        return;

    mem.Write<float>(this->self + rbx::offests::Transparency, value);
}

rbx::rinstance rbx::rinstance::Parent() const
{
    if (!this->self)
        return rbx::rinstance();

    return mem.Read<rbx::rinstance>(this->self + rbx::offests::Parent);
}

rbx::rinstance rbx::rinstance::SpectateObject(rbx::rinstance stringhere) {
    if (!this->self || !stringhere.self || !globals::datamodel.self)
        return rbx::rinstance();

    auto workspace = globals::datamodel.FindFirstChildOfClass("Workspace");
    if (!workspace.self)
        return rbx::rinstance();

    auto camera = workspace.FindFirstChild("Camera");
    if (!camera.self)
        return rbx::rinstance();

    mem.Write<std::uint64_t>(globals::datamodel.FindFirstChildOfClass("Workspace").FindFirstChild("Camera").self + rbx::offests::CameraSubject, globals::players.FindFirstChild(stringhere.GetName()).GetCharacter().FindFirstChild("Humanoid").self);
    return rbx::rinstance();
}

rbx::rvector3 rbx::rinstance::GetSize() {
    if (!this->self)
        return rbx::rvector3{};

    auto primitive = mem.Read<std::uint64_t>(this->self + rbx::offests::Primitive);
    if (!primitive)
        return rbx::rvector3{};

    return mem.Read<rbx::rvector3>(primitive + rbx::offests::BasePartSize);
}

void rbx::rinstance::SetPartSize(rbx::rvector3 value) {
    if (!this->self)
        return;

    auto primitive = mem.Read<std::uint64_t>(this->self + rbx::offests::Primitive);
    if (!primitive)
        return;

    mem.Write<rbx::rvector3>(primitive + rbx::offests::BasePartSize, value);
}

std::uint32_t rbx::rinstance::GetColor3() const {
    if (!this->self)
        return 0;

    uint32_t rawValue = mem.Read<uint32_t>(this->self + rbx::offests::BasePartColor);
    uint32_t maskedValue = rawValue & 0x00FFFFFF;
    return maskedValue;
}

rbx::rvector3 rbx::rinstance::GetMoveDirection() const {
    if (!this->self)
        return rbx::rvector3{};

    return mem.Read<rbx::rvector3>(this->self + rbx::offests::MoveDirection);
}

rbx::rmatrix3 rbx::rinstance::GetCameraRotation() {
    if (!this->self)
        return rbx::rmatrix3{};

    return mem.Read<rbx::rmatrix3>(this->self + rbx::offests::CameraRotation);
}

void rbx::rinstance::WriteCameraRotations(rbx::rmatrix3 Rotation) {
    if (!this->self)
        return;

    mem.Write<rbx::rmatrix3>(this->self + rbx::offests::CameraRotation, Rotation);
}

rbx::rvector3 rbx::rinstance::GetCameraPosition() {
    if (!this->self)
        return rbx::rvector3{};

    return mem.Read<rbx::rvector3>(this->self + rbx::offests::CameraPosition);
}

void rbx::rinstance::SetWalkSpeed(float speed)
{
    mem.Write<float>(this->self + rbx::offests::WalkSpeedA, speed);
    mem.Write<float>(this->self + rbx::offests::WalkSpeedB, speed);
}

double rbx::rinstance::DoubleValue()
{
    return mem.Read<double>(this->self + rbx::offests::Value);
}

double rbx::rinstance::SetDoubleValue(double value)
{
    mem.Write<double>(this->self + rbx::offests::Value, value);
    return mem.Read<double>(this->self + rbx::offests::Value);
}

void rbx::rinstance::SetBoolValue(bool value)
{
    mem.Write<bool>(this->self + rbx::offests::Value, value);
}

bool rbx::rinstance::BoolValue()
{
    return mem.Read<bool>(this->self + rbx::offests::Value);
}

int rbx::rinstance::IntValue()
{
    return mem.Read<int>(this->self + rbx::offests::Value);
}

rbx::rinstance rbx::rinstance::GetCamera() {
    if (!this->self)
        return rbx::rinstance();

    return mem.Read<rbx::rinstance>(this->self + rbx::offests::CurrentCamera);
}

rbx::rinstance rbx::rinstance::Adornee()
{
    auto part = mem.Read<rbx::rinstance>(this->self + rbx::offests::Adornee);
    return part;
}

void rbx::rinstance::SetCFrame(const rbx::CFrame& cf) {
    if (!this->self)
        return;

    auto primitive = mem.Read<std::uint64_t>(this->self + rbx::offests::Primitive);
    if (!primitive)
        return;

    mem.Write<rbx::CFrame>(primitive + rbx::offests::CFrame, cf);
}

rbx::rmatrix3 rbx::rinstance::GetPartRotation() {
    if (!this->self)
        return rbx::rmatrix3{};

    auto primitive = mem.Read<std::uint64_t>(this->self + rbx::offests::Primitive);
    if (!primitive)
        return rbx::rmatrix3{};

    return mem.Read<rbx::rmatrix3>(primitive + rbx::offests::CFrame);
}

std::string rbx::rinstance::TextLabelText()
{
    if (!this->self)
        return "???";
    return readstringAlt(this->self + rbx::offests::TextLabelText);
}

rbx::rvector2 rbx::rinstance::Dimensions() {
    if (!this->self)
        return rbx::rvector2{};

    return mem.Read<rbx::rvector2>(this->self + rbx::offests::ClientDimensions);
}

rbx::rmatrix4 rbx::rinstance::ViewMatrix() {
    if (!this->self)
        return rbx::rmatrix4{};

    return mem.Read<rbx::rmatrix4>(this->self + rbx::offests::ViewMatrix);
}

rbx::rvector3 rbx::rinstance::GetPartPosition() {
    if (!this->self)
        return rbx::rvector3{};

    auto primitive = mem.Read<std::uint64_t>(this->self + rbx::offests::Primitive);
    if (!primitive)
        return rbx::rvector3{};

    return mem.Read<rbx::rvector3>(primitive + rbx::offests::BasePartPosition);
}

void rbx::rinstance::SetPartPosition(rvector3 position) {
    if (!this->self)
        return;

    auto primitive = mem.Read<std::uint64_t>(this->self + rbx::offests::Primitive);
    if (!primitive)
        return;

    mem.Write<rbx::rvector3>(primitive + rbx::offests::BasePartPosition, position);
}
                                                      
rbx::rvector3 rbx::rinstance::GetPartVelocity() {
    if (!this->self)
        return rbx::rvector3{};

    auto primitive = mem.Read<std::uint64_t>(this->self + rbx::offests::Primitive);
    if (!primitive)
        return rbx::rvector3{};

    return mem.Read<rbx::rvector3>(primitive + rbx::offests::AssemblyLinearVelocity);
}

void rbx::rinstance::SetPartVelocity(rvector3 velocity) {
    if (!this->self)
        return;

    auto primitive = mem.Read<std::uint64_t>(this->self + rbx::offests::Primitive);
    if (!primitive)
        return;

    mem.Write<rvector3>(primitive + rbx::offests::AssemblyLinearVelocity, velocity);
}
union convertion
{
    std::uint64_t hex;
    float f;
} conv;




void rbx::rinstance::frameposY(uint64_t pos)
{
    uintptr_t mouseServiceInput = mem.Read<uintptr_t>(globals::mouse_service.self + 0x108);
    mem.Write<uint64_t>(this->self + 0x3B4, pos);
}
void rbx::rinstance::frameposX(uint64_t pos)
{
    uintptr_t mouseServiceInput = mem.Read<uintptr_t>(globals::mouse_service.self + 0x108);
    mem.Write<uint64_t>(this->self + 0x3AC, pos);
}
float rbx::rinstance::Health() {
    std::uint64_t base = mem.Read<std::uint64_t>(this->self + rbx::offests::Health);
    if (!base)
        return -1.0f;

    std::uint64_t xor_value = mem.Read<std::uint64_t>(base);
    conv.hex = base ^ xor_value;
    float health = conv.f;

    if (health >= 0.1f && health <= 10000.0f)
        return health;

    return -1.0f;
}

void rbx::rinstance::SetHealth(float value)
{
    mem.Write<std::uint64_t>(this->self + rbx::offests::Health, value);
}

int32_t rbx::rinstance::RigType()
{
    return mem.Read<std::uint8_t>(this->self + rbx::offests::RigType);
}


float rbx::rinstance::MaxHealth() {
    std::uint64_t base = mem.Read<std::uint64_t>(this->self + rbx::offests::MaxHealth);
    if (!base)
        return -1.0f;

    std::uint64_t xor_value = mem.Read<std::uint64_t>(base);
    conv.hex = base ^ xor_value;
    float max_health = conv.f;

    if (max_health >= 0.1f && max_health <= 10000.0f)
        return max_health;

    return -1.0f;
}


rbx::rinstance rbx::rinstance::Team() {
    if (!this->self)
        return rbx::rinstance();

    return mem.Read<rinstance>(this->self + rbx::offests::Team);
}

std::uint64_t rbx::rinstance::GameID() {
    if (!this->self)
        return 0;

    return mem.Read<std::uint64_t>(this->self + rbx::offests::GameId);
}