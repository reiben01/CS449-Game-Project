#pragma once

// One jump: the peg at (fr, fc) jumps over its neighbor and lands at (tr, tc).
struct Move {
    int fr, fc, tr, tc;
    bool operator==(const Move& o) const {
        return fr == o.fr && fc == o.fc && tr == o.tr && tc == o.tc;
    }
};