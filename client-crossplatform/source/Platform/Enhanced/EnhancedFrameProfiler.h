#pragma once

#include <algorithm>
#include <array>
#include <cstddef>

namespace platform
{
namespace enhanced
{
	struct FrameProfilerSnapshot
	{
		float avg_fps = 0.0f;
		float fps_1pct_low = 0.0f;
		float avg_frame_ms = 0.0f;
		float p95_frame_ms = 0.0f;
		int sample_count = 0;
	};

	// ENH-002: Zero-allocation 120-frame ring buffer for baseline (M0) vs Enhanced (M5) profiling.
	class EnhancedFrameProfiler
	{
	public:
		static constexpr size_t kMaxSamples = 120;

		void Reset()
		{
			write_index_ = 0;
			count_ = 0;
			samples_.fill(0.0f);
		}

		void RecordFrameMs(float frame_ms)
		{
			if (!(frame_ms > 0.0f) || frame_ms > 1000.0f)
			{
				return;
			}
			samples_[write_index_] = frame_ms;
			write_index_ = (write_index_ + 1) % kMaxSamples;
			if (count_ < kMaxSamples)
			{
				++count_;
			}
		}

		FrameProfilerSnapshot ComputeSnapshot() const
		{
			FrameProfilerSnapshot snap;
			if (count_ == 0)
			{
				return snap;
			}

			std::array<float, kMaxSamples> sorted{};
			float sum = 0.0f;
			for (size_t i = 0; i < count_; ++i)
			{
				const float v = samples_[i];
				sorted[i] = v;
				sum += v;
			}
			std::sort(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(count_));

			const float avg_ms = sum / static_cast<float>(count_);
			const size_t p95_idx = (count_ * 95 - 1) / 100;
			const float p95_ms = sorted[p95_idx < count_ ? p95_idx : count_ - 1];
			// 1% low approximates the slowest ~1% frames (or slowest single frame when count < 100)
			const float slow_ms = sorted[count_ - 1];

			snap.sample_count = static_cast<int>(count_);
			snap.avg_frame_ms = avg_ms;
			snap.p95_frame_ms = p95_ms;
			snap.avg_fps = (avg_ms > 0.001f) ? (1000.0f / avg_ms) : 0.0f;
			snap.fps_1pct_low = (slow_ms > 0.001f) ? (1000.0f / slow_ms) : 0.0f;
			return snap;
		}

	private:
		std::array<float, kMaxSamples> samples_{};
		size_t write_index_ = 0;
		size_t count_ = 0;
	};

	inline EnhancedFrameProfiler& GetEnhancedFrameProfiler()
	{
		static EnhancedFrameProfiler g_profiler;
		return g_profiler;
	}
} // namespace enhanced
} // namespace platform
