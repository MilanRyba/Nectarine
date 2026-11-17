#pragma once

#include "Camera.h"
#include "Bookmark.h"

#include "Nectarine/Core/Keyboard.h"
#include "Nectarine/Core/Mouse.h"

struct ManipulatorSettings
{
	Vector3 Position = Vector3(0, 0, -5);
	Vector3 TargetPosition = Vector3::Zero;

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
	/// Constructor.
	FreeFlightManipulator(const ManipulatorSettings& inSettings);

	/// Process input.
	/// Use keyboard to translate the camera:
	///   W and S dolly the camera forwards and backwards.
	///   A and D strafe the camera left and right.
	///   E and Q boom the camera upwards and downwards (along the global up direction (0, 1, 0)).
	/// Use mouse to pan and tilt the camera.
	/// @param inDeltaTime The amount of time, in seconds, passed since the previous update.
	/// @return True if camera's position or orientation has changed. False otherwise.
	bool Update(const Keyboard& inKeyboard, const Mouse& inMouse, float inDeltaTime);

	/// Set the current world matrix on a camera.
	/// @param inCamera The camera that will inherit the manipulator's world matrix.
	void SetCameraWorldMatrix(Camera& inCamera);

	/// Display UI widgets to control manipulator's attributes.
	void DrawUI();

	/// Get an object that can be used to reset the manipulator back to its current position.
	FreeFlightBookmark GetCurrentBookmark() const;

	/// Set the manipulators position and orientation back to a stashed state.
	void JumpToBookmark(const FreeFlightBookmark& inBookmark);

private:
	void UpdateWorldMatrix();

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
