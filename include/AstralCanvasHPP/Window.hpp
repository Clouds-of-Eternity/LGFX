#pragma once
#include "AstralCanvasHPP/InputState.hpp"
#include "lgfx/lgfx.h"
#include "Maths/All.hpp"
#include "Box.hpp"
#include "Linxc.h"
#include "option.hpp"
#include "string.hpp"

struct GLFWwindow;
typedef GLFWwindow WindowImpl;

namespace AstralCanvas
{
	enum WindowMouseState
	{
		WindowMouseState_Default,
		WindowMouseState_Hidden,
		WindowMouseState_Disabled
	};
	struct Window;

	def_delegate(WindowOnTextInputFunction, void, Window *window, u32 characterUnicode);
	def_delegate(WindowOnKeyInteractedFunction, void, Window *window, AstralCanvas::Keys key, i32 action);
	def_delegate(WindowOnDropFunction, void, Window* window, int count, const char** paths);
	def_delegate(WindowCloseFunction, void, Window* window);
	def_delegate(WindowFocusChangedFunction, void, Window* window, i32 isFocused);

	struct Window
	{
		void *customCursorHandle;
		WindowImpl *handle;
		LGFXSwapchain swapchain;
		LGFXCommandBuffer *frameCommandBuffers;
		LGFXCommandBuffer currentCommandBuffer;

		Maths::Point2 resolution;
		Maths::Point2 frameBufferSize;
		Maths::Point2 position;
		InputState windowInputState;
		string windowTitle;
		bool isFullscreen;
		bool isMaximized;
		bool isVSync;
		bool justResized;

		WindowOnTextInputFunction onTextInputFunc;
		WindowOnKeyInteractedFunction onKeyInteractFunc;
        WindowOnDropFunction onDropFunc;
        WindowCloseFunction onCloseFunc;
		WindowFocusChangedFunction onFocusChangedFunc;

		bool isDisposed;

		Window();

		void deinit();
		inline Rect32 AsRectangle()
		{
			return Rect32(0, 0, resolution.X, resolution.Y);
		}
		void SetWindowTitle(string title);
		void SetMaximized(bool value);
		void SetFullscreen(bool value);
		void SetMouseState(WindowMouseState state);
		WindowMouseState GetMouseState();
		void SetWindowIcon(void *iconData, u32 iconWidth, u32 iconHeight);
		void SetCanDragResize(bool canDragResize);
		void SetMouseIcon(void *iconData, u32 iconWidth, u32 iconHeight, i32 originX, i32 originY);
		void CloseWindow();
		bool GetShouldClose();
        void InterceptClose();
		void *GetOSWindowHandle();
		void HideWindow();
		void ShowWindow();
		i32 GetCurrentMonitorFramerate();
		Maths::Vec2 GetCurrentMonitorResolution();
		
		void SetResolution(u32 width, u32 height);
		void SetPosition(float posX, float posY);
		void SetMousePosition(float X, float Y);
		Maths::Vec2 GetOSContentScale();
	};

	Window *CreateNewWindow(IAllocator allocator, const char *name, i32 width, i32 height, bool resizeable, bool maximized, bool fullscreen, void *iconData, u32 iconWidth, u32 iconHeight, LGFXSwapchainPresentationMode presentMode, LGFXColor initialColor);
}