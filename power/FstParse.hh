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

#include <cstdint>
#include <string>
#include <vector>

#include "VcdParse.hh"

struct fstHier;

namespace sta {

class Report;
class Debug;

// Reads an FST (Fast Signal Trace) waveform file, as written by Verilator,
// Icarus Verilog, GHDL or GTKWave's vcd2fst, and passes its variables and
// value changes to a VcdReader the same way VcdParse does for a VCD file.
// Values are streamed one block at a time, and only the variables the
// reader uses (VcdReader::varIdUsed) are decompressed.
class FstParse
{
public:
  FstParse(Report *report,
           Debug *debug);
  void read(const char *filename,
            VcdReader *reader,
            VcdTime begin_time,
            VcdTime end_time);
  // Value change callback from libfst.
  void appendValue(VcdTime time,
                   uint32_t handle,
                   const unsigned char *value);

private:
  void readHeader();
  void readTimescale();
  void readHierarchy();
  void makeVar(const fstHier *hier);
  void readValues();

  VcdReader *reader_ = nullptr;
  // libfst reader context.
  void *fst_ = nullptr;
  const char *filename_ = nullptr;
  VcdTime begin_time_ = vcd_null_time;
  VcdTime end_time_ = vcd_null_time;
  VcdTime prev_time_ = 0;
  VcdScope scope_;
  // FST handle -> VcdReader var id, empty if the handle has no var to read.
  std::vector<std::string> ids_;
  // FST handle -> var width, 0 if the values are not read.
  std::vector<uint32_t> widths_;
  // Reused bus value, least significant bit first.
  std::string bus_value_;

  Report *report_;
  Debug *debug_;
};

// True if the file starts with an FST header block.
// Throws FileNotReadable if the file cannot be opened.
bool
isFstFile(const char *filename);

} // namespace sta
