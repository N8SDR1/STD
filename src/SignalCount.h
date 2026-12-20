// Copyright (C) 2026 Rick Langford (N8SDR)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Counts FT8-width signals in a stretch of audio without decoding them. It
// answers one question: is there something on the band to decode? No Qt.

#pragma once

// Separate 50 Hz wide humps standing well over the noise between lowHz and
// highHz. Gain does not matter. 0 for silence, plain noise, or bad input.
int countSignals(const double* samples, int count, int rateHz, int lowHz, int highHz);
