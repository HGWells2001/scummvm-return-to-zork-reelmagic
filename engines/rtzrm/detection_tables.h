/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef RTZRM_DETECTION_TABLES_H
#define RTZRM_DETECTION_TABLES_H

#include "rtzrm/detection.h"

#include "common/translation.h"

namespace Rtzrm {

static const MadeGameDescription gameDescriptions[] = {

	{
		// Return to Zork - English ReelMagic MPEG version 1.00 5/25/94 (installed)
		// This release replaces most of the animations with MPEG-1 video which was
		// decoded by a Sigma Designs ReelMagic card.
		{
			"rtzrm",
			"ReelMagic V1.00, 5/25/94, installed, CD",
			AD_ENTRY1s("rtzrm.dat", "2cb1a9fa63536cf56f104a729aa72a91", 506368),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_CD,
			GUIO2(GAMEOPTION_INTRO_MUSIC_DIGITAL, GAMEOPTION_REELMAGIC_REDUCE)
		},
		GID_RTZ,
		0,
		GF_CD | GF_REELMAGIC,
		3,
	},

	{
		// Return to Zork - English ReelMagic MPEG version 1.00 5/25/94
		{
			"rtzrm",
			"ReelMagic V1.00, 5/25/94, CD",
			AD_ENTRY1s("rtzrm.red", "861470fa722260217127c7e5c1b1ff4a", 278708),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_CD,
			GUIO2(GAMEOPTION_INTRO_MUSIC_DIGITAL, GAMEOPTION_REELMAGIC_REDUCE)
		},
		GID_RTZ,
		0,
		GF_CD_COMPRESSED | GF_REELMAGIC,
		3,
	},

	{ AD_TABLE_END_MARKER, 0, 0, 0, 0 }
};

/**
 * The fallback game descriptor used by the Rtzrm engine's fallbackDetector.
 * Contents of this struct are to be overwritten by the fallbackDetector.
 */
static MadeGameDescription g_fallbackDesc = {
	{
		"",
		"",
		AD_ENTRY1(0, 0), // This should always be AD_ENTRY1(0, 0) in the fallback descriptor
		Common::UNK_LANG,
		Common::kPlatformDOS,
		ADGF_NO_FLAGS,
		GUIO0()
	},
	0,
	0,
	0,
	0,
};

} // End of namespace Rtzrm

#endif
