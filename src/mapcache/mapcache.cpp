#include "mapcache.h"
#include "../includes.h"	

std::vector<rbx::rinstance> CachedParts;
void GetParts(rbx::rinstance instance);

void GetParts(rbx::rinstance instance)
{
    if (instance.GetChildren().empty())
        return;
    for (rbx::rinstance child : instance.GetChildren())
    {
        CachedParts.push_back(child);
			
        GetParts(child);
    }
	std::cout << "[adornee] [mapcache] GetParts\n";
}


void mapcache::thread()
{
	std::cout << "[adornee] [mapcache] Started thread\n";
	while (true)
	{
		std::cout << "[adornee] [mapcache] [before clear] Cached " << CachedParts.size() << " parts\n";
		CachedParts.clear();
		GetParts(globals::workspace);
		std::cout << "[adornee] [mapcache] Cached " << CachedParts.size() << " parts\n";
		std::this_thread::sleep_for(std::chrono::seconds(3));
	}
}


