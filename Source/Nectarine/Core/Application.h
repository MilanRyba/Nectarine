#pragma once

#include "Nectarine/RHI/Device.h"
#include "Window.h"
#include "Keyboard.h"
#include "Mouse.h"

/// Main application class from which client applications are derived
class Application
{
public:
	Application();
	~Application();

	/// Main application loop
	void Run();

	// TODO: Not sure if I should keep these parameters. Deal with once we use delegates
	void OnWindowResized(uint32_t inWidth, uint32_t inHeight);

	Ref<Device> mDevice;
	Keyboard mKeyboard; ///< Used to poll keyboard events
	Mouse mMouse;       ///< Used to poll mouse events

protected:
	/// Function for derived application to initialize it's state and resources
	virtual void Initialize() = 0;

	/// Function for derived application to free and destroy it's resources
	virtual void Shutdown() = 0;

	/// Called every frame. Update application state here
	virtual void Update() = 0;

	/// Called every frame after Update(). Put rendering code in here
	virtual void Render() = 0;

	/// Called after window size changes
	virtual void AfterResize() = 0;

	Window mWindow; ///< Main window to which is being rendered to

private:
	/// Initialize application's systems
	void Initialize_Internal();

	/// Shutdown application's systems
	void Shutdown_Internal();

	/// Update application's state
	void Update_Internal();

	/// Handle rendering of the frame
	void Render_Internal();

	/// Run after window resizes
	void AfterResize_Internal();
};