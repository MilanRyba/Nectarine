#pragma once

#include <bitset>

class Window;

enum class EMouseButton
{
	Left = 0,
	Right,
	Middle,
	NumMouseButtons
};

/// Mouse interface class, keeps track of the mouse button state and of the absolute and relative movements of the mouse.
class Mouse
{
public:
	void Initialize(Window* inWindow);

	/// Called at the end of every frame by application to reset mouse state.
	void Reset();


	/// Update a particular mouse button as being held down or released. Called by the input handler.
	/// @param inButton Mouse button code.
	/// @param inIsDown True if mouse button should be pressed, false if it should be released.
	void UpdateMouseButton(uint32_t inButton, bool inIsDown);

	/// Update mouse position. Called by the input handler.
	/// @param inX X coordinate in client area.
	/// @param inY Y coordinate in client area.
	void UpdateMousePosition(int inX, int inY);

	void UpdateMouseWheel(float inMouseWheel);


	/// Checks if a mouse button is held down or not.
	/// @param inButton Mouse button to check.
	bool IsButtonDown(EMouseButton inButton) const;

	/// Checks if a mouse button was pressed this frame or not.
	/// @param inButton Mouse button to check.
	bool IsButtonPressed(EMouseButton inButton) const;

	bool IsCursorCaptured() const { return mIsCaptured; }


	/// Return the mouse position in client coordinates. (0, 0) is the top left corner of the window.
	/// When the cursor is captured, the function returns screen coordinates of window's center pixel.
	Vector2 GetMousePosition() const { return mMousePosition; }

	/// Return the change in mouse position during this frame.
	Vector2 GetMouseDelta() const { return mMouseDelta; }

	float GetWheelDelta() const { return mMouseWheel; }


	/// Hides cursor and anchors it to the center of client area.
	void CaptureCursor();

	void CaptureCursor(const Vector2& inAnchorScreenCoords);

	/// Releases previously captured cursor by showing it and restoring it to its original position.
	void ReleaseCursor();

private:
	/// Helper function to convert EMouseButton enum to Windows virtual key codes.
	uint32_t FromMouseButton(EMouseButton inButton) const;

	Window* mWindow; ///< Pointer to the window class

	std::bitset<16> mPersistentButtonStates = {}; ///< Mouse button states that only change by a call to UpdateMouseButton().
	std::bitset<16> mCurrentButtonStates = {};    ///< Mouse button states for the current frame. These are reset with each frame.

	Vector2 mMousePosition = {}; ///< X and Y client coordinates of the cursor
	Vector2 mMouseDelta = {};    ///< How many pixels did the mouse move in horizontal and vertical directions since last update
	float mMouseWheel = 0.0f;    ///< Mouse wheel delta

	Vector2 mRestorePosition = {}; ///< Screen coordinates of cursor when it was captured
	bool mIsCaptured = false;
};