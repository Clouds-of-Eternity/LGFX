#pragma once
#include "AstralCanvasHPP/Window.hpp"
#include "lgfx/lgfx.h"
#include "List.hpp"
#include "ArenaAllocator.hpp"
#include "Maths/All.hpp"

namespace AstralCanvas
{
	def_delegate(ApplicationUpdateFunction, void, float);
	def_delegate(ApplicationDrawFunction, void, float, Window *);
	def_delegate(ApplicationVoidFunction, void);

	struct Application
	{
		collections::List<Window *> windows;
		Window *currentWindow;
		IAllocator allocator;

		LGFXInstance instance;
		LGFXDevice device;

		bool alwaysUpdate;
		bool shouldShutdown;

		string appName;
		string engineName;
		u32 appVersion;
		u32 engineVersion;

		float currFrameTime;
		float lastFrameTime;

		float fixedUpdateTimer;
		float deltaTime;
		/// @brief If true, the subsequent frame will have a deltaTime value of 0. This is important for
		/// when completing operations that may take significant amounts of time, since otherwise, the
		/// deltaTime value may be greater than what is acceptable within your application.
		bool shouldResetDeltaTimer;
		/// @brief If true, the application will not run the subsequent Update() loop until any 'new input'
		/// is recorded. This includes key/mouse presses, mouse moves and so on. Useful for when building
		/// editors or other static applications.
		bool shouldPauseUntilNewInput;
		/// @brief If true, the subsequent frame will be updated in order,
		/// regardless of whether there is a new input or otherwise. This has no effect if
		/// shouldPauseUntilNewInput is false.
		bool shouldUpdateFrame;

		float framesPerSecond;
		float fixedTimeStep;
		float timeScale;

		Application();
		Application(IAllocator allocator, text appName, text engineName, u32 appVersion, u32 engineVersion, float framesPerSecond, bool noGraphicsContext);
		
		bool AddWindow(text name, i32 width, i32 height, bool resizeable, bool fullscree, bool maximized, void *iconData, u32 iconWidth, u32 iconHeight, LGFXSwapchainPresentationMode presentMode, LGFXColor initialColor);
		void Run(ApplicationUpdateFunction updateFunc, ApplicationUpdateFunction fixedUpdateFunc, ApplicationDrawFunction drawFunc, ApplicationUpdateFunction postEndDrawFunc, ApplicationVoidFunction initFunc, ApplicationVoidFunction deinitFunc);
		void ResetDeltaTimer();
	};

	extern Application applicationInstance;

	text GetClipboardText();
	void SetClipboardText(text text);
	double GetElapsedTime();
}