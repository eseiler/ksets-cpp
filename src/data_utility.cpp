// SPDX-FileCopyrightText: 2006-2026 Knut Reinert & Freie Universität Berlin
// SPDX-FileCopyrightText: 2016-2026 Knut Reinert & MPI für molekulare Genetik
// SPDX-License-Identifier: BSD-3-Clause

#include "data_utility.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace ksets
{

std::vector<std::vector<size_t>> read_file(std::filesystem::path const & file_path)
{
    std::ifstream input(file_path);
    if (!input.is_open())
    {
        throw std::runtime_error("Failed to open input file: " + file_path.string());
    }

    std::vector<std::vector<size_t>> data;
    std::string line;
    while (std::getline(input, line))
    {
        std::vector<size_t> row;
        std::istringstream iss(line);
        std::string token;
        while (iss >> token)
        {
            row.push_back(std::hash<std::string>{}(token));
        }
        data.push_back(std::move(row));
    }

    return data;
}

} // namespace ksets
