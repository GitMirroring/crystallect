/*
# Copyright (C) 2025 Yaroslav Granowski
#
# This file is part of Crystallect.
# Crystallect is free software: you can redistribute it and/or modify it
# under the terms of the GNU General Public License as published
# by the Free Software Foundation, either version 3 of the License,
# or (at your option) any later version.
# Crystallect is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty
# of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
# See the GNU General Public License for more details.
# You should have received a copy of the GNU General Public License along
# with Crystallect. If not, see <https://www.gnu.org/licenses/>.
*/
#ifndef Graniar_Crystallect_Colors_H
#define Graniar_Crystallect_Colors_H

#include <SDL2/SDL.h>

enum{
    AggregatorColor_base,
    AggregatorColor_bg,
    AggregatorColor_bg_sel,
    AggregatorColor_bg_toggled,
    AggregatorColor_bg_toggled_sel,
    AggregatorColor_bg_targetable,
    AggregatorColor_bg_nontargetable,
    AggregatorColor_bg_flagged,
    AggregatorColor_fork_boundary,
    AggregatorColor_node_boundary,
    AggregatorColor_fork_func,
    AggregatorColor_fork_var,
    AggregatorColor_func,
    AggregatorColor_func_nonportable,
    AggregatorColor_func_portable,
    AggregatorColor_func_branched,
    AggregatorColor_func_never,
    AggregatorColor_goal,
    AggregatorColor_goal_never,
    AggregatorColor_var_defined,
    AggregatorColor_var_free,
    AggregatorColor_var_defunct,
    AggregatorColor_var_deleted,
    AggregatorColor_var_error,
    AggregatorColor_var_unassigned,
    AggregatorColorCount
};

extern SDL_Color Aggregator_colors[AggregatorColorCount];

#endif
