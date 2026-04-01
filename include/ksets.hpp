// SPDX-FileCopyrightText: 2006-2026 Knut Reinert & Freie Universität Berlin
// SPDX-FileCopyrightText: 2016-2026 Knut Reinert & MPI für molekulare Genetik
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <cstddef>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "data_utility.hpp"

namespace ksets
{

using Histogram = std::unordered_map<size_t, size_t>;

struct ClusterResult
{
    std::vector<size_t> labels;
    std::vector<Histogram> histograms;
    std::vector<double> sumd;
};

ClusterResult cluster(std::vector<std::vector<size_t>> const & data,
                      size_t number_of_cluster,
                      size_t max_hist_length,
                      std::vector<std::vector<size_t>> const & rep_data,
                      size_t max_iter = 0,
                      std::mt19937 * rng = nullptr);

double total_sumd(std::vector<double> const & sumd);

} // namespace ksets
