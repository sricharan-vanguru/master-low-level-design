// Three sources of log lines share one bounded queue; one shipper thread
// takes the lines off and "ships" them. The output is only a summary, so
// it is the same however the threads are interleaved.

#include "bounded_queue.hpp"

#include <cstdio>
#include <string>
#include <thread>
#include <vector>

int main() {
    constexpr int sources = 3;
    constexpr int lines_per_source = 100;
    shipping::BoundedQueue<std::string> queue(8);

    std::vector<std::vector<int>> shipped(sources);  // line numbers, per source
    std::jthread shipper([&] {
        while (const auto line = queue.pop()) {
            const int source = (*line)[0] - 'A';
            shipped[static_cast<std::size_t>(source)].push_back(std::stoi(line->substr(2)));
        }
    });
    {
        std::vector<std::jthread> writers;
        for (int s = 0; s < sources; ++s) {
            writers.emplace_back([&queue, s] {
                for (int n = 0; n < lines_per_source; ++n) {
                    static_cast<void>(queue.push(std::string(1, static_cast<char>('A' + s)) + ' ' +
                                                 std::to_string(n)));
                }
            });
        }
    }  // every writer has finished
    queue.close();
    shipper.join();

    int total = 0;
    bool in_order = true;
    for (const std::vector<int>& lines : shipped) {
        total += static_cast<int>(lines.size());
        for (std::size_t i = 0; i < lines.size(); ++i) {
            in_order = in_order && lines[i] == static_cast<int>(i);
        }
    }
    std::printf("shipped %d of %d lines from %d sources\n", total, sources * lines_per_source,
                sources);
    std::printf("each source's lines arrived in order: %s\n", in_order ? "yes" : "no");
}
