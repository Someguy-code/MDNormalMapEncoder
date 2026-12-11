module;
#include <windows.h>

#include "imgui.h"
#include "backends/imgui_impl_win32.h"

#include "UI/ImGUIExternal.h"

export module UI;

import :UIEngine;
import GraphicsClass;

export class UI
{
	UIEngine<UI> m_oUIEngine;
public:
	UI(int _iWindowPositionX, int _iWindowPositionY, unsigned int _uWindowWidth, unsigned int _uWindowHeight) :
		m_oUIEngine(this, _iWindowPositionX, _iWindowPositionY, _uWindowWidth, _uWindowHeight)
	{
		// Make process DPI aware and obtain main monitor scale
		ImGui_ImplWin32_EnableDpiAwareness();

        // Setup Dear ImGui context
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO(); (void)io;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls

        // Setup Dear ImGui style
        ImGuiStyle& style = ImGui::GetStyle();
        ImGui::StyleColorsDark();
        //ImGui::StyleColorsLight();
        //style.FontSizeBase = 16.0f;           // Default to 13.0f when unspecified, which allows crisp legacy font for non-4K screens.
        style.FrameRounding = 3.0f;
        style.GrabRounding = 3.0f;

        // Setup scaling
        //style.ScaleAllSizes(main_scale);        // Bake a fixed style scale. (until we have a solution for dynamic style scaling, changing this requires resetting Style + calling this again)
        //style.FontScaleDpi = main_scale;        // Set initial font scale. (in docking branch: using io.ConfigDpiScaleFonts=true automatically overrides this for every window depending on the current monitor)

        // Setup Platform/Renderer backends
        ImGui_ImplWin32_Init(m_oUIEngine.GetWindow().GetWindowHandle());
        IRenderer* pRenderer = m_oUIEngine.GetGraphicsClass()->GetRenderer();
        pRenderer->InitializeImGui();
	}

    ~UI()
	{
        IRenderer* pRenderer = m_oUIEngine.GetGraphicsClass()->GetRenderer();
		pRenderer->ShutdownImGui();
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
	}

	int Execute()
	{
        while (true)
        {
            {
                bool bSkipFrame = false;
                if (std::optional<int> iResult = m_oUIEngine.StartFrame(bSkipFrame); iResult == 0)
                    return *iResult;
                else if (bSkipFrame)
                    continue;
            }

            IRenderer* pRenderer = m_oUIEngine.GetGraphicsClass()->GetRenderer();
            // Start the Dear ImGui frame
            pRenderer->BeginFrameImGui();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();

            ImGui::Begin("WIP");
            ImGui::Text("Interactive mode not yet implemented");
            if (ImGui::Button("Close"))
				return 0;
            ImGui::End();

            // Rendering
            ImGui::Render();
            constexpr std::array<float, 4> oClearColor = {};
            pRenderer->SetMainRenderTarget();
            pRenderer->ClearMainRenderTarget(oClearColor);
            pRenderer->RenderDrawDataImGui(ImGui::GetDrawData());

            m_oUIEngine.EndFrame();
        }
		return 0;
	}

    LRESULT ProcessWindowMessages(HWND _oWindowHandle, UINT _uMessage, WPARAM _wPARAM, LPARAM _lPARAM)
    {
        return ImGui_ImplWin32_WndProcHandler(_oWindowHandle, _uMessage, _wPARAM, _lPARAM);
    }
};