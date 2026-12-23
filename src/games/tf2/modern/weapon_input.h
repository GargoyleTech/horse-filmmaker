#pragma once

namespace SfmTf
{
    // The TF branch uses bits 0..25 of the existing 32-bit CUserCmd buttons.
    constexpr int InspectButton = 1 << 26;
}
