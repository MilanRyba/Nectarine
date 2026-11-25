#include "Pch.h"
#include "FreeFlightManipulator.h"

#include "imgui.h"

FreeFlightManipulator::FreeFlightManipulator(const ManipulatorSettings& inSettings)
	: mPosition(inSettings.Position)
{
	Vector3 target;
	(inSettings.TargetPosition - inSettings.Position).Normalize(target);

	Vector2 pitch_yaw = Math::CartesianToSpherical(target);
	mPitch = -pitch_yaw.y;
	mYaw = -(pitch_yaw.x - Math::PiDiv2);
	if (mYaw >= Math::Pi)
		mYaw = Math::Remap(mYaw, Math::Pi, Math::Pi2, -Math::Pi, 0.0f);
	NCR_INFO("Pitch: {}, Yaw: {}", mPitch, mYaw);
	UpdateWorldMatrix();
}

void FreeFlightManipulator::SetCameraWorldMatrix(Camera& inCamera)
{
	inCamera.SetWorldMatrix(mWorld);
}

void FreeFlightManipulator::UpdateWorldMatrix()
{
	mWorld = Matrix::CreateFromQuaternion(Quaternion::CreateFromYawPitchRoll(mYaw, mPitch, 0.0f));
	mWorld.Translation(mPosition);
}

bool FreeFlightManipulator::Update(const Keyboard& inKeyboard, const Mouse& inMouse, float inDeltaTime)
{
	if (!inMouse.IsButtonDown(EMouseButton::Right))
		return false;

	PanAndTilt(inMouse.GetMouseDelta());
	Scroll(inMouse.GetWheelDelta());

	Vector3 local_direction = Vector3::Zero;
	if (inKeyboard.IsKeyDown(EKey::W))
		local_direction += Vector3::Backward;
	else if (inKeyboard.IsKeyDown(EKey::S))
		local_direction += Vector3::Forward;
	if (inKeyboard.IsKeyDown(EKey::A))
		local_direction += Vector3::Left;
	else if (inKeyboard.IsKeyDown(EKey::D))
		local_direction += Vector3::Right;

	Vector3 world_direction = Vector3::TransformNormal(local_direction, mWorld);

	if (inKeyboard.IsKeyDown(EKey::E))
		world_direction += Vector3::Up;
	else if (inKeyboard.IsKeyDown(EKey::Q))
		world_direction += Vector3::Down;

	if (inKeyboard.IsKeyDown(EKey::Shift))
		world_direction *= 5.0;

	// Dont call if world_direction is 0
	if (world_direction != Vector3::Zero)
		Move(world_direction, inDeltaTime);

	return true;
}

void FreeFlightManipulator::Move(const Vector3& inWorldDirection, float inDeltaTime)
{
	const float damping_factor = mMoveDamping;
	if (damping_factor == 0.0f)
	{
		mVelocity = inWorldDirection * mMoveSpeed;
		const Vector3 position_delta = mVelocity * inDeltaTime;
		mPosition += position_delta;
	}
	else
	{
		NCR_UNREACHABLE_POINT;
	}

	mWorld.Translation(mPosition);
}

void FreeFlightManipulator::PanAndTilt(Int2 inMouseDelta)
{
	if (inMouseDelta == Int2::Zero())
		return;

	constexpr float Epsilon = 0.001f;
	constexpr float MinPitch = -Math::PiDiv2 + Epsilon;
	constexpr float MaxPitch = Math::PiDiv2 - Epsilon;

	mPitch = Math::Clamp(mPitch + inMouseDelta.y * mPanSpeed.y, MinPitch, MaxPitch);
	mYaw = Math::ModAngle(mYaw + inMouseDelta.x * mPanSpeed.x);

	UpdateWorldMatrix();
}

void FreeFlightManipulator::Scroll(float inScrollDelta)
{
	if (inScrollDelta == 0.0f)
		return;

	const float HalfSpeedSteps = mSpeedSteps / 2.0f;
	mScrollWheel = Math::Clamp(mScrollWheel + inScrollDelta, -HalfSpeedSteps, HalfSpeedSteps);
	mScrollPositionNormalized = (mScrollWheel + HalfSpeedSteps) / HalfSpeedSteps - 1.0f;
	mMoveSpeed = std::pow(mMaxSpeed, mScrollPositionNormalized);
}

void FreeFlightManipulator::DrawUI()
{
	ImGui::Begin("Camera");

	ImGui::Text("Position: %.2f, %.2f, %.2f", mPosition.x, mPosition.y, mPosition.z);
	ImGui::Text("Forward: %.2f, %.2f, %.2f", mWorld.Backward().x, mWorld.Backward().y, mWorld.Backward().z);

	ImGui::Text("Move Speed: %.3f (Max. %.1f)", mMoveSpeed, mMaxSpeed);
	ImGui::Text("Speed Step: %.1f (Max. %.1f)", mScrollWheel, mSpeedSteps / 2.0f);

	ImGui::ProgressBar((mScrollPositionNormalized + 1.0f) / 2.0f);

	static FreeFlightBookmark bookmark;
	if (ImGui::Button("Save Current Bookmark"))
	{
		bookmark = GetCurrentBookmark();
	}

	if (ImGui::Button("Jump To Saved Bookmark"))
	{
		JumpToBookmark(bookmark);
	}

	ImGui::End();
}

FreeFlightBookmark FreeFlightManipulator::GetCurrentBookmark() const
{
	FreeFlightBookmark bookmark;
	bookmark.Pitch = mPitch;
	bookmark.Yaw = mYaw;
	bookmark.Position = mPosition;
	return bookmark;
}

void FreeFlightManipulator::JumpToBookmark(const FreeFlightBookmark& inBookmark)
{
	mPitch = inBookmark.Pitch;
	mYaw = inBookmark.Yaw;
	UpdateWorldMatrix();

	mPosition = inBookmark.Position;
	mWorld.Translation(mPosition);
}
