#pragma once

#include <bitset>

enum class EKey
{
	A, B, C, D,	E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
	Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
	Space,
	Comma,
	Period,
	Escape,
	Shift,
	Control,
	Alt,
	Left, Right, Up, Down,
	NumKeys
};

/// Keyboard interface class which keeps track on the status of all keys and their state.
class Keyboard
{
public:
	/// Called at the end of every frame by application to reset keyboard state.
	void Reset();


	/// Update a particular key as being held down or released. Called by the input handler.
	/// @param inKeyCode Key code to update.
	/// @param inIsDown True if key should be pressed, false if it should be released.
	void UpdateKey(uint32_t inKeyCode, bool inIsDown);

	
	/// Checks if a key is held down or not.
	/// @param inKey Key code to check.
	bool IsKeyDown(EKey inKey) const;

	/// Checks if a key was pressed this frame or not.
	/// @param inKey Key code to check.
	bool IsKeyPressed(EKey inKey) const;

private:
	/// Helper function to convert EKey enum to Windows virtual key codes.
	uint32_t FromKey(EKey inKey) const;

	std::bitset<256> mPersistentKeyStates = {}; ///< Key states that only change by a call to UpdateMouseButton().
	std::bitset<256> mCurrentKeyStates = {};    ///< Key states for the current frame. These are reset with each frame.
};