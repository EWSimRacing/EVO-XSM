# Assetto Corsa EVO telemetry with C++ and the EVO-XSM C API

[SDK overview](../README.md) · [C header](../include/evo_xsm.h) · [Complete C++ example](../examples/cpp/main.cpp)

Use a Windows x64 target. Add `include` to the header search path, link `lib/EVO-XSM.lib` and deploy `bin/EVO-XSM.dll` beside your executable. The import library is needed at build time. The DLL is needed at run time.

## Compile the supplied reader

Start an **x64 Native Tools Command Prompt for Visual Studio** in the [extracted SDK folder](getting-started.md). These commands build a second example named `read_evo.exe` beside the DLL.

```bat
cl /nologo /EHsc /std:c++20 /utf-8 /DXSM_VERSION=\"0.1.1\" /Iinclude examples\cpp\main.cpp lib\EVO-XSM.lib /Fe:bin\read_evo.exe
bin\read_evo.exe --version
bin\read_evo.exe examples\instant-race.txt
```

The version check should report `EVO-XSM 0.1.1 ABI 1`. The example uses `XSM_VERSION` for its version label. The DLL supplies the ABI and the JSON field `sdk_version`. The second run prints UTF-8 JSON for two cars. The same example is already compiled as `bin\xsm_example.exe` if you only want to inspect the result.

## Read one snapshot in your application

After a successful live poll or manual feed, call this helper on the thread that owns the reader.

```cpp
#include "evo_xsm.h"
#include <stdexcept>
#include <string>
#include <vector>

std::string snapshot(xsm_reader* reader) {
    size_t size = 0;
    if (xsm_snapshot_json(reader, nullptr, 0, &size) != XSM_BUFFER || !size)
        throw std::runtime_error("Cannot size the EVO snapshot");
    std::vector<char> bytes(size);
    if (xsm_snapshot_json(reader, bytes.data(), bytes.size(), &size) != XSM_OK)
        throw std::runtime_error("Cannot read the EVO snapshot");
    return std::string(bytes.data(), size - 1);
}
```

The size includes the trailing NUL. Keep the reader unchanged between calls.

For a live app, check `xsm_abi_version() == 1` and create a non-null handle with `xsm_create(XSM_LIVE, nullptr)`. Call `xsm_poll` roughly every 50 ms. Skip `XSM_WAITING`, read on `XSM_OK` and copy `xsm_last_error` immediately on a negative status. Release the handle with `xsm_destroy`. See the [API guide](api.md) for manual input and return codes.
