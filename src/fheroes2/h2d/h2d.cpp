/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2021 - 2026                                             *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/

#include "h2d.h"

#include <functional>
#include <set>
#include <stdexcept>

#include "h2d_file.h"
#include "logging.h"
#include "settings.h"
#include "system.h"

namespace
{
    const std::set<std::string, std::less<>> resurrectionH2DFileListSample{
        "abandoned_mine_crack.image",
        "abandoned_mine_desert.image",
        "abandoned_mine_lava.image",
        "abandoned_mine_rock.image",
        "abandoned_mine_snow.image",
        "abandoned_mine_swamp.image",
        "adventure-map-grass-cave-diff-01.image",
        "adventure-map-grass-cave-diff-02.image",
        "barbarian_castle_captain_quarter_left_side.image",
        "barrel_animation_0.image",
        "barrel_animation_1.image",
        "barrel_animation_2.image",
        "barrel_animation_3.image",
        "barrel_animation_4.image",
        "barrel_animation_5.image",
        "black_cat.image",
        "black_cat_animation_0.image",
        "black_cat_animation_1.image",
        "black_cat_animation_2.image",
        "black_cat_animation_3.image",
        "black_cat_animation_4.image",
        "black_cat_animation_5.image",
        "book_corner.image",
        "circular_stone_liths_center.image",
        "circular_stone_liths_left.image",
        "circular_stone_liths_top.image",
        "graphics_option_icon.image",
        "hotkeys_option_icon.image",
        "keyboard_button_pressed_evil.image",
        "keyboard_button_pressed_good.image",
        "keyboard_button_released_evil.image",
        "keyboard_button_released_good.image",
        "knight_castle_left_farm.image",
        "lean-to-diff-part1.image",
        "lean-to-diff-part2.image",
        // TODO: rename maelstrom into abyss.
        "maelstrom_animation_0_x0_y0.image",
        "maelstrom_animation_0_x0_y1.image",
        "maelstrom_animation_0_x1_y0.image",
        "maelstrom_animation_0_x1_y1.image",
        "maelstrom_animation_0_x2_y0.image",
        "maelstrom_animation_0_x2_y1.image",
        "maelstrom_animation_0_x3_y0.image",
        "maelstrom_animation_0_x3_y1.image",
        "maelstrom_animation_1_x0_y0.image",
        "maelstrom_animation_1_x0_y1.image",
        "maelstrom_animation_1_x1_y0.image",
        "maelstrom_animation_1_x1_y1.image",
        "maelstrom_animation_1_x2_y0.image",
        "maelstrom_animation_1_x2_y1.image",
        "maelstrom_animation_1_x3_y0.image",
        "maelstrom_animation_1_x3_y1.image",
        "maelstrom_animation_10_x0_y0.image",
        "maelstrom_animation_10_x0_y1.image",
        "maelstrom_animation_10_x1_y0.image",
        "maelstrom_animation_10_x1_y1.image",
        "maelstrom_animation_10_x2_y0.image",
        "maelstrom_animation_10_x2_y1.image",
        "maelstrom_animation_10_x3_y0.image",
        "maelstrom_animation_10_x3_y1.image",
        "maelstrom_animation_11_x0_y0.image",
        "maelstrom_animation_11_x0_y1.image",
        "maelstrom_animation_11_x1_y0.image",
        "maelstrom_animation_11_x1_y1.image",
        "maelstrom_animation_11_x2_y0.image",
        "maelstrom_animation_11_x2_y1.image",
        "maelstrom_animation_11_x3_y0.image",
        "maelstrom_animation_11_x3_y1.image",
        "maelstrom_animation_2_x0_y0.image",
        "maelstrom_animation_2_x0_y1.image",
        "maelstrom_animation_2_x1_y0.image",
        "maelstrom_animation_2_x1_y1.image",
        "maelstrom_animation_2_x2_y0.image",
        "maelstrom_animation_2_x2_y1.image",
        "maelstrom_animation_2_x3_y0.image",
        "maelstrom_animation_2_x3_y1.image",
        "maelstrom_animation_3_x0_y0.image",
        "maelstrom_animation_3_x0_y1.image",
        "maelstrom_animation_3_x1_y0.image",
        "maelstrom_animation_3_x1_y1.image",
        "maelstrom_animation_3_x2_y0.image",
        "maelstrom_animation_3_x2_y1.image",
        "maelstrom_animation_3_x3_y0.image",
        "maelstrom_animation_3_x3_y1.image",
        "maelstrom_animation_4_x0_y0.image",
        "maelstrom_animation_4_x0_y1.image",
        "maelstrom_animation_4_x1_y0.image",
        "maelstrom_animation_4_x1_y1.image",
        "maelstrom_animation_4_x2_y0.image",
        "maelstrom_animation_4_x2_y1.image",
        "maelstrom_animation_4_x3_y0.image",
        "maelstrom_animation_4_x3_y1.image",
        "maelstrom_animation_5_x0_y0.image",
        "maelstrom_animation_5_x0_y1.image",
        "maelstrom_animation_5_x1_y0.image",
        "maelstrom_animation_5_x1_y1.image",
        "maelstrom_animation_5_x2_y0.image",
        "maelstrom_animation_5_x2_y1.image",
        "maelstrom_animation_5_x3_y0.image",
        "maelstrom_animation_5_x3_y1.image",
        "maelstrom_animation_6_x0_y0.image",
        "maelstrom_animation_6_x0_y1.image",
        "maelstrom_animation_6_x1_y0.image",
        "maelstrom_animation_6_x1_y1.image",
        "maelstrom_animation_6_x2_y0.image",
        "maelstrom_animation_6_x2_y1.image",
        "maelstrom_animation_6_x3_y0.image",
        "maelstrom_animation_6_x3_y1.image",
        "maelstrom_animation_7_x0_y0.image",
        "maelstrom_animation_7_x0_y1.image",
        "maelstrom_animation_7_x1_y0.image",
        "maelstrom_animation_7_x1_y1.image",
        "maelstrom_animation_7_x2_y0.image",
        "maelstrom_animation_7_x2_y1.image",
        "maelstrom_animation_7_x3_y0.image",
        "maelstrom_animation_7_x3_y1.image",
        "maelstrom_animation_8_x0_y0.image",
        "maelstrom_animation_8_x0_y1.image",
        "maelstrom_animation_8_x1_y0.image",
        "maelstrom_animation_8_x1_y1.image",
        "maelstrom_animation_8_x2_y0.image",
        "maelstrom_animation_8_x2_y1.image",
        "maelstrom_animation_8_x3_y0.image",
        "maelstrom_animation_8_x3_y1.image",
        "maelstrom_animation_9_x0_y0.image",
        "maelstrom_animation_9_x0_y1.image",
        "maelstrom_animation_9_x1_y0.image",
        "maelstrom_animation_9_x1_y1.image",
        "maelstrom_animation_9_x2_y0.image",
        "maelstrom_animation_9_x2_y1.image",
        "maelstrom_animation_9_x3_y0.image",
        "maelstrom_animation_9_x3_y1.image",
        "maelstrom_close_animation_0_x0_y0.image",
        "maelstrom_close_animation_0_x0_y1.image",
        "maelstrom_close_animation_0_x1_y0.image",
        "maelstrom_close_animation_0_x1_y1.image",
        "maelstrom_close_animation_1_x0_y0.image",
        "maelstrom_close_animation_1_x0_y1.image",
        "maelstrom_close_animation_1_x1_y0.image",
        "maelstrom_close_animation_1_x1_y1.image",
        "maelstrom_close_animation_2_x0_y0.image",
        "maelstrom_close_animation_2_x0_y1.image",
        "maelstrom_close_animation_2_x1_y0.image",
        "maelstrom_close_animation_2_x1_y1.image",
        "maelstrom_close_animation_3_x0_y0.image",
        "maelstrom_close_animation_3_x0_y1.image",
        "maelstrom_close_animation_3_x1_y0.image",
        "maelstrom_close_animation_3_x1_y1.image",
        "maelstrom_close_animation_4_x0_y0.image",
        "maelstrom_close_animation_4_x0_y1.image",
        "maelstrom_close_animation_4_x1_y0.image",
        "maelstrom_close_animation_4_x1_y1.image",
        "maelstrom_close_animation_5_x0_y0.image",
        "maelstrom_close_animation_5_x0_y1.image",
        "maelstrom_close_animation_5_x1_y0.image",
        "maelstrom_close_animation_5_x1_y1.image",
        "maelstrom_close_animation_6_x0_y0.image",
        "maelstrom_close_animation_6_x0_y1.image",
        "maelstrom_close_animation_6_x1_y0.image",
        "maelstrom_close_animation_6_x1_y1.image",
        "main_menu_editor_highlighted_button.image",
        "main_menu_editor_icon.image",
        "main_menu_editor_pressed_button.image",
        "main_menu_editor_released_button.image",
        "market_icon_evil.image",
        "market_icon_good.image",
        "mass-dispel-contour.image",
        "mercenary_camp_snow_-2.image",
        "mercenary_camp_snow_-1.image",
        "mercenary_camp_snow_0.image",
        "mercenary_camp_snow_+1.image",
        "missing_sphinx_part.image",
        "monocle.image",
        "observation_tower_desert_bottom_part.image",
        "observation_tower_desert_right_part.image",
        "observation_tower_generic_bottom_part.image",
        "observation_tower_snow_bottom_part.image",
        "observation_tower_snow_right_part.image",
        "observation_tower_snow_top_part.image",
        "petrification_spell_icon.image",
        "petrification_spell_icon_mini.image",
        "resolution_option_icon.image",
        "sleeping_hero_icon_normal.image",
        "sleeping_hero_icon_small_good.image",
        "sleeping_hero_icon_small_evil.image",
        "sorceress_castle_captain_quarter_left_side.image",
        // TODO: rename steaming scroll into scroll of the depth.
        "steaming-scroll-artifact.image",
        "steaming-scroll-artifact-small.image",
        "steaming-scroll-adv-artifact-main.image",
        "steaming-scroll-adv-artifact-shadow.image",
        "swordsman_walking_frame_extra_part.image",
        "swordsman_walking_frame_extra_part_mask.image",
        "toggle-all-off-pressed.image",
        "toggle-all-off-released.image",
        "toggle-all-on-pressed.image",
        "toggle-all-on-released.image",
        "townbkg2_fix.image",
        "twnsspec_fix.image",
        "underwater_battlefield_bubbles_1.image",
        "underwater_battlefield_bubbles_10.image",
        "underwater_battlefield_bubbles_11.image",
        "underwater_battlefield_bubbles_12.image",
        "underwater_battlefield_bubbles_13.image",
        "underwater_battlefield_bubbles_14.image",
        "underwater_battlefield_bubbles_15.image",
        "underwater_battlefield_bubbles_16.image",
        "underwater_battlefield_bubbles_17.image",
        "underwater_battlefield_bubbles_18.image",
        "underwater_battlefield_bubbles_19.image",
        "underwater_battlefield_bubbles_2.image",
        "underwater_battlefield_bubbles_20.image",
        "underwater_battlefield_bubbles_21.image",
        "underwater_battlefield_bubbles_22.image",
        "underwater_battlefield_bubbles_23.image",
        "underwater_battlefield_bubbles_24.image",
        "underwater_battlefield_bubbles_3.image",
        "underwater_battlefield_bubbles_4.image",
        "underwater_battlefield_bubbles_5.image",
        "underwater_battlefield_bubbles_6.image",
        "underwater_battlefield_bubbles_7.image",
        "underwater_battlefield_bubbles_8.image",
        "underwater_battlefield_bubbles_9.image",
        "witch_doctor_hut_snow_bottom_part.image",
        "witch_doctor_hut_snow_top_part.image",
        "wizard_bay_diff_to_twnzdock.image",
        "wizard_bay_diff_to_twnzdock_animation_0.image",
        "wizard_bay_diff_to_twnzdock_animation_1.image",
        "wizard_bay_diff_to_twnzdock_animation_2.image",
        "wizard_bay_diff_to_twnzdock_animation_3.image",
        "wizard_bay_diff_to_twnzdock_animation_4.image",
    };

    fheroes2::H2DReader reader;

    bool getH2DFilePath( const std::string & fileName, std::string & path )
    {
#if defined( MACOS_APP_BUNDLE )
        return Settings::findFile( "h2d", fileName, path );
#else
        return Settings::findFile( System::concatPath( "files", "data" ), fileName, path );
#endif
    }
}

namespace fheroes2::h2d
{
    H2DInitializer::H2DInitializer()
    {
        const std::string fileName{ "resurrection.h2d" };

        std::string filePath;
        if ( !getH2DFilePath( fileName, filePath ) ) {
            const std::string errorMessage{ "The '" + fileName + "' file was not found." };

            VERBOSE_LOG( errorMessage )
            throw std::logic_error( errorMessage );
        }

        if ( !reader.open( filePath ) ) {
            const std::string errorMessage{ "The '" + filePath + "' file cannot be opened." };

            VERBOSE_LOG( errorMessage )
            throw std::logic_error( errorMessage );
        }

        if ( reader.getAllFileNames() != resurrectionH2DFileListSample ) {
            const std::string errorMessage{ "The list of files contained in '" + filePath
                                            + "' does not match the sample. Make sure that you are using the latest version of the '" + fileName + "' file." };

            VERBOSE_LOG( errorMessage )
            throw std::logic_error( errorMessage );
        }
    }

    bool readImage( const std::string & name, Sprite & image )
    {
        return readImageFromH2D( reader, name, image );
    }
}
