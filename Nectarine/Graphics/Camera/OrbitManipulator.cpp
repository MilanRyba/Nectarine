#include "Pch.h"
#include "OrbitManipulator.h"
#include <imgui.h>

OrbitManipulator::OrbitManipulator(const OrbitSettings& inSettings)
{
	mWorld.Translation(inSettings.Position);
	mPivot = inSettings.TargetPosition;
	mDistance = Vector3::Distance(inSettings.Position, mPivot);

	Vector3 normalized_position;
	inSettings.Position.Normalize(normalized_position);
	Vector2 phi_theta = Math::CartesianToSpherical(normalized_position);
	mPhi = phi_theta.x;
	mTheta = phi_theta.y;

	mOrbitSpeed = inSettings.OrbitSpeed;

	UpdateWorldMatrix();
}

void OrbitManipulator::UpdateWorldMatrix()
{
	mWorld = Math::CreateWorldLookAtMatrix(CalculatePosition(), mPivot, Vector3::Up);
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

	Int2 mouse_delta = inMouse.GetMouseDelta();

	if (inMouse.IsButtonDown(EMouseButton::Left))
	{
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

	return true;
}

void OrbitManipulator::Orbit(Int2 inMouseDelta)
{
	const float MaxTheta = Math::PiDiv2 - 0.001f;

	mPhi -= inMouseDelta.x * mOrbitSpeed.x;
	mTheta = Math::Clamp(mTheta + inMouseDelta.y * mOrbitSpeed.y, -MaxTheta, MaxTheta);

	UpdateWorldMatrix();
}

void OrbitManipulator::Pan(Int2 inMouseDelta)
{
	const float PanSpeed = 0.001f;
	mPivot -= mWorld.Right() * inMouseDelta.x * mDistance * PanSpeed;
	mPivot += mWorld.Up() * inMouseDelta.y * mDistance * PanSpeed;

	UpdateWorldMatrix();
}

void OrbitManipulator::Dolly(Int2 inMouseDelta)
{
	mDistance -= inMouseDelta.x * mZoomSpeed;
	mDistance -= inMouseDelta.y * mZoomSpeed;
	if (mDistance < 1.0f)
	{
		mDistance = 1.0f;
	}

	UpdateWorldMatrix();
}

void OrbitManipulator::Scroll(float inScrollDelta)
{
	Dolly(Int2(inScrollDelta * 25.0f, 0.0f));
}

Vector3 OrbitManipulator::CalculatePosition() const
{
	return mPivot + mDistance * Math::SphericalToCartesian(mPhi, mTheta);
}

OrbitBookmark OrbitManipulator::GetCurrentBookmark() const
{
	OrbitBookmark bookmark;
	bookmark.Phi = mPhi;
	bookmark.Theta = mTheta;
	bookmark.Distance = mDistance;
	bookmark.Pivot = mPivot;
	return bookmark;
}

void OrbitManipulator::JumpToBookmark(const OrbitBookmark& inBookmark)
{
	mPhi = inBookmark.Phi;
	mTheta = inBookmark.Theta;
	mDistance = inBookmark.Distance;
	mPivot = inBookmark.Pivot;

	UpdateWorldMatrix();
}

static void PrintVec3(const char* inMessage, const Vector3& inV)
{
	ImGui::Text("%s: %.2f, %.2f, %.2f", inMessage, inV.x, inV.y, inV.z);
}

void OrbitManipulator::DrawUI()
{
	ImGui::Begin("Orbit");

	PrintVec3("Position", mWorld.Translation());
	PrintVec3("Right", mWorld.Right());
	PrintVec3("Up", mWorld.Up());
	PrintVec3("Forward", mWorld.Backward());

	PrintVec3("Spherical Position", Math::SphericalToCartesian(mPhi, mTheta));
	PrintVec3("Spherical Position (Mod)", CalculatePosition());

	PrintVec3("Pivot", mPivot);
	ImGui::Text("Phi: %.2f", mPhi);
	ImGui::Text("Theta: %.2f", mTheta);
	ImGui::Text("Distance: %.2f", mDistance);

	static OrbitBookmark bookmark;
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
