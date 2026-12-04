# The mochizuki runtime's C ABI, vendored

`LmxxfNrApi.h` and `MochizukiNrControls.h`, copied unmodified from the OptiScaler AMD NR fork
(<https://github.com/MatheusFerreiraS/neural-amd-opti>, commit `9ece2b51a`, OptiScaler 0.7.1-opennr: the ABI of
the runtime synced to mochizuki v0.1.0-hotfix, with CC_SMALL_FP8_OPTIMIZED, Style Grade Acceleration, Passes (fast)
Interleaved and the RX 7000 and RX 6000 networks):
`OptiScaler/dlssnr/backend/lmxxf_runtime/LmxxfNrApi.h` and
`OptiScaler/dlssnr/backend/mochizuki_runtime/MochizukiNrControls.h`.

They describe `MochizukiNrRuntime.dll`, which runs mochizuki0323's Vulkan port of the network
(<https://github.com/mochizuki0323/DLSSNR-AMD>, MIT). The add-on loads that DLL at run time and
links nothing from it.
