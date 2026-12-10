/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2023 - 2026                                             *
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

#include "editor_object_popup_window.h"

#include <array>
#include <cassert>
#include <cstdint>
#include <map>
#include <optional>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

#include "artifact.h"
#include "color.h"
#include "editor_interface.h"
#include "game_string.h"
#include "ground.h"
#include "interface_gamearea.h"
#include "logging.h"
#include "map_format_info.h"
#include "map_object_info.h"
#include "maps.h"
#include "maps_tiles.h"
#include "monster.h"
#include "mp2.h"
#include "race.h"
#include "resource.h"
#include "tools.h"
#include "translations.h"
#include "ui_map_interface.h"
#include "ui_text.h"
#include "world.h"

namespace
{
    bool isEqual( const Maps::LayeredObjectPartInfo & info, const Maps::ObjectPart & part )
    {
        return info.icnIndex == part.icnIndex && info.icnType == part.icnType;
    }

    std::string getCapturableObjectInfo( const Maps::Tile & tile, const Maps::Map_Format::MapFormat & mapFormat, const MP2::MapObjectType type,
                                         const Maps::ObjectGroup group )
    {
        for ( const auto & info : Maps::getObjectsByGroup( group ) ) {
            assert( !info.groundLevelParts.empty() );

            if ( info.objectType == type && isEqual( info.groundLevelParts.front(), tile.getMainObjectPart() ) ) {
                const auto iter = mapFormat.capturableObjectsMetadata.find( tile.getMainObjectPart()._uid );
                if ( iter != mapFormat.capturableObjectsMetadata.end() ) {
                    assert( iter->second.ownerColor != PlayerColor::NONE );
                    std::string message = _( "editor|%{object}\n(%{color} player)" );
                    StringReplace( message, "%{object}", MP2::StringObject( type ) );
                    StringReplace( message, "%{color}", Color::String( iter->second.ownerColor ) );

                    return message;
                }

                return MP2::StringObject( type );
            }
        }

        return {};
    }

    template <typename T>
    std::vector<fheroes2::LocalizedString> getTextObjectInfo( const Maps::Tile & tile, const Maps::Map_Format::MapFormat & mapFormat, const MP2::MapObjectType type,
                                                              const Maps::ObjectGroup group, const std::map<uint32_t, T> & metadata )
    {
        for ( const auto & info : Maps::getObjectsByGroup( group ) ) {
            assert( !info.groundLevelParts.empty() );

            if ( info.objectType == type && isEqual( info.groundLevelParts.front(), tile.getMainObjectPart() ) ) {
                const auto iter = metadata.find( tile.getMainObjectPart()._uid );
                if ( iter != metadata.end() && iter->second != T{} ) {
                    return { { MP2::StringObject( type ) + std::string( "\n\n" ), std::nullopt }, { iter->second.message, mapFormat.mainLanguage } };
                }

                return { { MP2::StringObject( type ), std::nullopt } };
            }
        }

        return {};
    }

    std::vector<fheroes2::LocalizedString> getObjectInfoText( const Maps::Tile & tile, const Maps::Map_Format::MapFormat & mapFormat )
    {
        const MP2::MapObjectType type = tile.getMainObjectType();
        switch ( type ) {
        case MP2::OBJ_NONE:
            if ( tile.isRoad() ) {
                return { { _( "Road" ), std::nullopt } };
            }

            return { { Maps::Ground::String( tile.GetGround() ), std::nullopt } };
        case MP2::OBJ_RESOURCE: {
            for ( const auto & info : Maps::getObjectsByGroup( Maps::ObjectGroup::ADVENTURE_TREASURES ) ) {
                assert( !info.groundLevelParts.empty() );

                if ( info.objectType == type && isEqual( info.groundLevelParts.front(), tile.getMainObjectPart() ) ) {
                    const auto iter = mapFormat.valueMetadata.find( tile.getMainObjectPart()._uid );
                    if ( iter != mapFormat.valueMetadata.end() && iter->second.count > 0 ) {
                        std::string message = _( "editor|%{count} %{resource}" );
                        StringReplace( message, "%{count}", iter->second.count );
                        StringReplace( message, "%{resource}", Resource::String( static_cast<int32_t>( info.metadata[0] ) ) );

                        return { { message, std::nullopt } };
                    }

                    return { { Resource::String( static_cast<int32_t>( info.metadata[0] ) ), std::nullopt } };
                }
            }

            // This is an invalid object!
            assert( 0 );
            break;
        }
        case MP2::OBJ_MAELSTROM: {
            for ( const auto & info : Maps::getObjectsByGroup( Maps::ObjectGroup::ADVENTURE_WATER ) ) {
                assert( !info.groundLevelParts.empty() );

                if ( info.objectType != type ) {
                    continue;
                }

                // Maelstrom object has 4 action parts so we need to check all of them.
                bool objectFound{ false };
                for ( const auto & part : info.groundLevelParts ) {
                    if ( part.objectType != type ) {
                        continue;
                    }

                    if ( isEqual( part, tile.getMainObjectPart() ) ) {
                        objectFound = true;
                        break;
                    }
                }

                if ( !objectFound ) {
                    continue;
                }

                const auto iter = mapFormat.valueMetadata.find( tile.getMainObjectPart()._uid );
                if ( iter != mapFormat.valueMetadata.end() && iter->second.count > 0 ) {
                    std::string message = _( "editor|%{object}\nRadius %{radius}" );
                    StringReplace( message, "%{object}", MP2::StringObject( MP2::OBJ_MAELSTROM ) );
                    StringReplace( message, "%{radius}", iter->second.count );

                    return { { message, std::nullopt } };
                }

                return { { MP2::StringObject( type ), std::nullopt } };
            }

            // This is an invalid object!
            assert( 0 );
            break;
        }
        case MP2::OBJ_ARTIFACT: {
            for ( const auto & info : Maps::getObjectsByGroup( Maps::ObjectGroup::ADVENTURE_ARTIFACTS ) ) {
                assert( !info.groundLevelParts.empty() );

                if ( info.objectType == type && isEqual( info.groundLevelParts.front(), tile.getMainObjectPart() ) ) {
                    return { { MP2::StringObject( type ) + std::string( "\n" ) + Artifact( static_cast<int32_t>( info.metadata[0] ) ).GetName(), std::nullopt } };
                }
            }

            // This is an invalid object!
            assert( 0 );
            break;
        }
        case MP2::OBJ_MONSTER: {
            for ( const auto & info : Maps::getObjectsByGroup( Maps::ObjectGroup::MONSTERS ) ) {
                assert( !info.groundLevelParts.empty() );

                if ( info.objectType == type && isEqual( info.groundLevelParts.front(), tile.getMainObjectPart() ) ) {
                    const auto iter = mapFormat.monsterMetadata.find( tile.getMainObjectPart()._uid );
                    if ( iter != mapFormat.monsterMetadata.end() && iter->second.count > 0 ) {
                        const int32_t monsterCount = iter->second.count;
                        std::string message = "%{count} %{monster}";
                        StringReplace( message, "%{count}", monsterCount );

                        if ( monsterCount == 1 ) {
                            StringReplace( message, "%{monster}", Monster( static_cast<int32_t>( info.metadata[0] ) ).GetName() );
                        }
                        else {
                            StringReplace( message, "%{monster}", Monster( static_cast<int32_t>( info.metadata[0] ) ).GetMultiName() );
                        }

                        return { { message, std::nullopt } };
                    }

                    return { { MP2::StringObject( type ) + std::string( "\n" ) + Monster( static_cast<int32_t>( info.metadata[0] ) ).GetMultiName(), std::nullopt } };
                }
            }

            // This is an invalid object!
            assert( 0 );
            break;
        }
        case MP2::OBJ_MINE: {
            for ( const auto & info : Maps::getObjectsByGroup( Maps::ObjectGroup::ADVENTURE_MINES ) ) {
                assert( !info.groundLevelParts.empty() );

                // Mines always have the last image part in the background layer to indicate their type.
                if ( info.objectType == type && isEqual( info.groundLevelParts.back(), tile.getMainObjectPart() ) ) {
                    const auto iter = mapFormat.capturableObjectsMetadata.find( tile.getMainObjectPart()._uid );
                    if ( iter != mapFormat.capturableObjectsMetadata.end() ) {
                        assert( iter->second.ownerColor != PlayerColor::NONE );
                        std::string message = _( "editor|%{object}\n(%{color} player)" );
                        StringReplace( message, "%{object}", Maps::GetMineName( static_cast<int32_t>( info.metadata[0] ) ) );
                        StringReplace( message, "%{color}", Color::String( iter->second.ownerColor ) );

                        return { { message, std::nullopt } };
                    }

                    return { { Maps::GetMineName( static_cast<int32_t>( info.metadata[0] ) ), std::nullopt } };
                }
            }

            // This is an invalid object!
            assert( 0 );
            break;
        }
        case MP2::OBJ_ALCHEMIST_LAB:
        case MP2::OBJ_SAWMILL: {
            auto infoString = getCapturableObjectInfo( tile, mapFormat, type, Maps::ObjectGroup::ADVENTURE_MINES );
            if ( !infoString.empty() ) {
                return { { infoString, std::nullopt } };
            }

            // This is an invalid object!
            assert( 0 );
            break;
        }
        case MP2::OBJ_LIGHTHOUSE: {
            auto infoString = getCapturableObjectInfo( tile, mapFormat, type, Maps::ObjectGroup::ADVENTURE_MISCELLANEOUS );
            if ( !infoString.empty() ) {
                return { { infoString, std::nullopt } };
            }

            // This is an invalid object!
            assert( 0 );
            break;
        }
        case MP2::OBJ_BARRIER: {
            const auto & objects = Maps::getObjectsByGroup( Maps::ObjectGroup::ADVENTURE_MISCELLANEOUS );

            const auto & tileInfo = mapFormat.tiles[tile.GetIndex()];
            for ( const auto & objectInfo : tileInfo.objects ) {
                if ( objectInfo.group == Maps::ObjectGroup::ADVENTURE_MISCELLANEOUS ) {
                    assert( objectInfo.index < objects.size() );
                    const auto & object = objects[objectInfo.index];
                    if ( object.objectType == type ) {
                        std::string str = _( "%{color} Barrier" );
                        StringReplace( str, "%{color}", fheroes2::getBarrierColorName( static_cast<int>( object.metadata[0] ) ) );
                        return { { str, std::nullopt } };
                    }
                }
            }

            break;
        }
        case MP2::OBJ_TRAVELLER_TENT: {
            const auto & objects = Maps::getObjectsByGroup( Maps::ObjectGroup::ADVENTURE_MISCELLANEOUS );

            const auto & tileInfo = mapFormat.tiles[tile.GetIndex()];
            for ( const auto & objectInfo : tileInfo.objects ) {
                if ( objectInfo.group == Maps::ObjectGroup::ADVENTURE_MISCELLANEOUS ) {
                    assert( objectInfo.index < objects.size() );
                    const auto & object = objects[objectInfo.index];
                    if ( object.objectType == type ) {
                        std::string str = _( "%{color} Tent" );
                        StringReplace( str, "%{color}", fheroes2::getTentColorName( static_cast<int>( object.metadata[0] ) ) );
                        return { { str, std::nullopt } };
                    }
                }
            }

            break;
        }
        case MP2::OBJ_EVENT: {
            auto texts = getTextObjectInfo( tile, mapFormat, type, Maps::ObjectGroup::ADVENTURE_MISCELLANEOUS, mapFormat.adventureMapEventMetadata );
            if ( !texts.empty() ) {
                return texts;
            }

            // This is an invalid object!
            assert( 0 );
            break;
        }
        case MP2::OBJ_SIGN: {
            auto texts = getTextObjectInfo( tile, mapFormat, type, Maps::ObjectGroup::ADVENTURE_MISCELLANEOUS, mapFormat.signMetadata );
            if ( !texts.empty() ) {
                return texts;
            }

            // This is an invalid object!
            assert( 0 );
            break;
        }
        case MP2::OBJ_BOTTLE: {
            auto texts = getTextObjectInfo( tile, mapFormat, type, Maps::ObjectGroup::ADVENTURE_WATER, mapFormat.signMetadata );
            if ( !texts.empty() ) {
                return texts;
            }

            // This is an invalid object!
            assert( 0 );
            break;
        }
        case MP2::OBJ_SPHINX: {
            for ( const auto & info : Maps::getObjectsByGroup( Maps::ObjectGroup::ADVENTURE_MISCELLANEOUS ) ) {
                assert( !info.groundLevelParts.empty() );

                if ( info.objectType == type && isEqual( info.groundLevelParts.front(), tile.getMainObjectPart() ) ) {
                    const auto iter = mapFormat.sphinxMetadata.find( tile.getMainObjectPart()._uid );
                    if ( iter != mapFormat.sphinxMetadata.end() && iter->second != Maps::Map_Format::SphinxMetadata{} ) {
                        return { { MP2::StringObject( type ) + std::string( "\n\n" ), std::nullopt }, { iter->second.riddle, mapFormat.mainLanguage } };
                    }

                    return { { MP2::StringObject( type ), std::nullopt } };
                }
            }

            // This is an invalid object!
            assert( 0 );
            break;
        }
        case MP2::OBJ_HERO: {
            for ( const auto & info : Maps::getObjectsByGroup( Maps::ObjectGroup::KINGDOM_HEROES ) ) {
                assert( !info.groundLevelParts.empty() );

                if ( info.objectType == type && isEqual( info.groundLevelParts.front(), tile.getMainObjectPart() ) ) {
                    const PlayerColor color = static_cast<PlayerColor>( 1 << info.metadata[0] );

                    std::string message = _( "editor|%{object}\n(%{color} player)" );
                    StringReplace( message, "%{color}", Color::String( color ) );

                    if ( Race::IndexToRace( static_cast<int32_t>( info.metadata[1] ) ) == Race::RAND ) {
                        StringReplace( message, "%{object}", _( "Random hero" ) );
                    }
                    else {
                        StringReplace( message, "%{object}", MP2::StringObject( type ) );
                    }

                    return { { message, std::nullopt } };
                }
            }

            // This is an invalid object!
            assert( 0 );
            break;
        }

        default:
            break;
        }

        return { { MP2::StringObject( type ), std::nullopt } };
    }
}

namespace Editor
{
    void showPopupWindow( const Maps::Tile & tile, const Maps::Map_Format::MapFormat & mapFormat )
    {
        DEBUG_LOG( DBG_DEVEL, DBG_INFO, '\n' << tile.String() )

        std::vector<fheroes2::LocalizedString> strings;
        const int32_t mainTileIndex = Maps::Tile::getIndexOfMainTile( tile );

        if ( mainTileIndex != -1 ) {
            strings = getObjectInfoText( world.getTile( mainTileIndex ), mapFormat );
        }
        else {
            strings = getObjectInfoText( tile, mapFormat );
        }

        assert( !strings.empty() );

        auto & lastString = strings.back().text;
        lastString += "\n[";
        lastString += std::to_string( tile.GetIndex() % world.w() );
        lastString += "; ";
        lastString += std::to_string( tile.GetIndex() / world.w() );
        lastString += ']';

        fheroes2::MultiFontText text;
        for ( auto && [string, language] : strings ) {
            text.add( fheroes2::Text{ std::move( string ), fheroes2::FontType::smallWhite(), language } );
        }

        Interface::displayStandardPopupWindow( text, Interface::EditorInterface::Get().getGameArea().GetROI() );
    }
}
