/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
#pragma once
#include <juce_graphics/juce_graphics.h>

namespace tg
{
/* a traced chrome toggle: a 40 x 54 unit picture at sc pixels a unit, the switch 5 units above its centre; position
 * 0..positions-1; variant 0..2 (the nut turned its own way); sideways: thrown left / right instead of up / down */
juce::Image renderToggle(float sc, int position, int positions, int variant, juce::Colour panelUnder, bool sideways);
}
