// OpenSTA, Static Timing Analyzer
// Copyright (c) 2026, Parallax Software, Inc.
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.
//
// The origin of this software must not be misrepresented; you must not
// claim that you wrote the original software.
//
// Altered source versions must be plainly marked as such, and must not be
// misrepresented as being the original software.
//
// This notice may not be removed or altered from any source distribution.

#pragma once

#include <functional>
#include <string_view>

#include "VcdParse.hh"

namespace sta {

class Mode;
class StaState;

// Reads a waveform file, passing its variables and value changes to reader.
using WaveformParseFunc = std::function<void (VcdReader *reader)>;

// Annotate pin activities from the value changes that parse passes to
// a VcdReader. Shared by read_vcd (VcdParse) and read_fst (FstParse).
void
readWaveformActivities(std::string_view scope,
                       const Mode *mode,
                       VcdTime begin_time,
                       VcdTime end_time,
                       const WaveformParseFunc &parse,
                       StaState *sta);

} // namespace sta
