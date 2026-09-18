#include "Pch.h"
#include "OrbitManipulator.h"
#include <imgui.h>

OrbitManipulator::OrbitManipulator(const OrbitSettings& inSettings)
{
	mWorld.Translation(inSettings.Position);
	mPivot = inSettings.TargetPosition;
	mDistance = Vector3::Distance(inSettings.Position, mPivot);

	// Math::CartesianToSpherical()

	Vector3 pivot_to_pos = inSettings.Position - mPivot;
	Vector3 pos = Vector3(pivot_to_pos.x / mDistance, pivot_to_pos.z / mDistance, pivot_to_pos.z / mDistance);
	mPhi = atan2f(pos.x, pos.z);
	mTheta = asinf(pos.y);

	mOrbitSpeed = inSettings.OrbitSpeed;
}

void OrbitManipulator::UpdateOrientation()
{
	mWorld = Matrix::CreateFromQuaternion(Quaternion::CreateFromYawPitchRoll(mPhi, mTheta, 0.0f));
	mPosition = mPivot - mWorld.Backward() * mDistance;
	mWorld.Translation(mPosition);
}

void OrbitManipulator::MakeCameraLookAt(Camera* inCamera)
{
	inCamera->SetWorldMatrix(mWorld);
}

bool OrbitManipulator::Update(const Keyboard& inKeyboard, const Mouse& inMouse, float inDeltaTime)
{
	if (!inKeyboard.IsKeyDown(EKey::Alt))
		return false;

	Scroll(inMouse.GetWheelDelta());

	// TODO: Scrolling
	// Scrolling up moves forward
	// Scrolling down moves backward

	Int2 mouse_delta = inMouse.GetMouseDelta();

	if (inMouse.IsButtonDown(EMouseButton::Left))
	{
		if (!mOrbiting)
			EnterOrbiting();

		Orbit(mouse_delta);
	}
	else if (inMouse.IsButtonDown(EMouseButton::Middle))
	{
		Pan(mouse_delta);
	}
	else if (inMouse.IsButtonDown(EMouseButton::Right))
	{
		Dolly(mouse_delta);
	}

	// If only we had some OnMouseButtonBegin or whatever
	if (mOrbiting && !inMouse.IsButtonDown(EMouseButton::Left))
		StopOrbiting();

	return true;
}

void OrbitManipulator::Orbit(Int2 inMouseDelta)
{
	mPhi += mPhiDirection * inMouseDelta.x * mOrbitSpeed.x;
	mTheta += inMouseDelta.y * mOrbitSpeed.y;

	UpdateOrientation();
}

void OrbitManipulator::Pan(Int2 inMouseDelta)
{
	const float PanSpeed = 0.001f;
	mPivot -= mWorld.Right() * inMouseDelta.x * mDistance * PanSpeed;
	mPivot += mWorld.Up() * inMouseDelta.y * mDistance * PanSpeed;

	UpdateOrientation();
}

void OrbitManipulator::Dolly(Int2 inMouseDelta)
{
	mDistance -= inMouseDelta.x * mZoomSpeed;
	mDistance -= inMouseDelta.y * mZoomSpeed;
	if (mDistance < 1.0f)
	{
		mDistance = 1.0f;
	}

	UpdateOrientation();
}

void OrbitManipulator::Scroll(float inScrollDelta)
{
	Dolly(Int2(inScrollDelta * 25.0f, 0.0f));
}

void OrbitManipulator::EnterOrbiting()
{
	mPhiDirection = mWorld.Up().y < 0.0f ? -1.0f : 1.0f;
	mOrbiting = true;
}

void OrbitManipulator::StopOrbiting()
{
	mOrbiting = false;
}

OrbitBookmark OrbitManipulator::GetCurrentBookmark() const
{
	OrbitBookmark bookmark;
	return bookmark;
}

void OrbitManipulator::JumpToBookmark(const OrbitBookmark& inBookmark)
{
}

static void PrintVec3(const char* inMessage, const Vector3& inV)
{
	ImGui::Text("%s: %.2f, %.2f, %.2f", inMessage, inV.x, inV.y, inV.z);
}

void OrbitManipulator::DrawUI()
{
	ImGui::Begin("Orbit");

	Vector3 position = mWorld.Translation();
	PrintVec3("Position", position);

	Vector3 pos = Math::SphericalToCartesian(mPhi, mTheta);
	PrintVec3("Spherical Position", pos);

	PrintVec3("Pivot", mPivot);
	ImGui::Text("Phi: %.2f, Theta: %.2f", mPhi, mTheta);

	ImGui::Text("Phi Direction: %.1f", mPhiDirection);

	ImGui::End();
}