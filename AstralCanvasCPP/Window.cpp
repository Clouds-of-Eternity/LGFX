#include <stdio.h>
#include "lgfx/lgfx.h"
#include "lgfx/lgfx-glfw.h"
#include "AstralCanvasHPP/Application.hpp"

using namespace Maths;

GLFWmonitor* GetCurrentMonitor(GLFWwindow *window)
{
    i32 nmonitors, i;
    i32 wx, wy, ww, wh;
    i32 mx, my, mw, mh;
    i32 overlap, bestoverlap;
	GLFWmonitor *bestmonitor = NULL;
	GLFWmonitor **monitors;
    const GLFWvidmode *mode;

    bestoverlap = 0;
    bestmonitor = NULL;

    glfwGetWindowPos(window, &wx, &wy);
    glfwGetWindowSize(window, &ww, &wh);
    monitors = glfwGetMonitors(&nmonitors);

    for (i = 0; i < nmonitors; i++) 
	{
        mode = glfwGetVideoMode(monitors[i]);
        glfwGetMonitorPos(monitors[i], &mx, &my);
        mw = mode->width;
        mh = mode->height;

        overlap =
            fmaxl(0, fminl(wx + ww, mx + mw) - fmaxl(wx, mx)) *
            fmaxl(0, fminl(wy + wh, my + mh) - fmaxl(wy, my));

        if (bestoverlap < overlap) {
            bestoverlap = overlap;
            bestmonitor = monitors[i];
        }
    }

    return bestmonitor;
}

namespace AstralCanvas
{
	/// Called when the window is hidden
	void WindowHidden(GLFWwindow* window, i32 iconified)
	{
		if (iconified)
		{
			Window *canvas = (Window*)glfwGetWindowUserPointer(window);
			canvas->windowInputState.ClearAllInputStates();
		}
	}
	/// Called when the window is maximized or restored to original size
	void WindowMaximized(GLFWwindow* window, i32 maximized)
	{
		Window *canvas = (Window*)glfwGetWindowUserPointer(window);
		glfwGetWindowSize(window, &canvas->resolution.X, &canvas->resolution.Y);
		glfwGetFramebufferSize(window, &canvas->frameBufferSize.X, &canvas->frameBufferSize.Y);
		canvas->isMaximized = maximized;//glfwGetWindowAttrib(window, GLFW_MAXIMIZED);
	}
	void WindowOnTextInput(GLFWwindow* window, u32 characterUnicode)
	{
		Window *canvas = (Window*)glfwGetWindowUserPointer(window);
		canvas->windowInputState.textInputCharacters.Add(characterUnicode);

		if (canvas->onTextInputFunc != NULL)
		{
			canvas->onTextInputFunc(canvas, characterUnicode);
		}
	}
	void WindowOnKeyInteracted(GLFWwindow* window, i32 glfwKey, i32 scancode, i32 action, i32 mods)
	{
		Window *canvas = (Window*)glfwGetWindowUserPointer(window);
		if (glfwKey == GLFW_KEY_UNKNOWN)
		{
			return;
		}
		AstralCanvas::Keys key = (AstralCanvas::Keys)glfwKey;
		if (action == GLFW_PRESS)
		{
			AstralCanvas::KeyStateStatus status;
			status.perFrameState = AstralCanvas::KeyState_Pressed;
			status.status = true;
			canvas->windowInputState.keyStatuses.Insert(glfwKey, status);
		}
		else if (action == GLFW_RELEASE)
		{
			AstralCanvas::KeyStateStatus status;
			status.perFrameState = AstralCanvas::KeyState_Released;
			status.status = false;
			canvas->windowInputState.keyStatuses.Insert(glfwKey, status);
		}
		if (key == GLFW_KEY_BACKSPACE)
		{
			if (action == GLFW_PRESS || action == GLFW_REPEAT)
			{
				canvas->windowInputState.textInputCharacters.Add('\b');
			}
		}
		if (canvas->onKeyInteractFunc != NULL)
		{
			canvas->onKeyInteractFunc(canvas, key, action);
		}
	}
	void WindowOnMouseInteracted(GLFWwindow *window, i32 button, i32 action, i32 mods)
	{
		Window *canvas = (Window*)glfwGetWindowUserPointer(window);

		AstralCanvas::MouseButtons btn = MouseButton_Other;
		if (button == GLFW_MOUSE_BUTTON_LEFT)
		{
			btn = MouseButton_Left;
		}
		else if (button == GLFW_MOUSE_BUTTON_RIGHT)
		{
			btn = MouseButton_Right;
		}
		else if (button == GLFW_MOUSE_BUTTON_MIDDLE)
		{
			btn = MouseButton_Middle;
		}

		if (action == GLFW_PRESS)
		{
			if (canvas->windowInputState.mouseStatuses.Get(btn) == NULL || !canvas->windowInputState.mouseStatuses.Get(btn)->status)
			{
				AstralCanvas::KeyStateStatus status;
				status.perFrameState = AstralCanvas::KeyState_Pressed;
				status.status = true;
				canvas->windowInputState.mouseStatuses.Insert(btn, status);
			}
		}
		else if (action == GLFW_RELEASE)
		{
			if (canvas->windowInputState.mouseStatuses.Get(btn) != NULL && canvas->windowInputState.mouseStatuses.Get(btn)->status)
			{
				AstralCanvas::KeyStateStatus status;
				status.perFrameState = AstralCanvas::KeyState_Released;
				status.status = false;
				canvas->windowInputState.mouseStatuses.Insert(btn, status);
			}
		}
	}
	void WindowOnMouseScrolled(GLFWwindow *window, double xPos, double yPos)
	{
		Window *canvas = (Window*)glfwGetWindowUserPointer(window);
		canvas->windowInputState.scroll = Maths::Vec2((float)xPos, (float)yPos);
	}
	void WindowOnCursorMoved(GLFWwindow *window, double xPos, double yPos)
	{
		Window *canvas = (Window*)glfwGetWindowUserPointer(window);
		Maths::Vec2 cursorPos = Maths::Vec2((float)xPos, (float)yPos);
		cursorPos.X /= canvas->resolution.X;
		cursorPos.Y /= canvas->resolution.Y;
		cursorPos.X *= canvas->frameBufferSize.X;
		cursorPos.Y *= canvas->frameBufferSize.Y;
		canvas->windowInputState.mousePosition = cursorPos;
	}
    void WindowSizeChanged(GLFWwindow *window, i32 width, i32 height)
    {
		Window *canvas = (Window*)glfwGetWindowUserPointer(window);
        canvas->resolution.X = width;
        canvas->resolution.Y = height;
		canvas->justResized = true;
	}
	void WindowFramebufferSizeChanged(GLFWwindow* window, i32 width, i32 height)
	{
		Window *canvas = (Window*)glfwGetWindowUserPointer(window);
        canvas->frameBufferSize.X = width;
        canvas->frameBufferSize.Y = height;
		canvas->justResized = true;
	}
    void WindowOnDrop(GLFWwindow* window, int count, const char** paths)
    {
		Window* astralWindow = (Window*)glfwGetWindowUserPointer(window);
        if (astralWindow->onDropFunc)
        {
            astralWindow->onDropFunc(astralWindow, count, paths);
        }
    }
    void WindowOnClose(GLFWwindow* window)
    {
        Window* astralWindow = (Window*)glfwGetWindowUserPointer(window);
        if (astralWindow->onCloseFunc)
        {
            astralWindow->onCloseFunc(astralWindow);
        }
		if (glfwWindowShouldClose(window))
		{
			astralWindow->handle = NULL;
			astralWindow->deinit();
		}
    }
	void WindowOnFocusChanged(GLFWwindow* window, int focused)
	{
        Window* astralWindow = (Window*)glfwGetWindowUserPointer(window);
		//this can be null because the focus will change the moment the window is created
		if (astralWindow == NULL)
		{
			return;
		}
		if (astralWindow->onFocusChangedFunc != NULL)
		{
			astralWindow->onFocusChangedFunc(astralWindow, focused);
		}
	}
	
	void InitWindowClear(LGFXDevice device, AstralCanvas::Window *window, LGFXColor initialColor)
	{
		if (LGFXNewFrame(device, &window->swapchain, (u32)window->frameBufferSize.X, (u32)window->frameBufferSize.Y))
		{
			const u32 frameIndex = LGFXSwapchainGetCurrentFrameIndex(window->swapchain);
			LGFXCommandBuffer commandBuffer = window->frameCommandBuffers[frameIndex];
			window->currentCommandBuffer = commandBuffer;
			LGFXCommandBufferReset(commandBuffer);
			LGFXCommandBufferBegin(commandBuffer, true);

			LGFXTexture frame = LGFXSwapchainGetCurrentFrame(window->swapchain);
			LGFXClearValues clearValues = LGFXClearValues();

			clearValues.floatRGBA[0] = initialColor.R / 255.0f;
			clearValues.floatRGBA[1] = initialColor.G / 255.0f;
			clearValues.floatRGBA[2] = initialColor.B / 255.0f;
			clearValues.floatRGBA[3] = 1.0f;

			LGFXTextureTransitionLayout(device, frame, LGFXTextureLayout_TransferDstOptimal, commandBuffer, 0, 1);
			LGFXClearTexture(device, commandBuffer, frame, clearValues, 0, 1, false);
			LGFXTextureTransitionLayout(device, frame, LGFXTextureLayout_PresentSource, commandBuffer, 0, 1);

			LGFXCommandBufferEndSwapchain(commandBuffer, window->swapchain);
			LGFXSubmitFrame(device, window->swapchain);
			window->currentCommandBuffer = NULL;
		}
	}
	Window::Window()
	{
		customCursorHandle = NULL;
		handle = NULL;
		swapchain = NULL;
		frameCommandBuffers = NULL;
		currentCommandBuffer = NULL;

		resolution = Maths::Point2();
		frameBufferSize = Maths::Point2();
		position = Maths::Point2();
		windowInputState = {};
		windowTitle = string();
		isFullscreen = false;
		isMaximized = false;
		isVSync = false;
		justResized = false;

		onTextInputFunc = NULL;
		onKeyInteractFunc = NULL;
        onDropFunc = NULL;
        onCloseFunc = NULL;
		onFocusChangedFunc = NULL;

		isDisposed = false;
	}
	AstralCanvas::Window *CreateNewWindow(IAllocator allocator, const char *name, i32 width, i32 height, bool resizeable, bool maximized, bool fullscreen, void *iconData, u32 iconWidth, u32 iconHeight, LGFXSwapchainPresentationMode presentMode, LGFXColor initialColor)
	{
		AstralCanvas::Window *result = (AstralCanvas::Window *)allocator.Allocate(sizeof(AstralCanvas::Window));
		*result = AstralCanvas::Window();

		result->isFullscreen = fullscreen;
		result->isMaximized = maximized;
		
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		glfwWindowHint(GLFW_RESIZABLE, (i32)resizeable);
		glfwWindowHint(GLFW_MAXIMIZED, (i32)maximized);

		GLFWmonitor *toFullscreenOn = NULL;
		if (fullscreen)
		{
			toFullscreenOn = glfwGetPrimaryMonitor();
			const GLFWvidmode *vidMode = glfwGetVideoMode(toFullscreenOn);
			width = vidMode->width;
			height = vidMode->height;
		}
		else
		{
			glfwWindowHint(GLFW_VISIBLE, (i32)false);
		}
		
		GLFWwindow *handle = glfwCreateWindow(width, height, name, toFullscreenOn, NULL);
		result->handle = handle;
		assert(result->handle != NULL);
		
		if (result->handle != NULL)
		{
			glfwSetWindowUserPointer(handle, result);
			if (iconData != NULL)
			{
				GLFWimage image;
				image.width = iconWidth;
				image.height = iconHeight;
				image.pixels = (u8 *)iconData;
				glfwSetWindowIcon(handle, 1, &image);
				glfwPollEvents();
			}
			
			result->windowInputState = AstralCanvas::InputState(allocator);
			result->resolution = Point2(width, height);

			glfwSetWindowIconifyCallback(handle, &WindowHidden);
			glfwSetWindowMaximizeCallback(handle, &WindowMaximized);
            glfwSetWindowSizeCallback(handle, &WindowSizeChanged);
			glfwSetFramebufferSizeCallback(handle, &WindowFramebufferSizeChanged);
			glfwSetCharCallback(handle, &WindowOnTextInput);
			glfwSetKeyCallback(handle, &WindowOnKeyInteracted);
			glfwSetMouseButtonCallback(handle, &WindowOnMouseInteracted);
			glfwSetScrollCallback(handle, &WindowOnMouseScrolled);
			glfwSetCursorPosCallback(handle, &WindowOnCursorMoved);
			glfwGetWindowPos(handle, &result->position.Y, &result->position.Y);
            glfwSetDropCallback(handle, &WindowOnDrop);
            glfwSetWindowCloseCallback(handle, &WindowOnClose);
			glfwSetWindowFocusCallback(handle, &WindowOnFocusChanged);

			//init swapchain here
			//create swapchain
			LGFXSwapchainCreateInfo swapchainCreateInfo = {0};
			swapchainCreateInfo.oldSwapchain = NULL;
			swapchainCreateInfo.presentationMode = presentMode;
			result->isVSync = swapchainCreateInfo.presentationMode == LGFXSwapchainPresentationMode_Fifo;
			
			glfwGetFramebufferSize(handle, &result->frameBufferSize.X, &result->frameBufferSize.Y);
			swapchainCreateInfo.width = (u32)result->frameBufferSize.X;
			swapchainCreateInfo.height = (u32)result->frameBufferSize.Y;
			swapchainCreateInfo.createSurfaceFunc = (LGFXCreateWindowSurfaceFunc)&glfwCreateWindowSurface;
			swapchainCreateInfo.windowHandle = handle;
			swapchainCreateInfo.preferredColorSpace = LGFXWindowColorSpace_SRGB;

			result->swapchain = LGFXCreateSwapchain(applicationInstance.device, &swapchainCreateInfo);
			u32 totalTextures = LGFXSwapchainGetBackbufferTexturesCount(result->swapchain);
			result->frameCommandBuffers = (LGFXCommandBuffer *)malloc(sizeof(LGFXCommandBuffer *) * totalTextures);
			for (u32 i = 0; i < totalTextures; i++)
			{
				result->frameCommandBuffers[i] = LGFXCreateCommandBuffer(applicationInstance.device, false);
			}

			//clear backbuffer for the first time
			if (initialColor.A != 0)
			{
				glfwPollEvents();
			}
			if (!fullscreen)
			{
				glfwShowWindow((GLFWwindow *)result->handle);
			}
			return result;
		}
		else
		{
			result->deinit();
			allocator.Free(result);
			return NULL;
		}
	}

	void Window::deinit()
	{
		if (!isDisposed)
		{
			if (swapchain != NULL)
			{
				LGFXAwaitSwapchainIdle(swapchain);
				if (handle != NULL)
				{
					glfwDestroyWindow((GLFWwindow*)handle);
				}
				LGFXDestroySwapchain(swapchain, true);
			}

			handle = NULL;
			isDisposed = true;
		}
	}
	void Window::CloseWindow()
	{
		glfwSetWindowShouldClose((GLFWwindow *)this->handle, GLFW_TRUE);
	}
	bool Window::GetShouldClose()
	{
		if (this->handle == NULL)
		{
			return true;
		}
		return glfwWindowShouldClose((GLFWwindow *)this->handle);
	}

    void Window::InterceptClose()
    {
        glfwSetWindowShouldClose((GLFWwindow*)this->handle, GLFW_FALSE);
    }
	void *Window::GetOSWindowHandle()
	{
#if WINDOWS
		return glfwGetWin32Window((GLFWwindow*)this->handle);
#endif
#if LINUX
#ifdef X11
		if (glfwGetPlatform() == GLFW_PLATFORM_X11)
		{
			return (void *)glfwGetX11Window((GLFWwindow *)this->handle);
		}
#endif
#ifdef WAYLAND
		if (glfwGetPlatform() == GLFW_PLATFORM_WAYLAND)
		{
			return glfwGetWaylandWindow((GLFWwindow *)this->handle);
		}
#endif
#endif
#if MACOS
		return glfwGetCocoaWindow((GLFWwindow *)this->handle);
#endif
return NULL;
	}
	void Window::HideWindow()
	{
		glfwHideWindow((GLFWwindow *)this->handle);
	}
	void Window::ShowWindow()
	{
		glfwShowWindow((GLFWwindow *)this->handle);
	}

	void Window::SetResolution(u32 width, u32 height)
	{
		if (isFullscreen)
		{
			return;
		}
		i32 w;
		i32 h;
		GLFWmonitor *monitor = GetCurrentMonitor((GLFWwindow *)handle);
		glfwGetMonitorWorkarea(monitor, NULL, NULL, &w, &h);

		glfwSetWindowSize((GLFWwindow *)handle, (u32)width, (u32)height);
		if (isMaximized)
		{
			glfwRestoreWindow((GLFWwindow *)handle);
			isMaximized = false;
		}
	}
	void Window::SetPosition(float posX, float posY)
	{
		if (handle != NULL) glfwSetWindowPos((GLFWwindow *)handle, posX, posY);
	}
	void Window::SetMousePosition(float posX, float posY)
	{
		posX /= frameBufferSize.X;
		posY /= frameBufferSize.Y;

		posX *= resolution.X;
		posY *= resolution.Y;
		
		if (handle != NULL) glfwSetCursorPos((GLFWwindow*)handle, (double)posX, (double)posY);
	}
	void Window::SetMouseState(WindowMouseState state)
	{
		if (handle != NULL)
		{
			if (state == AstralCanvas::WindowMouseState_Default)
			{
				glfwSetInputMode((GLFWwindow *)handle, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
			}
			else if (state == AstralCanvas::WindowMouseState_Disabled)
			{
				glfwSetInputMode((GLFWwindow *)handle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
			}
			else
			{ 
				glfwSetInputMode((GLFWwindow *)handle, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
			}
		}
	}
	Maths::Vec2 Window::GetOSContentScale()
	{
		Maths::Vec2 result = {};
		glfwGetWindowContentScale((GLFWwindow *)this->handle, &result.X, &result.Y);
		return result;
	}
	WindowMouseState Window::GetMouseState()
	{
		i32 mouseState = glfwGetInputMode((GLFWwindow *)handle, GLFW_CURSOR);

		switch (mouseState)
		{
			case GLFW_CURSOR_NORMAL:
				return WindowMouseState_Default;
			case GLFW_CURSOR_DISABLED:
				return WindowMouseState_Disabled;
			default:
				return WindowMouseState_Hidden;
		}
	}
	void Window::SetWindowIcon(void *iconData, u32 iconWidth, u32 iconHeight)
	{
		if (iconData == NULL)
		{
			glfwSetWindowIcon((GLFWwindow *)handle, 0, NULL);
		}
		else
		{
			GLFWimage image = {};
			image.pixels = (u8 *)iconData;
			image.width = (i32)iconWidth;
			image.height = (i32)iconHeight;
			glfwSetWindowIcon((GLFWwindow *)handle, 1, &image);
		}
		glfwPollEvents();
	}
	void Window::SetCanDragResize(bool canDragResize)
	{
		glfwSetWindowAttrib((GLFWwindow *)handle, GLFW_RESIZABLE, canDragResize ? 1 : 0);
	}
	void Window::SetMouseIcon(void *iconData, u32 iconWidth, u32 iconHeight, i32 originX, i32 originY)
	{
		if (this->customCursorHandle == NULL)
		{
			glfwDestroyCursor((GLFWcursor*)this->customCursorHandle);
			this->customCursorHandle = NULL;
		}
		if (iconData != NULL)
		{
			GLFWimage image;
			image.pixels = (u8 *)iconData;
			image.width = iconWidth;
			image.height = iconHeight;
			this->customCursorHandle = glfwCreateCursor(&image, originX, originY);
			glfwSetCursor((GLFWwindow *)this->handle, (GLFWcursor *)this->customCursorHandle);
		}
		else
		{
			glfwSetCursor((GLFWwindow *)this->handle, NULL);
		}
	}


	void Window::SetWindowTitle(string title)
	{
		if (handle == NULL)
		{
			return;
		}
		glfwSetWindowTitle((GLFWwindow*)handle, title.buffer);
		windowTitle = title;
	}
	i32 Window::GetCurrentMonitorFramerate()
	{
		GLFWmonitor *monitor = GetCurrentMonitor((GLFWwindow*)handle);
		const GLFWvidmode *vidmode = glfwGetVideoMode(monitor);

		return vidmode->refreshRate;
	}
	Maths::Vec2 Window::GetCurrentMonitorResolution()
	{
		GLFWmonitor *monitor = GetCurrentMonitor((GLFWwindow*)handle);
		const GLFWvidmode *videoMode = glfwGetVideoMode(monitor);

		return Maths::Vec2(videoMode->width, videoMode->height);
	}
	void Window::SetMaximized(bool value)
	{
		if (value)
		{
			glfwMaximizeWindow((GLFWwindow *)handle);
		}
		else
		{
			glfwRestoreWindow((GLFWwindow *)handle);
		}
		isMaximized = value;
	}
	void Window::SetFullscreen(bool value)
	{
		if (value)
		{
			GLFWmonitor *monitor = GetCurrentMonitor((GLFWwindow *)handle);
			if (monitor == NULL)
			{
				monitor = glfwGetPrimaryMonitor();
			}
			i32 xpos;
			i32 ypos;
			i32 w;
			i32 h;
			glfwGetMonitorWorkarea(monitor, &xpos, &ypos, &w, &h);

			const GLFWvidmode *videoMode = glfwGetVideoMode(monitor);

			glfwSetWindowMonitor((GLFWwindow*)handle, monitor, xpos, ypos, w, h, videoMode->refreshRate);
			resolution.X = videoMode->width;
			resolution.Y = videoMode->height;
		}
		else
		{
			glfwSetWindowMonitor((GLFWwindow*)handle, NULL, position.X, position.Y, resolution.X, resolution.Y, GLFW_DONT_CARE);
		}
		isFullscreen = value;
	}
}
