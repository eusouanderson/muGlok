#pragma once

#include "Platform/Telemetry/TelemetryTypes.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace platform
{
namespace telemetry
{
	constexpr size_t kCombatHistoryCapacity = 256;

	class CombatHistoryRing
	{
	public:
		void Push(const TelemetryEvent& event);
		void Clear();

		size_t GetCount() const;
		uint64_t GetTotalPushed() const;
		bool GetAtOldest(size_t index, TelemetryEvent* out_event) const;

	private:
		std::array<TelemetryEvent, kCombatHistoryCapacity> buffer_{};
		size_t head_ = 0;
		size_t count_ = 0;
		uint64_t total_pushed_ = 0;
	};
} // namespace telemetry
} // namespace platform
