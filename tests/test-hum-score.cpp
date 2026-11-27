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
}
