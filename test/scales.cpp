// The scales a producer expects, by their notes, and the levels of the steps as a source.
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "Dsp.h"

int main()
{
    int bad = 0;
    const auto has = [&](const char* name, std::initializer_list<int> notes) {
        uint16_t want = 0;
        for (int n : notes) want |= (uint16_t)(1 << n);
        for (int i = 0; i < kScaleCount; ++i)
            if (!std::strcmp(kScaleNames[i], name) && kScaleMasks[i] == want) return;
        std::printf("BAD %s\n", name), ++bad;
    };
    has("major", {0, 2, 4, 5, 7, 9, 11}), has("minor", {0, 2, 3, 5, 7, 8, 10}), has("dorian", {0, 2, 3, 5, 7, 9, 10});
    has("mixolydian", {0, 2, 4, 5, 7, 9, 10}), has("lydian", {0, 2, 4, 6, 7, 9, 11});
    has("phrygian", {0, 1, 3, 5, 7, 8, 10}), has("locrian", {0, 1, 3, 5, 6, 8, 10});
    has("whole tone", {0, 2, 4, 6, 8, 10}), has("half-whole dim", {0, 1, 3, 4, 6, 7, 9, 10});
    has("whole-half dim", {0, 2, 3, 5, 6, 8, 9, 11}), has("blues", {0, 3, 5, 6, 7, 10});
    has("pent minor", {0, 3, 5, 7, 10}), has("pent major", {0, 2, 4, 7, 9});
    has("harm minor", {0, 2, 3, 5, 7, 8, 11}), has("harm major", {0, 2, 4, 5, 7, 8, 11});
    has("dorian #4", {0, 2, 3, 6, 7, 9, 10}), has("phrygian dom", {0, 1, 4, 5, 7, 8, 10});
    has("melodic min", {0, 2, 3, 5, 7, 9, 11}), has("lydian aug", {0, 2, 4, 6, 8, 9, 11});
    has("lydian dom", {0, 2, 4, 6, 7, 9, 10}), has("super locrian", {0, 1, 3, 4, 6, 8, 10});
    has("8-tone spanish", {0, 1, 3, 4, 5, 6, 8, 10}), has("bhairav", {0, 1, 4, 5, 7, 8, 11});
    has("hungarian min", {0, 2, 3, 6, 7, 8, 11}), has("hirajoshi", {0, 2, 3, 7, 8}), has("in sen", {0, 1, 5, 7, 10});
    has("iwato", {0, 1, 5, 6, 10}), has("kumoi", {0, 2, 3, 7, 9}), has("pelog selisir", {0, 1, 3, 7, 8});
    has("pelog tembung", {0, 1, 5, 7, 8}), has("messiaen 3", {0, 2, 3, 4, 6, 7, 8, 10, 11});
    has("messiaen 4", {0, 1, 2, 5, 6, 7, 8, 11}), has("messiaen 5", {0, 1, 5, 6, 7, 11});
    has("messiaen 6", {0, 2, 4, 5, 6, 8, 10, 11}), has("messiaen 7", {0, 1, 2, 3, 5, 6, 7, 8, 9, 11});
    if ((int)P(pScale).max != kScaleCount - 1) std::puts("BAD not all can be chosen"), ++bad;
    std::puts(bad ? "FAIL" : "PASS");
    return bad != 0;
}
