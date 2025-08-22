#pragma once
#pragma once
#include "../includes.h"
namespace rbx::cache
{
	void thread();
	struct bone
	{
		std::string name;
		rbx::rvector3 size;
		rbx::rinstance Bone;
	};
	struct cachedplayer
	{
		rbx::rinstance PlayerObject;
		rbx::rinstance Humanoid;
		rbx::rinstance Head;
		rbx::rinstance HumanoidRootPart;
		std::string PlayerName;
		std::vector<bone> bones;
		uint64_t address;
		int distance;
		double health;
		double maxhealth;
		rbx::rinstance tool;
		rbx::rinstance team;
		bool r15;
		

		rbx::rinstance aim;
		rbx::rinstance kh_aim;
		rbx::rinstance hc_aim;
		rbx::rinstance rh_aim;
		

	};
	inline rbx::cache::cachedplayer localplayer;
	inline std::vector<rbx::cache::cachedplayer> cachedplayers;
}