#include "Platform/Telemetry/CombatHistoryRing.h"

namespace platform
{
namespace telemetry
{
	void CombatHistoryRing::Push(const TelemetryEvent& event)
	{
		if (count_ < kCombatHistoryCapacity)
		{
			const size_t idx = (head_ + count_) % kCombatHistoryCapacity;
			buffer_[idx] = event;
			++count_;
		}
		else
		{
			buffer_[head_] = event;
			head_ = (head_ + 1) % kCombatHistoryCapacity;
		}
		++total_pushed_;
	}

	void CombatHistoryRing::Clear()
	{
		buffer_ = {};
		head_ = 0;
		count_ = 0;
		total_pushed_ = 0;
	}

	size_t CombatHistoryRing::GetCount() const
	{
		return count_;
	}

	uint64_t CombatHistoryRing::GetTotalPushed() const
	{
		return total_pushed_;
	}

	bool CombatHistoryRing::GetAtOldest(size_t index, TelemetryEvent* out_event) const
	{
		if (out_event == nullptr || index >= count_)
		{
			return false;
		}
		*out_event = buffer_[(head_ + index) % kCombatHistoryCapacity];
		return true;
	}
} // namespace telemetry
} // namespace platform
