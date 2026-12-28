#pragma once
#include <cstdint>
#include <string>
namespace AIE::Fusion {
    struct HudSource {
        bool Available() const;
        std::uint64_t Revision() const;
        std::string Key(std::uint32_t baseFormID) const;
        bool Read(const std::string& key, bool wantGeometry, std::string& picture) const;
        void Pump() const;
    };
}
