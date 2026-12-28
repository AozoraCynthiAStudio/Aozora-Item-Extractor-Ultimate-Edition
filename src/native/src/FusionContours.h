#pragma once
#include <array>
#include <string>
#include <span>

namespace AIE::Fusion {
    // 64x64 run geometry from the Fusion HUD public ABI. Turn shared edges into
    // single paths so GFx never anti-aliases seams between neighboring scanlines.
    struct Run { int x, y, length, alpha; };

    inline std::string Contours(std::span<const Run> runs)
    {
        if (runs.size() > 4096) return {};
        std::array<unsigned char, 4096> density{};
        for (const auto& r : runs) {
            if (r.x<0 || r.x>=64 || r.y<0 || r.y>=64 || r.length<1 ||
                r.length>64-r.x || r.alpha<0 || r.alpha>255) return {};
            const int weight = (r.alpha*8+127)/255;
            for (int i=0;i<r.length;++i) {
                auto& cell = density[r.y*64+r.x+i];
                if (cell<weight) cell=static_cast<unsigned char>(weight);
            }
        }
        std::string out;
        std::array<bool,9> used{};
        for (auto v : density) used[v]=true;
        constexpr int step[]{1,65,-1,-65};
        for (int level=1;level<=8;++level) {
            if (!used[level]) continue;
            // Clockwise around a filled cell. Cancel the opposite edge of any neighbor.
            std::array<unsigned char,65*65> edges{};
            for (int j=0;j<4096;++j) {
                if (density[j]<level) continue;
                int corner=j+j/64;
                for(int d=0;d<4;++d) {
                    const int end=corner+step[d];
                    const int opposite=1<<((d+2)%4);
                    if (edges[end]&opposite) edges[end]&=static_cast<unsigned char>(~opposite);
                    else edges[corner]|=static_cast<unsigned char>(1<<d);
                    corner=end;
                }
            }
            // '}' introduces a density, '~' a closed loop. Coordinates use ASCII 33..97.
            out+='}'; out+=char(33+level);
            for (int start=0;start<65*65;++start) while (edges[start]) {
                out+='~';
                int p=start, prev=-1;
                do {
                    int d=-1;
                    for (int turn : {1,0,3,2}) {
                        const int next=(prev+turn+4)%4;
                        if (edges[p]&(1<<next)) { d=next; break; }
                    }
                    if (d<0) return {};
                    if (d!=prev) { out+=char(33+p%65); out+=char(33+p/65); }
                    edges[p]^=static_cast<unsigned char>(1<<d);
                    prev=d;
                    p+=step[d];
                } while (p!=start);
            }
        }
        return out;
    }
}
