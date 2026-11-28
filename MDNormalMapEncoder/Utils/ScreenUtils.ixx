module;
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

export module ScreenUtils;

import std;
import DebugUtils;

export struct ScreenUtils
{
	static POINT GetScreenSize()
	{
		return {
            GetSystemMetrics(SM_CXSCREEN),
            GetSystemMetrics(SM_CYSCREEN)
		};
	}

    static POINT GetCenteredWindowPosition(unsigned int _uWindowWidth, unsigned int _uWindowHeight)
	{
		const POINT oScreenSize = GetScreenSize();
		return {
            (oScreenSize.x - static_cast<LONG>(_uWindowWidth)) / 2,
            (oScreenSize.y - static_cast<LONG>(_uWindowHeight)) / 2
		};
	}

	static DISPLAYCONFIG_PATH_TARGET_INFO GetTargetInfoFoRect(const RECT& _oRect)
	{
		auto [oPaths, oModes] = GetActiveDisplayInfo();

        LONG uMaxPathScore = 0;
        size_t uClosesetPathIndex = 0;
        size_t uPathIndex = 0;
        for (; uPathIndex < oPaths.size(); ++uPathIndex)
        {
            const DISPLAYCONFIG_SOURCE_MODE& oSourceDisplayModeInfo = oModes[oPaths[uPathIndex].sourceInfo.sourceModeInfoIdx].sourceMode;
            const LONG uPathScore =
                std::max(0L, static_cast<LONG>(oSourceDisplayModeInfo.width) - std::max(0L, _oRect.left - oSourceDisplayModeInfo.position.x)) +
                std::max(0L, static_cast<LONG>(oSourceDisplayModeInfo.height) - std::max(0L, _oRect.top - oSourceDisplayModeInfo.position.y));
            if (uMaxPathScore < uPathScore)
            {
                uClosesetPathIndex = uPathIndex;
                uMaxPathScore = uPathScore;
            }
        }
        return oPaths[uClosesetPathIndex].targetInfo;
	}

private:
    static std::tuple<std::vector< DISPLAYCONFIG_PATH_INFO>, std::vector< DISPLAYCONFIG_MODE_INFO>> GetActiveDisplayInfo()
    {
        std::vector<DISPLAYCONFIG_PATH_INFO> oPaths;
        std::vector<DISPLAYCONFIG_MODE_INFO> oModes;
        const UINT32 uFlags = QDC_ONLY_ACTIVE_PATHS | QDC_VIRTUAL_MODE_AWARE;
        LONG uResult = ERROR_SUCCESS;

        do
        {
            // Determine how many path and mode structures to allocate
            UINT32 uPathCount, uModeCount;
            uResult = GetDisplayConfigBufferSizes(uFlags, &uPathCount, &uModeCount);

            if (uResult != ERROR_SUCCESS)
                throw std::runtime_error(std::format("GetDisplayConfigBufferSizes error: {}", DebugUtils::GetHResultErrorMessage(HRESULT_FROM_WIN32(uResult))));

            // Allocate the path and mode arrays
            oPaths.resize(uPathCount);
            oModes.resize(uModeCount);

            // Get all active paths and their modes
            uResult = QueryDisplayConfig(uFlags, &uPathCount, oPaths.data(), &uModeCount, oModes.data(), nullptr);

            // The function may have returned fewer paths/modes than estimated
            oPaths.resize(uPathCount);
            oModes.resize(uModeCount);

            // It's possible that between the call to GetDisplayConfigBufferSizes and QueryDisplayConfig
            // that the display state changed, so loop on the case of ERROR_INSUFFICIENT_BUFFER.
        } while (uResult == ERROR_INSUFFICIENT_BUFFER);

        if (uResult != ERROR_SUCCESS)
            throw std::runtime_error(std::format("QueryDisplayConfig error: {}", DebugUtils::GetHResultErrorMessage(HRESULT_FROM_WIN32(uResult))));

        return { oPaths , oModes };
    }
};