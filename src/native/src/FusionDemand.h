#pragma once
#include <cstdint>
#include <string>
#include <utility>

namespace AIE::Fusion {
    // A per-menu single-flight reader. The caller supplies one *currently visible*
    // base form ID per UI frame. Never keeps game pointers, runs or a list index.
    // Return protocol: "!" no provider / stalled, "?" pending, "" no artwork, otherwise contours.
    class Demand {
        std::uint32_t active_{};
        std::uint64_t revision_{}, pollAt_{}, forceAt_{}, deadline_{};
        std::string key_;
        bool stalled_{};
    public:
        template <class Provider>
        std::string Lookup(std::uint32_t id, std::uint64_t now, Provider& source) {
            if (!id) return {};
            if (stalled_ || !source.Available()) return "!";
            if (active_) {
                if (now < pollAt_) return "?";
                pollAt_=now+32;
                source.Pump();
                const auto revision=source.Revision();
                // Also retry occasionally for hosts that finish without a revision change.
                if (revision==revision_ && now<forceAt_) return "?";
                revision_=revision; forceAt_=now+250;
                std::string picture;
                if (!source.Read(key_,active_==id,picture)) {
                    // Check once after an inactive viewport: a completed request
                    // must not be mistaken for a timeout when the player returns.
                    if (now >= deadline_) { active_=0; key_.clear(); stalled_=true; return "!"; }
                    return "?";
                }
                const auto old=std::exchange(active_,0u);
                key_.clear();
                if (old==id) return picture;
                // A request was superseded: never return its geometry to a new row.
            }
            auto key=source.Key(id);
            if (key.empty()) return {};
            std::string picture;
            if (source.Read(key,true,picture)) return picture;
            active_=id; key_=std::move(key); revision_=source.Revision();
            pollAt_=now+32; forceAt_=now+250; deadline_=now+12000;
            return "?";
        }
    };
}
