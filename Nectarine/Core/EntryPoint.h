#pragma once

#define ENTRY_POINT(AppName)                  \
                                              \
int32_t APIENTRY WinMain(                     \
	[[maybe_unused]] HINSTANCE hInstance,     \
	[[maybe_unused]] HINSTANCE hPrevInstance, \
	[[maybe_unused]] char* lpCmdLine,         \
	[[maybe_unused]] int32_t nCmdShow)        \
{                                             \
	AppName app;                              \
	app.Run();                                \
	return 0;                                 \
}                                             \
                                              \
int __cdecl main(                             \
	[[maybe_unused]] int inArgC,              \
	[[maybe_unused]]char** inArgV)            \
{                                             \
	AppName app;                              \
	app.Run();                                \
	return 0;                                 \
}
