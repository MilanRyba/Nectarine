#include "Pch.h"
#include "Camera.h"

#include "imgui.h"

// void Camera::LookAt(const Vector3& inPosition, const Vector3& inTarget, const Vector3& inWorldUp)
// {
// 	mWorld = Math::CreateLookAtMatrix(inPosition, inTarget, inWorldUp);
// 	mWorld.Translation(inPosition);
// 	mView = Math::InverseRigidTransform(mWorld);
// }
// 
// void Camera::LookTo(const Vector3& inPosition, const Vector3& inDirection, const Vector3& inWorldUp)
// {
// 	mWorld = Math::CreateLookToMatrix(inPosition, inDirection, inWorldUp);
// 	mView = Math::InverseRigidTransform(mWorld);
// }

void Camera::SetWorldMatrix(const Matrix& inMatrix)
{
	mWorld = inMatrix;
	mView = Math::InverseRigidTransform(mWorld);
}

Matrix Camera::Projection(float inFocalLengthInMillimeters, float inAspect, float inNear, float inFar)
{
	const float height = (0.5f * inNear) * (SENSOR_SIZE / inFocalLengthInMillimeters);
	const float width = height * inAspect;
	return Math::CreatePerspectiveOffCenterMatrix(-width, width, -height, height, inNear, inFar);
}

Matrix Camera::Projection(EFov inDirection, float inFovInDegress, float inAspect, float inNear, float inFar)
{
	float width, height;

	// Size represents either half width or half height
	float size = std::tan(DirectX::XMConvertToRadians(inFovInDegress) * 0.5f) * inNear;
	if (inDirection == EFov::Vertical)
	{
		height = size;
		width = size * inAspect;
	}
	else
	{
		width = size;
		height = size / inAspect;
	}
	return Math::CreatePerspectiveOffCenterMatrix(-width, width, -height, height, inNear, inFar);
}

void Camera::SetLensProjection(float inFocalLengthInMillimeters, float inAspect, float inNear, float inFar)
{
	NCR_ASSERT(inNear > 0.0f && inFar > inNear);

	SetProjection_Internal(Projection(inFocalLengthInMillimeters, inAspect, inNear, inFar), inNear, inFar);
}

void Camera::SetProjection(float inFovInDegress, float inAspect, float inNear, float inFar, EFov inDirection)
{
	NCR_ASSERT(inNear > 0.0f && inFar > inNear);
	SetProjection_Internal(Projection(inDirection, inFovInDegress, inAspect, inNear, inFar), inNear, inFar);
}

float Camera::GetFieldOfViewInRadians(EFov inDirection) const
{
	switch (inDirection)
	{
	case EFov::Vertical:
	{
		const float TwoNearDivHeight = mProjection.m[1][1];
		return std::abs(2.0f * std::atan(1.0f / TwoNearDivHeight));
	}
	case EFov::Horizontal:
	{
		const float TwoNearDivWidth = mProjection.m[0][0];
		return std::abs(2.0f * std::atan(1.0f / TwoNearDivWidth));
	}
	}

	return 0.0f;
}

float Camera::GetFieldOfViewInDegrees(EFov inDirection) const
{
	return DirectX::XMConvertToDegrees(GetFieldOfViewInRadians(inDirection));
}

float Camera::GetFocalLength() const
{
	const float TwoNearDivHeight = mProjection.m[1][1];
	return TwoNearDivHeight * 0.5f * SENSOR_SIZE;
}

void Camera::SetProjection_Internal(const Matrix& inProjection, float inNear, float inFar)
{
	mProjection = inProjection;
	mNear = inNear;
	mFar = inFar;
}


























// void Camera2::Initialize(float inNearZ, float inFarZ)
// {
// 	mNearZ = inNearZ;
// 	mFarZ = inFarZ;
// }
// 
// void Camera2::SetPosition(const Vector3& inPosition)
// {
// 	mPosition = inPosition;
// 	mWorld.Translation(mPosition);
// 	WorldMatrixChanged();
// }
// 
// void Camera2::SetOrientation(const Quaternion& inOrientation)
// {
// 	mOrientation = inOrientation;
// 	mWorld = Matrix::CreateFromQuaternion(inOrientation);
// 	mWorld.Translation(mPosition);
// 	WorldMatrixChanged();
// }
// 
// void Camera2::WorldMatrixChanged()
// {
// 	mView = Math::InverseRigidTransform(mWorld);
// 	mViewProjection = mView * mProjection;
// }
// 
// void PerspectiveCamera::Initialize(float inAspect, float inFOV, float inNearZ, float inFarZ)
// {
// 	Camera2::Initialize(inNearZ, inFarZ);
// 	mAspect = inAspect;
// 	mFOV = inFOV;
// 	mView = Math::CreateLookToMatrix(mPosition, Forward(), Vector3::Up);
// 	CalculateProjection();
// }
// 
// void PerspectiveCamera::Update(Keyboard& inKeyboard, Mouse& inMouse, float inDelta)
// {
// 	if (!inMouse.IsButtonDown(EMouseButton::Right))
// 		return;
// 
// 	float cam_move_speed = 10.0f * inDelta;
// 	const float cam_rot_speed = 0.001f;
// 
// 	// Move the camera with keyboard input
// 	if (inKeyboard.IsKeyDown(EKey::Shift)) // Left shift
// 		cam_move_speed *= 5.0f;
// 
// 	Vector3 position = mPosition;
// 	if (inKeyboard.IsKeyDown(EKey::W))
// 		position += Forward() * cam_move_speed;
// 	else if (inKeyboard.IsKeyDown(EKey::S))
// 		position += Backward() * cam_move_speed;
// 	if (inKeyboard.IsKeyDown(EKey::A))
// 		position += Left() * cam_move_speed;
// 	else if (inKeyboard.IsKeyDown(EKey::D))
// 		position += Right() * cam_move_speed;
// 	if (inKeyboard.IsKeyDown(EKey::E))
// 		position += Vector3(0, 1, 0) * cam_move_speed;
// 	else if (inKeyboard.IsKeyDown(EKey::Q))
// 		position += Vector3(0, -1, 0) * cam_move_speed;
// 	SetPosition(position);
// 
// 	// Rotate the camera with the mouse
// 	if (inMouse.IsButtonDown(EMouseButton::Right) && mouseState.IsOverWindow)
// 	{
// 		Int2 delta = inMouse.GetMouseDelta();
// 		mPitch += delta.y * cam_rot_speed;
// 		mYaw += delta.x * cam_rot_speed;
// 		SetOrientation(Quaternion::CreateFromYawPitchRoll(mYaw, mPitch, 0.0f));
// 	}
// }
// 
// void PerspectiveCamera::SetAspectRatio(float inAspect)
// {
// 	mAspect = inAspect;
// 	CalculateProjection();
// }
// 
// void PerspectiveCamera::SetFieldOfView(float inFOV)
// {
// 	mFOV = inFOV;
// 	CalculateProjection();
// }
// 
// void PerspectiveCamera::SetPitch(float inPitch)
// {
// 	mPitch = Math::Clamp(inPitch, -Math::PI_Div_2, Math::PI_Div_2);
// 	SetOrientation(Quaternion::CreateFromYawPitchRoll(mYaw, mPitch, 0.0f));
// }
// 
// void PerspectiveCamera::SetYaw(float inYaw)
// {
// 	mYaw = Math::ModAngle(inYaw);
// 	SetOrientation(Quaternion::CreateFromYawPitchRoll(mYaw, mPitch, 0.0f));
// }
// 
// void PerspectiveCamera::CalculateProjection()
// {
// 	mProjection = Math::CreatePerspectiveMatrix(DirectX::XMConvertToRadians(mFOV), mAspect, mNearZ, mFarZ);
// 	mViewProjection = mView * mProjection;
// }




FreeFlightManipulator::FreeFlightManipulator(const ManipulatorSettings& inSettings)
	: mPosition(inSettings.Position)
{
	mPitch = inSettings.StartPitch;
	mYaw = inSettings.StartYaw;
	UpdateOrientation();
}

void FreeFlightManipulator::MakeCameraLookAt(Camera* inCamera)
{
	inCamera->SetWorldMatrix(mWorld);
}

void FreeFlightManipulator::UpdateOrientation()
{
	mWorld = Matrix::CreateFromQuaternion(Quaternion::CreateFromYawPitchRoll(mYaw, mPitch, 0.0f));
	mWorld.Translation(mPosition);
}

void FreeFlightManipulator::Update(const Keyboard& inKeyboard, const Mouse& inMouse, float inDeltaTime)
{
	if (!inMouse.IsButtonDown(EMouseButton::Right))
		return;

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
	
	// Dont call if world_direction is 0
	if (world_direction != Vector3::Zero)
		Move(world_direction, inDeltaTime);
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
	constexpr float MinPitch = -Math::PI_Div_2 + Epsilon;
	constexpr float MaxPitch = Math::PI_Div_2 - Epsilon;

	mPitch = Math::Clamp(mPitch + inMouseDelta.y * mPanSpeed.y, MinPitch, MaxPitch);
	mYaw = Math::ModAngle(mYaw + inMouseDelta.x * mPanSpeed.x);

	UpdateOrientation();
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

void FreeFlightManipulator::RenderUI()
{
	ImGui::Begin("Free Flight");

	ImGui::Text("Position: %.2f, %.2f, %.2f", mPosition.x, mPosition.y, mPosition.z);
	ImGui::Text("Forward: %.2f, %.2f, %.2f", mWorld.Backward().x, mWorld.Backward().y, mWorld.Backward().z);

	ImGui::Text("Move Speed: %.3f (Max. %.1f)", mMoveSpeed, mMaxSpeed);
	ImGui::Text("Speed Step: %.1f (Max. %.1f)", mScrollWheel, mSpeedSteps / 2.0f);

	ImGui::ProgressBar((mScrollPositionNormalized + 1.0f) / 2.0f);

	ImGui::End();
}