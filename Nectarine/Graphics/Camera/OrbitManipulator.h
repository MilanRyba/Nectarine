#pragma once

#include "Camera.h"
#include "Bookmark.h"

#include "Nectarine/Core/Keyboard.h"
#include "Nectarine/Core/Mouse.h"

struct OrbitSettings
{
	Vector3 Position = Vector3(0.0f, 1.0f, -5.0f);
	Vector3 TargetPosition = Vector3::Zero;
};

class OrbitManipulator
{
public:
	/// Constructor.
	OrbitManipulator(const OrbitSettings& inSettings);

	/// Process input.
	/// Use mouse to pan and tilt the camera.
	/// @return True if camera's position or orientation has changed. False otherwise.
	bool Update(const Keyboard& inKeyboard, const Mouse& inMouse, [[maybe_unused]] float inDeltaTime);

	/// Set the current world matrix on a camera.
	/// @param inCamera The camera that will inherit the manipulator's world matrix.
	void SetCameraWorldMatrix(Camera& inCamera);

	/// Display UI widgets to control manipulator's attributes.
	void DrawUI();

	/// Get an object that can be used to reset the manipulator back to its current position.
	OrbitBookmark GetCurrentBookmark() const;

	/// Set the manipulators position and orientation back to a stashed state.
	void JumpToBookmark(const OrbitBookmark& inBookmark);

private:
	void UpdateWorldMatrix();

	/// Orbit around pivot.
	void Orbit(Int2 inMouseDelta);

	void Pan(Int2 inMouseDelta);

	/// Move the camera along its forward direction.
	/// Moving the mouse up or left dollies backward whilst moving down and right dollies forward.
	void Dolly(Int2 inMouseDelta);

	void Scroll(int inScrollDelta);
	
	/// Calculate camera's world space position from spherical coordinates and pivot.
	Vector3 CalculatePosition() const;

	float CalculateDollySpeed() const;

	/// Camera's world space matrix.
	Matrix mWorld = Matrix::Identity;

	/// The point around which the camera is orbiting.
	Vector3 mPivot;

	/// Angle of rotation around the Y axis.
	float mPhi = 0.0f;

	/// The angle measured from the XZ plane.
	float mTheta = 0.0f;

	///                 PHI                |            THETA
	/// -----------------------------------|-------------------------------
	///    Phi=Pi/2 ... +Z                 |   +Y ... Theta=Pi/2
	///                  |                 |    |
	/// Phi=Pi ... -X ---|--- +X ... Phi=0 | ---|--- XZ plane ... Theta=0
	///                  |                 |    |
	///   Phi=3Pi/2 ... -Z                 |   -Y ... Theta=-Pi/2

	/// Distance from camera's position to the pivot.
	float mDistance = 5.0f;

	const Vector2 cOrbitSpeed = Vector2(0.01f);
	const float cDollySpeed = 0.005f;
};
