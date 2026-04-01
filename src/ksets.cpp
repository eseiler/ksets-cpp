// SPDX-FileCopyrightText: 2006-2026 Knut Reinert & Freie Universität Berlin
// SPDX-FileCopyrightText: 2016-2026 Knut Reinert & MPI für molekulare Genetik
// SPDX-License-Identifier: BSD-3-Clause

#define USE_IBF 1

#include "ksets.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <unordered_set>

#if USE_IBF
#    include <hibf/config.hpp>
#    include <hibf/interleaved_bloom_filter.hpp>
#endif

namespace ksets
{
namespace
{

std::vector<size_t> get_data_indices_for_cluster(size_t current_cluster_id, std::vector<size_t> const & labels)
{
    std::vector<size_t> indices;
    for (size_t i = 0; i < labels.size(); ++i)
    {
        if (labels[i] == current_cluster_id)
        {
            indices.push_back(i);
        }
    }
    return indices;
}

Histogram histogram_from_row(std::vector<size_t> const & row)
{
    Histogram histogram;
    for (auto const & item : row)
    {
        histogram[item] += 1;
    }
    return histogram;
}

std::vector<Histogram>
build_initial_histograms(std::vector<std::vector<size_t>> const & data, size_t number_of_cluster, std::mt19937 & rng)
{
    size_t const rows = data.size();
    if (number_of_cluster > rows)
    {
        throw std::invalid_argument("number_of_cluster cannot exceed number of data rows");
    }

    std::vector<size_t> indices(rows);
    std::iota(indices.begin(), indices.end(), size_t{});
    std::shuffle(indices.begin(), indices.end(), rng);

    std::vector<Histogram> histograms;
    histograms.reserve(number_of_cluster);
    for (size_t i = 0; i < number_of_cluster; ++i)
    {
        histograms.push_back(histogram_from_row(data[indices[i]]));
    }

    return histograms;
}

std::vector<Histogram> build_initial_histograms(std::vector<std::vector<size_t>> const & rep_data,
                                                size_t number_of_cluster)
{
    size_t const rows = rep_data.size();
    if (number_of_cluster > rows)
    {
        throw std::invalid_argument("number_of_cluster cannot exceed number of data rows");
    }
    std::vector<Histogram> histograms;
    histograms.reserve(number_of_cluster);
    for (size_t i = 0; i < number_of_cluster; ++i)
    {
        histograms.push_back(histogram_from_row(rep_data[i]));
    }

    return histograms;
}

std::vector<Histogram> get_histogram(std::vector<size_t> const & labels,
                                     std::vector<std::vector<size_t>> const & data,
                                     size_t const number_of_cluster,
                                     size_t const max_hist_length)
{
    std::vector<Histogram> histograms;
    histograms.reserve(number_of_cluster);

    for (size_t i = 0; i < number_of_cluster; ++i)
    {
        auto cluster_indices = get_data_indices_for_cluster(i, labels);

        std::unordered_map<size_t, size_t> counts;
        for (size_t idx : cluster_indices)
        {
            for (auto const & token : data[idx])
            {
                counts[token] += 1;
            }
        }

        std::vector<std::pair<size_t, size_t>> sorted_counts(counts.begin(), counts.end());
        std::sort(sorted_counts.begin(),
                  sorted_counts.end(),
                  [](auto const & a, auto const & b)
                  {
                      if (a.second == b.second)
                      {
                          return a.first < b.first;
                      }
                      return a.second > b.second;
                  });

        if (max_hist_length != 0)
        {
            // Keep parity with Python implementation, which slices [0:max_hist_length+1].
            size_t const keep = max_hist_length + 1u;
            if (sorted_counts.size() > keep)
            {
                sorted_counts.resize(keep);
            }
        }

        Histogram histogram;
        for (auto const & [token, count] : sorted_counts)
        {
            histogram[token] = count;
        }
        histograms.push_back(std::move(histogram));
    }

    return histograms;
}

double distance_to_histogram(std::vector<size_t> const & data_row, Histogram const & histogram)
{
    size_t not_match = 0;
    size_t summation = 0;

    for (auto const & item : data_row)
    {
        auto it = histogram.find(item);
        if (it != histogram.end())
        {
            summation += it->second;
        }
        else
        {
            not_match += 1;
        }
    }

    size_t histogram_sum = 0;
    for (auto const & kv : histogram)
    {
        histogram_sum += kv.second;
    }

    double const denominator = static_cast<double>(histogram_sum + not_match);
    if (denominator == 0.0)
    {
        return 1.0;
    }

    return 1.0 - (static_cast<double>(summation) / denominator);
}

void fix_empty_cluster(std::vector<size_t> & labels,
                       size_t number_of_cluster,
                       std::vector<double> & distances,
                       std::vector<double> & sumd,
                       std::unordered_set<size_t> const & available_ids)
{
    std::vector<size_t> missing_labels;
    missing_labels.reserve(number_of_cluster);
    for (size_t cid = 0; cid < number_of_cluster; ++cid)
    {
        if (!available_ids.contains(cid))
        {
            missing_labels.push_back(cid);
        }
    }

    for (size_t missing_label : missing_labels)
    {
        auto max_it = std::max_element(distances.begin(), distances.end());
        if (max_it == distances.end())
        {
            break;
        }

        size_t const idx_data = static_cast<size_t>(std::distance(distances.begin(), max_it));
        size_t const idx_selected_cluster = labels[idx_data];

        labels[idx_data] = missing_label;
        sumd[idx_selected_cluster] -= distances[idx_data];
        distances[idx_data] = 0.0;
    }
}

struct LabelResult
{
    std::vector<size_t> labels;
    std::vector<double> sumd;
};

LabelResult get_labels(std::vector<std::vector<size_t>> const & data,
                       std::vector<Histogram> const & histograms,
                       size_t number_of_cluster)
{
    std::vector<size_t> labels(data.size());
    std::vector<double> sumd(number_of_cluster);
    std::vector<double> distances(data.size());

#if USE_IBF
    seqan::hibf::config config{.input_fn =
                                   [&histograms](size_t const user_bin_index, seqan::hibf::insert_iterator it)
                               {
                                   for (auto && value : histograms[user_bin_index])
                                       it = value.first;
                               },
                               .number_of_user_bins = histograms.size()};

    size_t const max_elements = std::ranges::max_element(histograms,
                                                         std::ranges::less{},
                                                         [](auto const & hist)
                                                         {
                                                             return hist.size();
                                                         })
                                    ->size();
    seqan::hibf::interleaved_bloom_filter ibf{config, std::max<size_t>(histograms.size(), max_elements)};
    auto agent = ibf.membership_agent();
#endif

    for (size_t i = 0; i < data.size(); ++i)
    {
        double distance_min = std::numeric_limits<double>::infinity();
        size_t best_cluster = -1;

        // IBF preselection
#if USE_IBF
        double thr = 0.8;
        auto const & preselect = [&]()
        {
            while (true)
            {
                auto & foo = agent.membership_for(data[i], data[i].size() * thr);
                if (foo.empty())
                    thr /= 2.0;
                else
                    return foo;
            }
        }();
        for (size_t j : preselect)
#else
        for (size_t j = 0; j < number_of_cluster; ++j)
#endif
        {
            double const d = distance_to_histogram(data[i], histograms[j]);
            if (d < distance_min)
            {
                distance_min = d;
                best_cluster = j;
            }
        }

        labels[i] = best_cluster;
        distances[i] = distance_min;
        sumd[best_cluster] += distance_min;
    }

    std::unordered_set<size_t> available_ids(labels.begin(), labels.end());
    if (available_ids.size() < number_of_cluster)
    {
        fix_empty_cluster(labels, number_of_cluster, distances, sumd, available_ids);
    }

    return {std::move(labels), std::move(sumd)};
}

} // namespace

ClusterResult cluster(std::vector<std::vector<size_t>> const & data,
                      size_t number_of_cluster,
                      size_t max_hist_length,
                      std::vector<std::vector<size_t>> const & rep_data,
                      size_t max_iter,
                      std::mt19937 * rng)
{
    if (data.empty())
    {
        throw std::invalid_argument("Input data must not be empty");
    }
    if (number_of_cluster <= 0)
    {
        throw std::invalid_argument("number_of_cluster must be positive");
    }

    if (max_iter == 0)
    {
        max_iter = 50;
    }

    std::mt19937 owned_rng(std::random_device{}());
    std::mt19937 & active_rng = rng != nullptr ? *rng : owned_rng;
    std::vector<Histogram> histograms = rep_data.empty() ? build_initial_histograms(data, number_of_cluster, active_rng)
                                                         : build_initial_histograms(rep_data, number_of_cluster);

    std::vector<size_t> labels;

    double new_sdth = 0.0;
    double sdth = std::numeric_limits<double>::infinity();
    std::vector<double> sumd;

    size_t j = 0;
    while (std::abs(sdth - new_sdth) > 0.00001 && j < max_iter)
    {
        auto label_result = get_labels(data, histograms, number_of_cluster);
        new_sdth = total_sumd(label_result.sumd);

        if (new_sdth < sdth)
        {
            labels = std::move(label_result.labels);
            sumd = std::move(label_result.sumd);
            std::swap(sdth, new_sdth);
            histograms = get_histogram(labels, data, number_of_cluster, max_hist_length);
            ++j;
            continue;
        }
        break;
    }

    return {std::move(labels), std::move(histograms), std::move(sumd)};
}

double total_sumd(std::vector<double> const & sumd)
{
    return std::accumulate(sumd.begin(), sumd.end(), 0.0);
}

} // namespace ksets
