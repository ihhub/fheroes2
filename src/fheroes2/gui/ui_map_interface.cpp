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

#include "ui_map_interface.h"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <utility>

#include "cursor.h"
#include "game_assets.h"
#include "icn.h"
#include "image.h"
#include "localevent.h"
#include "screen.h"
#include "ui_constants.h"
#include "ui_text.h"

namespace
{
    constexpr fheroes2::Rect qwikinfoRoi{ 22, 10, 126, 62 };
    constexpr fheroes2::Rect qwikheroRoi{ 23, 10, 158, 156 };
    constexpr fheroes2::Rect qwiktownRoi{ 23, 10, 190, 152 };

    double getTextCoverage( const fheroes2::TextBase & text, const fheroes2::Rect & area )
    {
        const int32_t width{ text.width( area.width ) };
        const int32_t height{ text.height( area.width ) };

        const double widthRatio{ static_cast<double>( width ) / area.width };
        const double heightRatio{ static_cast<double>( height ) / area.height };

        if ( widthRatio < 1 && heightRatio < 1 ) {
            return widthRatio * heightRatio;
        }

        const double maxRatio{ std::max<double>( widthRatio, heightRatio ) };

        return maxRatio * maxRatio;
    }

    void getWindowSettings( fheroes2::TextBase & text, int & icnId, fheroes2::Rect & area )
    {
        // For most cases the standard window is more than enough.
        const double qwikinfoCoverage = getTextCoverage( text, qwikinfoRoi );
        if ( qwikinfoCoverage < 1 ) {
            icnId = ICN::QWIKINFO;
            area = qwikinfoRoi;
            return;
        }

        const double qwikheroCoverage = getTextCoverage( text, qwikheroRoi );
        const double qwiktownCoverage = getTextCoverage( text, qwiktownRoi );

        if ( qwikheroCoverage < qwiktownCoverage && qwikheroCoverage < 1 ) {
            icnId = ICN::QWIKHERO;
            area = qwikheroRoi;
            return;
        }

        if ( qwiktownCoverage < qwikheroCoverage  && qwiktownCoverage < 1 ) {
            icnId = ICN::QWIKTOWN;
            area = qwiktownRoi;
            return;
        }

        // It looks like the text is too big. Find the best area that has the most text length.
        const int32_t qwikheroHeight = text.height( qwikheroRoi.width );
        const int32_t qwiktownHeight = text.height( qwiktownRoi.width );

        if ( qwikheroHeight <= qwiktownHeight ) {
            text.fitToArea( qwikheroRoi.width, qwikheroRoi.height );
            icnId = ICN::QWIKHERO;
            area = qwikheroRoi;
            return;
        }

        text.fitToArea( qwiktownRoi.width, qwiktownRoi.height );
        icnId = ICN::QWIKTOWN;
        area = qwiktownRoi;
        return;
    }
}

namespace Interface
{
    fheroes2::Rect getPopupWindowPosition( const fheroes2::Point & mousePos, const fheroes2::Rect & interfaceArea, const fheroes2::Size & windowSize )
    {
        // If this assertion blows up then you are trying to render a window bigger than the interface area.
        assert( interfaceArea.width >= windowSize.width && interfaceArea.height >= windowSize.height );

        fheroes2::Point windowsPos{ ( ( mousePos.x - fheroes2::borderWidthPx ) / fheroes2::tileWidthPx ) * fheroes2::tileWidthPx + fheroes2::tileWidthPx
                                        - ( windowSize.width / 2 ),
                                    ( ( mousePos.y - fheroes2::borderWidthPx ) / fheroes2::tileWidthPx ) * fheroes2::tileWidthPx + fheroes2::tileWidthPx
                                        - ( windowSize.height / 2 ) };

        // Clamp area to the edges of the area.
        windowsPos.x = std::clamp<int32_t>( windowsPos.x, fheroes2::borderWidthPx, ( interfaceArea.width - windowSize.width ) + fheroes2::borderWidthPx );
        windowsPos.y = std::clamp<int32_t>( windowsPos.y, fheroes2::borderWidthPx, ( interfaceArea.height - windowSize.height ) + fheroes2::borderWidthPx );

        return { windowsPos.x, windowsPos.y, windowSize.width, windowSize.height };
    }

    void displayStandardPopupWindow( std::string text, const fheroes2::Rect & interfaceArea )
    {
        fheroes2::Text textUi{ std::move( text ), fheroes2::FontType::smallWhite() };
        displayStandardPopupWindow( textUi, interfaceArea );
    }
    void displayStandardPopupWindow( fheroes2::TextBase & text, const fheroes2::Rect & interfaceArea )
    {
        const CursorRestorer cursorRestorer( false );

        int icnId{ 0 };
        fheroes2::Rect roi;

        getWindowSettings( text, icnId, roi );

        const fheroes2::Sprite & windowImage = Assets::getImage( icnId, 0 );

        LocalEvent & le = LocalEvent::Get();
        const fheroes2::Rect windowRoi = Interface::getPopupWindowPosition( le.getMouseCursorPos(), interfaceArea, { windowImage.width(), windowImage.height() } );

        fheroes2::Display & display = fheroes2::Display::instance();
        fheroes2::ImageRestorer restorer( display, windowRoi.x, windowRoi.y, windowRoi.width, windowRoi.height );
        fheroes2::Blit( windowImage, display, windowRoi.x, windowRoi.y );

        const fheroes2::Rect textRoi{ windowRoi.x + roi.x, windowRoi.y + roi.y, roi.width, roi.height };
        
        text.draw( textRoi.x, textRoi.y + ( textRoi.height - text.height( textRoi.width ) ) / 2, textRoi.width, display );

        display.render( restorer.rect() );

        while ( le.HandleEvents() && le.isMouseRightButtonPressed() ) {
            // Do nothing and wait till the user releases the button.
        }

        restorer.restore();
        display.render( restorer.rect() );
    }
}
