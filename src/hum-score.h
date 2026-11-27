#pragma once
#include "notation.h"
#include <algorithm>
#include <cmath>
#include <vector>

// Estimate one fundamental period using the first reliable minimum of
// YIN's cumulative mean normalized difference. The input rate is 8 kHz.
static int hum_note(const float * frame) {
    constexpr int window = 320, longest = 124, shortest = 8;
    constexpr double threshold = 0.24;
    double power = 0;
    for (int i = 0; i < window; ++i) power += frame[i] * frame[i];
    if (power < window * 1e-6) return -1;
    double differences[longest + 1] = {}, sum = 0;
    for (int lag = 1; lag <= longest; ++lag) {
        double delta = 0;
        for (int i = 0; i < window; ++i) {
            double difference = frame[i] - frame[i + lag];
            delta += difference * difference;
        }
        sum += delta;
        differences[lag] = sum > 0 ? delta * lag / sum : 1;
        int p = lag - 1;
        if (p < shortest || differences[p] >= threshold || differences[p] > differences[lag]) continue;
        double left = differences[p - 1], center = differences[p], right = differences[lag];
        double curvature = left + right - 2 * center;
        double period = p + (curvature > 1e-9 ? 0.5 * (left - right) / curvature : 0);
        if (period < 8000.0 / 900 || period > 8000.0 / 65) continue;
        return static_cast<int>(std::lround(69 + 12 * std::log2(8000 / (period * 440))));
    }
    return -1;
}

// Input is 24 kHz mono. At 100 bpm a 32nd note is 75 ms. Each cell has
// multiple independent pitch observations; retain leading and internal rests.
static std::string hum_score(const std::vector<float> & mono, bool vocal) {
    constexpr int cell = 600, window = 444;
    const int samples = static_cast<int>(mono.size() / 3);
    std::vector<float> audio(samples + window, 0);
    for (int i = 0; i < samples; ++i)
        audio[i + window / 2] = (mono[3*i] + mono[3*i+1] + mono[3*i+2]) / 3;
    std::vector<int> notes;
    for (int start = 0; start < samples; start += cell) {
        std::vector<int> voiced;
        int count = 0;
        for (int i = start; i < std::min(samples, start + cell); i += 80) {
            int note = hum_note(audio.data() + i);
            if (note >= 0) voiced.push_back(note);
            ++count;
        }
        std::sort(voiced.begin(), voiced.end());
        notes.push_back(static_cast<int>(voiced.size()) * 2 >= count ? voiced[voiced.size()/2] : -1);
    }
    auto raw = notes;
    for (size_t i = 1; i + 1 < raw.size(); ++i)
        if (raw[i-1] == raw[i+1]) notes[i] = raw[i-1];
    if (std::none_of(notes.begin(), notes.end(), [](int p){ return p >= 0; })) return {};
    // A lead sheet has complete bars. Padding with rests does not change the
    // requested audio duration, which is taken from the recording.
    notes.resize(((notes.size() + 31) / 32) * 32, -1);
    std::string abc = "X:1\nT:\nM:4/4\nL:1/32\nQ:1/4=100\n"
                      "V: Vocal clef=treble name=\"Vocal Melody\" snm=\"Vocal\"\n"
                      "V: Ins clef=treble name=\"Ins Melody\" snm=\"Inst.\"\nK:C\n% chorus\n";
    std::string melody, rests;
    const int natural[7] = {};
    for (size_t begin = 0; begin < notes.size(); begin += 32) {
        std::map<int, int> accidentals;
        for (size_t i = begin; i < begin + 32;) {
            size_t j = i + 1;
            while (j < begin + 32 && notes[j] == notes[i]) ++j;
            std::string pitch = notes[i] < 0 ? "z" : not_note_abc(notes[i], natural, accidentals);
            not_render_duration(melody, "", pitch, static_cast<int>(j-i), j < notes.size() && notes[j] == notes[i]);
            i = j;
        }
        melody += "|";
        rests += "Z|";
        // Match the model's score grammar: each line has at most four bars,
        // with matching Vocal and Ins lines for the same time span.
        const size_t next_bar = begin / 32 + 1;
        if (next_bar % 4 == 0 || next_bar * 32 == notes.size()) {
            abc += "V: Vocal\n" + (vocal ? melody : rests) + "\nV: Ins\n" +
                   (vocal ? rests : melody) + "\n";
            melody.clear();
            rests.clear();
        }
    }
    return abc;
}
