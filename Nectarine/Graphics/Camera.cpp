#include "Pch.h"
#include "Camera.h"

#include "imgui.h"

Matrix Camera::Projection(float inFocalLengthInMillimeters, float inAspect, float inNear, float inFar)
{
	const float height = (0.5f * inNear) * (cSensorSize / inFocalLengthInMillimeters);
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

	mCurrentProjection = EProjection::Perspective;
	mFocalLengthInMillimeters = inFocalLengthInMillimeters;
	mAspect = inAspect;
	mNear = inNear;
	mFar = inFar;

	RecalculateLensProjection();
}

void Camera::SetProjection(float inFovInDegress, float inAspect, float inNear, float inFar, EFov inDirection)
{
	NCR_ASSERT(inNear > 0.0f && inFar > inNear);

	mCurrentProjection = EProjection::Perspective;
	mFovInDegrees = inFovInDegress;
	mAspect = inAspect;
	mCurrentFovDirection = inDirection;
	mNear = inNear;
	mFar = inFar;

	RecalculateProjection();
}

void Camera::SetFieldOfView(float inFovInDegrees)
{
	mFovInDegrees = inFovInDegrees;
	RecalculateProjection();
}

void Camera::SetFocalLength(float inFocalLengthInMillimeters)
{
	mFocalLengthInMillimeters = inFocalLengthInMillimeters;
	RecalculateLensProjection();
}

void Camera::SetFovDirection(EFov inDirection)
{
	mCurrentFovDirection = inDirection;
	RecalculateProjection();
}

void Camera::SetAspect(float inAspect)
{
	mAspect = inAspect;
	RecalculateProjection();
}

void Camera::SetNear(float inNear)
{
	mNear = inNear;
	RecalculateProjection();
}

void Camera::SetFar(float inFar)
{
	mFar = inFar;
	RecalculateProjection();
}

void Camera::LookAt(Vector3 inPosition, Vector3 inTarget, Vector3 inGlobalUp)
{
	mView = Math::CreateLookAtMatrix(inPosition, inTarget, inGlobalUp);
	mWorld = Math::InverseRigidTransform(mView);
}

void Camera::LookTo(Vector3 inPosition, Vector3 inDirection, Vector3 inGlobalUp)
{
	mView = Math::CreateLookToMatrix(inPosition, inDirection, inGlobalUp);
	mWorld = Math::InverseRigidTransform(mView);
}

void Camera::SetWorldMatrix(const Matrix& inMatrix)
{
	mWorld = inMatrix;
	mView = Math::InverseRigidTransform(mWorld);
}

void Camera::RecalculateProjection()
{
	mProjection = Projection(mCurrentFovDirection, mFovInDegrees, mAspect, mNear, mFar);
	mFocalLengthInMillimeters = CalculateFocalLength();
}

void Camera::RecalculateLensProjection()
{
	mProjection = Projection(mFocalLengthInMillimeters, mAspect, mNear, mFar);
	mFovInDegrees = CalculateFieldOfViewInDegrees(mCurrentFovDirection);
}

// Helper to display a little (?) mark which shows a tooltip when hovered.
// In your own code you may want to display an actual icon if you are using a merged icon fonts (see docs/FONTS.md)
static void HelpMarker(const char* desc)
{
	ImGui::TextDisabled("(?)");
	if (ImGui::BeginItemTooltip())
	{
		ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
		ImGui::TextUnformatted(desc);
		ImGui::PopTextWrapPos();
		ImGui::EndTooltip();
	}
}

void Camera::DrawUI()
{
	ImGui::Begin("Camera");

	bool dirty = false;
	bool dirty_lens = false;

	dirty |= ImGui::SliderFloat("Near", &mNear, 0.01f, 1.0f);
	dirty |= ImGui::SliderFloat("Far", &mFar, 10.0f, 1000.0f);

	dirty |= ImGui::SliderFloat("Field Of View [deg]", &mFovInDegrees, 7.5f, 90.0f);

	int fov_direction = (int)mCurrentFovDirection;
	dirty |= ImGui::RadioButton("Vertical", &fov_direction, 0); ImGui::SameLine();
	dirty |= ImGui::RadioButton("Horizontal", &fov_direction, 1);
	mCurrentFovDirection = (EFov)fov_direction;

	dirty_lens |= ImGui::SliderFloat("Focal Length [mm]", &mFocalLengthInMillimeters, 18.0f, 180.0f);
	ImGui::SameLine(); HelpMarker("Focal length in millimeters [mm] for a 35mm camera.");

	if (dirty)
		RecalculateProjection();

	if (dirty_lens)
		RecalculateLensProjection();

	ImGui::Separator();

	Vector3 pos = GetPosition();
	ImGui::Text("Position: %.2f, %.2f, %.2f", pos.x, pos.y, pos.z);

	ImGui::End();
}

float Camera::CalculateFieldOfViewInRadians(EFov inDirection) const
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

float Camera::CalculateFieldOfViewInDegrees(EFov inDirection) const
{
	return DirectX::XMConvertToDegrees(CalculateFieldOfViewInRadians(inDirection));
}

float Camera::CalculateFocalLength() const
{
	const float TwoNearDivHeight = mProjection.m[1][1];
	return TwoNearDivHeight * 0.5f * cSensorSize;
}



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

	if (inKeyboard.IsKeyDown(EKey::Shift))
		world_direction *= 5.0;
	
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

void FreeFlightManipulator::DrawUI()
{
	ImGui::Begin("Camera");

	ImGui::Text("Position: %.2f, %.2f, %.2f", mPosition.x, mPosition.y, mPosition.z);
	ImGui::Text("Forward: %.2f, %.2f, %.2f", mWorld.Backward().x, mWorld.Backward().y, mWorld.Backward().z);

	ImGui::Text("Move Speed: %.3f (Max. %.1f)", mMoveSpeed, mMaxSpeed);
	ImGui::Text("Speed Step: %.1f (Max. %.1f)", mScrollWheel, mSpeedSteps / 2.0f);

	ImGui::ProgressBar((mScrollPositionNormalized + 1.0f) / 2.0f);

	static Bookmark bookmark;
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

Bookmark FreeFlightManipulator::GetCurrentBookmark() const
{
	Bookmark bookmark;
	bookmark.Pitch = mPitch;
	bookmark.Yaw = mYaw;
	bookmark.Position = mPosition;
	return bookmark;
}

void FreeFlightManipulator::JumpToBookmark(const Bookmark& inBookmark)
{
	mPitch = inBookmark.Pitch;
	mYaw = inBookmark.Yaw;
	UpdateOrientation();

	mPosition = inBookmark.Position;
	mWorld.Translation(mPosition);
}
