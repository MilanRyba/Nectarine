#pragma once

#include "Camera.h"
#include "Bookmark.h"

#include "Nectarine/Core/Keyboard.h"
#include "Nectarine/Core/Mouse.h"

struct ManipulatorSettings
{
	Vector3 Position = Vector3(0, 0, -5);
	Vector3 TargetPosition = Vector3::Zero;
	Vector3 UpVector = Vector3::Up;
	// float ZoomSpeed;

	float StartPitch = 0.0f;
	float StartYaw = 0.0f;
	float MaxSpeed = 15.0f;
	float SpeedSteps = 80.0f;
	Vector2 PanSpeed = Vector2(0.01f, 0.01f);
	float MoveDamping = 15.0f;
};

class FreeFlightManipulator
{
public:
	FreeFlightManipulator(const ManipulatorSettings& inSettings);

	bool Update(const Keyboard& inKeyboard, const Mouse& inMouse, float inDeltaTime);

	void MakeCameraLookAt(Camera* inCamera);

	void DrawUI();

	FreeFlightBookmark GetCurrentBookmark() const;
	void JumpToBookmark(const FreeFlightBookmark& inBookmark);

private:
	void UpdateOrientation();

	void Move(const Vector3& inWorldDirection, float inDeltaTime);
	void PanAndTilt(Int2 inMouseDelta);
	void Scroll(float inScrollDelta);

	Vector3 mPosition;    ///< Position of the camera in world space
	Matrix mWorld = Matrix::Identity;
	float mPitch = 0.0f;  ///< Rotation around the X axis
	float mYaw = 0.0f;    ///< Rotation around the Y axis

	float mScrollWheel = 0.0f;
	float mScrollPositionNormalized = 0.0f;
	float mMoveSpeed = 1.0f;
	Vector3 mVelocity;

	float mMaxSpeed = 10.0f;
	float mSpeedSteps = 80.0f;
	Vector2 mPanSpeed = Vector2(0.001f, 0.001f);
	float mMoveDamping = 0.0f; // 15
};
