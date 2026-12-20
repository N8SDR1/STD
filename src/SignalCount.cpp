// Copyright (C) 2026 Rick Langford (N8SDR)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "SignalCount.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>

namespace {

constexpr int kFft = 2048;
constexpr double kPi = 3.14159265358979323846;
// A signal is 50 Hz wide and stands this far over the middle of the band.
constexpr double kWidthHz = 50.0;
constexpr double kOverNoise = 4.0;  // 6 dB
// Two humps closer than this are one signal and its skirts.
constexpr double kApartHz = 75.0;

void fft(std::vector<std::complex<double>>& a) {
  const size_t n = a.size();
  for (size_t i = 1, j = 0; i < n; ++i) {
    size_t bit = n >> 1;
    for (; j & bit; bit >>= 1)
      j ^= bit;
    j ^= bit;
    if (i < j)
      std::swap(a[i], a[j]);
  }
  for (size_t len = 2; len <= n; len <<= 1) {
    const std::complex<double> step = std::polar(1.0, -2.0 * kPi / double(len));
    for (size_t i = 0; i < n; i += len) {
      std::complex<double> w = 1.0;
      for (size_t k = 0; k < len / 2; ++k) {
        const std::complex<double> u = a[i + k];
        const std::complex<double> v = a[i + k + len / 2] * w;
        a[i + k] = u + v;
        a[i + k + len / 2] = u - v;
        w *= step;
      }
    }
  }
}

}  // namespace

int countSignals(const double* samples, int count, int rateHz, int lowHz, int highHz) {
  if (!samples || count < kFft || rateHz <= 0)
    return 0;
  const double binHz = double(rateHz) / kFft;
  const int first = (std::max)(1, int(lowHz / binHz));
  const int last = (std::min)(kFft / 2 - 1, int(highHz / binHz));
  const int width = (std::max)(1, int(std::lround(kWidthHz / binHz)));
  if (last - first < width * 4)
    return 0;
  std::vector<double> power(size_t(kFft / 2), 0.0);
  std::vector<std::complex<double>> block(static_cast<size_t>(kFft));
  for (int at = 0; at + kFft <= count; at += kFft) {
    for (int i = 0; i < kFft; ++i)
      block[size_t(i)] = samples[at + i] * (0.5 - 0.5 * std::cos(2.0 * kPi * i / (kFft - 1)));
    fft(block);
    for (int k = first; k <= last; ++k)
      power[size_t(k)] += std::norm(block[size_t(k)]);
  }
  // Power in each 50 Hz window, and the quiet part of the band as noise: a
  // busy band fills more than half of it, so take the lower quarter.
  std::vector<double> window;
  for (int k = first; k + width <= last + 1; ++k) {
    double sum = 0.0;
    for (int i = 0; i < width; ++i)
      sum += power[size_t(k + i)];
    window.push_back(sum);
  }
  std::vector<double> sorted = window;
  std::sort(sorted.begin(), sorted.end());
  const double top = sorted.back();
  // The radio's filter edges are silent; they are not the noise.
  const auto live = std::lower_bound(sorted.begin(), sorted.end(), top * 1e-7);
  const double noise = *(live + (sorted.end() - live) / 4);
  if (!(top > 0.0) || !(noise > 0.0))
    return 0;
  const int apart = int(std::lround(kApartHz / binHz));
  int found = 0;
  int lastAt = -apart;
  const int n = int(window.size());
  for (int k = 0; k < n; ++k) {
    const double p = window[size_t(k)];
    if (p < noise * kOverNoise || k - lastAt < apart)
      continue;
    bool peak = true;
    for (int i = (std::max)(0, k - apart / 2); i <= (std::min)(n - 1, k + apart / 2) && peak; ++i)
      peak = window[size_t(i)] <= p;
    if (peak) {
      ++found;
      lastAt = k;
    }
  }
  return found;
}
