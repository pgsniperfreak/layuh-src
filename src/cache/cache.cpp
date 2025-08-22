#include "cache.h"

void sync_lists(std::vector<rbx::cache::cachedplayer>& old_list, std::vector<rbx::cache::cachedplayer>& new_list) {
    if (new_list.empty()) return;

    // Replace std::remove_if + std::find with manual iteration
    auto old_it = old_list.begin();
    while (old_it != old_list.end()) {
        bool found = false;
        for (const auto& new_item : new_list) {
            if (old_it->address == new_item.address) {
                found = true;
                break;
            }
        }
        if (!found) {
            old_it = old_list.erase(old_it);
        }
        else {
            ++old_it;
        }
    }

    // Insert or update items
    for (auto it = new_list.begin(); it != new_list.end(); ++it) {
        auto pos = std::distance(new_list.begin(), it);
        if (pos >= old_list.size() || it->address != old_list[pos].address) {
            old_list.insert(old_list.begin() + pos, *it);
        }
    }

    // Update existing items
    for (auto& player : old_list) {
        for (auto& player1 : new_list) {
            if (player.address == player1.address) {
                if (player1.Humanoid.self != 0 &&
                    (player1.HumanoidRootPart.GetPartPosition().x != 0 ||
                        player1.HumanoidRootPart.GetPartPosition().y != 0 ||
                        player1.HumanoidRootPart.GetPartPosition().z != 0) &&
                    (player1.Head.GetPartPosition().x != 0 ||
                        player1.Head.GetPartPosition().y != 0 ||
                        player1.Head.GetPartPosition().z != 0)) {
                    player = player1;
                }
                break;
            }
        }
    }
}

float vector_distance(const rbx::rvector3& a, const rbx::rvector3& b) {
    return sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
}

rbx::rinstance IndexToBodyPart(rbx::rinstance body, int index)
{
    std::vector<rbx::rinstance> childrenVector;
    for (auto& object : body.GetChildren()) {
        childrenVector.push_back(object);
    }
    if (index < childrenVector.size()) {
        return childrenVector[index];
    }
    return rbx::rinstance();
}
rbx::rinstance PhantomForcesGetTeam(rbx::rinstance PlayerModel)
{
    if (PlayerModel.self && PlayerModel.Parent().self && PlayerModel.FindFirstChildOfClass("Folder").self) {
        auto Folder = PlayerModel.FindFirstChildOfClass("Folder");
        for (auto& child : Folder.GetChildren()) {

            if (child.GetColor3() == (std::uint32_t)0x5a4b36) {
                return globals::datamodel.FindFirstChildOfClass("Teams").FindFirstChild("Phantoms");
            }
        }
    }
    return globals::datamodel.FindFirstChildOfClass("Teams").FindFirstChild("Ghosts");
}

std::vector<rbx::rinstance> bbGetPlayers()
{
    std::vector<rbx::rinstance> targetPlayers;

   
    if (!globals::esp::teamcheck && !globals::aimbot::teamcheck) {
        auto charactersFolder = globals::workspace.FindFirstChild("Characters");
        if (charactersFolder.self != 0) {
            targetPlayers = charactersFolder.GetChildren();
        }
    }
    else {
        auto localEntity = globals::players.GetLocalPlayer();
        auto playerGui = localEntity.FindFirstChild("PlayerGui");
        if (playerGui.self != 0) {
            for (auto& child : playerGui.GetChildren()) {
                if (child.GetClass() == "Highlight") {
                    auto adornee = child.Adornee();
                    if (adornee.self != 0) {
                        bool alreadyAdded = false;
                        for (const auto& player : targetPlayers) {
                            if (player.self == adornee.self) {
                                alreadyAdded = true;
                                break;
                            }
                        }
                        if (!alreadyAdded) {
                            targetPlayers.push_back(adornee);
                        }
                    }
                }
            }
        }
    }

    return targetPlayers;
}
std::vector<rbx::rinstance> getPlayers() {
    auto characterFolder = globals::workspace.GetChildren()[5];

    if (!globals::esp::teamcheck && !globals::aimbot::teamcheck) {
        // No team checking, return all players
        return characterFolder.GetChildren();
    }
    else {
        std::vector<rbx::rinstance> returnplayers;

        for (rbx::rinstance playermodel : characterFolder.GetChildren()) {
            bool isteamate = false;

            if (playermodel.FindFirstChild("torso").self)
            {
                for (rbx::rinstance child : playermodel.FindFirstChild("torso").GetChildren())
                {
                    if (child.GetClass() == "BillboardGui")
                    {
                        isteamate = true;
                        break;
                    }
                }
            }

            if (!isteamate)
                 returnplayers.push_back(playermodel);
        }

       
        return returnplayers;
    }
}

std::vector<rbx::rinstance> FrontLinesGetPlayers()
{
    std::vector<rbx::rinstance> returnplayers;
    if (!globals::esp::teamcheck && !globals::aimbot::teamcheck) {
        
        for (rbx::rinstance playermodel : globals::workspace.GetChildren())
        {
            if (playermodel.GetName() != "soldier_model")
                continue;
            returnplayers.push_back(playermodel);
        }
    }
    else
    {
        for (rbx::rinstance playermodel : globals::workspace.GetChildren())
        {
            if (playermodel.GetName() != "soldier_model")
                continue;
            if (playermodel.FindFirstChild("friendly_marker").self)
                continue;
            returnplayers.push_back(playermodel);
        }
    }
    return returnplayers;
}

std::vector<rbx::rinstance> ArmsOfSolitareGetPlayers()
{
    std::vector<rbx::rinstance> players;
    if (!globals::esp::teamcheck && !globals::aimbot::teamcheck) {
        rbx::rinstance PlayersFolder = globals::workspace.FindFirstChild("Game").FindFirstChild("Players");
        std::vector<rbx::rinstance> teams = PlayersFolder.GetChildren();
        if (teams.size() == 2)
        {
            rbx::rinstance team1 = teams[0];
            rbx::rinstance team2 = teams[1];
            for (rbx::rinstance PlayerModel : team1.GetChildren())
            {
                if (PlayerModel.GetClass() == "Model")
                    players.push_back(PlayerModel);
            }
            for (rbx::rinstance PlayerModel : team2.GetChildren())
            {
                if (PlayerModel.GetClass() == "Model")
                    players.push_back(PlayerModel);
            }
        }
    }
    else
    {
        rbx::rinstance PlayersFolder = globals::workspace.FindFirstChild("Game").FindFirstChild("Players");
        std::vector<rbx::rinstance> teams = PlayersFolder.GetChildren();
        if (teams.size() == 2)
        {
            rbx::rinstance team1 = teams[0];
            rbx::rinstance team2 = teams[1];
            rbx::rinstance enemyteam;
            for (rbx::rinstance PlayerModel : team1.GetChildren())
            {
                if (PlayerModel.GetClass() == "Model")
                {
                    if (PlayerModel.GetName() == globals::players.GetLocalPlayer().GetName())
                    {
                        enemyteam = team2;
                        break;
                    }
                }
                    
            }
            for (rbx::rinstance PlayerModel : team2.GetChildren())
            {
                if (PlayerModel.GetClass() == "Model")
                {
                    if (PlayerModel.GetName() == globals::players.GetLocalPlayer().GetName())
                    {
                        enemyteam = team1;
                        break;
                    }
                }

            }
            for (rbx::rinstance PlayerModel : enemyteam.GetChildren())
            {
                if (PlayerModel.GetClass() == "Model")
                    players.push_back(PlayerModel);
            }
        }
    }
    return players;
}



void rbx::cache::thread()
{
    while (true)
    {
        globals::cameraposition = globals::workspace.GetCamera().GetCameraPosition();
        std::vector<rbx::cache::cachedplayer> cachelist;
        
        if (globals::gameid == 113491250)
        {
            
                rbx::rinstance TeamsFolder = globals::workspace.FindFirstChild("Players");
                if (TeamsFolder.self && TeamsFolder.GetChildren().size() == 2)
                {
                    auto FirstTeam = TeamsFolder.GetChildren()[0];
                    auto SecondTeam = TeamsFolder.GetChildren()[1];
                    for (rbx::rinstance PlayerModel : FirstTeam.GetChildren())
                    {
                        if (PlayerModel.GetClass() != "Model")
                        {
                            std::cout << "[aimware] [pf] Not Model\n";
                            continue;
                        }
                        rbx::cache::cachedplayer plr;
                        plr.address = PlayerModel.self;
                        plr.HumanoidRootPart = IndexToBodyPart(PlayerModel, 0);
                       // plr.Head = IndexToBodyPart(PlayerModel, 1);
                        plr.team = PhantomForcesGetTeam(PlayerModel);
                        for (rbx::rinstance bodypart : PlayerModel.GetChildren())
                        {
                            if (bodypart.GetClass() == "Folder")
                            {
                                for (rbx::rinstance folderchild : bodypart.GetChildren())
                                {
                                    if (folderchild.GetClass() != "Part" && folderchild.GetClass() != "MeshPart")
                                        continue;
                                    rbx::cache::bone bone;
                                    bone.name = folderchild.GetName();
                                    //std::cout << "[aimware] [pf] [team2] Cached bodypart - " << bodypart.GetClass() << "\n";
                                    bone.Bone = folderchild;
                                    bone.size = folderchild.GetSize();
                                    plr.bones.push_back(bone);

                                }

                            }
                            else
                            {
                                if (bodypart.GetClass() != xorstr_("Part") && bodypart.GetClass() != xorstr_("MeshPart"))
                                    continue;
                                rbx::cache::bone bone;
                                bone.name = bodypart.GetName();
                                //std::cout << "[aimware] [pf] [team2] Cached bodypart - " << bodypart.GetClass() << "\n";
                                bone.Bone = bodypart;
                                bone.size = bodypart.GetSize();
                                plr.bones.push_back(bone);
                            }
                        }
                        for (rbx::cache::bone bone : plr.bones)
                        {
                            for (rbx::rinstance child : bone.Bone.GetChildren())
                            {
                                if (child.GetClass() == "BillboardGui")
                                {

                                    plr.Head = child;
                                    if (child.FindFirstChildOfClass("TextLabel").self)
                                    {
                                        plr.PlayerName = child.FindFirstChildOfClass("TextLabel").TextLabelText();
                                    }
                                }
                                if (child.GetClass() == "BillboardGui")
                                {
                                    plr.HumanoidRootPart = child;
                                }

                            }
                        }
                        for (rbx::cache::bone bone : plr.bones)
                        {
                            plr.distance = vector_distance(bone.Bone.GetPartPosition(), rbx::cache::localplayer.HumanoidRootPart.GetPartPosition());
                            break;
                        }
                        if (plr.PlayerName == globals::players.GetLocalPlayer().GetName())
                        {
                            rbx::cache::localplayer = plr;
                        }
                        else
                        {
                            cachelist.push_back(plr);
                        }
                    }
                    for (rbx::rinstance PlayerModel : SecondTeam.GetChildren())
                    {
                        if (PlayerModel.GetClass() != "Model")
                        {
                            std::cout << "[aimware] [pf] Not Model\n";
                            continue;
                        }
                        rbx::cache::cachedplayer plr;
                        plr.address = PlayerModel.self;
                        plr.team = PhantomForcesGetTeam(PlayerModel);
                        for (rbx::rinstance bodypart : PlayerModel.GetChildren())
                        {
                            if (bodypart.GetClass() == "Folder")
                            {
                                for (rbx::rinstance folderchild : bodypart.GetChildren())
                                {
                                    if (folderchild.GetClass() != "Part" && folderchild.GetClass() != "MeshPart")
                                        continue;
                                    rbx::cache::bone bone;
                                    bone.name = folderchild.GetName();
                                   // std::cout << "[aimware] [pf] [team2] Cached bodypart - " << folderchild.GetClass() << "\n";
                                    bone.Bone = folderchild;
                                    bone.size = folderchild.GetSize();
                                    plr.bones.push_back(bone);

                                }

                            }
                            else
                            {
                                if (bodypart.GetClass() != xorstr_("Part") && bodypart.GetClass() != xorstr_("MeshPart"))
                                    continue;
                                rbx::cache::bone bone;
                                bone.name = bodypart.GetName();
                               // std::cout << "[aimware] [pf] [team2] Cached bodypart - " << bodypart.GetClass() << "\n";
                                bone.Bone = bodypart;
                                bone.size = bodypart.GetSize();
                                plr.bones.push_back(bone);
                            }
                        }
                        for (rbx::cache::bone bone : plr.bones)
                        {
                            for (rbx::rinstance child : bone.Bone.GetChildren())
                            {
                                if (child.GetClass() == "BillboardGui")
                                {
                                    
                                    plr.Head = child;
                                    if (child.FindFirstChildOfClass("TextLabel").self)
                                    {
                                        plr.PlayerName = child.FindFirstChildOfClass("TextLabel").TextLabelText();
                                    } 
                                }
                                if (child.GetClass() == "BillboardGui")
                                {
                                    plr.HumanoidRootPart = child;
                                }

                            }
                        }
                        //plr.HumanoidRootPart = plr.bones[5].Bone;
                        //plr.Head = plr.bones[6].Bone;
                        for (rbx::cache::bone bone : plr.bones)
                        {
                            plr.distance = vector_distance(bone.Bone.GetPartPosition(), rbx::cache::localplayer.HumanoidRootPart.GetPartPosition());
                            break;
                        }
                        
                        if (plr.PlayerName == globals::players.GetLocalPlayer().GetName())
                        {
                            rbx::cache::localplayer = plr;
                        }
                        else
                        {
                            cachelist.push_back(plr);
                        }
                    }
                }
                else
                {
                    std::cout << "[aimware] [pf] Either Players Folder is NonExsitent or More than 2 Teams\n";
                }
            
            
        }
        else if (globals::gameid == 1168263273)
        {   
            for (rbx::rinstance PlayerModel : bbGetPlayers())
            {
                if (PlayerModel.GetClass() != "Model")
                    continue;
                
                rbx::cache::cachedplayer plr;
                plr.address = PlayerModel.self;
                plr.PlayerName = PlayerModel.GetName();
                for (rbx::rinstance BodyPart : PlayerModel.FindFirstChild("Body").GetChildren())
                {
                    rbx::cache::bone bone;
                    bone.name = BodyPart.GetName();
                    bone.Bone = BodyPart;
                    bone.size = BodyPart.GetSize();
                    plr.bones.push_back(bone);
                    if (bone.name == "Head")
                    {
                        plr.Head = bone.Bone;
                    }
                    else if (bone.name == "Abdomen") {
                        plr.HumanoidRootPart = bone.Bone;
                    }
                }
                for (rbx::cache::bone bone : plr.bones)
                {
                    plr.distance = vector_distance(bone.Bone.GetPartPosition(), rbx::cache::localplayer.Head.GetPartPosition());
                 
                }
                plr.health = PlayerModel.FindFirstChild("Health").DoubleValue();
                
                plr.maxhealth = PlayerModel.FindFirstChild("Health").FindFirstChild("MaxHealth").DoubleValue();
                
                if (PlayerModel.FindFirstChild("Clothes").self == 0)
                {
                    rbx::cache::localplayer = plr;
                }
                else
                {
                    cachelist.push_back(plr);
                }
            }
        }
        else if (globals::gameid == 4785126950)
        {
            for (rbx::rinstance player : getPlayers())
            {
                rbx::cache::cachedplayer plr;
                
                for (rbx::rinstance bodypart : player.GetChildren())
                {
                    if (bodypart.GetClass() != xorstr_("Part") && bodypart.GetClass() != xorstr_("MeshPart"))
                        continue;
                    rbx::cache::bone bone;
                    bone.name = bodypart.GetName();
                    bone.Bone = bodypart;
                    bone.size = bodypart.GetSize();
                    plr.bones.push_back(bone);
                    if (bone.name == "root")
                        plr.HumanoidRootPart = bone.Bone;
                    if (bone.name == "head")
                        plr.Head = bone.Bone;
                    
                }
                cachelist.push_back(plr);

            }
            std::cout << "cached " << cachelist.size() << " players" << std::endl;
        }
        else if (globals::gameid == 4620241901)
        {
           
            for (rbx::rinstance PlayerModel : globals::workspace.GetChildren())
            {
                if (PlayerModel.GetClass() != "Model" || !PlayerModel.FindFirstChild("Head").self)
                    continue;
                rbx::cache::cachedplayer plr;
                for (rbx::rinstance bodypart : PlayerModel.GetChildren())
                {
                    if (bodypart.GetClass() != xorstr_("Part") && bodypart.GetClass() != xorstr_("MeshPart"))
                        continue;
                    rbx::cache::bone bone;
                    bone.name = bodypart.GetName();
                    bone.Bone = bodypart;
                    bone.size = bodypart.GetSize();
                    plr.bones.push_back(bone);
                    if (bone.name == "Head")
                        plr.Head = bodypart;
                    if (bone.name == "HumanoidRootPart")
                        plr.HumanoidRootPart = bodypart;
                }
                cachelist.push_back(plr);
            }
        }
        else if (globals::gameid == 2132866904)
        {
            for (rbx::rinstance PlayerModel : FrontLinesGetPlayers())
            {
                rbx::cache::cachedplayer plr;
                for (rbx::rinstance bodypart : PlayerModel.GetChildren())
                {
                    if (bodypart.GetClass() != xorstr_("Part") && bodypart.GetClass() != xorstr_("MeshPart"))
                        continue;
                   
                    rbx::cache::bone bone;
                    bone.name = bodypart.GetName();
                    bone.Bone = bodypart;
                    bone.size = bodypart.GetSize();
                    plr.bones.push_back(bone);
                    if (bone.name == "TPVBodyVanillaHead")
                        plr.Head = bodypart;
                    if (bone.name == "HumanoidRootPart")
                        plr.HumanoidRootPart = bodypart;
                }
                cachelist.push_back(plr);
            }
        }
        else if (globals::gameid == 3021395192)
        {
            
            for (rbx::rinstance playermodel : globals::workspace.FindFirstChild("Characters").GetChildren())
            {
                rbx::cache::cachedplayer player;
                player.PlayerName = playermodel.GetName();
                for (rbx::rinstance bodypart : playermodel.GetChildren())
                {
                    if (bodypart.GetClass() != xorstr_("Part") && bodypart.GetClass() != xorstr_("MeshPart"))
                        continue;

                    rbx::cache::bone bone;
                    bone.name = bodypart.GetName();
                    bone.Bone = bodypart;
                    bone.size = bodypart.GetSize();
                    player.bones.push_back(bone);
                    if (bone.name == "Top")
                        player.Head = bodypart;
                    if (bone.name == "Center")
                        player.HumanoidRootPart = bodypart;
                }
                cachelist.push_back(player);
            }
            }
        else if (globals::gameid == 913400159)
        {
            for (rbx::rinstance PlayerModel : ArmsOfSolitareGetPlayers())
            {
                rbx::cache::cachedplayer player;
                player.PlayerName = PlayerModel.GetName();
                player.health = PlayerModel.FindFirstChild("Health").IntValue();
                player.maxhealth = PlayerModel.FindFirstChild("Health").FindFirstChild("Max").IntValue();
                for (rbx::rinstance bodypart : PlayerModel.GetChildren())
                {
                    if (bodypart.GetClass() != xorstr_("Part") && bodypart.GetClass() != xorstr_("MeshPart"))
                        continue;

                    rbx::cache::bone bone;
                    bone.name = bodypart.GetName();
                    bone.Bone = bodypart;
                    bone.size = bodypart.GetSize();
                    player.bones.push_back(bone);
                    if (bone.name == "Hitbox")
                        player.Head = bodypart;
                    if (bone.name == "Hitbox")
                        player.HumanoidRootPart = bodypart;
                }
                cachelist.push_back(player);
            }
        }
        else
        {
            for (rbx::rinstance player : globals::players.GetChildren())
            {
                if (!player.self)
                    continue;
                
                rbx::cache::cachedplayer plr;
                plr.Humanoid = player.GetCharacter().FindFirstChildOfClass(xorstr_("Humanoid"));


                if (plr.Humanoid.RigType() == 0)
                {
                    plr.r15 = true;
                }
                else
                {
                    plr.r15 = false;
                }



                plr.HumanoidRootPart = player.GetCharacter().FindFirstChild(xorstr_("HumanoidRootPart"));



                plr.Head = player.GetCharacter().FindFirstChild(xorstr_("Head"));

                plr.PlayerObject = player;
                plr.PlayerName = player.GetName();
                plr.address = player.self;
                plr.tool = player.GetCharacter().FindFirstChildOfClass(xorstr_("Tool"));
                plr.health = player.GetCharacter().FindFirstChildOfClass("Humanoid").Health();
                plr.maxhealth = player.GetCharacter().FindFirstChildOfClass("Humanoid").MaxHealth();

                plr.team = player.Team();


                plr.distance = static_cast<int>(std::round(vector_distance(plr.Head.GetPartPosition(), globals::players.GetLocalPlayer().GetCharacter().FindFirstChild(xorstr_("Head")).GetPartPosition())));
                for (rbx::rinstance bodypart : player.GetCharacter().GetChildren())
                {
                    if (bodypart.GetClass() != xorstr_("Part") && bodypart.GetClass() != xorstr_("MeshPart"))
                        continue;
                    rbx::cache::bone bone;
                    bone.name = bodypart.GetName();
                    bone.Bone = bodypart;
                    bone.size = bodypart.GetSize();
                    plr.bones.push_back(bone);
                }
                if (player == globals::players.GetLocalPlayer())
                {
                    rbx::cache::cachedplayer lpplr;
                    lpplr.Humanoid = player.GetCharacter().FindFirstChildOfClass(xorstr_("Humanoid"));
                    lpplr.HumanoidRootPart = player.GetCharacter().FindFirstChild(xorstr_("HumanoidRootPart"));
                    lpplr.Head = player.GetCharacter().FindFirstChild(xorstr_("Head"));
                    lpplr.PlayerObject = player;
                    lpplr.PlayerName = player.GetName();
                    lpplr.address = player.self;
                    lpplr.tool = player.GetCharacter().FindFirstChildOfClass(xorstr_("Tool"));
                    lpplr.team = player.Team();
                    lpplr.distance = static_cast<int>(std::round(vector_distance(lpplr.Head.GetPartPosition(), globals::players.GetLocalPlayer().GetCharacter().FindFirstChild(xorstr_("Head")).GetPartPosition())));
                    for (rbx::rinstance bodypart : player.GetCharacter().GetChildren())
                    {
                        if (bodypart.GetClass() != xorstr_("Part") && bodypart.GetClass() != xorstr_("MeshPart"))
                            continue;
                        rbx::cache::bone bone;
                        bone.name = bodypart.GetName();
                        bone.Bone = bodypart;
                        bone.size = bodypart.GetSize();
                        lpplr.bones.push_back(bone);
                        //std::cout << bone.name << std::endl;
                    }


                    auto playergui = player.FindFirstChild("PlayerGui");

                    lpplr.aim = playergui.FindFirstChild("MainScreenGui").FindFirstChild("Aim");
                    lpplr.kh_aim = playergui.FindFirstChild("IntellectUi").FindFirstChild("Aim");
                    lpplr.hc_aim = playergui.FindFirstChild("Main Screen").FindFirstChild("Aim");
                    lpplr.rh_aim = playergui.FindFirstChild("Interface").FindFirstChild("Main").FindFirstChild("Aim");

                    rbx::cache::localplayer = lpplr;
                }

                cachelist.push_back(plr);
            }
        }
        if (globals::gameid == 7406797672)
        {
            rbx::cache::cachedplayer plr;
            rbx::rinstance player = globals::workspace.FindFirstChild("Bots").FindFirstChild("Dummy");
            plr.Humanoid = player.FindFirstChildOfClass(xorstr_("Humanoid"));


            if (plr.Humanoid.RigType() == 0)
            {
                plr.r15 = true;
            }
            else
            {
                plr.r15 = false;
            }



            plr.HumanoidRootPart = player.FindFirstChild(xorstr_("HumanoidRootPart"));



            plr.Head = player.FindFirstChild(xorstr_("Head"));

            plr.PlayerObject = player;
            plr.PlayerName = player.GetName();
            plr.address = player.self;
            plr.tool = player.FindFirstChildOfClass(xorstr_("Tool"));
            plr.health = player.FindFirstChildOfClass("Humanoid").Health();
            plr.maxhealth = player.FindFirstChildOfClass("Humanoid").MaxHealth();

            //plr.team = player.Team();


            plr.distance = static_cast<int>(std::round(vector_distance(plr.Head.GetPartPosition(), globals::players.GetLocalPlayer().GetCharacter().FindFirstChild(xorstr_("Head")).GetPartPosition())));
            for (rbx::rinstance bodypart : player.GetChildren())
            {
                if (bodypart.GetClass() != xorstr_("Part") && bodypart.GetClass() != xorstr_("MeshPart"))
                    continue;
                rbx::cache::bone bone;
                bone.name = bodypart.GetName();
                bone.Bone = bodypart;
                bone.size = bodypart.GetSize();
                plr.bones.push_back(bone);
            }
            cachelist.push_back(plr);
        }
        sync_lists(rbx::cache::cachedplayers, cachelist);
        std::this_thread::sleep_for(std::chrono::seconds(3));
    
    }
}