#include "AstralCanvasHPP/Application.hpp"
#include "Array.hpp"
#include "string.hpp"
#include "AstralCanvasHPP/Input.hpp"
#include "GLFW/glfw3.h"
#include "lgfx/lgfx.h"
#include "AstralCanvasHPP/ShaderFunction.hpp"

namespace AstralCanvas
{
	Application applicationInstance;
	float refreshTimer = 0.0f;

	double GetElapsedTime()
	{
		return glfwGetTime();
	}
	Application::Application()
	{
		windows = collections::List<Window *>();
		currentWindow = NULL;
		allocator = IAllocator{};
		shouldPauseUntilNewInput = false;

		instance = NULL;
		device = NULL;

		appName = string();
		engineName = string();
		appVersion = 0;
		engineVersion = 0;
		currFrameTime = 0.0f;
		lastFrameTime = 0.0f;
		fixedUpdateTimer = 0.0f;
		deltaTime = 0.0f;
		shouldResetDeltaTimer = false;

		framesPerSecond = 0.0f;
		fixedTimeStep = 0.0f;
		timeScale = 1.0f;
	}
	Application::Application(IAllocator allocator, text appName, text engineName, u32 appVersion, u32 engineVersion, float framesPerSecond, bool noGraphicsContext)
	{
		currentWindow = NULL;
		instance = NULL;
		device = NULL;
		shouldPauseUntilNewInput = false;

		this->framesPerSecond = framesPerSecond;
		this->allocator = allocator;
		this->windows = collections::List<Window *>(allocator);
		this->appName = string(allocator, appName);
		this->engineName = string(allocator, engineName);
		this->appVersion = appVersion;
		this->engineVersion = engineVersion;
		this->currFrameTime = 0.0f;
		this->lastFrameTime = 0.0f;
		this->timeScale = 1.0f;
		this->fixedTimeStep = 0.02f;
		this->fixedUpdateTimer = 0.0f;
		this->shouldShutdown = false;
		this->deltaTime = 0.0f;
		this->shouldResetDeltaTimer = false;

		if (!noGraphicsContext)
		{
			#ifdef X11
			glfwInitHint(GLFW_X11_XCB_VULKAN_SURFACE, GLFW_FALSE);
			#endif
			if (!glfwInit())
			{
				assert(false);
			}
			u32 extensionsCount;
			const char **extensions = glfwGetRequiredInstanceExtensions(&extensionsCount);

			LGFXInstanceCreateInfo instanceCreateInfo = {0};
			instanceCreateInfo.appName = appName;
			instanceCreateInfo.appVersion = appVersion;
			instanceCreateInfo.engineName = engineName;
			instanceCreateInfo.engineVersion = engineVersion;
	#if DEBUG
			instanceCreateInfo.runtimeErrorChecking = true;
			instanceCreateInfo.allowProblematicEnvironmentVariables = true;
	#else
			instanceCreateInfo.runtimeErrorChecking = false;
			instanceCreateInfo.allowProblematicEnvironmentVariables = false;
	#endif
			instanceCreateInfo.backend = LGFXBackendType_Vulkan;
			instanceCreateInfo.enabledExtensionsCount = extensionsCount;
			instanceCreateInfo.enabledExtensions = extensions;

			this->instance = LGFXCreateInstance(&instanceCreateInfo);

			//create device
			LGFXDeviceCreateInfo deviceCreateInfo = {0};
			deviceCreateInfo.requiredFeatures.fillModeNonSolid = true;
			//deviceCreateInfo.requiredFeatures.wideLines = true;
			this->device = LGFXCreateDevice(this->instance, &deviceCreateInfo);
		}
	}
	bool Application::AddWindow(const char *name, i32 width, i32 height, bool resizeable, bool fullscreen, bool maximized, void *iconData, u32 iconWidth, u32 iconHeight, LGFXSwapchainPresentationMode presentMode, LGFXColor initialColor)
	{
		Window *result = (Window *)allocator.Allocate(sizeof(Window));

		const GLFWvidmode *vidMode = glfwGetVideoMode(glfwGetPrimaryMonitor());
		if (width == 0)
		{
			width = vidMode->width;
		}
		if (height == 0)
		{
			height = vidMode->height;
		}
		*result = Window(allocator, name, width, height, resizeable, maximized, fullscreen, iconData, iconWidth, iconHeight, presentMode, initialColor);
		
		// if (framesPerSecond <= -1.0f)
		// {
		// 	framesPerSecond = (float)result->GetCurrentMonitorFramerate();
		// 	//glfwsetwindow((GLFWwindow *)result.handle, GLFW_REFRESH_RATE, );
		// }

		windows.Add(result);
		glfwSetWindowUserPointer((GLFWwindow*)result->handle, result);

		return true;
	}
	void Application::ResetDeltaTimer()
	{
		deltaTime = 0.0f;
		currFrameTime = glfwGetTime();
		lastFrameTime = currFrameTime;
	}
	void Application::Run(ApplicationUpdateFunction updateFunc, ApplicationUpdateFunction fixedUpdateFunc, ApplicationDrawFunction drawFunc, ApplicationUpdateFunction postEndDrawFunc, ApplicationVoidFunction initFunc, ApplicationVoidFunction deinitFunc)
	{
		AstralCanvas::globalTemplateStore = AstralCanvas::BatchTemplateStore(GetCAllocator(), AstralCanvas::applicationInstance.device);
		currentWindow = windows.count > 0 ? windows.ptr[0] : NULL;
		
		bool noWindows = windows.count == 0;
		if (noWindows)
		{
			alwaysUpdate = true;
		}
		
		if (initFunc != NULL)
		{
			initFunc();
		}
		fixedUpdateTimer = 0.0f;
		lastFrameTime = glfwGetTime();

		bool shouldStop = false;
		while (!shouldStop)
		{
			if (shouldPauseUntilNewInput && !noWindows)
			{
				if (!shouldUpdateFrame)
				{
					glfwWaitEvents();
				}
				else
				{
					glfwPollEvents();
				}
			}
			else glfwPollEvents();
			shouldUpdateFrame = false;

			currFrameTime = (float)glfwGetTime();
			deltaTime = currFrameTime - lastFrameTime;

			bool runUpdate = true;
			bool minimized = windows.count > 0;
			for (i32 i = (i32)windows.count - 1; i >= 0; i--)
			{
				Window *window = windows[i];
				if (window->isDisposed)
				{
					allocator.Free(window);
					windows.RemoveAt_Pullback((usize)i);
					continue;
				}

				if (window->resolution.X > 0 && window->resolution.Y > 0)
				{
					minimized = false;
					break;
				}
			}
			if (windows.count == 0 && !noWindows)
			{
				break;
			}
			if (minimized)
			{
				glfwWaitEvents();
				currFrameTime= (float)glfwGetTime();
				lastFrameTime = currFrameTime;
				deltaTime = 0.0f;
			}
			// if (framesPerSecond > 0.0f && endTime - startTime < 1.0 / framesPerSecond)
			// {
			// 	endTime = (float)glfwGetTime();
			// 	continue;
			// }

			fixedUpdateTimer += deltaTime;
			//fixed update
			if (fixedUpdateTimer > fixedTimeStep * 4.0f) //cap to avoid death spiral
			{
				fixedUpdateTimer = fixedTimeStep * 4.0f;
			}
			while (fixedUpdateTimer > fixedTimeStep)
			{
				if (!minimized || alwaysUpdate)
				{
					fixedUpdateFunc(fixedTimeStep);
				}
				fixedUpdateTimer -= fixedTimeStep;
			}

			u32 windowsActive = 0;
			for (i32 i = (i32)windows.count - 1; i >= 0; i--)
			{
				Window *window = windows[i];
				Maths::Point2 resolution = window->resolution;
				Maths::Point2 frameSize = window->frameBufferSize;

				if (resolution.X == 0 || resolution.Y == 0 || frameSize.X == 0 || frameSize.Y == 0)
				{
					windowsActive++;
					continue;
				}
				currentWindow = windows.ptr[i];
				if (runUpdate || alwaysUpdate)
				{
					updateFunc(deltaTime);
				}

				if (window->GetShouldClose())
				{
					continue;
				}
				window->windowInputState.ResetPerFrameInputStates();
				window->windowInputState.LoadSimulatedInputStates();

				//begin draw
				if (LGFXNewFrame(device, &window->swapchain, (u32)window->frameBufferSize.X, (u32)window->frameBufferSize.Y))
				{
					const u32 frameIndex = LGFXSwapchainGetCurrentFrameIndex(window->swapchain);
					LGFXCommandBuffer commandBuffer = window->frameCommandBuffers[frameIndex];
					window->currentCommandBuffer = commandBuffer;
					LGFXCommandBufferReset(commandBuffer);
					LGFXCommandBufferBegin(commandBuffer, true);

					drawFunc(deltaTime, window);

					//end draw
					LGFXCommandBufferEndSwapchain(commandBuffer, window->swapchain);
					LGFXSubmitFrame(device, window->swapchain);
					window->currentCommandBuffer = NULL;

					if (postEndDrawFunc != NULL)
					{
						postEndDrawFunc(deltaTime);
					}
				}
				windowsActive++;
			}

			if (windowsActive == 0 && !noWindows)
			{
				break;
			}

			lastFrameTime = currFrameTime;
			if (shouldShutdown)
			{
				shouldStop = true;
				for (usize i = 0; i < windows.count; i++)
				{
					if (windows[i]->handle != NULL)
					{
						glfwSetWindowShouldClose((GLFWwindow *)windows[i]->handle, 1);
					}
				}
			}
		}

		//await rendering process shutdown
		LGFXAwaitGraphicsIdle(device);

		if (deinitFunc != NULL)
		{
			deinitFunc();
		}
		for (u32 i = 0; i < windows.count; i++)
		{
			windows[i]->deinit();
			DEFAULT_FREE(windows[i]);
		}
		windows.deinit();
		AstralCanvas::globalTemplateStore.deinit();

		//deinitialize backend
		if (device != NULL)
		{
			LGFXDestroyDevice(device);
		}
		if (instance != NULL)
		{
			LGFXDestroyInstance(instance);
		}
	}
	const char *GetClipboardText()
	{
		return glfwGetClipboardString(NULL);
	}
	void SetClipboardText(const char *text)
	{
		glfwSetClipboardString(NULL, text);
	}
}
