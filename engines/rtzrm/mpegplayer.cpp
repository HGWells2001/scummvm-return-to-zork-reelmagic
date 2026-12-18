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

#include "rtzrm/mpegplayer.h"
#include "rtzrm/made.h"
#include "rtzrm/screen.h"

#include "common/debug.h"
#include "common/file.h"
#include "common/memstream.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "graphics/surface.h"

#ifdef USE_MPEG2
#include "rtzrm/reelmagic_decoder.h"
#include "rtzrm/mpegps_decoder.h"
#endif

namespace Rtzrm {

MpegPlayer::MpegPlayer(MadeEngine *vm) :
		_vm(vm), _decoder(nullptr), _looping(false), _passComplete(false), _paused(false),
		_enginePaused(false), _enginePauseStart(0),
		_clockPaused(false), _clockPauseStart(0),
		_videoLayer(nullptr), _startTime(0), _framesDrawn(0), _loopFrames(0), _loops(0),
		_playToken(0), _frameDurNum(1001), _frameDurDen(30) {
}

MpegPlayer::~MpegPlayer() {
	stop();

	// stop() leaves the last picture attached to the screen, but the surface is
	// about to be freed.
	_vm->_screen->setVideoLayer(nullptr);

	if (_videoLayer) {
		_videoLayer->free();
		delete _videoLayer;
	}
}

#ifdef USE_MPEG2

/** Expose the protected video-track EOF query needed by these assets. */
class MadeMpegDecoder : public Video::RtzrmMPEGPSDecoder {
public:
	bool videoTracksEnded() const { return endOfVideoTracks(); }
};

void MpegPlayer::drawFrame(const Graphics::Surface *frame) {
	if (!_videoLayer)
		return;

	const uint bytesPerPixel = _videoLayer->format.bytesPerPixel;
	const int width = MIN<int>(_videoLayer->w, frame->w);

	// The common path is a 320x240 frame in the active screen format.
	if (_videoLayer->w == frame->w && _videoLayer->h == frame->h &&
		_videoLayer->pitch == frame->pitch) {
		memcpy(_videoLayer->getPixels(), frame->getPixels(), frame->pitch * frame->h);
		return;
	}

	_videoLayer->fillRect(_videoLayer->getRect(), 0);
	int srcY = 0;
	for (int y = 0; y < _videoLayer->h && srcY < frame->h; y++) {
		memcpy(_videoLayer->getBasePtr(0, y), frame->getBasePtr(0, srcY), width * bytesPerPixel);

		srcY++;
		if (!_vm->_screen->isGraphicsStretched() && (srcY % 6) == 5)
			srcY++;
	}
}

bool MpegPlayer::openDecoder() {
	if (!_loopData.empty()) {
		return openDecoderFrom(new Common::MemoryReadStream(
			&_loopData[0], _loopData.size(), DisposeAfterUse::NO));
	}

	Common::File *file = new Common::File();
	if (!file->open(_filename.c_str())) {
		warning("MpegPlayer: could not open '%s'", _filename.c_str());
		delete file;
		return false;
	}

	// Program streams need their audio padding repaired even when their video
	// headers are not scrambled. Bare elementary streams carry no audio.
	const bool magical = Video::RtzrmReelMagicMPEG::isReelMagicStream(*file);
	const bool programStream = Video::RtzrmReelMagicMPEG::isProgramStream(*file);
	debug(1, "RTZRMTRACE open file=%s magical=%d program=%d size=%lld",
		_filename.c_str(), magical ? 1 : 0, programStream ? 1 : 0, (long long)file->size());

	Common::SeekableReadStream *stream = file;
	if (magical || programStream) {
		stream = Video::RtzrmReelMagicMPEG::normalize(*file, Video::RtzrmReelMagicMPEG::kDefaultMagicKey, magical);
		delete file;
		if (!stream) {
			warning("MpegPlayer: could not prepare '%s'", _filename.c_str());
			return false;
		}
	}

	// Cache a prepared looping stream, avoiding disk I/O and both repair passes
	// at every loop boundary.
	if (_looping && _loopData.empty()) {
		if (stream->size() <= 0 || stream->size() > 0xFFFFFFFFU) {
			warning("MpegPlayer: invalid stream size for '%s'", _filename.c_str());
			delete stream;
			return false;
		}

		_loopData.resize((uint32)stream->size());
		stream->seek(0);
		if (stream->read(&_loopData[0], _loopData.size()) == _loopData.size()) {
			delete stream;
			stream = new Common::MemoryReadStream(
				&_loopData[0], _loopData.size(), DisposeAfterUse::NO);
		} else {
			_loopData.clear();
			stream->seek(0);
		}
	}

	return openDecoderFrom(stream);
}

bool MpegPlayer::openDecoderFrom(Common::SeekableReadStream *stream) {
	// Pace from the sequence header. The PTS values in these assets do not map
	// reliably to the displayed pictures.
	_frameDurNum = 1001;
	_frameDurDen = 30;
	Video::RtzrmReelMagicMPEG::getFrameDuration(*stream, _frameDurNum, _frameDurDen);
	stream->seek(0);

	_decoder = new MadeMpegDecoder();
	_decoder->setPrebufferedPackets(600);
	_decoder->setStopAtFirstFrame(true);
	_decoder->setAudioLeadTime(750);

	if (!_decoder->loadStream(stream)) {
		warning("MpegPlayer: could not load '%s'", _filename.c_str());
		delete _decoder;
		_decoder = nullptr;
		return false;
	}

	// Frames are copied directly into the screen's video layer, so the formats
	// must match exactly rather than merely use the same bytes per pixel.
	if (!_decoder->setOutputPixelFormat(_vm->_system->getScreenFormat())) {
		warning("MpegPlayer: unsupported screen format for '%s'", _filename.c_str());
		delete _decoder;
		_decoder = nullptr;
		return false;
	}

	_decoder->start();
	if (_enginePaused)
		_decoder->pauseVideo(true);
	return true;
}

bool MpegPlayer::start(const char *filename, int16 playMode, int16 layerMode) {
	if (!filename || !*filename) {
		warning("MpegPlayer: no filename supplied");
		return false;
	}
	if (playMode < kPlayOnce || playMode > kPlayBlocking) {
		warning("MpegPlayer: invalid play mode %d for '%s'", playMode, filename);
		return false;
	}

	stop();

	if (!_loopData.empty() && _filename != filename)
		_loopData.clear();

	_filename = filename;
	_looping = (playMode == kPlayLoop);
	_passComplete = false;
	_paused = false;
	_clockPaused = false;
	_clockPauseStart = 0;
	_playToken++;
	debug(1, "RTZRMTRACE start token=%u mode=%d layer=%d file=%s", _playToken, playMode, layerMode, _filename.c_str());

	if (!openDecoder()) {
		_looping = false;
		return false;
	}

	if (!_videoLayer) {
		_videoLayer = new Graphics::Surface();
		_videoLayer->create(320, _vm->_screen->getOutputHeight(),
			_vm->_system->getScreenFormat());
	}

	// The first argument to PLAYMPEGMOVIE is translated by MADERM.EXE to
	// ReelMagic surface Z-order 2 (MPEG over VGA) only when it equals 2;
	// every other value selects Z-order 4 (MPEG under VGA).
	_vm->_screen->setVideoInFront(layerMode == 2);

	// The first cutscene after the opening credits finishes them, as in PmvPlayer.
	if (scumm_stricmp(filename, "FWIZ01XX.MPG") == 0)
		_vm->_openingCreditsOpen = false;

	_vm->_screen->setVideoLayer(_videoLayer);

	_startTime = _vm->_system->getMillis();
	_framesDrawn = 0;
	_loopFrames = 0;
	_loops = 0;
	if (_enginePaused) {
		beginFrameClockPause();
		// The decoder was just created after the global pause began, so it has
		// not received the matching pauseVideo(true) from setEnginePaused().
		// Pause it here as well, otherwise its audio clock can advance while the
		// MADE frame clock is frozen.
		_decoder->pauseVideo(true);
	}

	// Prime the decoder before the mixer starts consuming its empty audio queue.
	update();
	return true;
}
bool MpegPlayer::restartForLoop() {
	if (_framesDrawn == _loopFrames)
		return false;

	delete _decoder;
	_decoder = nullptr;
	if (!openDecoder())
		return false;

	// Exclude decoder restart time from the frame schedule.
	_startTime = _vm->_system->getMillis() -
		(uint32)((uint64)_framesDrawn * _frameDurNum / _frameDurDen);
	_loopFrames = _framesDrawn;
	_loops++;
	debug(1, "RTZRMTRACE loop-restart token=%u file=%s loops=%u frames=%u", _playToken, _filename.c_str(), _loops, _framesDrawn);
	return true;
}

void MpegPlayer::update() {
	if (!_decoder || _enginePaused || _paused)
		return;

	if (!_decoder->isPlaying() || _decoder->videoTracksEnded()) {
		debug(1, "RTZRMTRACE pass-complete token=%u file=%s frames=%u loops=%u",
			_playToken, _filename.c_str(), _framesDrawn, _loops);
		_passComplete = true;

		if (_looping && restartForLoop()) {
			// A looping ReelMagic handle keeps reporting Playing. _passComplete is
			// retained only for the internal blocking-wait helper.
			_paused = false;
			return;
		}

		// Pause-on-complete is the hardware behaviour used by MADERM.EXE. Keep
		// both the decoder and last picture alive so external 106 can resume the
		// same handle rather than creating a different movie instance.
		beginFrameClockPause();
		_paused = true;
		_decoder->pauseVideo(true);
		return;
	}

	const uint32 now = _vm->_system->getMillis();
	const uint32 due = _startTime +
		(uint32)((uint64)_framesDrawn * _frameDurNum / _frameDurDen);
	if (now < due)
		return;

	const uint32 kMaxCatchUpFrames = 10;
	uint32 backlog = (uint32)(((uint64)(now - _startTime) * _frameDurDen) / _frameDurNum);
	backlog = (backlog > _framesDrawn) ? backlog - _framesDrawn : 0;
	backlog = MIN(backlog, kMaxCatchUpFrames);

	while (backlog > 1) {
		backlog--;
		if (!_decoder->decodeNextFrame() || _decoder->videoTracksEnded())
			break;
		_framesDrawn++;
	}

	const Graphics::Surface *frame = _decoder->decodeNextFrame();
	if (!frame)
		return;

	_framesDrawn++;
	drawFrame(frame);
	_vm->_screen->presentWorkScreen();
	_vm->_system->updateScreen();
}
void MpegPlayer::stop() {
	if (!_decoder)
		return;

	const uint32 elapsed = _vm->_system->getMillis() - _startTime;
	debug(1, "MpegPlayer: '%s' %s, %u frames in %u ms, %u loop(s)",
		_filename.c_str(), _looping ? "looping" : "once", _framesDrawn, elapsed, _loops);

	delete _decoder;
	_decoder = nullptr;

	// The card retains the current picture when playback stops.
	_vm->_screen->setVideoLayer(_videoLayer);
}

void MpegPlayer::pause() {
	debug(1, "RTZRMTRACE script-pause token=%u file=%s state=%d", _playToken, _filename.c_str(), playState());
	if (!_decoder || _paused)
		return;

	beginFrameClockPause();
	_paused = true;
	_decoder->pauseVideo(true);
}

void MpegPlayer::resume() {
	debug(1, "RTZRMTRACE script-resume token=%u file=%s state=%d", _playToken, _filename.c_str(), playState());
	if (!_decoder || !_paused)
		return;

	// VideoDecoder pause levels nest, which is important when the ScummVM
	// global pause and MADERM's script pause overlap.
	_decoder->pauseVideo(false);
	_paused = false;
	endFrameClockPause();
}

bool MpegPlayer::skip() {
	// Mode 2 is normally a persistent room/background overlay. Do not let the
	// Space shortcut destroy those handles.
	if (!_decoder || _looping || _passComplete)
		return false;

	debug(1, "MpegPlayer: user skipped '%s' with Space at frame %u",
		_filename.c_str(), _framesDrawn);

	// Match the state reached by natural completion. The script sees state 2
	// (Paused), blocking waits see !isPlaying(), and VideoDecoder::pauseVideo()
	// pauses both video and MPEG audio immediately.
	_passComplete = true;
	beginFrameClockPause();
	_paused = true;
	_decoder->pauseVideo(true);
	return true;
}
void MpegPlayer::close() {
	debug(1, "RTZRMTRACE script-close token=%u file=%s state=%d", _playToken, _filename.c_str(), playState());
	_paused = false;
	_passComplete = false;
	_clockPaused = false;
	_clockPauseStart = 0;
	stop();
	_loopData.clear();
	_vm->_screen->setVideoLayer(nullptr);
	_vm->_screen->setVideoInFront(false);
}

int16 MpegPlayer::playState() const {
	if (!_decoder)
		return kStateClosed;
	if (_paused)
		return kStatePaused;
	return kStatePlaying;
}

void MpegPlayer::beginFrameClockPause() {
	if (_clockPaused)
		return;
	_clockPaused = true;
	_clockPauseStart = _vm->_system->getMillis();
}

void MpegPlayer::endFrameClockPause() {
	if (!_clockPaused || _enginePaused || _paused)
		return;
	_startTime += _vm->_system->getMillis() - _clockPauseStart;
	_clockPauseStart = 0;
	_clockPaused = false;
}

void MpegPlayer::setEnginePaused(bool pause) {
	if (_enginePaused == pause)
		return;

	const uint32 now = _vm->_system->getMillis();
	if (pause) {
		debug(1, "RTZRMTRACE engine-pause token=%u file=%s", _playToken, _filename.c_str());
		_enginePaused = true;
		_enginePauseStart = now;
		beginFrameClockPause();
		if (_decoder)
			_decoder->pauseVideo(true);
		return;
	}

	debug(1, "RTZRMTRACE engine-resume token=%u file=%s paused_ms=%u", _playToken, _filename.c_str(), _enginePauseStart ? now - _enginePauseStart : 0);
	if (_decoder)
		_decoder->pauseVideo(false);
	_enginePaused = false;
	endFrameClockPause();
	_enginePauseStart = 0;
}
#else

bool MpegPlayer::start(const char *filename, int16 playMode, int16 layerMode) {
	warning("MpegPlayer: cannot play '%s'; ScummVM was built without MPEG-2 support",
		filename ? filename : "");
	return false;
}

void MpegPlayer::update() {
}

void MpegPlayer::stop() {
}

void MpegPlayer::pause() {
}

void MpegPlayer::resume() {
}

bool MpegPlayer::skip() {
	return false;
}

void MpegPlayer::close() {
}

void MpegPlayer::setEnginePaused(bool pause) {
	_enginePaused = pause;
}
int16 MpegPlayer::playState() const {
	return kStateClosed;
}

#endif // USE_MPEG2

} // End of namespace Rtzrm
