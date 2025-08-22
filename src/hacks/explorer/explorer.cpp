#include "explorer.h"
#include "../../includes.h"
#include "ClassImages.h"
#include <unordered_map>
void recursivedraw(rbx::rinstance instance, std::string parentPath);
ID3D11ShaderResourceView* classnamespallete = nullptr;
bool firsttime = true;
void hacks::explorer::render( )
{
    if (firsttime)
    {
        HRESULT hr = D3DX11CreateShaderResourceViewFromMemory(
            globals::overlaydevice,
            ClassImagesRawData,
            sizeof(ClassImagesRawData),
            NULL,
            NULL,
            &classnamespallete,
            NULL
        );

        if (FAILED(hr)) {
            char buffer[256];
            sprintf(buffer, "Texture loading failed: 0x%lX", hr);
            MessageBoxA(NULL, buffer, "Error", MB_OK);
        }
        firsttime = false;
    }
    recursivedraw(globals::datamodel, "NULL");
}

void renderClassIcon(const char* className, ImVec2 size = ImVec2(16, 16)) {
   
    static std::unordered_map<std::string, int> classIconMap = {
     {"Default", 0},
     {"Part", 1},
     {"Model", 2},
     {"Model", 4},
     {"Camera", 5},
     {"Script", 6},
     {"ImageFrame", 7},
     {"Mesh", 8},
     {"SpecialMesh", 8},
     {"Humanoid", 9},
     {"Texture", 10},
     {"Sound", 11},
     {"Players", 21},
     {"SpotLight", 13},
     {"SurfaceLight", 14},
     {"RocketPropulsion", 15},
     {"Tool", 17},
     {"LocalScript", 18},
     {"Workspace", 19},
     {"Player", 12},
     {"Folder", 77},

     
    };

    int iconIndex = 0; 
    auto it = classIconMap.find(className);
    if (it != classIconMap.end()) {
        iconIndex = it->second;
    }
    else {
     
        iconIndex = classIconMap["Default"];
    }

  
    float iconWidth = 16.0f / (float)2352.0f; 
    float startU = iconIndex * iconWidth;
    float endU = startU + iconWidth;

   
    ImGui::Image(
        (ImTextureID)(uintptr_t)classnamespallete,
        size,
        ImVec2(startU, 0),     
        ImVec2(endU, 1.0f)      
    );
}
bool isValid(const std::string& str) {
    bool startsWithNumber = std::isdigit(str[0]);
    bool containsSymbol = false;

    for (char ch : str) {
        if (!std::isalnum(ch) && ch != '_') {
            containsSymbol = true;
            break;
        }
    }

    return startsWithNumber || containsSymbol;
}

void recursivedraw(rbx::rinstance instance, std::string parentPath)
{
    std::string instancePath;
    std::string istanceName = instance.GetName();
    if (parentPath == "NULL") {
        instancePath = "game:GetService(\"";
    }
    else {
        instancePath = (parentPath == "game:GetService(\"") ? parentPath + istanceName + "\")" : (!isValid(istanceName)) ? parentPath + "[\"" + istanceName + "\"]" : parentPath + "." + instance.GetName();
    }

    
    auto children = instance.GetChildren();

    
    if (!children.empty()) {
        std::string unique_id = istanceName + " [" + instance.GetClass() + "]" + "##" + std::to_string(instance.self);

      
        renderClassIcon(instance.GetClass().c_str());

        ImGui::SameLine();
        if (ImGui::TreeNode(unique_id.c_str())) {
            
            for (rbx::rinstance child : children) {
                recursivedraw(child, instancePath);
            }
            ImGui::TreePop();
        }
    }
    else {
        std::string unique_id = istanceName + " [" + instance.GetClass() + "]" + "##" + std::to_string(instance.self);

       
        renderClassIcon(instance.GetClass().c_str());

        ImGui::SameLine();
        ImGui::Selectable(unique_id.c_str(), false);
    }


    if (ImGui::IsItemHovered() && ImGui::IsMouseReleased(1))
    {
        std::string popup_id = "Context Menu##" + std::to_string(instance.self);
        ImGui::OpenPopup(popup_id.c_str());
        if (ImGui::BeginPopup(popup_id.c_str()))
        {
            if (ImGui::MenuItem("Copy Path"))
            {
                ImGui::SetClipboardText(instancePath.c_str());
            }
            ImGui::EndPopup();
        }
    }
}
