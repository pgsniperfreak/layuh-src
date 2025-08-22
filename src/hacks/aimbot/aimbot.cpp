#include "aimbot.h"
#include "../../includes.h"
#include "hitsounds.h"
float calculate_distance(rbx::rvector2 a, rbx::rvector2 b) {
	return sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}

rbx::cache::bone GetBoneByName(std::string name, std::vector<rbx::cache::bone> bones)
{
	for (rbx::cache::bone bone : bones)
	{
		if (bone.name == name)
		{
			return bone;
		}
	}
	return rbx::cache::bone();
}

std::tuple<rbx::rinstance, rbx::rinstance> get_closest_player_to_cursor() {
	POINT cursor_point;
	GetCursorPos(&cursor_point);
	ScreenToClient(FindWindowA(0, ("Roblox")), &cursor_point);
	rbx::rvector2 cursor = {
		static_cast<float>(cursor_point.x),
		static_cast<float>(cursor_point.y)
	};

	rbx::rinstance closest_player;
	rbx::rinstance closest_body_part;
	float min_dist = 9e9;
	auto dimensions = globals::visualengine.Dimensions();
	auto view_matrix = globals::visualengine.ViewMatrix();
	auto local_player = globals::players.GetLocalPlayer();

	for (rbx::cache::cachedplayer& player : rbx::cache::cachedplayers) {
		// Skip if player is local player
		if (globals::gameid != 113491250 && globals::gameid != 1168263273 && globals::gameid != 4785126950 && globals::gameid != 4620241901 && globals::gameid != 2132866904 && globals::gameid != 913400159)
		{
			if (player.PlayerObject == local_player)
				continue;

			// Skip if team checking is enabled and player is on same team
			

			// Skip if player is dead (health check)
			
		}
		if (globals::gameid != 4785126950 && globals::gameid != 113491250 && globals::gameid != 4620241901 && globals::gameid != 2132866904 )
		{
			if (player.health <= 3)
				continue;
			if (player.distance > globals::aimbot::minimumdsitacne)
				continue;
		}
		
		if (globals::gameid != 1168263273 && globals::gameid != globals::gameid != 4785126950 && globals::gameid != 4620241901 && globals::gameid != 2132866904 && globals::gameid != 913400159)
		{
			if (player.team == rbx::cache::localplayer.team && globals::aimbot::teamcheck)
				continue;
		}
		rbx::rinstance body_part;

		switch (globals::aimbot::aimpart)
		{
		case 0: // Head
			body_part = player.Head;
			if (!body_part.self)
				continue;

			{
				auto part_pos_screen = rbx::WorldToScreen(body_part.GetPartPosition(), dimensions, view_matrix);
				float dist = calculate_distance(part_pos_screen, cursor);

				if ((!globals::aimbot::disableoutoffov || dist < globals::aimbot::fov) && (min_dist > dist)) {
					closest_player = player.PlayerObject;
					min_dist = dist;
					closest_body_part = body_part;
				}
			}
			break;

		case 1: // HumanoidRootPart
			body_part = player.HumanoidRootPart;
			if (!body_part.self)
				continue;

			{
				auto part_pos_screen = rbx::WorldToScreen(body_part.GetPartPosition(), dimensions, view_matrix);
				float dist = calculate_distance(part_pos_screen, cursor);

				if ((!globals::aimbot::disableoutoffov || dist < globals::aimbot::fov) && (min_dist > dist)) {
					closest_player = player.PlayerObject;
					min_dist = dist;
					closest_body_part = body_part;
				}
			}
			break;

		case 2: // Closest part
		{
			// Get all body parts from the player's character
			

			// Get all children (body parts) of the character
			auto parts = player.bones;

			// Find the closest part to the cursor
			float closest_part_dist = 9e9;
			rbx::rinstance closest_part;

			for (auto& part : parts) {
				// Skip non-BasePart instances
				if (part.Bone.GetClass() != "Part" && part.Bone.GetClass() != "MeshPart" &&
					part.Bone.GetClass() != "UnionOperation" && part.Bone.GetClass() != "CornerWedgePart" &&
					part.Bone.GetClass() != "WedgePart" && part.Bone.GetClass() != "TrussPart")
					continue;

				// Convert part position to screen space
				auto part_pos_screen = rbx::WorldToScreen(part.Bone.GetPartPosition(), dimensions, view_matrix);

				// Calculate distance to cursor
				float dist = calculate_distance(part_pos_screen, cursor);

				// Update closest part if this one is closer
				if (dist < closest_part_dist) {
					closest_part_dist = dist;
					closest_part = part.Bone;
				}
			}

			// If a valid part was found and it's within FOV constraints
			if (closest_part.self && (!globals::aimbot::disableoutoffov || closest_part_dist < globals::aimbot::fov) &&
				(min_dist > closest_part_dist)) {
				closest_player = player.PlayerObject;
				min_dist = closest_part_dist;
				closest_body_part = closest_part;
			}
		}
		break;

		default: // Default to HumanoidRootPart
			body_part = player.HumanoidRootPart;
			if (!body_part.self)
				continue;

			{
				auto part_pos_screen = rbx::WorldToScreen(body_part.GetPartPosition(), dimensions, view_matrix);
				float dist = calculate_distance(part_pos_screen, cursor);

				if ((!globals::aimbot::disableoutoffov || dist < globals::aimbot::fov) && (min_dist > dist)) {
					closest_player = player.PlayerObject;
					min_dist = dist;
					closest_body_part = body_part;
				}
			}
			break;
		}
	}

	return { closest_body_part, closest_player };
}


static rbx::rvector3 crossProduct(const rbx::rvector3& vec1, const rbx::rvector3& vec2) {
	return {
		vec1.y * vec2.z - vec1.z * vec2.y,
		vec1.z * vec2.x - vec1.x * vec2.z,
		vec1.x * vec2.y - vec1.y * vec2.x
	};
}
static rbx::rvector3 normalize(const rbx::rvector3& vec) {
	float length = sqrt(vec.x * vec.x + vec.y * vec.y + vec.z * vec.z);
	if (length != 0) {
		return { vec.x / length, vec.y / length, vec.z / length };
	}
	else {
		// dont divide by zero silly
		return vec;
	}
}

static rbx::rmatrix3 lerp_rmatrix3(const rbx::rmatrix3& a, const rbx::rmatrix3& b, float t)
{
	rbx::rmatrix3 result{};
	for (int i = 0; i < 9; ++i) {
		result.data[i] = a.data[i] + (b.data[i] - a.data[i]) * t;
	}
	return result;
}

static rbx::rmatrix3 LookAtToMatrix(const rbx::rvector3& cameraPosition, const rbx::rvector3& targetPosition) {
	rbx::rvector3 forward = normalize(rbx::rvector3{ (targetPosition.x - cameraPosition.x), (targetPosition.y - cameraPosition.y), (targetPosition.z - cameraPosition.z) }); // Calculate the forward direction
	rbx::rvector3 right = normalize(crossProduct({ 0, 1, 0 }, forward)); // Calculate the right direction
	rbx::rvector3 up = crossProduct(forward, right); // Calculate the up direction

	// Construct the transformation matrix
	rbx::rmatrix3 lookAtMatrix{};
	lookAtMatrix.data[0] = (right.x * -1);  lookAtMatrix.data[1] = up.x;  lookAtMatrix.data[2] = -forward.x;
	lookAtMatrix.data[3] = right.y;  lookAtMatrix.data[4] = up.y;  lookAtMatrix.data[5] = -forward.y;
	lookAtMatrix.data[6] = (right.z * -1);  lookAtMatrix.data[7] = up.z;  lookAtMatrix.data[8] = -forward.z;

	return lookAtMatrix;
}
struct savedaimbotplayer
{
	rbx::rinstance player;
	rbx::rinstance bodypart;
};
savedaimbotplayer savedplayer = { 0,0 };
void hacks::aimbot::thread()
{
	while (true)
	{
		
		if (!globals::datamodel.FindFirstChildOfClass("Players").self) continue;
		if (!globals::focused) continue;
		if (!globals::aimbot::enabled) continue;
		if (globals::aimbot::togglekey)
		{
			static bool aimbotToggled = false; 
			static bool keyPressed = false;    

			if (GetAsyncKeyState(globals::aimbot::aimbotkey) & 0x8000) 
			{
				if (!keyPressed) 
				{
					aimbotToggled = !aimbotToggled; 
					keyPressed = true; 
				}
			}
			else
			{
				keyPressed = false; 
			}

			
			if (!aimbotToggled)
			{
				savedplayer.player.self = 0;
				globals::aimbotbodypart = rbx::rvector3(-1, -1, -1);
				std::this_thread::sleep_for(std::chrono::seconds(1));
				continue;
			}

		}
		else
		{
			if (!GetAsyncKeyState(globals::aimbot::aimbotkey))
			{
				savedplayer.player.self = 0;
				globals::aimbotbodypart = rbx::rvector3(-1, -1, -1);
				std::this_thread::sleep_for(std::chrono::seconds(1));
				continue;
			}
		}
		rbx::rinstance bodypart, player;
		if (savedplayer.player.self == 0)
		{
			std::tie(bodypart, player) = get_closest_player_to_cursor();
			savedaimbotplayer prl;
			prl.bodypart = bodypart;
			prl.player = player;
			savedplayer = prl;
		}
		else
		{
			bodypart = savedplayer.bodypart;
			player = savedplayer.player;

		}
		globals::aimbotbodypart = savedplayer.bodypart.GetPartPosition();
		POINT cursor_point;
		GetCursorPos(&cursor_point);
		ScreenToClient(FindWindowA(NULL, "Roblox"), &cursor_point);

		//ScreenToClient(, &cursor_point);
		auto camera = globals::workspace.FindFirstChildOfClass("Camera");
		float smoothness = ((static_cast<float>(101) - static_cast<float>(globals::aimbot::smoth)) / 100);
		rbx::rvector3 camera_position = camera.GetCameraPosition();
		rbx::rmatrix3 camera_rotation = camera.GetCameraRotation();

		rbx::rvector3 part_pos_3d;
		part_pos_3d = bodypart.GetPartPosition();
		if (globals::aimbot::prediction)
		{
			rbx::rvector3 velocity = bodypart.GetPartVelocity();
			rbx::rvector3 target_pos = bodypart.GetPartPosition();

			float prediction_x = globals::aimbot::predx;
			float prediction_y = globals::aimbot::predy;
			float prediction_z = globals::aimbot::predx;
			rbx::rvector3 velocity_vector = bodypart.GetPartVelocity();;
			velocity_vector = { velocity.x / prediction_x, velocity.y / prediction_y, 0 };
			part_pos_3d = target_pos + velocity_vector;
		}

		auto part_pos = rbx::WorldToScreen(part_pos_3d, globals::visualengine.Dimensions(), globals::visualengine.ViewMatrix());
		if (part_pos.x == -1)
			continue;
		
		float dist = calculate_distance(part_pos, { static_cast<float>(cursor_point.x), static_cast<float>(cursor_point.y) });
		rbx::rvector2 relative = { 0, 0 };
		relative.x = (part_pos.x - cursor_point.x) * 0.1f / globals::aimbot::smoth;
		relative.y = (part_pos.y - cursor_point.y) * 0.1f / globals::aimbot::smoth;
			
		if (!globals::aimbot::disableoutoffov || dist <= globals::aimbot::fov) {
			if (globals::aimbot::aimtype == 1)
			{
				rbx::rmatrix3 hit_matrix = LookAtToMatrix(camera_position, part_pos_3d);
				rbx::rmatrix3 relative_matrix = lerp_rmatrix3(camera_rotation, hit_matrix, smoothness);
				camera.WriteCameraRotations(relative_matrix);
			}
			if (globals::aimbot::aimtype == 0)
			{
				if (relative.x != -1 && relative.y != -1) {
					INPUT input{};
					input.mi.time = 0;
					input.type = INPUT_MOUSE;
					input.mi.mouseData = 0;
					input.mi.dx = relative.x;
					input.mi.dy = relative.y;
					input.mi.dwFlags = MOUSEEVENTF_MOVE;
					SendInput(1, &input, sizeof(input));

					std::this_thread::sleep_for(std::chrono::milliseconds(1));
				}
			}
			if (globals::aimbot::aimtype == 2)
			{
				rbx::ApplyFrame(part_pos,globals::visualengine.Dimensions(), cursor_point);
				
				
			}
		}
	}
}

void orbit()
{
	auto start_time = std::chrono::high_resolution_clock::now();
	float radius = 1.0f;       
	float orbitSpeed = 100.0f;
	float heightOffset = 10.0f;
	// Keep track of the target even when not looking at them
	rbx::rinstance persistentTarget;
	bool targetAcquired = false;

	while (true)
	{
		
		if (globals::HVH::enabled)
		{
			// First, try to get or update the target if available
			if (savedplayer.player.self == 0)
			{
				continue;
			}

			// If we have a valid target, orbit around them

			rbx::rinstance humanoidrootpart = savedplayer.bodypart;
			if (!humanoidrootpart.self)
				continue;

			// Get local player's HumanoidRootPart
			rbx::rinstance localHRP = rbx::cache::localplayer.HumanoidRootPart;
			if (!localHRP.self)
				continue;

			float speed = (float)30;
			float offset = (float)10;
			float radius = (float)10;

			auto target_pos = humanoidrootpart.GetPartPosition();
			auto current_time = std::chrono::high_resolution_clock::now();
			float time_elapsed = std::chrono::duration_cast<std::chrono::duration<float>>(current_time - start_time).count();

			float angle = speed * time_elapsed;
			float new_x = target_pos.x + radius * cos(angle);
			float new_z = target_pos.z + radius * sin(angle);
			rbx::rvector3 new_pos = { new_x, target_pos.y + offset, new_z };

			
			localHRP.SetPartPosition( new_pos);
			

		}
		else
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(1000));
		}
	}
}

void spamtp()
{
	// Orbit parameters
	

	while (true)
	{
		std::this_thread::sleep_for(std::chrono::milliseconds(500));
		if (globals::HVH::spamtp)
		{
			// First, try to get or update the target if available
			if (savedplayer.player.self == 0)
			{
				continue;
			}

			// If we have a valid target, orbit around them

			rbx::rinstance humanoidrootpart = savedplayer.bodypart;
			if (!humanoidrootpart.self)
				continue;

			// Get local player's HumanoidRootPart
			rbx::rinstance localHRP = rbx::cache::localplayer.HumanoidRootPart;
			if (!localHRP.self)
				continue;

			// Get positions
			rbx::rvector3 targetPos = humanoidrootpart.GetPartPosition();
			rbx::rvector3 localPos = localHRP.GetPartPosition();

			localHRP.SetPartPosition(targetPos);

		}
	}
}

// Initialize random seed (do this once at program start)
int random_int(int min, int max) {
	return min + rand() % (max - min + 1);
}
void aa()
{
	srand(time(NULL));
	try {
 

		while (true)
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(500));
			if (globals::HVH::antiaim)
			{
				
				// Check if references are valid
				if (!rbx::cache::localplayer.address) {
				
					continue;
				}

				rbx::rvector3 oldvel = rbx::cache::localplayer.HumanoidRootPart.GetPartPosition();
				

				rbx::rvector3 newvec(oldvel.x+ random_int(0, 5), oldvel.y + random_int(0,5), oldvel.z + random_int(0, 5));

				 rbx::cache::localplayer.HumanoidRootPart.SetPartPosition(newvec);
				 std::this_thread::sleep_for(std::chrono::milliseconds(1));
				 rbx::cache::localplayer.HumanoidRootPart.SetPartPosition(oldvel);
			}
		}
	}
	catch (const std::exception& e) {
		std::cout << _("Exception in anti-aim thread: ") << e.what() << std::endl;
	}
}

void rapidfire()
{
	
}

void antistomp()
{
	while (true)
	{
		if (globals::HVH::antistomp)
		{
			rbx::rinstance bodyeffects = globals::players.GetLocalPlayer().GetCharacter().FindFirstChild(_("BodyEffects"));
			bool IsKnocked = bodyeffects.FindFirstChild(_("K.O")).BoolValue();
			if (IsKnocked)
			{
				globals::players.GetLocalPlayer().GetCharacter().FindFirstChildOfClass(_("Humanoid")).SetHealth(0.0f);
			}
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(30));
	}
}

void hitlogs()
{
	while (true)
	{
		if (savedplayer.player.self == 0)
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(100)); // Add delay here
			continue;
		}

		static float previousHealth = -1.0f;
		auto humanoid = savedplayer.player.GetCharacter().FindFirstChildOfClass(_("Humanoid"));
		auto name = savedplayer.player.GetName();
		float currentHealth = humanoid.Health();
		int healthPercentage = static_cast<int>(currentHealth);

		// First initialization of previousHealth
		if (previousHealth < 0.0f) {
			previousHealth = currentHealth;
		}

		if (currentHealth < previousHealth && currentHealth > 0 && (previousHealth - currentHealth) > 5) {
			float damageDealt = previousHealth - currentHealth;
			std::string hitNotification = name + _(" has been shot for ") + std::to_string(static_cast<int>(damageDealt)) + _(" health");
			
			overlay::addnotification(hitNotification.c_str());
			if (globals::hitsound)
			{
				if (globals::selectedhitsound == 0) {
					PlaySoundA(reinterpret_cast<char*>(amongus), NULL, SND_ASYNC | SND_MEMORY);
				}
				else if (globals::selectedhitsound == 1) {
					PlaySoundA(reinterpret_cast<char*>(skeet_sound), NULL, SND_ASYNC | SND_MEMORY);
				}
				else if (globals::selectedhitsound == 2) {
					PlaySoundA(reinterpret_cast<char*>(beep), NULL, SND_ASYNC | SND_MEMORY);
				}
				else if (globals::selectedhitsound == 3) {
					PlaySoundA(reinterpret_cast<char*>(bonk), NULL, SND_ASYNC | SND_MEMORY);
				}
				else if (globals::selectedhitsound == 4) {
					PlaySoundA(reinterpret_cast<char*>(bubble), NULL, SND_ASYNC | SND_MEMORY);
				}
				else if (globals::selectedhitsound == 5) {
					PlaySoundA(reinterpret_cast<char*>(cod), NULL, SND_ASYNC | SND_MEMORY);
				}
				else if (globals::selectedhitsound == 6) {
					PlaySoundA(reinterpret_cast<char*>(csgo), NULL, SND_ASYNC | SND_MEMORY);
				}
				else if (globals::selectedhitsound == 7) {
					PlaySoundA(reinterpret_cast<char*>(fairy), NULL, SND_ASYNC | SND_MEMORY);
				}
				else if (globals::selectedhitsound == 8) {
					PlaySoundA(reinterpret_cast<char*>(fatality), NULL, SND_ASYNC | SND_MEMORY);
				}
				else if (globals::selectedhitsound == 9) {
					PlaySoundA(reinterpret_cast<char*>(osu), NULL, SND_ASYNC | SND_MEMORY);
				}
				else if (globals::selectedhitsound == 10) {
					PlaySoundA(reinterpret_cast<char*>(rust), NULL, SND_ASYNC | SND_MEMORY);
				}
				else if (globals::selectedhitsound == 11) {
					PlaySoundA(reinterpret_cast<char*>(bameware), NULL, SND_ASYNC | SND_MEMORY);
				}
			}
		}

		// Update previousHealth for the next iteration
		previousHealth = currentHealth;

		std::this_thread::sleep_for(std::chrono::milliseconds(500)); // Longer sleep time
	}
}

void hacks::aimbot::sthread()
{
	std::thread(orbit).detach();
	std::thread(spamtp).detach();
	std::thread(aa).detach();
	std::thread(rapidfire).detach();
	std::thread(antistomp).detach();
	std::thread(hitlogs).detach();
}	