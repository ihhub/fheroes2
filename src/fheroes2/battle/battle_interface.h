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

#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "battle_animation.h"
#include "battle_board.h"
#include "battle_troop.h"
#include "color.h"
#include "cursor.h"
#include "dialog.h"
#include "game_delays.h"
#include "icn.h"
#include "image.h"
#include "math_base.h"
#include "screen.h"
#include "spell.h"
#include "ui_button.h"
#include "ui_text.h"

class Castle;
class HeroBase;
class Kingdom;
class LocalEvent;

namespace fheroes2
{
    class StandardWindow;
}

namespace Battle
{
    class Actions;
    class Arena;
    class Cell;
    class Interface;
    class Position;
    class StatusListBox;
    class Tower;
    class Units;

    struct TargetInfo;
    struct TargetsInfo;

    enum class CastleDefenseStructure : int;
    enum class CellDirection;

    void DialogBattleSettings( const bool isTurnOrderInsideWindow );
    bool DialogBattleSurrender( const HeroBase & hero, uint32_t cost, Kingdom & kingdom );

    enum class HeroAnimation : uint32_t
    {
        OP_JOY,
        OP_CAST_MASS,
        OP_CAST_MASS_RETURN,
        OP_CAST_UP,
        OP_CAST_UP_RETURN,
        OP_CAST_DOWN,
        OP_CAST_DOWN_RETURN,
        OP_IDLE,
        OP_IDLE2,
        OP_STATIC,
        OP_SORROW
    };

    enum BattleHeroType
    {
        KNIGHT,
        BARBARIAN,
        SORCERESS,
        WARLOCK,
        WIZARD,
        NECROMANCER,
        CAPTAIN
    };

    enum ArmyColor : uint8_t
    {
        ARMY_COLOR_BLACK = 0x00,
        ARMY_COLOR_BLUE = 0x47,
        ARMY_COLOR_GREEN = 0x67,
        ARMY_COLOR_RED = 0xbd,
        ARMY_COLOR_YELLOW = 0x70,
        ARMY_COLOR_ORANGE = 0xcd,
        ARMY_COLOR_PURPLE = 0x87,
        ARMY_COLOR_GRAY = 0x10
    };

    // Sprite data to render over the unit (spell effect animation)
    struct UnitSpellEffectInfo
    {
        UnitSpellEffectInfo( const uint32_t setUnitId, const int32_t setIcnId, const bool setReflectedImage )
            : unitId( setUnitId )
            , icnId( setIcnId )
            , isReflectedImage( setReflectedImage )
        {}

        uint32_t unitId{ 0 };
        int32_t icnId{ ICN::UNKNOWN };
        uint32_t icnIndex{ 0 };
        fheroes2::Point position;
        bool isReflectedImage{ false };
    };

    class OpponentSprite final
    {
    public:
        OpponentSprite( const fheroes2::Rect & area, HeroBase * hero, const bool isReflect );
        OpponentSprite( const OpponentSprite & ) = delete;

        ~OpponentSprite() = default;

        OpponentSprite & operator=( const OpponentSprite & ) = delete;

        const fheroes2::Rect & GetArea() const
        {
            return _area;
        }

        fheroes2::Point GetCastPosition() const;
        void Redraw( fheroes2::Image & dst ) const;

        // Return true is animation state was changed.
        bool updateAnimationState();

        void SetAnimation( const Battle::HeroAnimation rule );
        void IncreaseAnimFrame();

        bool isFinishFrame() const
        {
            return _currentAnim.isLastFrame();
        }

        HeroBase * GetHero() const
        {
            return _heroBase;
        }

        fheroes2::Point Offset() const
        {
            return _offset;
        }

        enum
        {
            RIGHT_HERO_X_OFFSET = 29,
            LEFT_HERO_X_OFFSET = 30,
            LEFT_HERO_Y_OFFSET = 183,
            RIGHT_HERO_Y_OFFSET = 148,
            CAPTAIN_X_OFFSET = 6,
            CAPTAIN_Y_OFFSET = -13
        };

    private:
        HeroBase * _heroBase{ nullptr };
        AnimationSequence _currentAnim;
        RandomizedDelay _idleTimer{ 8000 };

        fheroes2::Rect _area;
        fheroes2::Point _offset;

        Battle::HeroAnimation _animationType{ Battle::HeroAnimation::OP_STATIC };
        int _heroIcnId{ ICN::UNKNOWN };

        bool _isFlippedHorizontally{ false };
    };

    class Status final : public fheroes2::Rect
    {
    public:
        Status();
        Status( const Status & ) = delete;
        ~Status() = default;

        Status & operator=( const Status & ) = delete;

        void setPosition( const int32_t cx, const int32_t cy )
        {
            x = cx;
            y = cy;
        }

        void setLogs( StatusListBox * logs )
        {
            _battleStatusLog = logs;
        }

        void setMessage( std::string messageString, const bool top );
        void redraw( fheroes2::Image & output ) const;

        const std::string & getMessage() const
        {
            return _lastMessage;
        }

        void clear();

    private:
        fheroes2::Text _upperText;
        fheroes2::Text _lowerText;
        const fheroes2::Sprite & _upperBackground;
        const fheroes2::Sprite & _lowerBackground;
        std::string _lastMessage;
        StatusListBox * _battleStatusLog{ nullptr };
    };

    class TurnOrder final
    {
    public:
        TurnOrder() = default;
        TurnOrder( const TurnOrder & ) = delete;
        ~TurnOrder() = default;

        TurnOrder & operator=( const TurnOrder & ) = delete;

        void set( const fheroes2::Rect & roi, const std::shared_ptr<const Units> & units, const PlayerColor opponentColor )
        {
            _battleRoi = roi;
            _orderOfUnits = units;
            _opponentColor = opponentColor;
        }

        // Castle towers and the catapult are shown in the order of units right before the first unit from the defending and the attacking army respectively.
        void setSiegeWeapons( const PlayerColor catapultColor, const bool isCatapultActed, const bool areTowersActed )
        {
            _catapultColor = catapultColor;
            _isCatapultActed = isCatapultActed;
            _areTowersActed = areTowersActed;
        }

        void redraw( const Unit * current, const uint8_t currentUnitColor, const Unit * underCursor, fheroes2::Image & output, const fheroes2::Rect & dialogRoi,
                     const bool isAboveDialog );

        bool queueEventProcessing( Interface & interface, std::string & msg, const fheroes2::Point & offset, const bool highlightUnitMomevementArea ) const;

        const fheroes2::Rect & getRenderingRoi() const
        {
            return _renderingRoi;
        }

        void restore()
        {
            if ( _restorer ) {
                _restorer->restore();
            }
        }

        void clear()
        {
            _restorer.reset();
        }

        // Pass window area which might include frame decorations.
        static bool isRenderingInsideBattlefieldWindow( const fheroes2::Rect & battlefieldWindow );

    private:
        using UnitPos = std::pair<const Unit *, fheroes2::Rect>;

        static void _redrawUnit( const fheroes2::Rect & pos, const Battle::Unit & unit, const bool revert, const uint8_t currentUnitColor, fheroes2::Image & output );
        static void _redrawSiegeWeapon( const fheroes2::Rect & pos, const bool isTowers, const bool isActed, const uint8_t color, fheroes2::Image & output );

        std::weak_ptr<const Units> _orderOfUnits;
        fheroes2::Rect _renderingRoi;
        fheroes2::Rect _battleRoi;
        std::vector<UnitPos> _rects;

        std::unique_ptr<fheroes2::ImageRestorer> _restorer;
        PlayerColor _opponentColor{ PlayerColor::NONE };
        // NONE means that there is no catapult in the battle.
        PlayerColor _catapultColor{ PlayerColor::NONE };
        bool _isCatapultActed{ false };
        bool _areTowersActed{ false };
        bool _isInsideBattleField{ false };
        bool _isAboveDialog{ false };
    };

    class PopupDamageInfo : public Dialog::FrameBorder
    {
    public:
        PopupDamageInfo()
            : Dialog::FrameBorder( 5 )
        {
            // Do nothing.
        }

        PopupDamageInfo( const PopupDamageInfo & ) = delete;

        PopupDamageInfo & operator=( const PopupDamageInfo & ) = delete;

        void setBattleUIRect( const fheroes2::Rect & battleUIRect )
        {
            _battleUIRect = battleUIRect;
        }

        void setAttackInfo( const Unit * attacker, const Unit * defender );
        void setSpellAttackInfo( const HeroBase * hero, const Unit * defender, const Spell & spell );
        void reset();
        void redraw() const;

    private:
        bool _setDamageInfoBase( const Unit * defender );
        void _makeDamageImage();

        fheroes2::Sprite _damageImage;
        fheroes2::Rect _battleUIRect;
        const Battle::Unit * _defender{ nullptr };
        uint32_t _minDamage{ 0 };
        uint32_t _maxDamage{ 0 };
        bool _redraw{ false };
        bool _needDelay{ true };
    };

    class Interface final
    {
    public:
        Interface( Arena & battleArena, const int32_t tileIndex );
        Interface( const Interface & ) = delete;

        ~Interface();

        Interface & operator=( const Interface & ) = delete;

        void fullRedraw(); // only at the start of the battle
        void Redraw();
        void RedrawPartialStart();
        void RedrawPartialFinish();

        void getPendingActions( Actions & actions );
        void HumanTurn( const Unit & unit, Actions & actions );

        const fheroes2::Rect & GetArea() const
        {
            return _surfaceInnerArea;
        }

        // Battlefield interface ROI.
        const fheroes2::Rect & GetInterfaceRoi() const
        {
            return _interfacePosition;
        }

        fheroes2::Point getRelativeMouseCursorPos() const;

        void setStatus( const std::string & message, const bool top );

        void setUnitTobeHighlighted( const Unit * unit )
        {
            _unitToHighlight = unit;
        }

        void setUnitToShowMovementArea( const Unit * unit )
        {
            _highlightUnitMovementArea = unit;
        }

        void SetOrderOfUnits( const std::shared_ptr<const Units> & units );

        void setSiegeWeaponsInOrderOfUnits( const PlayerColor catapultColor, const bool isCatapultActed, const bool areTowersActed )
        {
            _turnOrder.setSiegeWeapons( catapultColor, isCatapultActed, areTowersActed );
        }

        void FadeArena( const bool clearMessageLog );

        void RedrawActionNewTurn() const;
        void RedrawActionAttackPart1( Unit & attacker, const Unit & defender, const TargetsInfo & targets );
        void RedrawActionAttackPart2( Unit & attacker, const Unit & defender, const TargetsInfo & targets, const uint32_t resurrects );
        void redrawActionSpellCastStatus( const Spell & spell, int32_t dst, const std::string & name, const TargetsInfo & targets );
        void redrawActionSpellCastPart1( const Spell & spell, int32_t dst, const HeroBase * caster, const TargetsInfo & targets );
        void redrawActionSpellCastPart2( const Spell & spell, const TargetsInfo & targets );
        void RedrawActionResistSpell( const Unit & target, const bool playSound );
        void RedrawActionMonsterSpellCastStatus( const Spell & spell, const Unit & attacker, const TargetInfo & target );
        void RedrawActionMove( Unit & unit, const Indexes & path );
        void RedrawActionFly( Unit & unit, const Position & pos );
        void RedrawActionMorale( Unit & unit, const bool isGoodMorale );
        void RedrawActionLuck( const Unit & unit );
        void RedrawActionTowerPart1( const Tower & tower, const Unit & defender );
        void RedrawActionTowerPart2( const Tower & tower, const TargetInfo & target );
        void RedrawActionCatapultPart1( const CastleDefenseStructure catapultTarget, const bool isHit );
        void RedrawActionCatapultPart2( const CastleDefenseStructure catapultTarget );
        void redrawActionEarthquakeSpellPart1( const HeroBase & caster, const std::vector<CastleDefenseStructure> & targets );
        void redrawActionEarthquakeSpellPart2( const std::vector<CastleDefenseStructure> & targets );
        void redrawActionMirrorImageSpell( const HeroBase & caster, const int32_t targetCell, const Unit & originalUnit, Unit & mirrorUnit );
        void RedrawActionSkipStatus( const Unit & unit );
        void RedrawActionRemoveMirrorImage( const std::vector<Unit *> & mirrorImages );
        void RedrawBridgeAnimation( const bool bridgeDownAnimation );
        void RedrawMissileAnimation( const fheroes2::Point & startPos, const fheroes2::Point & endPos, const double angle, const uint32_t monsterID );
        static void drawHitPointsBar( fheroes2::Image & output, const fheroes2::Sprite & troopCountBar, const fheroes2::Point & troopCountBarPosition,
                                      const int32_t hitPointsBarHeight, const uint32_t remainingHitPoints, const uint32_t maximumHitPoints );

    private:
        enum CreatureSpellAnimation
        {
            NONE,
            WINCE,
            RESURRECT
        };

        void HumanBattleTurn( const Unit & unit, Actions & actions, std::string & msg );
        void HumanCastSpellTurn( const Unit & /* unused */, Actions & actions, std::string & msg );

        void RedrawCover();
        void _redrawBattleGround();
        void _redrawCoverStatic();

        // Draws cracks and pools that are not higher than the ground level.
        void _redrawGroundObjects( const int32_t cellId );

        // Draws trees, rocks, bushes and other objects that are higher than the ground level.
        void _redrawHighObjects( const int32_t cellId );

        void RedrawCastle( const Castle & castle, const int32_t cellId );
        void RedrawCastleMainTower( const Castle & castle );
        void RedrawKilled();
        void RedrawInterface();
        void RedrawOpponents();
        void RedrawOpponentsFlags();
        void redrawPreRender();
        void RedrawArmies();
        void RedrawTroopSprite( const Unit & unit );

        fheroes2::Point _drawTroopSprite( const Unit & unit, const fheroes2::Sprite & troopSprite );

        void RedrawTroopCount( const Unit & unit, const bool isHitPointsBarEnabled );

        bool _drawTroopSpriteWithMoatMask( const Unit & unit, const fheroes2::Sprite & sprite, const fheroes2::Point & offset, const fheroes2::Point & movementDelta,
                                           const CellDirection movementDirection );

        void _redrawActionArmageddonSpell();
        void _redrawActionArrowSpell( const Unit & target );
        void _redrawActionBloodLustSpell( const Unit & target );
        void _redrawActionChainLightningSpell( const TargetsInfo & targets );
        void _redrawActionColdRaySpell( Unit & target );
        void _redrawActionColdRingSpell( const int32_t dst, const TargetsInfo & targets );
        void _redrawActionDeathWaveSpell( const int32_t strength );
        void _redrawActionDisruptingRaySpell( Unit & target );
        void _redrawActionElementalStormSpell( const TargetsInfo & targets );
        void _redrawActionHolyShoutSpell( const uint8_t strength );
        void _redrawActionLightningBoltSpell( const Unit & target );
        void _redrawActionResurrectSpell( Unit & target, const Spell & spell );
        void _redrawActionStoneSpell( const Unit & target );
        void _redrawActionSummonElementalSpell( Unit & target );
        void _redrawActionTeleportSpell( Unit & target, const int32_t dst );
        void _redrawActionWincesKills( const TargetsInfo & targets, Unit * attacker = nullptr, const Unit * defender = nullptr );
        void _redrawLightningOnTargets( const std::vector<fheroes2::Point> & points, const fheroes2::Rect & drawRoi ); // helper function
        void _redrawRaySpell( const Unit & target, const int spellICN, const int spellSound, const int32_t size );

        // Wait for all possible battlefield action delays that could be set in previous functions to pass.
        // Use this if a function may be called from other functions with different render delay types.
        void WaitForAllActionDelays();

        void _animateOpponents( const OpponentSprite * hero );
        void AnimateUnitWithDelay( Unit & unit, const bool skipLastFrameRender = false );
        void RedrawTroopDefaultDelay( Unit & unit );
        void RedrawTroopWithFrameAnimation( Unit & unit, const int icn, const int m82, const CreatureSpellAnimation animation );
        void RedrawTargetsWithFrameAnimation( const int32_t dst, const TargetsInfo & targets, const int icn, const int m82, int repeatCount = 0 );
        void RedrawTargetsWithFrameAnimation( const TargetsInfo & targets, const int icn, const int m82, const bool wnce );

        bool IdleTroopsAnimation() const;
        void ResetIdleTroopAnimation() const;
        void SwitchAllUnitsAnimation( const int32_t animationState ) const;
        void UpdateContourColor();

        // Warning: This method checks and resets the next delays: BATTLE_SELECTED_UNIT_DELAY, BATTLE_FLAGS_DELAY, BATTLE_OPPONENTS_DELAY.
        void _checkGlobalEvents( LocalEvent & le );
        void InterruptAutoCombatIfRequested( LocalEvent & le );
        void SetHeroAnimationReactionToTroopDeath( const PlayerColor deathColor ) const;

        void ProcessingHeroDialogResult( const int result, Actions & actions );

        void _openBattleSettingsDialog();
        void OpenAutoModeDialog( const Unit & unit, Actions & actions );
        void EventShowOptions();
        void MouseLeftClickBoardAction( const int themes, const Cell & cell, const bool isConfirmed, Actions & actions );
        bool MousePressRightBoardAction( const Cell & cell ) const;

        int GetBattleCursor( std::string & statusMsg, const bool highlightUnitMomevementArea );
        int GetBattleSpellCursor( std::string & statusMsg ) const;

        void _startAutoCombat( const Unit & unit, Actions & actions );
        void _quickCombat( Actions & actions );

        std::vector<Game::DelayType> _mergeWithCommonAnimationsDelays( std::vector<Game::DelayType> otherDelays ) const;

        Arena & arena;
        Dialog::FrameBorder border;

        fheroes2::Rect _interfacePosition;
        fheroes2::Rect _surfaceInnerArea{ 0, 0, fheroes2::Display::DEFAULT_WIDTH, fheroes2::Display::DEFAULT_HEIGHT };
        fheroes2::Image _mainSurface;
        fheroes2::Image _battleGround;
        fheroes2::Image _hexagonGrid;
        fheroes2::Image _hexagonShadow;
        fheroes2::Image _hexagonGridShadow;
        fheroes2::Image _hexagonCursorShadow;
        fheroes2::Image _hexagonHighlightShadow;

        int _battleGroundIcn{ ICN::UNKNOWN };
        int _borderObjectsIcn{ ICN::UNKNOWN };

        fheroes2::Button _buttonAuto;
        fheroes2::Button _buttonSettings;
        fheroes2::Button _buttonSkip;
        Status status;

        std::unique_ptr<OpponentSprite> _attackingOpponent;
        std::unique_ptr<OpponentSprite> _defendingOpponent;

        std::vector<Game::DelayType> _commonAnimationsDelays;

        Spell humanturn_spell{ Spell::NONE };
        bool humanturn_exit{ true };
        bool _needRedraw{ true };

        bool _applyUnderwaterEffect{ false };

        // True if background is bright. It is done to determine current unit contour cycling colors.
        bool _brightLandType{ false };

        uint32_t _flagAnimationFrameIndex{ 0 };
        int catapult_frame{ 0 };
        uint32_t _backgroundAnimationFrame{ 0 };

        // The Channel ID of pre-battle sound. Used to check it is over to start the battle music.
        std::optional<int> _preBattleSoundChannelId{ -1 };

        uint8_t _contourColor{ 110 };

        PlayerColor _interruptAutoCombatForColor{ PlayerColor::NONE };

        uint32_t _contourCycle{ 0 };

        const Unit * _currentUnit{ nullptr };
        const Unit * _movingUnit{ nullptr };
        const Unit * _flyingUnit{ nullptr };
        const Unit * _unitToHighlight{ nullptr };
        const Unit * _highlightUnitMovementArea{ nullptr };
        const fheroes2::Sprite * _spriteInsteadCurrentUnit{ nullptr };
        fheroes2::Point _movingPos;
        fheroes2::Point _flyingPos;

        int32_t _currentCellIndex{ -1 };
        // Index of the cell selected as the source for the Teleport spell
        int32_t _teleportSpellSrcIdx{ -1 };
        fheroes2::Rect _ballistaTowerRect;

        std::unique_ptr<StatusListBox> listlog;

        PopupDamageInfo popup;
        TurnOrder _turnOrder;

        std::unique_ptr<fheroes2::StandardWindow> _background;

        struct BridgeMovementAnimation
        {
            enum AnimationStatusId : uint32_t
            {
                DOWN_POSITION = 21,
                UP_POSITION = 23,
                DESTROYED = 24
            };

            bool animationIsRequired{ false };

            uint32_t currentFrameId{ 0 };
        };

        BridgeMovementAnimation _bridgeAnimation{ false, BridgeMovementAnimation::UP_POSITION };

        struct SwipeAttack
        {
            void setSrc( int theme, int32_t index, const Unit * unit )
            {
                currentUnit = unit;
                srcTheme = theme;
                srcCellIndex = index;
            }

            void setDst( int theme, int32_t index )
            {
                dstTheme = theme;
                dstCellIndex = index;
            }

            bool isValidDestination( int theme, int32_t index ) const
            {
                if ( !currentUnit ) {
                    return false;
                }

                if ( !Board::isNearIndexes( srcCellIndex, index ) ) {
                    return false;
                }

                if ( theme < Cursor::SWORD_TOPRIGHT || theme > Cursor::SWORD_BOTTOM ) {
                    return false;
                }

                if ( srcTheme != Cursor::WAR_MOVE && srcTheme != Cursor::WAR_FLY && srcCellIndex != currentUnit->GetHeadIndex()
                     && srcCellIndex != currentUnit->GetTailIndex() ) {
                    return false;
                }

                return true;
            }

            bool isValid() const
            {
                return isValidDestination( dstTheme, dstCellIndex );
            }

            const Unit * currentUnit{ nullptr };
            int32_t srcCellIndex{ -1 };
            int32_t dstCellIndex{ -1 };
            int srcTheme{ Cursor::NONE };
            int dstTheme{ Cursor::NONE };
        };

        SwipeAttack _swipeAttack;

        // TODO: While currently we don't need to persist 'UnitSpellEffectInfos' between render functions,
        // this may be needed in the future (for example, in expansion) to display some sprites over
        // troops for some time (e.g. long duration spell effects or other permanent effects).
        std::vector<UnitSpellEffectInfo> _unitSpellEffectInfos;

        struct BoardActionIntent
        {
            int cursorTheme = Cursor::NONE;
            int32_t cellIndex = -1;

            bool operator==( const BoardActionIntent & other ) const
            {
                return cursorTheme == other.cursorTheme && cellIndex == other.cellIndex;
            }
        };

        // Intents are used to confirm actions in combat performed using touch gestures
        BoardActionIntent _boardActionIntent;

        class BoardActionIntentUpdater
        {
        public:
            BoardActionIntentUpdater( BoardActionIntent & storedIntent, const bool isFromTouchpad )
                : _storedIntent( storedIntent )
                , _isFromTouchpad( isFromTouchpad )
            {}

            BoardActionIntentUpdater( const BoardActionIntentUpdater & ) = delete;

            ~BoardActionIntentUpdater()
            {
                // Do not remember intermediate touch gestures as intents
                if ( _isFromTouchpad ) {
                    return;
                }

                _storedIntent = _intent.value_or( BoardActionIntent{} );
            }

            BoardActionIntentUpdater & operator=( const BoardActionIntentUpdater & ) = delete;

            void setIntent( const BoardActionIntent & intent )
            {
                _intent = intent;
            }

            bool isConfirmed()
            {
                // If the mouse event has been triggered by the touchpad, it should be considered confirmed only if this event orders to
                // perform the same action that is already indicated on the battle board with the mouse cursor.
                return ( !_isFromTouchpad || _storedIntent == _intent );
            }

        private:
            BoardActionIntent & _storedIntent;
            const bool _isFromTouchpad{ false };
            std::optional<BoardActionIntent> _intent;
        };
    };
}
