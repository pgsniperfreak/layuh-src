#pragma once
#include <string>
#include <vector>
namespace rbx
{
	void rescan();
	struct rvector2 final {

		float x{ 0.0f }, y{ 0.0f };

		rvector2 operator+(const rvector2& rhs) const {
			return { x + rhs.x, y + rhs.y };
		}

		rvector2 operator-(const rvector2& rhs) const {
			return { x - rhs.x, y - rhs.y };
		}

		rvector2 operator*(float scalar) const {
			return { x * scalar, y * scalar };
		}

		rvector2& operator+=(const rvector2& rhs) {
			x += rhs.x;
			y += rhs.y;
			return *this;
		}

		rvector2& operator-=(const rvector2& rhs) {
			x -= rhs.x;
			y -= rhs.y;
			return *this;
		}
	};

	struct rvector3 final {

		float x{ 0.0f }, y{ 0.0f }, z{ 0.0f };

		rvector3 operator+(const rvector3& rhs) const {
			return { x + rhs.x, y + rhs.y, z + rhs.z };
		}

		rvector3 operator-(const rvector3& rhs) const {
			return { x - rhs.x, y - rhs.y, z - rhs.z };
		}

		rvector3 operator*(float scalar) const {
			return { x * scalar, y * scalar, z * scalar };
		}

		rvector3 operator*(const rvector3& other) const {
			return { x * other.x, y * other.y, z * other.z };
		}

		rvector3 operator/(const rvector3& rhs) const {
			return { x / rhs.x, y / rhs.y, z / rhs.z };
		}

		rvector3& operator+=(const rvector3& rhs) {
			x += rhs.x;
			y += rhs.y;
			z += rhs.z;
			return *this;
		}

		rvector3& operator-=(const rvector3& rhs) {
			x -= rhs.x;
			y -= rhs.y;
			z -= rhs.z;
			return *this;
		}


		bool operator== (const rvector3& other) const {
			return (this->x == other.x && this->y == other.y && this->z == other.z);
		}


		rvector3 operator/(float scalar) const {
			return { x / scalar, y / scalar, z / scalar };
		}

		const float magnitude() const
		{
			return sqrtf(powf(x, 2) + powf(y, 2) + powf(z, 2));
		}

		const float distance(rvector3 vector) const
		{
			return (*this - vector).magnitude();
		}

		const rvector3 normalize() const
		{
			rvector3 ret;
			float mag = this->magnitude();
			ret.x = x / mag;
			ret.y = y / mag;
			ret.z = z / mag;
			return ret;
		}

		auto cross(rvector3 vec) const
		{
			rvector3 ret;
			ret.x = y * vec.z - z * vec.y;
			ret.y = -(x * vec.z - z * vec.x);
			ret.z = x * vec.y - y * vec.x;
			return ret;
		}
	};


	struct quaternion final { float x, y, z, w; };
	struct rmatrix4 final { float data[16]; };
	struct rmatrix3 final { float data[9]; };
	


	struct CFrame
	{
		rvector3 right_vector = { 1, 0, 0 };
		rvector3 up_vector = { 0, 1, 0 };
		rvector3 back_vector = { 0, 0, 1 };
		rvector3 position = { 0, 0, 0 };

		CFrame() = default;
		CFrame(rvector3 position) : position{ position } {}
		CFrame(rvector3 right_vector, rvector3 up_vector, rvector3 back_vector, rvector3 position) : right_vector{ right_vector }, up_vector{ up_vector }, back_vector{ back_vector }, position{ position } {}

	public:


		CFrame look_at(rvector3 point) noexcept
		{
			rvector3 look_vector = (position - point).normalize() * rvector3 { -1, -1, -1 };
			rvector3 right_vector = rvector3(0, 1, 0).cross(look_vector);
			rvector3 up_vector = look_vector.cross(right_vector);

			return CFrame{ right_vector, up_vector, look_vector, this->position };
		}

		auto operator*(CFrame cframe) const noexcept
		{
			CFrame ret;

			ret.right_vector =
			{
				right_vector.x * cframe.right_vector.x + right_vector.y * cframe.up_vector.x + right_vector.z * cframe.back_vector.x,
				right_vector.x * cframe.right_vector.y + right_vector.y * cframe.up_vector.y + right_vector.z * cframe.back_vector.y,
				right_vector.x * cframe.right_vector.z + right_vector.y * cframe.up_vector.z + right_vector.z * cframe.back_vector.z
			};
			ret.up_vector =
			{
				up_vector.x * cframe.right_vector.x + up_vector.y * cframe.up_vector.x + up_vector.z * cframe.back_vector.x,
				up_vector.x * cframe.right_vector.y + up_vector.y * cframe.up_vector.y + up_vector.z * cframe.back_vector.y,
				up_vector.x * cframe.right_vector.z + up_vector.y * cframe.up_vector.z + up_vector.z * cframe.back_vector.z
			};
			ret.back_vector =
			{
				back_vector.x * cframe.right_vector.x + back_vector.y * cframe.up_vector.x + back_vector.z * cframe.back_vector.x,
				back_vector.x * cframe.right_vector.y + back_vector.y * cframe.up_vector.y + back_vector.z * cframe.back_vector.y,
				back_vector.x * cframe.right_vector.z + back_vector.y * cframe.up_vector.z + back_vector.z * cframe.back_vector.z
			};
			ret.position =
			{
				right_vector.x * cframe.position.x + right_vector.y * cframe.position.y + right_vector.z * cframe.position.z + position.x,
				up_vector.x * cframe.position.x + up_vector.y * cframe.position.y + up_vector.z * cframe.position.z + position.y,
				back_vector.x * cframe.position.x + back_vector.y * cframe.position.y + back_vector.z * cframe.position.z + position.z
			};

			return ret;
		}

		auto operator*(rvector3 vec) const noexcept
		{
			rvector3 ret;

			ret.x = right_vector.x * vec.x + right_vector.y * vec.y + right_vector.z * vec.z + position.x;
			ret.y = up_vector.x * vec.x + up_vector.y * vec.y + up_vector.z * vec.z + position.y;
			ret.z = back_vector.x * vec.x + back_vector.y * vec.y + back_vector.z * vec.z + position.z;

			return ret;
		}
	};
	rbx::rvector2 WorldToScreen(rbx::rvector3 world, rbx::rvector2 dimensions, rbx::rmatrix4 viewmatrix);

	class rinstance final
	{


	public:

		std::uint64_t self;


		bool operator==(const rinstance& other) const {
			return this->self == other.self;
		}
		std::string GetName();
		std::string GetClass();
		std::vector<rbx::rinstance> GetChildren();
		rbx::rinstance FindFirstChild(const std::string& Name);
		rbx::rinstance FindFirstChildOfClass(const std::string& Name);
		rbx::rinstance GetLocalPlayer();
		rbx::rinstance GetCharacter();
		
		rbx::rinstance SpectateObject(rbx::rinstance stringhere);
		rbx::rvector3 GetSize();
		rbx::rinstance Team();
		void SetCFrame(const rbx::CFrame& cf);
		rbx::rinstance Parent() const;
		rbx::rvector3 GetMoveDirection() const;
		std::uint32_t GetColor3() const;
		void SetPartCanCollide(bool value);
		void SetPartTransperancy(float value);
		void SetPartSize(rbx::rvector3 value);
		void SetPartVelocity(rvector3 velocity);
		void SetPartPosition(rvector3 arghere);
		std::uint64_t GameID();
		rbx::rinstance GetCamera();
		rbx::rinstance Adornee();
		rbx::rvector3 GetCameraPosition();

		void SetWalkSpeed(float speed);

		double DoubleValue();
		double SetDoubleValue(double value);
		void SetBoolValue(bool value);
		bool BoolValue();
		int IntValue();

		std::string TextLabelText();
		rbx::rvector2 Dimensions();
		rbx::rmatrix4 ViewMatrix();
		rbx::rvector3 GetPartPosition();
		rbx::rvector3 GetPartVelocity();
		rbx::rmatrix3 GetPartRotation();
		rbx::rmatrix3 GetCameraRotation();
		void frameposX(uint64_t pos);
		void frameposY(uint64_t pos);
		float Health();
		void SetHealth(float value);
		int32_t RigType();
		float MaxHealth();
		void WriteCameraRotations(rbx::rmatrix3 Rotation);
	};
	void freeaim(rbx::rvector2 pos);
	void ApplyFrame(rbx::rvector2 targetpos,rbx::rvector2 dimensions, const POINT& cursorpoint);


}
