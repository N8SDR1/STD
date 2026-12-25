// Copyright (C) 2026 Rick Langford (N8SDR)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What rade_text.cpp needs from the FreeDV backend, done STD's way: no log,
// and an ordinary mutex. STD holds the shim's own lock around every call.
#pragma once

#include <mutex>

#define log_debug(...) ((void)0)
#define log_info(...) ((void)0)

using audio_spin_mutex = std::mutex;
