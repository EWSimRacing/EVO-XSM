// EVO-XSM by EWSimRacing LLC. See LICENSE and ATTRIBUTION.md in the SDK.
// SPDX-License-Identifier: LicenseRef-EVO-XSM-Attribution-1.0
#pragma once
#include <array>
#include <cstddef>

namespace evo {
enum class Page { missing, busy, ready };

// The producer can change bytes without advancing the packet number.
template<std::size_t N, class Copy>
Page stable_page(std::array<char,N>& dst, Copy copy) {
    std::array<char,N> first, second;
    for (int attempt=0; attempt<3; ++attempt) {
        copy(first);
        copy(second);
        if (first==second) {
            dst=first;
            return Page::ready;
        }
    }
    return Page::busy;
}
}
