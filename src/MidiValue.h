#pragma once

#include "FixedSortedSet.h"

struct MidiValue {
    int note, channel, vel;

    bool operator==(const MidiValue &r) const { return note == r.note && channel == r.channel; }

    bool operator>(const MidiValue &r) const { return r < *this; }

    bool operator<(const MidiValue &r) const { return note < r.note || (note == r.note && channel < r.channel); }

    bool operator>=(const MidiValue &r) const { return !(*this < r); }
};

// Every key on every channel
using MidiValues = FixedSortedSet<MidiValue, 16 * 128>;
