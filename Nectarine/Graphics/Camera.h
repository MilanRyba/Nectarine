#pragma once

#include "Nectarine/Math/MathHelper.h"
#include "Nectarine/Core/Keyboard.h"
#include "Nectarine/Core/Mouse.h"

class Camera;

struct Bookmark
{
	float Pitch;
	float Yaw;
	Vector3 Position;
};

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

	void Update(const Keyboard& inKeyboard, const Mouse& inMouse, float inDeltaTime);

	void MakeCameraLookAt(Camera* inCamera);

	void DrawUI();

	Bookmark GetCurrentBookmark() const;
	void JumpToBookmark(const Bookmark& inBookmark);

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

class Camera
{
public:
	enum class EProjection : uint8_t
	{
		Perspective,
		Orthographic
	};

	enum class EFov : uint8_t
	{
		Vertical,
		Horizontal
	};

	/// A 35mm camera has a 36x24mm wide frame size.
	static constexpr const float cSensorSize = 24.0f;

	/// Return the projection matrix from the focal length.
	/// @param inFocalLengthInMillimeters Lens's focal length in millimeters. Focal length > 0.
	/// @param inAspect                   Aspect ratio (width / height). Aspect > 0.
	/// @param inNear                     Distance in world units from the camera to the near plane. Near > 0.
	/// @param inFar                      Distance in world units from the camera to the far plane. Far > Near.
	static Matrix Projection(float inFocalLengthInMillimeters, float inAspect, float inNear, float inFar);

	/// Return the projection matrix from the field of view.
	/// @param inDirection                Direction of the field of view parameter.
	/// @param inFovInDegress             Field of view in degrees. 0 < fov < 180.
	/// @param inAspect                   Aspect ratio (width / height). Aspect > 0.
	/// @param inNear                     Distance in world units from the camera to the near plane. Near > 0.
	/// @param inFar                      Distance in world units from the camera to the far plane. Far > Near.
	static Matrix Projection(EFov inDirection, float inFovInDegress, float inAspect, float inNear, float inFar);

#pragma region Setters

	/// Set the projection matrix from the focal length.
	/// @param inFocalLengthInMillimeters Lens's focal length in millimeters. Focal length > 0.
	/// @param inAspect                   Aspect ratio (width / height). Aspect > 0.
	/// @param inNear                     Distance in world units from the camera to the near plane. Near > 0.
	/// @param inFar                      Distance in world units from the camera to the far plane. Far > Near.
	void SetLensProjection(float inFocalLengthInMillimeters, float inAspect, float inNear, float inFar);

	/// Set the projection matrix from the field of view.
	/// @param inFovInDegress             Field of view in degrees. 0 < fov < 180.
	/// @param inAspect                   Aspect ratio (width / height). Aspect > 0.
	/// @param inNear                     Distance in world units from the camera to the near plane. Near > 0.
	/// @param inFar                      Distance in world units from the camera to the far plane. Far > Near.
	/// @param inDirection                Direction of the field of view parameter. Defaults to Vertical.
	void SetProjection(float inFovInDegress, float inAspect, float inNear, float inFar, EFov inDirection = EFov::Vertical);

	/// Set field of view and recalculate projection matrix.
	/// @param inFovInDegrees             Field of view in degrees. 0 < fov < 180.
	void SetFieldOfView(float inFovInDegrees);

	/// Set focal length and recalculate projection matrix.
	/// @param inFocalLengthInMillimeters Lens's focal length in millimeters. Focal length > 0.
	void SetFocalLength(float inFocalLengthInMillimeters);

	void SetFovDirection(EFov inDirection);
	void SetAspect(float inAspect);

	/// Set the frustum's near plane and recalculate projection matrix.
	/// @param inNear                     Distance in world units from the camera to the near plane. Near > 0.
	void SetNear(float inNear);

	/// Set the frustum's far plane and recalculate projection matrix.
	/// @param inFar                      Distance in world units from the camera to the far plane. Far > Near.
	void SetFar(float inFar);

	void LookAt(Vector3 inPosition, Vector3 inTarget, Vector3 inGlobalUp = Vector3::Up);
	void LookTo(Vector3 inPosition, Vector3 inDirection, Vector3 inGlobalUp = Vector3::Up);

	void SetWorldMatrix(const Matrix& inMatrix);

#pragma endregion

#pragma region Getters

	const Matrix&        GetWorldMatrix() const { return mWorld; }
	const Matrix&        GetViewMatrix() const { return mView; }
	const Matrix&        GetProjectionMatrix() const { return mProjection; }
	const Matrix&        GetViewProjectionMatrix() const { return mView * mProjection; }

	/// Return the camera's position in world space.
	Vector3              GetPosition() const { return mWorld.Translation(); }

	/// Functions to access the current right, left... vectors of the camera, based on it's orientation
	Vector3              GetRightVector() const { return mWorld.Right(); }
	Vector3              GetLeftVector() const { return mWorld.Left(); }
	Vector3              GetUpVector() const { return mWorld.Up(); }
	Vector3              GetDownVector() const { return mWorld.Down(); }
	Vector3              GetForwardVector() const { return mWorld.Backward(); }
	Vector3              GetBackwardVector() const { return mWorld.Forward(); }

	/// Return the frustum's near plane.
	float                GetNear() const { return mNear; }

	/// Return the frustum's far plane.
	float                GetFar() const { return mFar; }

#pragma endregion

	void DrawUI();

private:
#pragma region CalculateMethods

	void RecalculateProjection();
	void RecalculateLensProjection();

	/// Calculate the camera's field of view in radians.
	float CalculateFieldOfViewInRadians(EFov inDirection) const;

	/// Calculate the camera's field of view in degrees.
	float CalculateFieldOfViewInDegrees(EFov inDirection) const;

	/// Calculate the focal length in millimeters [mm] for a 35mm camera.
	float CalculateFocalLength() const;

#pragma endregion

	Matrix mWorld = Matrix::Identity;                  ///< Transformation of the camera (and inverse of the view matrix)
	Matrix mView = Matrix::Identity;
	Matrix mProjection = Matrix::Identity;

	float mNear = 0.0f;
	float mFar = 0.0f;

	EProjection mCurrentProjection = EProjection::Perspective;
	EFov mCurrentFovDirection = EFov::Vertical;
	float mFovInDegrees;
	float mFocalLengthInMillimeters;
	float mAspect;
};
