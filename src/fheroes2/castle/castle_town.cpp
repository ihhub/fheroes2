/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2019 - 2026                                             *
 *                                                                         *
 *   Free Heroes2 Engine: http://sourceforge.net/projects/fheroes2         *
 *   Copyright (C) 2009 by Andrey Afletdinov <fheroes2@gmail.com>          *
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

#include <cassert>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>

#include "army.h"
#include "artifact.h"
#include "buildinginfo.h"
#include "captain.h"
#include "castle.h" // IWYU pragma: associated
#include "cursor.h"
#include "dialog.h"
#include "game_assets.h"
#include "game_hotkeys.h"
#include "heroes.h"
#include "heroes_base.h"
#include "heroes_recruits.h"
#include "icn.h"
#include "image.h"
#include "kingdom.h"
#include "localevent.h"
#include "maps_fileinfo.h"
#include "math_base.h"
#include "payment.h"
#include "race.h"
#include "resource.h"
#include "screen.h"
#include "settings.h"
#include "skill.h"
#include "statusbar.h"
#include "tools.h"
#include "translations.h"
#include "ui_button.h"
#include "ui_castle.h"
#include "ui_constants.h"
#include "ui_dialog.h"
#include "ui_kingdom.h"
#include "ui_language.h"
#include "ui_text.h"
#include "ui_tool.h"
#include "world.h"

int Castle::DialogBuyHero( const Heroes * hero ) const
{
    if ( !hero ) {
        return Dialog::CANCEL;
    }

    fheroes2::Display & display = fheroes2::Display::instance();

    // setup cursor
    const CursorRestorer cursorRestorer( true, Cursor::POINTER );

    const int32_t spacer = 10;
    const fheroes2::Sprite & portrait_frame = Assets::getImage( ICN::SURRENDR, 4 );

    const fheroes2::Text recruitHeroText( _( "Recruit Hero" ), fheroes2::FontType::normalYellow() );

    uint32_t count = hero->GetCountArtifacts();
    if ( hero->hasArtifact( Artifact::MAGIC_BOOK ) ) {
        --count;
    }

    std::string str = _( "%{name} is a level %{value} %{race} " );

    if ( count ) {
        str += count > 1 ? _( "with %{count} artifacts." ) : _( "with 1 artifact." );
    }
    else {
        str += _( "without artifacts." );
    }

    StringReplace( str, "%{name}", hero->GetName() );
    StringReplace( str, "%{value}", hero->GetLevel() );
    StringReplace( str, "%{race}", Race::String( hero->GetRace() ) );
    StringReplace( str, "%{count}", count );

    const fheroes2::Text heroDescriptionText( std::move( str ), fheroes2::FontType::normalWhite() );

    Resource::BoxSprite rbs( PaymentConditions::RecruitHero(), fheroes2::boxAreaWidthPx );

    const int32_t dialogHeight = recruitHeroText.height( fheroes2::boxAreaWidthPx ) + spacer + portrait_frame.height() + spacer
                                 + heroDescriptionText.height( fheroes2::boxAreaWidthPx ) + spacer + rbs.GetArea().height;

    const Dialog::FrameBox box( dialogHeight, true );
    const fheroes2::Rect & dialogRoi = box.GetArea();

    recruitHeroText.draw( dialogRoi.x, dialogRoi.y + 2, fheroes2::boxAreaWidthPx, display );

    // portrait and frame
    fheroes2::Point pos{ dialogRoi.x + ( dialogRoi.width - portrait_frame.width() ) / 2, dialogRoi.y + recruitHeroText.height( fheroes2::boxAreaWidthPx ) + spacer };
    fheroes2::Blit( portrait_frame, display, pos.x, pos.y );

    const fheroes2::Rect heroPortraitArea( pos.x, pos.y, portrait_frame.width(), portrait_frame.height() );
    pos.x = pos.x + 5;
    pos.y = pos.y + 6;
    hero->PortraitRedraw( pos.x, pos.y, PORT_BIG, display );

    pos.y += portrait_frame.height() + spacer;
    heroDescriptionText.draw( dialogRoi.x, pos.y + 2, fheroes2::boxAreaWidthPx, display );

    rbs.SetPos( dialogRoi.x, pos.y + heroDescriptionText.height( fheroes2::boxAreaWidthPx ) + spacer );
    rbs.Redraw();

    fheroes2::ButtonGroup buttonGroup( dialogRoi, Dialog::OK | Dialog::CANCEL );
    fheroes2::ButtonBase & buttonOkay = buttonGroup.button( 0 );
    const fheroes2::ButtonBase & buttonCancel = buttonGroup.button( 1 );

    if ( !AllowBuyHero() ) {
        buttonOkay.disable();
    }

    buttonGroup.draw();
    display.render();

    LocalEvent & le = LocalEvent::Get();
    while ( le.HandleEvents() ) {
        const int result = buttonGroup.processEvents();
        if ( result != Dialog::ZERO ) {
            return result;
        }

        if ( le.isMouseRightButtonPressedInArea( heroPortraitArea ) ) {
            Dialog::QuickInfo( *hero );
        }
        else if ( le.isMouseRightButtonPressedInArea( buttonOkay.area() ) ) {
            std::string recruitHero = _( "Recruit %{name} the %{race}" );
            StringReplace( recruitHero, "%{name}", hero->GetName() );
            StringReplace( recruitHero, "%{race}", Race::String( hero->GetRace() ) );
            recruitHero += '.';
            fheroes2::showStandardTextMessage( _( "Okay" ), std::move( recruitHero ), Dialog::ZERO );
        }
        else if ( le.isMouseRightButtonPressedInArea( buttonCancel.area() ) ) {
            fheroes2::showStandardTextMessage( _( "Cancel" ), _( "Exit this menu without doing anything." ), Dialog::ZERO );
        }
    }

    return Dialog::CANCEL;
}

int Castle::DialogBuyCastle( const bool hasButtons /* = true */ ) const
{
    const BuildingInfo info( *this, BUILD_CASTLE );
    return info.DialogBuyBuilding( hasButtons ) ? Dialog::OK : Dialog::CANCEL;
}

Castle::ConstructionDialogResult Castle::_openConstructionDialog( uint32_t & dwellingToBuild )
{
    dwellingToBuild = BUILD_NOTHING;

    // Setup display.
    fheroes2::Display & display = fheroes2::Display::instance();
    const CursorRestorer cursor( true, Cursor::POINTER );
    const fheroes2::ImageRestorer restorer( display,
                                            ( display.width()  - fheroes2::Display::DEFAULT_WIDTH  ) / 2,
                                            ( display.height() - fheroes2::Display::DEFAULT_HEIGHT ) / 2,
                                            fheroes2::Display::DEFAULT_WIDTH,
                                            fheroes2::Display::DEFAULT_HEIGHT );
    const Settings & conf = Settings::Get();
    const bool isEvilInterface = conf.isEvilInterfaceEnabled();
    fheroes2::Blit( Assets::getImage( isEvilInterface ? ICN::CASLWIND_EVIL : ICN::CASLWIND, 0 ), display, restorer.x(), restorer.y() );
    const fheroes2::Point cur( restorer.x(), restorer.y() );

    // Building tiles.
    const auto makeTile = [this, &cur]( BuildingType buildingType, int32_t x, int32_t y ) {
        BuildingInfo building( *this, buildingType );
        building.SetPos( cur.x + x, cur.y + y );
        return building;
    };
    const auto mageGuildInfo = static_cast<BuildingType>( BUILD_MAGEGUILD1 << ( std::max( 1, GetLevelMageGuild() ) - 1 ) );
    const std::array<BuildingInfo, 19> buildings = {
        makeTile( BUILD_CAPTAIN,     444, 165 ),
        makeTile( DWELLING_MONSTER1,   5,   2 ), makeTile( DWELLING_MONSTER2, 149,   2 ), makeTile( DWELLING_MONSTER3,  293,   2 ),
        makeTile( DWELLING_MONSTER4,   5,  77 ), makeTile( DWELLING_MONSTER5, 149,  77 ), makeTile( DWELLING_MONSTER6,  293,  77 ),
        makeTile( mageGuildInfo,       5, 157 ), makeTile( BUILD_TAVERN,      149, 157 ), makeTile( BUILD_THIEVESGUILD, 293, 157 ),
        makeTile( BUILD_SHIPYARD,      5, 232 ), makeTile( BUILD_STATUE,      149, 232 ), makeTile( BUILD_MARKETPLACE,  293, 232 ),
        makeTile( BUILD_WELL,          5, 307 ), makeTile( BUILD_WEL2,        149, 307 ), makeTile( BUILD_SPEC,         293, 307 ),
        makeTile( BUILD_LEFTTURRET,    5, 387 ), makeTile( BUILD_RIGHTTURRET, 149, 387 ), makeTile( BUILD_MOAT,         293, 387 )
    };
    for ( const BuildingInfo & building : buildings) {
        building.Redraw();
    }

    // Castle name and sprite or castle building tile.
    const BuildingInfo & buildingCastle = makeTile(BUILD_CASTLE, 471,  36);
    if ( isCastle() ) {
        DrawImageCastle ( fheroes2::Point { cur.x + 459, cur.y + 6 });
    }
    else {
        buildingCastle.Redraw();
    }
    const fheroes2::Text castleName( GetName(), fheroes2::FontType::smallWhite() );
    castleName.draw( cur.x + 538 - castleName.width() / 2, cur.y + 2, display );

    // Captain panel, army formation and army formation cursor.
    const fheroes2::Sprite & spriteArmySpread  = Assets::getImage( ICN::HSICONS, 9 );
    const fheroes2::Sprite & spriteArmyGrouped = Assets::getImage( ICN::HSICONS, 10 );
    const fheroes2::Rect rectArmySpread ( cur.x + 550, cur.y + 220,
                                          spriteArmySpread .width(), spriteArmySpread .height() );
    const fheroes2::Rect rectArmyGrouped( cur.x + 585, cur.y + 220,
                                          spriteArmyGrouped.width(), spriteArmyGrouped.height() );
    // Large rectangle covering the group of formation buttons
    const fheroes2::Rect rectFormation  ( rectArmySpread.x - 1, rectArmySpread.y - 1,
                                          rectArmyGrouped.x + rectArmyGrouped.width  - rectArmySpread.x + 2,
                                          rectArmyGrouped.y + rectArmyGrouped.height - rectArmySpread.y + 2);

    fheroes2::MovableSprite cursorFormat( Assets::getImage( ICN::HSICONS, 11 ) );
    const auto positionFormationMarker = [&]( bool spread, bool draw ) {
        const auto & area = spread ? rectArmySpread : rectArmyGrouped;
        _army.SetSpreadFormation( spread );
        cursorFormat.setPosition( area.x - 1, area.y - 1 );
        if ( draw ) display.render( rectFormation );
    };

    if ( isBuild( BUILD_CAPTAIN ) ) {
        // Captain stats.
        const auto drawStat = [&display, &cur]( int skill, int value, int32_t y ) {
            const auto font = fheroes2::FontType::smallWhite();
            fheroes2::Text( Skill::Primary::String( skill ), font ).draw( cur.x + 535, cur.y + y, display );
            fheroes2::Text( std::to_string( value ), font ).draw( cur.x + 625, cur.y + y, display );
        };
        drawStat( Skill::Primary::ATTACK,    _captain.GetAttack(),    170 );
        drawStat( Skill::Primary::DEFENSE,   _captain.GetDefense(),   182 );
        drawStat( Skill::Primary::POWER,     _captain.GetPower(),     194 );
        drawStat( Skill::Primary::KNOWLEDGE, _captain.GetKnowledge(), 206 );

        // Army formation controls.
        fheroes2::Copy( spriteArmySpread,  0, 0, display, rectArmySpread  );
        fheroes2::Copy( spriteArmyGrouped, 0, 0, display, rectArmyGrouped );
        positionFormationMarker( _army.isSpreadFormation(), false );
    } else {
        // Hide captain panel behind stone patch.
        const fheroes2::Sprite & backgroundImage = Assets::getImage( isEvilInterface ? ICN::STONEBAK_EVIL : ICN::STONEBAK, 0 );
        fheroes2::Copy( backgroundImage, 530, 163, display, cur.x + 530, cur.y + 163, 110, 84 );
    }

    // Hero recruitment tiles.
    struct HeroTile { Heroes * hero; fheroes2::Rect rect; std::string status; };
    const auto makeHeroTile = [this, &display]( Heroes * hero, fheroes2::Rect rect ) {
        if ( hero ) {
            hero->PortraitRedraw( rect.x, rect.y, PORT_BIG, display );
        }
        else {
            const fheroes2::Sprite & noHeroBackground = Assets::getImage( ICN::STRIP, 3 );
            fheroes2::Copy( noHeroBackground, 0, 0, display, rect.x, rect.y, rect.width, rect.height);
        }
        std::string status;
        bool const enabled = hero && AllowBuyHero( &status );
        if ( !enabled ) {
            const fheroes2::Sprite & spriteDeny = Assets::getImage( ICN::TOWNWIND, 12 );
            fheroes2::Blit( spriteDeny, display, rect.x + rect.width - spriteDeny.width() - 3, rect.y - spriteDeny.height() + 91 );
        } else {
            status = _( "Recruit %{name} the %{race}" );
            StringReplace( status, "%{name}", hero->GetName() );
            StringReplace( status, "%{race}", Race::String( hero->GetRace() ) );
        }
        return HeroTile { hero, rect, status };
    };
    std::array<HeroTile, 2> const heroes = {
        makeHeroTile( GetKingdom().GetRecruits().GetHero1(), fheroes2::Rect( cur.x + 443, cur.y + 260, 102, 93 ) ),
        makeHeroTile( GetKingdom().GetRecruits().GetHero2(), fheroes2::Rect( cur.x + 443, cur.y + 363, 102, 94 ) ),
    };

    // Resource panel and exit button.
    fheroes2::Button buttonExit( cur.x + 553, cur.y + 428, ICN::BUTTON_EXIT_TOWN, 0, 1 );
    const fheroes2::Rect & rectResource = fheroes2::drawResourcePanel( GetKingdom().GetFunds(), display, cur );
    const fheroes2::Rect resActiveArea( rectResource.x, rectResource.y, rectResource.width, buttonExit.area().y - rectResource.y - 3 );
    buttonExit.draw();

    // Navigation and status bar.
    const fheroes2::Sprite & bar = Assets::getImage( ICN::SMALLBAR, 0 );
    StatusBar statusBar;
    fheroes2::Button buttonPrev(        cur.x,                                         cur.y + 461, ICN::SMALLBAR, 1, 2 );
    fheroes2::Copy( bar, 0, 0, display, cur.x + buttonPrev.area().width,               cur.y + 461, bar.width(),      bar.height() );
    statusBar.setRoi(          {        cur.x + buttonPrev.area().width + 16,          cur.y + 461, bar.width() - 32, bar.height() } );
    fheroes2::Button buttonNext(        cur.x + buttonPrev.area().width + bar.width(), cur.y + 461, ICN::SMALLBAR, 3, 4 );

    fheroes2::TimedEventValidator timerPrev( [&buttonPrev]() { return buttonPrev.isPressed(); } );
    buttonPrev.subscribe( &timerPrev );
    fheroes2::TimedEventValidator timerNext( [&buttonNext]() { return buttonNext.isPressed(); } );
    buttonNext.subscribe( &timerNext );

    if ( GetKingdom().GetCastles().size() < 2 ) {
        buttonPrev.disable();
        buttonNext.disable();
    }

    // Carry held paging button state into first rendered frame. Prevents 1-frame button state flicker when paging between towns.
    auto & le = LocalEvent::Get();
    if (le.isMouseLeftButtonPressedAndHeldInArea( buttonPrev.area() ) ) buttonPrev.press();
    if (le.isMouseLeftButtonPressedAndHeldInArea( buttonNext.area() ) ) buttonNext.press();
    buttonPrev.draw();
    buttonNext.draw();

    // Status bar
    std::string defaultTitle( _( "Castle Options. Month: %{month}, Week: %{week}, Day: %{day}" ) );
    StringReplace( defaultTitle, "%{month}", world.GetMonth() );
    StringReplace( defaultTitle, "%{week}",  world.GetWeek() );
    StringReplace( defaultTitle, "%{day}",   world.GetDay() );

    // Draw, handle events.
    display.render( restorer.rect() );
    while ( le.HandleEvents() ) {
        std::string message = defaultTitle;

        // Click + Hold
        buttonPrev.drawOnState( le.isMouseLeftButtonPressedAndHeldInArea( buttonPrev.area() ), display );
        buttonNext.drawOnState( le.isMouseLeftButtonPressedAndHeldInArea( buttonNext.area() ), display );
        buttonExit.drawOnState( le.isMouseLeftButtonPressedAndHeldInArea( buttonExit.area() ), display );

        // Exit
        if ( le.MouseClickLeft( buttonExit.area() ) || Game::HotKeyCloseWindow() ) {
            break;
        }
        if ( le.isMouseRightButtonPressedInArea( buttonExit.area() ) ) {
            fheroes2::showStandardTextMessage( _( "Exit" ), _( "Exit this menu." ), Dialog::ZERO );
        }
        if ( le.isMouseCursorPosInArea( buttonExit.area() ) ) {
            message = _( "Exit Castle Options" );
        }

        // Previous Castle
        if ( buttonPrev.isEnabled()
             && ( le.MouseClickLeft( buttonPrev.area() )
                  || HotKeyPressEvent( Game::HotKeyEvent::DEFAULT_LEFT )
                  || timerPrev.isDelayPassed() ) ) {
            return ConstructionDialogResult::PrevConstructionWindow;
        }
        if ( le.isMouseRightButtonPressedInArea( buttonPrev.area() ) ) {
            fheroes2::showStandardTextMessage( _( "Show previous town" ), _( "Click to show the previous town." ), Dialog::ZERO );
        }
        if ( buttonPrev.isEnabled() && le.isMouseCursorPosInArea( buttonPrev.area() ) ) {
            message = _( "Show previous town" );
        }

        // Next Castle
        if ( buttonNext.isEnabled()
             && ( le.MouseClickLeft( buttonNext.area() )
                  || HotKeyPressEvent( Game::HotKeyEvent::DEFAULT_RIGHT )
                  || timerNext.isDelayPassed() ) ) {
            return ConstructionDialogResult::NextConstructionWindow;
        }
        if ( le.isMouseRightButtonPressedInArea( buttonNext.area() ) ) {
            fheroes2::showStandardTextMessage( _( "Show next town" ), _( "Click to show the next town." ), Dialog::ZERO );
        }
        if ( buttonNext.isEnabled() && le.isMouseCursorPosInArea( buttonNext.area() ) ) {
            message = _( "Show next town" );
        }

        // Resources
        if ( le.MouseClickLeft( resActiveArea ) ) {
            const fheroes2::ButtonRestorer exitRestorer( buttonExit );
            fheroes2::showKingdomIncome( world.GetKingdom( GetColor() ), Dialog::OK );
        }
        if ( le.isMouseRightButtonPressedInArea( resActiveArea ) ) {
            fheroes2::showKingdomIncome( world.GetKingdom( GetColor() ), 0 );
        }
        if ( le.isMouseCursorPosInArea( resActiveArea ) ) {
            message = _( "Show Income" );
        }

        // Build castle hotkey and tile click
        if ( !isCastle() ) {
            if ( HotKeyPressEvent( Game::HotKeyEvent::TOWN_CONSTRUCTION )
                 || le.MouseClickLeft( buildingCastle.GetArea() ) ) {
                const auto buildStatus = CheckBuyBuilding( BUILD_CASTLE );
                if ( buildStatus == BuildingStatus::ALLOW_BUILD
                     || buildStatus == BuildingStatus::LACK_RESOURCES ) {
                    const fheroes2::ButtonRestorer exitRestorer( buttonExit );
                    if ( buildingCastle.DialogBuyBuilding( true ) ) {
                        dwellingToBuild = BUILD_CASTLE;
                        return ConstructionDialogResult::Build;
                    }
                }
            }
            else if ( le.isMouseRightButtonPressedInArea( buildingCastle.GetArea() ) ) {
                buildingCastle.DialogBuyBuilding( false );
            }
            if ( le.isMouseCursorPosInArea( buildingCastle.GetArea() ) ) {
                std::string buildingMessage = buildingCastle.GetConditionDescription();
                if ( !buildingMessage.empty() ) {
                    message = std::move( buildingMessage );
                }
            }
        }

        // Building clicks
        for ( const BuildingInfo & building : buildings ) {
            const uint32_t buildingId = building.getBuilding();
            if ( buildingId != BUILD_NOTHING  // skip necromancer tavern when applicable
                 && le.isMouseCursorPosInArea( building.GetArea() ) ) {
                if ( building.QueueEventProcessing( buttonExit ) ) {
                    dwellingToBuild = buildingId;
                    return ConstructionDialogResult::Build;
                }
                std::string buildingMessage = building.GetConditionDescription();
                if ( !buildingMessage.empty() ) {
                    message = std::move( buildingMessage );
                }
                break;
            }
        }

        // Heroes
        for ( const HeroTile & hero : heroes ) {
            if ( !hero.hero ) continue;
            if ( le.MouseClickLeft( hero.rect ) ) {
                const fheroes2::ButtonRestorer exitRestorer( buttonExit );
                if ( Dialog::OK == DialogBuyHero( hero.hero ) ) {
                    RecruitHero( hero.hero );
                    return ConstructionDialogResult::RecruitHero;
                }
            }
            else if ( le.isMouseRightButtonPressedInArea( hero.rect ) ) {
                LocalEvent::Get().reset();
                hero.hero->OpenDialog( true, true, false, false, false, false, fheroes2::getLanguageFromAbbreviation( conf.getGameLanguage() ) );
                // Use half fade if game resolution is not 640x480.
                fheroes2::fadeInDisplay( restorer.rect(), !display.isDefaultSize() );
                break;
            }
            if ( le.isMouseCursorPosInArea( hero.rect ) ) {
                message = hero.status;
            }
        }

        // Captain status and formation controls
        if ( isBuild( BUILD_CAPTAIN ) ) {
            if ( le.MouseClickLeft( rectArmySpread ) && !_army.isSpreadFormation() ) {
                positionFormationMarker( true, true );
            } else if ( le.MouseClickLeft( rectArmyGrouped ) && _army.isSpreadFormation() ) {
                positionFormationMarker( false, true );
            } else if ( le.isMouseRightButtonPressedInArea( rectArmySpread ) ) {
                fheroes2::showStandardTextMessage( _( "Spread Formation" ),
                    _("'Spread' combat formation spreads the castle's units from the top to the bottom of the battlefield, with at least one empty space between each unit."), Dialog::ZERO );
            } else if ( le.isMouseRightButtonPressedInArea( rectArmyGrouped ) ) {
                fheroes2::showStandardTextMessage( _( "Grouped Formation" ),
                    _("'Grouped' combat formation bunches the castle's units together in the center of the castle's side of the battlefield."), Dialog::ZERO );
            }
            if ( le.isMouseCursorPosInArea( rectArmySpread ) ) {
                message = _( "Set garrison combat formation to 'Spread'" );
            } else if ( le.isMouseCursorPosInArea( rectArmyGrouped ) ) {
                message = _( "Set garrison combat formation to 'Grouped'" );
            }
        }

        // Hover
        statusBar.ShowMessage( message );
    }

    return ConstructionDialogResult::DoNothing;
}
