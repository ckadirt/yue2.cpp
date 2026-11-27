#include "hum-score.h"
#include <cassert>

int main() {
    std::vector<float> samples(48000, 0);
    assert(hum_score(samples, false).empty());
    for (size_t i = 0; i < samples.size(); ++i)
        samples[i] = static_cast<float>(0.3 * std::sin(2 * 3.141592653589793 * 440 * i / 24000));
    auto instrumental = hum_score(samples, false);
    assert(instrumental.find("V: Ins\nA") != std::string::npos);
    auto vocal = hum_score(samples, true);
    assert(vocal.find("V: Vocal\nA") != std::string::npos);
    samples.resize(24000 * 20);
    for (size_t i = 0; i < samples.size(); ++i)
        samples[i] = static_cast<float>(0.3 * std::sin(2 * 3.141592653589793 * 440 * i / 24000));
    const auto multi_line = hum_score(samples, false);
    const std::string first_staff = "V: Vocal\nZ|Z|Z|Z|\n";
    const auto first = multi_line.find(first_staff);
    assert(first != std::string::npos);
    const auto second = multi_line.find(first_staff, first + first_staff.size());
    assert(second != std::string::npos);
    assert(multi_line.find("V: Vocal\nZ|\n", second + first_staff.size()) != std::string::npos);
}
