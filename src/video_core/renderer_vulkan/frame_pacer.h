// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <chrono>
#include <cmath>
#include <optional>

#include "common/common_types.h"

namespace Vulkan {

/// The schedule Frame Pacing Mode holds presents to. Its targets count game frames: each game
/// frame takes one 1/target_fps slot, and the presents that show it (the frames generated for it
/// and the frame itself) share that slot evenly.
class FramePacer {
public:
    using Clock = std::chrono::steady_clock;

    /// When the present may go, or nullopt when it is late and goes at once.
    [[nodiscard]] std::optional<Clock::time_point> Next(Clock::time_point now, double target_fps,
                                                        u32 game_frame_presents) {
        if (!std::isfinite(target_fps) || target_fps < 1.0 || target_fps > 1000000.0 ||
            game_frame_presents == 0) {
            last_target_fps = 0.0;
            return std::nullopt;
        }
        if (last_target_fps != target_fps) {
            frame_interval = std::chrono::duration_cast<Clock::duration>(
                std::chrono::duration<double>(1.0 / target_fps));
            last_target_fps = target_fps;
            frames = 0.0;
            start_time = now;
        }
        frames += 1.0 / static_cast<double>(game_frame_presents);
        const Clock::time_point target_time =
            start_time + std::chrono::duration_cast<Clock::duration>(frame_interval * frames);
        if (target_time >= now) {
            return target_time;
        }
        // Preserve phase for minor wake-up jitter, but never repay a whole missed
        // presentation slot by issuing a burst of overdue presents after a stall.
        const auto present_interval = frame_interval / game_frame_presents;
        if (now - target_time >= present_interval) {
            frames = 0.0;
            start_time = now;
        }
        return std::nullopt;
    }

private:
    Clock::duration frame_interval{};
    Clock::time_point start_time{};
    double last_target_fps{};
    double frames{};
};

} // namespace Vulkan
