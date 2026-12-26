#pragma once

#if defined(__ANDROID__)

#include <EGL/egl.h>
#include <android/native_window.h>

namespace platform
{
	struct AndroidEglConfig
	{
		int red_bits;
		int green_bits;
		int blue_bits;
		int alpha_bits;
		int depth_bits;
		int stencil_bits;
		int swap_interval;
	};

	struct AndroidEglResult
	{
		bool ok;
		EGLint error_code;
		const char* step;
	};

	class AndroidEglWindow
	{
	public:
		AndroidEglWindow();

		void AttachWindow(ANativeWindow* window);
		void DetachWindow();

		AndroidEglResult Create(const AndroidEglConfig& config);
		void SuspendSurface();
		AndroidEglResult ResumeSurface(ANativeWindow* window);
		void Destroy();

		bool SwapBuffers() const;
		bool IsReady() const;
		bool HasPreservedContext() const;

		int GetWidth() const;
		int GetHeight() const;

		EGLDisplay GetDisplay() const;
		EGLSurface GetSurface() const;
		EGLContext GetContext() const;

		void UpdateSurfaceSize();

	private:
		AndroidEglResult Fail(const char* step) const;

	private:
		ANativeWindow* m_window;
		EGLDisplay m_display;
		EGLConfig m_egl_config;
		EGLSurface m_surface;
		EGLContext m_context;
		EGLint m_native_visual_id;
		int m_swap_interval;
		int m_width;
		int m_height;
	};
}

#endif
