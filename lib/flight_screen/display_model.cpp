#include "display_model.h"

#include <algorithm>

namespace
{
    constexpr int FAILED_POLLS_BEFORE_WARNING = 4;
}  // namespace

void DisplayModel::show(const Screen& screen, uint32_t nowMs)
{
    const bool sameHeadline = std::equal(screen.lines.begin(), screen.lines.end() - 1,
                                         screen_.lines.begin());
    screen_ = screen;
    if (!sameHeadline)
    {
        shownAtMs_ = nowMs;
    }
}

void DisplayModel::onPoll(const PollResult& result, const std::string& idleText, uint32_t nowMs)
{
    switch (result.status)
    {
    case PollStatus::NotDue:
        break;
    case PollStatus::RequestFailed:
        if (++failedPolls_ >= FAILED_POLLS_BEFORE_WARNING)
        {
            show(messageScreen("NO DATA", "retrying"), nowMs);
        }
        break;
    case PollStatus::NothingAirborne:
        failedPolls_ = 0;
        show(idleScreen(idleText), nowMs);
        break;
    case PollStatus::Found:
        failedPolls_ = 0;
        show(flightScreen(*result.nearest, result.route, layout_), nowMs);
        break;
    }
}

const Screen& DisplayModel::screen() const
{
    return screen_;
}

uint32_t DisplayModel::elapsedMs(uint32_t nowMs) const
{
    return nowMs - shownAtMs_;
}
