#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN             // Exclude rarely-used stuff from Windows headers.
#endif

#include <windows.h>

#undef min
#undef max

#include "d3d12.h"
#include "d3dx12/d3dx12.h"
#include <dxgi1_6.h>
#include <wrl.h>

using Microsoft::WRL::ComPtr;

using ID3D12DeviceX = ID3D12Device11;
using ID3D12GraphicsCommandListX = ID3D12GraphicsCommandList7;
using ID3D12ResourceX = ID3D12Resource2;

using IDXGIFactoryX = IDXGIFactory6;
using IDXGISwapChainX = IDXGISwapChain3;

#include "Nectarine/Core/Core.h"
#include "Nectarine/Core/Logger.h"
#include "Nectarine/Core/StringTools.h"
#include "Nectarine/Core/IssueReporting.h"
#include "Nectarine/Core/Reference.h"
#include "Nectarine/Core/Span.h"
#include "Nectarine/Core/EntryPoint.h"
#include "Nectarine/Math/MathHelper.h"
#include "Nectarine/Math/MathTypes.h"
