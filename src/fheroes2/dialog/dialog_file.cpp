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

#include "dialog_file.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "campaign_data.h"
#include "campaign_savedata.h"
#include "campaign_scenariodata.h"
#include "color.h"
#include "cursor.h"
#include "dialog.h"
#include "game.h"
#include "game_exit.h"
#include "game_hotkeys.h"
#include "game_interface.h"
#include "game_io.h"
#include "game_mode.h"
#include "icn.h"
#include "localevent.h"
#include "maps_fileinfo.h"
#include "players.h"
#include "screen.h"
#include "settings.h"
#include "tools.h"
#include "translations.h"
#include "ui_button.h"
#include "ui_dialog.h"
#include "ui_window.h"
#include "world.h"

namespace
{
    bool isRestartAvailable( const Settings & config )
    {
        if ( config.isCampaignGameType() ) {
            const Campaign::CampaignSaveData & campaignSaveData = Campaign::CampaignSaveData::Get();
            const int chosenCampaignID = campaignSaveData.getCampaignID();
            const Campaign::CampaignData & campaignData = Campaign::CampaignData::getCampaignData( chosenCampaignID );
            const Campaign::ScenarioInfoId & currentScenarioInfoId = campaignSaveData.getCurrentScenarioInfoId();
            assert( currentScenarioInfoId.scenarioId >= 0 );

            const std::vector<Campaign::ScenarioData> & scenarios = campaignData.getAllScenarios();

            assert( scenarios.size() > static_cast<size_t>( currentScenarioInfoId.scenarioId ) );
            const Campaign::ScenarioData & scenario = scenarios[currentScenarioInfoId.scenarioId];

            return scenario.isMapFilePresent();
        }

        const size_t humanPlayerCount{ PlayerColorsVector( Players::HumanColors() ).size() };
        if ( humanPlayerCount == 0 ) {
            return false;
        }

        const MapsFileInfoList maps = Maps::getAllMapFileInfos( static_cast<uint8_t>( humanPlayerCount ) );
        if ( maps.empty() ) {
            return false;
        }

        const auto & mapInfo = config.getCurrentMapInfo();
        const auto iter = std::find_if( maps.begin(), maps.end(),
                                        [&mapInfo]( const Maps::FileInfo & info ) { return info.name == mapInfo.name && info.filename == mapInfo.filename; } );

        return ( iter != maps.end() );
    }

    void showCorruptedMapMessage( const Maps::FileInfo & mapInfo )
    {
        std::string description = _( "The map '%{map-name}' with a filename '%{file-name}' is corrupted or doesn't exist." );
        StringReplace( description, "%{map-name}", mapInfo.name );
        StringReplace( description, "%{file-name}", mapInfo.filename );

        fheroes2::showStandardTextMessage( _( "Warning" ), std::move( description ), Dialog::OK );
    }

    fheroes2::GameMode selectFileOption()
    {
        // setup cursor
        const CursorRestorer cursorRestorer( true, Cursor::POINTER );

        fheroes2::Display & display = fheroes2::Display::instance();

        const auto & config = Settings::Get();
        const bool isEvilInterface = config.isEvilInterfaceEnabled();
        const int bigButtonsICN = isEvilInterface ? ICN::BUTTONS_FILE_DIALOG_EVIL : ICN::BUTTONS_FILE_DIALOG_GOOD;
        fheroes2::ButtonGroup optionButtons( bigButtonsICN );
        fheroes2::StandardWindow background( optionButtons, false, 0, display );

        const fheroes2::ButtonBase & newGameButton = optionButtons.button( 0 );
        const fheroes2::ButtonBase & loadGameButton = optionButtons.button( 1 );
        const fheroes2::ButtonBase & restartGameButton = optionButtons.button( 2 );
        const fheroes2::ButtonBase & saveGameButton = optionButtons.button( 3 );
        const fheroes2::ButtonBase & quickSaveButton = optionButtons.button( 4 );
        const fheroes2::ButtonBase & quitButton = optionButtons.button( 5 );

        background.renderSymmetricButtons( optionButtons, 0, false );

        fheroes2::Button buttonCancel;

        background.renderButton( buttonCancel, isEvilInterface ? ICN::BUTTON_SMALL_CANCEL_EVIL : ICN::BUTTON_SMALL_CANCEL_GOOD, 0, 1, { 0, 11 },
                                 fheroes2::StandardWindow::Padding::BOTTOM_CENTER );

        display.render( background.totalArea() );

        fheroes2::GameMode result = fheroes2::GameMode::CANCEL;

        LocalEvent & le = LocalEvent::Get();

        // dialog menu loop
        while ( le.HandleEvents() ) {
            optionButtons.drawOnState( le );
            buttonCancel.drawOnState( le.isMouseLeftButtonPressedAndHeldInArea( buttonCancel.area() ) );

            if ( le.MouseClickLeft( newGameButton.area() ) || Game::HotKeyPressEvent( Game::HotKeyEvent::MAIN_MENU_NEW_GAME ) ) {
                if ( Interface::AdventureMap::Get().EventNewGame() == fheroes2::GameMode::NEW_GAME ) {
                    result = fheroes2::GameMode::NEW_GAME;
                    break;
                }
            }
            else if ( le.MouseClickLeft( loadGameButton.area() ) || Game::HotKeyPressEvent( Game::HotKeyEvent::MAIN_MENU_LOAD_GAME ) ) {
                if ( Interface::AdventureMap::Get().EventLoadGame() == fheroes2::GameMode::LOAD_GAME ) {
                    result = fheroes2::GameMode::LOAD_GAME;
                    break;
                }
            }
            else if ( le.MouseClickLeft( restartGameButton.area() ) ) {
                if ( Dialog::restartGame( result ) ) {
                    break;
                }
            }
            else if ( le.MouseClickLeft( saveGameButton.area() ) || Game::HotKeyPressEvent( Game::HotKeyEvent::WORLD_SAVE_GAME ) ) {
                // Special case: since we show a window about file saving we don't want to display the current dialog anymore.
                background.hideWindow();
                display.updateNextRenderRoi( background.totalArea() );

                return Interface::AdventureMap::Get().EventSaveGame();
            }
            else if ( le.MouseClickLeft( quickSaveButton.area() ) ) {
                if ( !Game::QuickSave() ) {
                    fheroes2::showStandardTextMessage( "", _( "There was an issue during saving." ), Dialog::OK );
                }

                break;
            }

            if ( le.MouseClickLeft( quitButton.area() ) || Game::HotKeyPressEvent( Game::HotKeyEvent::GLOBAL_APP_QUIT ) ) {
                if ( Game::processExitEvent() == fheroes2::GameMode::QUIT_GAME ) {
                    result = fheroes2::GameMode::QUIT_GAME;
                    break;
                }
            }
            else if ( le.MouseClickLeft( buttonCancel.area() ) || Game::HotKeyCloseWindow() ) {
                break;
            }

            if ( le.isMouseRightButtonPressedInArea( newGameButton.area() ) ) {
                fheroes2::showStandardTextMessage( _( "New Game" ), _( "Start a single or multi-player game." ), Dialog::ZERO );
            }
            else if ( le.isMouseRightButtonPressedInArea( loadGameButton.area() ) ) {
                fheroes2::showStandardTextMessage( _( "Load Game" ), _( "Load a previously saved game." ), Dialog::ZERO );
            }
            else if ( le.isMouseRightButtonPressedInArea( restartGameButton.area() ) ) {
                fheroes2::showStandardTextMessage( _( "Restart Game" ), _( "Restart the scenario." ), Dialog::ZERO );
            }
            else if ( le.isMouseRightButtonPressedInArea( saveGameButton.area() ) ) {
                fheroes2::showStandardTextMessage( _( "Save Game" ), _( "Save the current game." ), Dialog::ZERO );
            }
            else if ( le.isMouseRightButtonPressedInArea( quickSaveButton.area() ) ) {
                fheroes2::showStandardTextMessage( _( "Quick Save" ), _( "Save the current game without name selection." ), Dialog::ZERO );
            }
            else if ( le.isMouseRightButtonPressedInArea( quitButton.area() ) ) {
                fheroes2::showStandardTextMessage( _( "Quit" ), _( "Quit out of Heroes of Might and Magic II." ), Dialog::ZERO );
            }
            else if ( le.isMouseRightButtonPressedInArea( buttonCancel.area() ) ) {
                fheroes2::showStandardTextMessage( _( "Cancel" ), _( "Exit this menu without doing anything." ), Dialog::ZERO );
            }
        }

        return result;
    }
}

fheroes2::GameMode Dialog::FileOptions()
{
    return selectFileOption();
}

bool Dialog::restartGame( fheroes2::GameMode & mode )
{
    Settings & config = Settings::Get();
    const auto & mapInfo = config.getCurrentMapInfo();

    if ( !isRestartAvailable( config ) ) {
        showCorruptedMapMessage( mapInfo );
        return false;
    }

    if ( config.isCampaignGameType() ) {
        if ( fheroes2::showStandardTextMessage( _( "Restart Game" ), _( "Are you sure you want to restart this scenario?" ), Dialog::YES | Dialog::NO ) == Dialog::NO ) {
            return false;
        }

        const Campaign::CampaignSaveData & campaignSaveData = Campaign::CampaignSaveData::Get();
        mode = Game::startCampaignScenario( campaignSaveData.getDifficulty(), true, campaignSaveData.getCurrentScenarioBonusId() );
        return true;
    }

    const size_t humanPlayerCount{ PlayerColorsVector( Players::HumanColors() ).size() };
    if ( humanPlayerCount == 0 ) {
        showCorruptedMapMessage( mapInfo );
        return false;
    }

    const MapsFileInfoList maps = Maps::getAllMapFileInfos( static_cast<uint8_t>( humanPlayerCount ) );
    if ( maps.empty() ) {
        showCorruptedMapMessage( mapInfo );
        return false;
    }

    const auto iter
        = std::find_if( maps.begin(), maps.end(), [&mapInfo]( const Maps::FileInfo & info ) { return info.name == mapInfo.name && info.filename == mapInfo.filename; } );

    if ( iter == maps.end() ) {
        showCorruptedMapMessage( mapInfo );
        return false;
    }

    if ( fheroes2::showStandardTextMessage( _( "Restart Game" ), _( "Are you sure you want to restart this scenario?" ), Dialog::YES | Dialog::NO ) == Dialog::NO ) {
        return false;
    }

    Players & players = config.GetPlayers();

    std::vector<Player> currentPlayers;
    for ( const auto * player : players ) {
        currentPlayers.emplace_back( *player );
    }

    config.setCurrentMapInfo( *iter );

    // It is a known limitation at the moment that if a player had a random race at the start, this won't apply.
    // This is due to a fact that the random race information is not saved anywhere except a static variable inside game_scenarioinfo.cppf file.
    //
    // TODO: add random race information (more specifically race chosen at the start of scenario) into save files.
    assert( players.size() == currentPlayers.size() );
    for ( size_t i = 0; i < players.size(); ++i ) {
        players[i]->SetRace( currentPlayers[i].GetRace() );
        players[i]->SetControl( currentPlayers[i].GetControl() );
        players[i]->SetFriends( currentPlayers[i].GetFriends() );
        players[i]->SetName( currentPlayers[i].GetName() );
        players[i]->setHandicapStatus( currentPlayers[i].getHandicapStatus() );
    }

    config.GetPlayers().SetStartGame();

    // Make sure to remove Save file loaded flag.
    config.SetGameType( config.GameType() & ( ~Game::TYPE_LOADFILE ) );

    if ( mapInfo.version == GameVersion::SUCCESSION_WARS || mapInfo.version == GameVersion::PRICE_OF_LOYALTY ) {
        if ( world.LoadMapMP2( mapInfo.filename, ( mapInfo.version == GameVersion::SUCCESSION_WARS ) ) ) {
            mode = fheroes2::GameMode::START_GAME;
            return true;
        }

        showCorruptedMapMessage( mapInfo );
        mode = fheroes2::GameMode::MAIN_MENU;
        return false;
    }

    assert( mapInfo.version == GameVersion::RESURRECTION );
    if ( world.loadResurrectionMap( mapInfo.filename ) ) {
        mode = fheroes2::GameMode::START_GAME;
        return true;
    }

    showCorruptedMapMessage( mapInfo );
    mode = fheroes2::GameMode::MAIN_MENU;
    return false;
}
