#pragma once

#include "Nectarine/Math/MathHelper.h"
#include "Nectarine/Core/Keyboard.h"
#include "Nectarine/Core/Mouse.h"

class Camera;

struct ManipulatorSettings
{
	Vector3 Position = Vector3(0, 0, -5);
	Vector3 TargetPosition = Vector3::Zero;
	Vector3 UpVector = Vector3::Up;
	// float ZoomSpeed;

	float StartPitch = 0.0f;
	float StartYaw = 0.0f;
	float MaxSpeed = 10.0f;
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
	void RenderUI();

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
	/// Set the camera's world matrix.
	/// @param inPosition The position of the camera in world space.
	/// @param inTarget The point in world space the camera is looking at.
	/// @param inWorldUp The global up vector. Defaults to (0, 1, 0).
	// void LookAt(const Vector3& inPosition, const Vector3& inTarget, const Vector3& inWorldUp = Vector3::Up);

	/// Set the camera's world matrix.
	/// @param inPosition The position of the camera in world space.
	/// @param inDirection The world space direction the camera is looking in.
	/// @param inWorldUp The global up vector. Defaults to (0, 1, 0).
	// void LookTo(const Vector3& inPosition, const Vector3& inDirection, const Vector3& inWorldUp = Vector3::Up);

	void SetWorldMatrix(const Matrix& inMatrix);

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
	static constexpr const float SENSOR_SIZE = 24.0f;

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

	/// Sets the projection matrix from the focal length.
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

	/// Return the camera's field of view in radians.
	float GetFieldOfViewInRadians(EFov inDirection) const;

	/// Return the camera's field of view in degrees.
	float GetFieldOfViewInDegrees(EFov inDirection) const;

	/// Return the focal length in millimeters [mm] for a 35mm camera.
	float GetFocalLength() const;

private:
	void SetProjection_Internal(const Matrix& inProjection, float inNear, float inFar);

	Matrix mWorld = Matrix::Identity;                  ///< Transformation of the camera (and inverse of the view matrix)
	Matrix mView = Matrix::Identity;
	Matrix mProjection = Matrix::Identity;

	float mNear = 0.0f;
	float mFar = 0.0f;

	EProjection mCurrentProjection = EProjection::Perspective;
	EFov mCurrentFovDirection = EFov::Vertical;
};







/// Base 3D camera class providing common properties like position, orientation and matrices
//class Camera2
//{
//public:
//	/// Initalize the camera
//	/// @param inNearZ Camera's near plane
//	/// @param inFarZ Camera's far plane
//	void Initialize(float inNearZ, float inFarZ);
//
//	/// Getters
//	const Matrix&        GetViewMatrix() const              { return mView; };
//	const Matrix&        GetProjectionMatrix() const        { return mProjection; };
//	const Matrix&        GetViewProjectionMatrix() const    { return mViewProjection; };
//	const Matrix&        GetWorldMatrix() const             { return mWorld; };
//	const Vector3&       GetPosition() const                { return mPosition; };
//	const Quaternion&    GetOrientation() const             { return mOrientation; };
//	float                GetNearClip() const                { return mNearZ; };
//	float                GetFarClip() const                 { return mFarZ; };
//
//	/// Functions to access the current right, left... vectors of the camera, based on it's orientation
//	Vector3              Right() const                      { return mWorld.Right(); }
//	Vector3              Left() const                       { return mWorld.Left(); }
//	Vector3              Up() const                         { return mWorld.Up(); }
//	Vector3              Down() const                       { return mWorld.Down(); }
//	Vector3              Forward() const                    { return mWorld.Backward(); }
//	Vector3              Backward() const                   { return mWorld.Forward(); }
//
//	void                 SetPosition(const Vector3& inPosition);
//	void                 SetOrientation(const Quaternion& inOrientation);
//
//protected:
//	/// When world matrix changes(e.g.camera moved), call this function to recalculate view matrix
//	void                 WorldMatrixChanged();
//
//	/// Derived class implements this based on the projection it uses
//	virtual void         CalculateProjection() = 0;
//
//	Matrix mWorld = Matrix::Identity;                  ///< Transformation of the camera (and inverse of the view matrix)
//	Matrix mView = Matrix::Identity;
//	Matrix mProjection = Matrix::Identity;
//	Matrix mViewProjection = Matrix::Identity;         ///< Premultiplied view and projection matrices
//
//	Vector3 mPosition = Vector3::Zero;                  ///< Position of the camera in world space
//	Quaternion mOrientation = Quaternion::Identity; ///< Orientation of camera store as a quaternion
//
//	float mNearZ = 0.0f; ///< Near plane
//	float mFarZ = 0.0f;  ///< Far plane
//};
//
///// Implements a perspective camera with free flight controls
//class PerspectiveCamera : public Camera2
//{
//public:
//	/// Initialize perspective camera.
//	/// Camera will be at origin looking in the forward direction (0, 0, 1).
//	void Initialize(float inAspect, float inFOV, float inNearZ, float inFarZ);
//
//	/// Update camera based on input from keyboard and mouse
//	void Update(Keyboard& inKeyboard, Mouse& inMouse, float inDelta);
//
//	void SetAspectRatio(float inAspect);
//
//	/// Set field of view in degrees.
//	void SetFieldOfView(float inFOV);
//
//	// Free flight camera
//	void SetPitch(float inPitch);
//	void SetYaw(float inYaw);
//
//	float GetAspectRatio() const { return mAspect; }
//	float GetFieldOfView() const { return mFOV; }
//	// Free flight camera
//	float GetPitch() const { return mPitch; }
//	float GetYaw() const { return mYaw; }
//
//
//	/// Get camera's current state as a bookmark
//	// Bookmark CurrentBookmark() const;
//
//	/// Sets the camera position and orientation to based on a bookmark
//	// void JumpToBookmark(const Bookmark& inBookmark);
//
//private:
//	virtual void CalculateProjection() override;
//
//	float mAspect = 0.0f; ///< Current aspect ratio
//	float mFOV = 0.0f;    ///< Current vertical field of view. Stored in degrees.
//
//	// Free flight camera
//	float mPitch = 0.0f;  ///< Rotation around the X axis
//	float mYaw = 0.0f;    ///< Rotation around the Y axis
//};
