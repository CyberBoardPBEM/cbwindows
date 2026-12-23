// MapFace.cpp
//
// Copyright (c) 1994-2026 By Dale L. Larson & William Su, All Rights Reserved.
//
// Permission is hereby granted, free of charge, to any person obtaining
// a copy of this software and associated documentation files (the
// "Software"), to deal in the Software without restriction, including
// without limitation the rights to use, copy, modify, merge, publish,
// distribute, sublicense, and/or sell copies of the Software, and to
// permit persons to whom the Software is furnished to do so, subject to
// the following conditions:
//
// The above copyright notice and this permission notice shall be
// included in all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
// EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
// MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
// NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
// LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
// OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
// WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
//

#include    <stdafx.h>
#include    "Gp.h"
#include    "GamDoc.h"
#include    "CDib.h"

///////////////////////////////////////////////////////////////////////

void CTileFacingMap::SetTileManager(CTileManager* pTileMgr)
{
    ASSERT(m_pTMgr == NULL);
    ASSERT(pTileMgr != NULL);
    m_pTMgr = pTileMgr;
    // All automatically generated rotated tiles are created in
    // the following hidden tile group.
    m_nTileSet = m_pTMgr->CreateTileSet("##-AutoFacings-##");
}

TileID CTileFacingMap::GetFacingTileID(ElementState state) const
{
    wxASSERT(m_pTMgr != NULL);
    auto it = find(state);
    if (it != end())
    {
        return it->second;
    }
    else
    {
        return nullTid;
    }
}

TileID CTileFacingMap::CreateFacingTileID(ElementState state, TileID baseTileID)
{
    wxASSERT(m_pTMgr != NULL);

    uint16_t nAngleDegCW = state.GetFacing();

    // Generate rotated full scale bitmap of tile...

    CTile tile = m_pTMgr->GetTile(baseTileID, fullScale);
    wxBitmap bmap = tile.CreateBitmapOfTile();
    CDib dibSrc(bmap);

    CDib pRDib = dibSrc.Rotate(nAngleDegCW, m_pTMgr->GetTransparentColor());
    wxBitmap pBMapFull = pRDib;
    wxSize sizeFull(pBMapFull.GetSize());

    // Generate rotated halfScale scale bitmap of tile...

    tile = m_pTMgr->GetTile(baseTileID, halfScale);
    bmap = tile.CreateBitmapOfTile();
    dibSrc = CDib(bmap);

    pRDib = dibSrc.Rotate(nAngleDegCW, m_pTMgr->GetTransparentColor());
    wxBitmap pBMapHalf = pRDib;

    wxSize sizeHalf(pBMapHalf.GetSize());

    // Fetch color of small scale tile
    tile = m_pTMgr->GetTile(baseTileID, smallScale);
    wxColour crSmall = tile.GetSmallColor();

    // Create the tile in our special tile set...
    TileID tidNew = m_pTMgr->CreateTile(m_nTileSet, sizeFull, sizeHalf, crSmall);
    m_pTMgr->UpdateTile(tidNew, pBMapFull, pBMapHalf, crSmall);

    // Finally, add the piece facing mapping...
    (*this)[state] = tidNew;

    return tidNew;
}

