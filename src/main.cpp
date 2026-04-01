// SPDX-FileCopyrightText: 2006-2026 Knut Reinert & Freie Universität Berlin
// SPDX-FileCopyrightText: 2016-2026 Knut Reinert & MPI für molekulare Genetik
// SPDX-License-Identifier: BSD-3-Clause

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include <sharg/parser.hpp>

#include "data_utility.hpp"
#include "ksets.hpp"

int main(int argc, char * argv[])
{
    try
    {
        std::filesystem::path data_path{};
        std::filesystem::path rep_data_path{};
        size_t number_of_clusters{};
        size_t max_hist_length{20u};
        size_t max_iter{50u};
        size_t seed{10u};

        sharg::parser parser{"ksets", argc, argv, sharg::update_notifications::off};
        parser.info.short_description = "k-sets clustering";

        parser.add_option(data_path,
                          sharg::config{.short_id = '\0',
                                        .long_id = "data",
                                        .description = "Input data file path.",
                                        .required = true,
                                        .validator = sharg::input_file_validator{}});
        parser.add_option(rep_data_path,
                          sharg::config{.short_id = '\0',
                                        .long_id = "repdata",
                                        .description = "Input repdata file path.",
                                        .validator = sharg::input_file_validator{}});
        parser.add_option(number_of_clusters,
                          sharg::config{.short_id = '\0',
                                        .long_id = "clusters",
                                        .description = "Number of clusters.",
                                        .required = true});
        parser.add_option(max_hist_length,
                          sharg::config{.short_id = '\0', //
                                        .long_id = "maxhist",
                                        .description = "Max histogram length."});
        parser.add_option(max_iter,
                          sharg::config{.short_id = '\0', //
                                        .long_id = "maxiter",
                                        .description = "Max iterations."});
        parser.add_option(seed,
                          sharg::config{.short_id = '\0', //
                                        .long_id = "seed",
                                        .description = "Seed."});
        parser.parse();

        auto data = ksets::read_file(data_path);
        std::vector<std::vector<size_t>> rep_data =
            parser.is_option_set("repdata") ? ksets::read_file(rep_data_path) : std::vector<std::vector<size_t>>{};
        std::mt19937 rng(static_cast<std::mt19937::result_type>(seed));

        auto result = ksets::cluster(data, number_of_clusters, max_hist_length, rep_data, max_iter, &rng);

        std::cout << "k-sets finished\n";
        std::cout << "samples=" << data.size() << " clusters=" << number_of_clusters << "\n";
        std::cout << "sumd_total=" << ksets::total_sumd(result.sumd) << "\n";
        // std::cout << "labels\n";
        // for (size_t label : result.labels)
        // {
        //     std::cout << label << '\n';
        // }

        return EXIT_SUCCESS;
    }
    catch (sharg::parser_error const & ex)
    {
        std::cerr << "Parsing error: " << ex.what() << '\n';
        return EXIT_FAILURE;
    }
    catch (std::exception const & ex)
    {
        std::cerr << ex.what() << '\n';
        return EXIT_FAILURE;
    }
}
