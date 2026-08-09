#pragma once

void FatalError [[noreturn]] (const char* inFMT, ...);

void FatalErrorIfFailed(HRESULT inHResult);