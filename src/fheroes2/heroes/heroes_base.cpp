/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2019 - 2026                                             *
 *                                                                         *
 *   Free Heroes2 Engine: http://sourceforge.net/projects/fheroes2         *
 *   Copyright (C) 2010 by Andrey Afletdinov <fheroes2@gmail.com>          *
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

#include "heroes_base.h"

#include <algorithm>
#include <cassert>
#include <vector>

#include "army.h"
#include "army_troop.h"
#include "artifact_info.h"
#include "castle.h"
#include "heroes.h"
#include "kingdom.h"
#include "maps.h"
#include "maps_tiles.h"
#include "monster.h"
#include "mp2.h"
#include "race.h"
#include "serialize.h"
#include "spell_info.h"
#include "tools.h"
#include "translations.h"
#include "world.h"

HeroBase::HeroBase( const int type, const int race )
{
    _bagArtifacts.assign( BagArtifacts::maxCapacity, Artifact::UNKNOWN );
    LoadDefaults( type, race );
}

void HeroBase::LoadDefaults( const int type, const int race )
{
    if ( Race::ALL & race ) {
        // fixed default primary skills
        Skill::Primary::LoadDefaults( type, race );

        // fixed default spell
        switch ( type ) {
        case HeroBase::CAPTAIN: {
            // force add spell book
            SpellBookActivate();

            const Spell spell = Skill::Primary::GetInitialSpell( race );
            if ( spell.isValid() )
                _spellBook.Append( spell );
            break;
        }

        case HeroBase::HEROES: {
            const Spell spell = Skill::Primary::GetInitialSpell( race );
            if ( spell.isValid() ) {
                SpellBookActivate();
                _spellBook.Append( spell );
            }
            break;
        }

        default:
            break;
        }
    }
}

bool HeroBase::isCaptain() const
{
    return GetType() == CAPTAIN;
}

bool HeroBase::isHeroes() const
{
    return GetType() == HEROES;
}

bool HeroBase::isPotentSpellcaster() const
{
    // With knowledge 5 or less there isn't enough spell points to make a difference
    if ( knowledge <= 5 )
        return false;

    for ( const Spell & spell : _spellBook ) {
        // This list is based on spells AI can use efficiently - should be updated later on
        switch ( spell.GetID() ) {
        case Spell::BLIND:
        case Spell::PARALYZE:
        case Spell::DIMENSIONDOOR:
        case Spell::SUMMONAELEMENT:
        case Spell::SUMMONEELEMENT:
        case Spell::SUMMONFELEMENT:
        case Spell::SUMMONWELEMENT:
        case Spell::MIRRORIMAGE:
            return true;
        case Spell::COLDRAY:
        case Spell::LIGHTNINGBOLT:
        case Spell::CHAINLIGHTNING:
        case Spell::METEORSHOWER:
        case Spell::ARMAGEDDON:
            if ( power > 5 )
                return true;
            break;
        case Spell::RESURRECT:
        case Spell::RESURRECTTRUE:
            if ( !GetArmy().AllTroopsAreUndead() )
                return true;
            break;
        case Spell::ANIMATEDEAD:
            if ( GetArmy().AllTroopsAreUndead() )
                return true;
            break;
        default:
            break;
        }
    }
    return false;
}

uint32_t HeroBase::getManaIndexSprite() const
{
    if ( _spellPoints == 0U ) {
        return 0U;
    }

    // Each 5 spell points interval is represented by 1 pixel in the hero's spell points bar.
    const uint32_t value = _spellPoints / 5U + 1U;

    // Valid sprite index range is (0 - 25).
    return std::min<uint32_t>( value, 25U );
}

bool HeroBase::HaveSpellPoints( const Spell & spell ) const
{
    return _spellPoints >= spell.spellPoints( this );
}

bool HeroBase::haveMovePoints( const Spell & spell ) const
{
    return _movePoints >= spell.minMovePoints();
}

void HeroBase::EditSpellBook()
{
    _spellBook.Edit( *this );
}

Spell HeroBase::OpenSpellBook( const SpellBook::Filter filter, const bool canCastSpell, const bool restorePreviousState,
                               const std::function<void( const std::string & )> & statusCallback ) const
{
    return _spellBook.Open( *this, filter, canCastSpell, restorePreviousState, statusCallback );
}

SpellStorage HeroBase::getAllSpells() const
{
    // If the hero doesn't have a spell book, then spell scrolls are useless
    if ( !HaveSpellBook() ) {
        return {};
    }

    SpellStorage storage;

    storage.Append( _spellBook );
    storage.Append( _bagArtifacts );

    return storage;
}

bool HeroBase::HaveSpell( const Spell & spell, const bool skipBag /* = false */ ) const
{
    return HaveSpellBook() && ( _spellBook.isPresentSpell( spell ) || ( !skipBag && _bagArtifacts.ContainSpell( spell.GetID() ) ) );
}

void HeroBase::AppendSpellToBook( const Spell & spell, const bool withoutWisdom /* = false */ )
{
    if ( withoutWisdom || CanLearnSpell( spell ) ) {
        _spellBook.Append( spell );
    }
}

void HeroBase::AppendSpellsToBook( const SpellStorage & spells, const bool withoutWisdom /* = false */ )
{
    for ( const auto & spell : spells ) {
        AppendSpellToBook( spell, withoutWisdom );
    }
}

bool HeroBase::SpellBookActivate()
{
    return !HaveSpellBook() && _bagArtifacts.PushArtifact( Artifact::MAGIC_BOOK );
}

void HeroBase::SpellBookDeactivate()
{
    _bagArtifacts.RemoveArtifact( Artifact::MAGIC_BOOK );

    // Hero should not have more than one spell book
    assert( !HaveSpellBook() );

    _spellBook.clear();
}

bool HeroBase::hasArtifact( const Artifact & art ) const
{
    return _bagArtifacts.isPresentArtifact( art );
}

int HeroBase::GetAttackModifier( std::string * strs ) const
{
    int modifier = 0;
    if ( strs == nullptr ) {
        modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::ATTACK_SKILL );
    }
    else {
        modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::ATTACK_SKILL, *strs );
    }

    // check castle modifier
    const Castle * castle = inCastle();

    if ( castle ) {
        modifier += castle->GetAttackModifier( strs );
    }

    return modifier;
}

int HeroBase::GetDefenseModifier( std::string * strs ) const
{
    int modifier = 0;
    if ( strs == nullptr ) {
        modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::DEFENCE_SKILL );
    }
    else {
        modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::DEFENCE_SKILL, *strs );
    }

    // check castle modifier
    const Castle * castle = inCastle();

    if ( castle ) {
        modifier += castle->GetDefenseModifier( strs );
    }

    return modifier;
}

int HeroBase::GetPowerModifier( std::string * strs ) const
{
    int modifier = 0;
    if ( strs == nullptr ) {
        modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::SPELL_POWER_SKILL );
        modifier -= _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactCurseType::SPELL_POWER_SKILL );
    }
    else {
        modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::SPELL_POWER_SKILL, *strs );
        modifier -= _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactCurseType::SPELL_POWER_SKILL, *strs );
    }

    // check castle modifier
    const Castle * castle = inCastle();

    if ( castle ) {
        modifier += castle->GetPowerModifier( strs );
    }

    return modifier;
}

int HeroBase::GetKnowledgeModifier( std::string * strs ) const
{
    int modifier = 0;
    if ( strs == nullptr ) {
        modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::KNOWLEDGE_SKILL );
    }
    else {
        modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::KNOWLEDGE_SKILL, *strs );
    }

    // check castle modifier
    const Castle * castle = inCastle();

    if ( castle ) {
        modifier += castle->GetKnowledgeModifier( strs );
    }

    return modifier;
}

int HeroBase::GetMoraleModifier( std::string * strs ) const
{
    int modifier = 0;

    // army modifier (including the castle modifier)
    modifier += GetArmy().GetMoraleModifier( strs );

    if ( strs == nullptr ) {
        modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::MORALE );
        if ( Modes( Heroes::SHIPMASTER ) ) {
            modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::SEA_BATTLE_MORALE_BOOST );
        }

        modifier -= _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactCurseType::MORALE );
    }
    else {
        modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::MORALE, *strs );
        if ( Modes( Heroes::SHIPMASTER ) ) {
            modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::SEA_BATTLE_MORALE_BOOST, *strs );
        }

        modifier -= _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactCurseType::MORALE, *strs );
    }

    return modifier;
}

int HeroBase::GetLuckModifier( std::string * strs ) const
{
    int modifier = 0;

    // army modifier (including the castle modifier)
    modifier += GetArmy().GetLuckModifier( strs );

    if ( strs == nullptr ) {
        modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::LUCK );
        if ( Modes( Heroes::SHIPMASTER ) ) {
            modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::SEA_BATTLE_LUCK_BOOST );
        }
    }
    else {
        modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::LUCK, *strs );
        if ( Modes( Heroes::SHIPMASTER ) ) {
            modifier += _bagArtifacts.getTotalArtifactEffectValue( fheroes2::ArtifactBonusType::SEA_BATTLE_LUCK_BOOST, *strs );
        }
    }

    return modifier;
}

double HeroBase::GetMagicStrategicValue( const double armyStrength ) const
{
    const uint32_t currentSpellPoints = GetSpellPoints();
    if ( currentSpellPoints == 0 ) {
        // The enemy's hero has no spell points so they can't cast anything.
        return 0;
    }

    const SpellStorage spells = getAllSpells();
    const int spellPower = GetPower();

    double bestValue = 0;
    for ( const Spell & spell : spells ) {
        if ( spell.isCombat() ) {
            bestValue = std::max( bestValue, spell.getStrategicValue( armyStrength, currentSpellPoints, spellPower ) );
        }
    }

    return bestValue;
}

bool HeroBase::CanCastSpell( const Spell & spell, std::string * res /* = nullptr */ ) const
{
    if ( !HaveSpellBook() ) {
        if ( res ) {
            // This should not happen for a human-controlled hero (for which this method is usually called with the non-null res)
            assert( 0 );
            *res = _( "No spell book is present." );
        }
        return false;
    }

    if ( !HaveSpellPoints( spell ) ) {
        if ( GetSpellPoints() == 0 && res != nullptr ) {
            *res = _( "This spell costs %{mana} spell points. You have no spell points, so you cannot cast it." );
            StringReplace( *res, "%{mana}", spell.spellPoints( this ) );
        }
        else if ( res != nullptr ) {
            *res = _( "This spell costs %{mana} spell points. You only have %{point} spell points, so you cannot cast it." );
            StringReplace( *res, "%{mana}", spell.spellPoints( this ) );
            StringReplace( *res, "%{point}", GetSpellPoints() );
        }
        return false;
    }

    if ( !HaveSpell( spell ) ) {
        if ( res ) {
            // This should not happen for a human-controlled hero (for which this method is usually called with the non-null res)
            assert( 0 );
            *res = _( "The spell was not found." );
        }
        return false;
    }

    if ( spell.isAdventure() ) {
        const Heroes * hero = dynamic_cast<const Heroes *>( this );
        if ( hero == nullptr ) {
            // How is it possible that a captain can access this spell?
            assert( 0 );
            if ( res != nullptr ) {
                *res = _( "Only heroes can cast this spell." );
            }
            return false;
        }

        if ( !hero->MayCastAdventureSpells() ) {
            // This should never happen
            assert( 0 );
            if ( res ) {
                *res = _( "This hero is not able to cast adventure spells." );
            }
            return false;
        }

        if ( ( spell == Spell::SUMMONBOAT || spell == Spell::TOWNGATE || spell == Spell::TOWNPORTAL ) && hero->isShipMaster() ) {
            if ( res != nullptr ) {
                *res = _( "This spell cannot be cast on a boat." );
            }
            return false;
        }

        if ( !haveMovePoints( spell ) ) {
            if ( res ) {
                *res = _( "Your hero is too tired to cast this spell today. Try again tomorrow." );
            }
            return false;
        }

        if ( spell == Spell::SUMMONBOAT ) {
            if ( !fheroes2::isHeroNearWater( *hero ) ) {
                if ( res != nullptr ) {
                    *res = _( "This spell can only be cast near an ocean." );
                }
                return false;
            }

            const int32_t boatSource = fheroes2::getSummonableBoat( *hero );
            const int32_t boatDestination = fheroes2::getPossibleBoatPosition( *hero );
            const bool validBoatDestination = Maps::isValidAbsIndex( boatDestination );
            if ( boatSource == -1 && !validBoatDestination ) {
                if ( res != nullptr ) {
                    *res = _( "There are no boats available and no ocean adjacent to the hero where this spell will work." );
                }
                return false;
            }
            if ( boatSource == -1 ) {
                if ( res != nullptr ) {
                    *res = _( "There are no boats available for this spell." );
                }
                return false;
            }
            if ( !validBoatDestination ) {
                if ( res != nullptr ) {
                    *res = _( "There is no ocean adjacent to the hero where this spell will work." );
                }
                return false;
            }
        }

        if ( spell == Spell::TOWNGATE ) {
            const Castle * castle = fheroes2::getNearestCastleTownGate( *hero );
            if ( castle == nullptr ) {
                if ( res != nullptr ) {
                    *res = _( "You do not own any town or castle that is not currently occupied by a hero. This spell will have no effect." );
                }
                return false;
            }

            assert( castle != nullptr );

            if ( castle->GetIndex() == hero->GetIndex() ) {
                if ( res != nullptr ) {
                    *res = _( "This hero is already in a town, so this spell will have no effect." );
                }
                return false;
            }

            const Heroes * townHero = castle->GetHero();
            if ( townHero != nullptr ) {
                if ( res != nullptr ) {
                    *res = _( "The nearest town is %{town}.\n\nThis town is occupied by your hero %{hero}." );
                    StringReplace( *res, "%{town}", castle->GetName() );
                    StringReplace( *res, "%{hero}", townHero->GetName() );
                }
                return false;
            }
        }

        if ( spell == Spell::TOWNPORTAL ) {
            const VecCastles & castles = hero->GetKingdom().GetCastles();
            const bool hasCastles = std::any_of( castles.begin(), castles.end(), []( const Castle * castle ) { return castle && castle->GetHero() == nullptr; } );
            if ( !hasCastles ) {
                if ( res != nullptr ) {
                    *res = _( "You do not own any town or castle that is not currently occupied by a hero. This spell will have no effect." );
                }
                return false;
            }
        }

        if ( spell == Spell::IDENTIFYHERO ) {
            const Kingdom & kingdom = hero->GetKingdom();
            if ( kingdom.Modes( Kingdom::IDENTIFYHERO ) ) {
                if ( res != nullptr ) {
                    *res = _( "This spell is already in effect." );
                }
                return false;
            }

            const bool opponentsHaveHeroes = kingdom.opponentsHaveHeroes();
            const bool opponentsCanRecruitHeroes = kingdom.opponentsCanRecruitMoreHeroes();
            // This text is shown in two cases. First when there are no opponents
            // left in the game. Second when opponent doesn't have heroes left
            // and cannot recruit more. This will happen when all opponent
            // heroes are defeated and the opponent has a town that cannot be
            // upgraded to a castle to recruit more heroes. Because having a
            // town opponent is not defeated yet.
            if ( !opponentsHaveHeroes && !opponentsCanRecruitHeroes ) {
                if ( res != nullptr ) {
                    *res = _( "No opponent neither has nor can have any hero under their command anymore. Casting this spell will have no effect." );
                }
                return false;
            }
            // This is shown when opponent exists, but doesn't have heroes at
            // the moment and can recruit more.
            if ( !opponentsHaveHeroes && opponentsCanRecruitHeroes ) {
                if ( res != nullptr ) {
                    *res = _( "No opponent has a hero under their command at this time. Casting this spell will have no effect." );
                }
                return false;
            }
        }

        if ( spell == Spell::VISIONS ) {
            const MapsIndexes monsters = Maps::getVisibleMonstersAroundHero( *hero );
            if ( monsters.empty() ) {
                if ( res != nullptr ) {
                    const uint32_t dist = Heroes::GetVisionsDistance();
                    *res = _( "You must be within %{count} spaces of a monster for the Visions spell to work." );
                    StringReplace( *res, "%{count}", dist );
                }
                return false;
            }
        }

        if ( spell == Spell::HAUNT || spell == Spell::SETAGUARDIAN || spell == Spell::SETEGUARDIAN || spell == Spell::SETFGUARDIAN || spell == Spell::SETWGUARDIAN ) {
            const Maps::Tile & tile = world.getTile( hero->GetIndex() );
            const MP2::MapObjectType object = tile.getMainObjectType( false );

            if ( MP2::OBJ_MINE != object ) {
                if ( res != nullptr ) {
                    *res = _( "You must be standing on the entrance to a mine (sawmills and alchemist labs do not count) to cast this spell." );
                }
                return false;
            }

            const Troop & troop = world.GetCapturedObject( tile.GetIndex() ).GetTroop();
            const int monsterType = troop.GetMonster().GetID();

            if ( monsterType == Monster::GHOST ) {
                if ( res != nullptr ) {
                    *res = _( "You must first defeat the ghosts guarding the mine to cast this spell." );
                }
                return false;
            }
            if ( spell != Spell::HAUNT ) {
                const uint32_t newCount = fheroes2::getGuardianMonsterCount( spell, hero->GetPower() );
                const uint32_t currentCount = troop.GetCount();
                if ( newCount <= currentCount ) {
                    if ( res != nullptr ) {
                        *res = _( "There are already at least as many elementals guarding the mine as this hero can generate. Casting this spell will have no effect." );
                    }
                    return false;
                }
            }
        }
    }

    return true;
}

void HeroBase::SpellCasted( const Spell & spell )
{
    const uint32_t spellPointsToRemove{ spell.spellPoints( this ) };

    _spellPoints -= std::min( spellPointsToRemove, _spellPoints );

    const uint32_t requiredMovePoints{ spell.movePoints() };

    _movePoints -= std::min( requiredMovePoints, _movePoints );

    if ( requiredMovePoints > 0 ) {
        // A sleeping hero cannot move so wake him up.
        ResetModes( Heroes::SLEEPER );
    }

    const fheroes2::ArtifactBonus freeSpellBonus{ fheroes2::ArtifactBonusType::ADD_FREE_SPELL };

    for ( auto & artifact : GetBagArtifacts() ) {
        if ( !artifact.isValid() ) {
            continue;
        }

        const std::vector<fheroes2::ArtifactBonus> & bonuses = fheroes2::getArtifactData( artifact.GetID() ).bonuses;
        auto iter = std::find( bonuses.begin(), bonuses.end(), freeSpellBonus );
        if ( ( iter != bonuses.end() ) && ( artifact.getSpellId() == spell.GetID() ) ) {
            // Make sure that no spell points are being used.
            assert( spellPointsToRemove == 0 );

            artifact.decreaseUsageCount();
            if ( artifact.getUsageCount() == 0 ) {
                GetBagArtifacts().RemoveArtifact( artifact );
            }

            break;
        }
    }
}

bool HeroBase::CanLearnSpell( const Spell & spell ) const
{
    const int wisdom = GetLevelSkill( Skill::Secondary::WISDOM );

    return ( ( 4 < spell.Level() && Skill::Level::EXPERT == wisdom ) || ( 4 == spell.Level() && Skill::Level::ADVANCED <= wisdom )
             || ( 3 == spell.Level() && Skill::Level::BASIC <= wisdom ) || 3 > spell.Level() );
}

OStreamBase & operator<<( OStreamBase & stream, const HeroBase & hero )
{
    return stream << static_cast<const Skill::Primary &>( hero ) << static_cast<const MapPosition &>( hero ) << hero.modes << hero._spellPoints << hero._movePoints
                  << hero._spellBook << hero._bagArtifacts;
}

IStreamBase & operator>>( IStreamBase & stream, HeroBase & hero )
{
    return stream >> static_cast<Skill::Primary &>( hero ) >> static_cast<MapPosition &>( hero ) >> hero.modes >> hero._spellPoints >> hero._movePoints >> hero._spellBook
           >> hero._bagArtifacts;
}
