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

#include "base/plugins.h"
#include "engines/advancedDetector.h"

#include "rtzrm/detection.h"

#include "common/config-manager.h"

static const PlainGameDescriptor madeGames[] = {
	{"rtzrm", "Return to Zork (ReelMagic)"},
	{nullptr, nullptr}
};

#include "rtzrm/detection_tables.h"

class RtzrmMetaEngineDetection : public AdvancedMetaEngineDetection<Rtzrm::MadeGameDescription> {
public:
	RtzrmMetaEngineDetection() : AdvancedMetaEngineDetection(Rtzrm::gameDescriptions, madeGames) {
		_guiOptions = GUIO1(GAMEOPTION_TTS);
	}

	const char *getName() const override {
		return "rtzrm";
	}

	const char *getEngineName() const override {
		return "Return to Zork ReelMagic";
	}

	const char *getOriginalCopyright() const override {
		return "MADE Engine (C) Activision";
	}

	ADDetectedGame fallbackDetect(const FileMap &allFiles, const Common::FSList &fslist, ADDetectedGameExtraInfo **extra) const override;
};

ADDetectedGame RtzrmMetaEngineDetection::fallbackDetect(const FileMap &allFiles, const Common::FSList &fslist, ADDetectedGameExtraInfo **extra) const {
	// Set the default values for the fallback descriptor's ADGameDescription part.
	Rtzrm::g_fallbackDesc.desc.language = Common::UNK_LANG;
	Rtzrm::g_fallbackDesc.desc.platform = Common::kPlatformDOS;
	Rtzrm::g_fallbackDesc.desc.flags = ADGF_NO_FLAGS;

	// Set default values for the fallback descriptor's MadeGameDescription part.
	Rtzrm::g_fallbackDesc.gameID = 0;
	Rtzrm::g_fallbackDesc.features = 0;
	Rtzrm::g_fallbackDesc.version = 3;

	//return (const ADGameDescription *)&Rtzrm::g_fallbackDesc;
	return ADDetectedGame();
}

REGISTER_PLUGIN_STATIC(RTZRM_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, RtzrmMetaEngineDetection);
