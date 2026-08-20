#include "Pch.h"
#include "Camera.h"

void Camera::Initialize(float inNearZ, float inFarZ)
{
	mNearZ = inNearZ;
	mFarZ = inFarZ;
}

void Camera::SetPosition(const Vector3& inPosition)
{
	mPosition = inPosition;
	mWorld.Translation(mPosition);
	WorldMatrixChanged();
}

void Camera::SetOrientation(const Quaternion& inOrientation)
{
	mOrientation = inOrientation;
	mWorld = Matrix::CreateFromQuaternion(inOrientation);
	mWorld.Translation(mPosition);
	WorldMatrixChanged();
}

void Camera::WorldMatrixChanged()
{
	mView = Math::InversedTranslationRotation(mWorld);
	mViewProjection = mView * mProjection;
}

void PerspectiveCamera::Initialize(float inAspect, float inFOV, float inNearZ, float inFarZ)
{
	Camera::Initialize(inNearZ, inFarZ);
	mAspect = inAspect;
	mFOV = inFOV;
	mView = Math::CreateLookToMatrix(mPosition, Forward(), Vector3::Up);
	CalculateProjection();
}

void PerspectiveCamera::Update(Keyboard& inKeyboard, Mouse& inMouse, float inDelta)
{
	float cam_move_speed = 5.0f * inDelta;
	const float cam_rot_speed = inDelta * 2.0f;

	// Move the camera with keyboard input
	if (inKeyboard.IsKeyDown(EKey::Shift)) // Left shift
		cam_move_speed *= 5.0f;

	Vector3 position = mPosition;
	if (inKeyboard.IsKeyDown(EKey::W))
		position += Forward() * cam_move_speed;
	else if (inKeyboard.IsKeyDown(EKey::S))
		position += Backward() * cam_move_speed;
	if (inKeyboard.IsKeyDown(EKey::A))
		position += Left() * cam_move_speed;
	else if (inKeyboard.IsKeyDown(EKey::D))
		position += Right() * cam_move_speed;
	if (inKeyboard.IsKeyDown(EKey::E))
		position += Vector3(0, 1, 0) * cam_move_speed;
	else if (inKeyboard.IsKeyDown(EKey::Q))
		position += Vector3(0, -1, 0) * cam_move_speed;
	SetPosition(position);

	// Rotate the camera with the mouse
	if (inMouse.IsButtonDown(EMouseButton::Right) /* && mouseState.IsOverWindow */)
	{
		Vector2 delta = inMouse.GetMouseDelta();
		mPitch += delta.y * cam_rot_speed;
		mYaw += delta.x * cam_rot_speed;
		SetOrientation(Quaternion::CreateFromYawPitchRoll(mYaw, mPitch, 0.0f));
	}
}

void PerspectiveCamera::SetAspectRatio(float inAspect)
{
	mAspect = inAspect;
	CalculateProjection();
}

void PerspectiveCamera::SetFieldOfView(float inFOV)
{
	mFOV = inFOV;
	CalculateProjection();
}

void PerspectiveCamera::SetPitch(float inPitch)
{
	mPitch = Math::Clamp(inPitch, -Math::PI_Div_2, Math::PI_Div_2);
	SetOrientation(Quaternion::CreateFromYawPitchRoll(mYaw, mPitch, 0.0f));
}

void PerspectiveCamera::SetYaw(float inYaw)
{
	mYaw = Math::ModAngle(inYaw);
	SetOrientation(Quaternion::CreateFromYawPitchRoll(mYaw, mPitch, 0.0f));
}

void PerspectiveCamera::CalculateProjection()
{
	mProjection = Math::CreatePerspectiveMatrix(DirectX::XMConvertToRadians(mFOV), mAspect, mNearZ, mFarZ);
	mViewProjection = mView * mProjection;
}
