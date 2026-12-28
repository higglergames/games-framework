#pragma once

// The standard library and Windows headers the framework uses. CMake compiles them once and includes this file
// at the top of every source file, so no source file includes them itself, as in the modules. A file that needs
// another one gets it by adding it here.

#include <algorithm>
#include <any>
#include <array>
#include <atomic>
#include <bit>
#include <cassert>
#include <charconv>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <future>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <numbers>
#include <numeric>
#include <optional>
#include <print>
#include <random>
#include <ranges>
#include <set>
#include <span>
#include <stdexcept>
#include <stop_token>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

// Windows itself, then the parts of it the audio device uses: WASAPI, the audio thread's priority and COM
// pointers. UNICODE, WIN32_LEAN_AND_MEAN and NOMINMAX come from the build.
#include <windows.h>

#include <audioclient.h>
#include <avrt.h>
#include <mmdeviceapi.h>
#include <mmreg.h>
#include <wrl/client.h>

// The C runtime's file descriptors, which main uses to send the output of a build without a console to its log.
#include <io.h>

// The user's folders, such as %LOCALAPPDATA%, where main keeps the settings, caches and log.
#include <shlobj.h>