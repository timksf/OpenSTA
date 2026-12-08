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

#include "FstParse.hh"

#include <cmath>
#include <cstdio>
#include <memory>

#include "fstapi.h"

#include "Debug.hh"
#include "Error.hh"
#include "Report.hh"
#include "Stats.hh"

namespace sta {

bool
isFstFile(const char *filename)
{
  bool is_fst = false;
  FILE *stream = fopen(filename, "rb");
  if (stream) {
    // A VCD file (or gzip header) never starts with these bytes.
    int block_type = fgetc(stream);
    is_fst = block_type == FST_BL_HDR || block_type == FST_BL_ZWRAPPER;
    fclose(stream);
  }
  else
    throw FileNotReadable(filename);
  return is_fst;
}

FstParse::FstParse(Report *report,
                   Debug *debug) :
  report_(report),
  debug_(debug)
{
}

void
FstParse::read(const char *filename,
               VcdReader *reader,
               VcdTime begin_time,
               VcdTime end_time)
{
  if (isFstFile(filename)) {
    std::unique_ptr<void, void (*)(void *)> fst(fstReaderOpen(filename),
                                                fstReaderClose);
    if (fst) {
      Stats stats(debug_, report_);
      fst_ = fst.get();
      filename_ = filename;
      reader_ = reader;
      begin_time_ = begin_time;
      end_time_ = end_time;
      readHeader();
      readHierarchy();
      readValues();
      fst_ = nullptr;
      stats.report("Read FST");
    }
    else
      throw FileNotReadable(filename);
  }
  else
    report_->error(811, "{} is not an FST file.", filename);
}

void
FstParse::readHeader()
{
  reader_->setDate(fstReaderGetDateString(fst_));
  reader_->setVersion(fstReaderGetVersionString(fst_));
  readTimescale();
  VcdTime start_time = fstReaderGetStartTime(fst_);
  VcdTime end_time = fstReaderGetEndTime(fst_);
  reader_->setTimeMin(begin_time_ == vcd_null_time ? start_time : begin_time_);
  reader_->setTimeMax(end_time_ == vcd_null_time ? end_time : end_time_);
  prev_time_ = start_time;
}

void
FstParse::readTimescale()
{
  // FST stores the timescale as a power of ten seconds.
  int exponent = fstReaderGetTimescale(fst_);
  if (exponent < -15)
    report_->error(810, "FST file {} timescale 1e{}s is not supported.",
                   filename_, exponent);
  else if (exponent < -12)
    reader_->setTimeUnit("fs", 1e-15, std::pow(10.0, exponent + 15));
  else if (exponent < -9)
    reader_->setTimeUnit("ps", 1e-12, std::pow(10.0, exponent + 12));
  else
    reader_->setTimeUnit("ns", 1e-9, std::pow(10.0, exponent + 9));
}

void
FstParse::readHierarchy()
{
  // Handles are numbered from 1.
  fstHandle max_handle = fstReaderGetMaxHandle(fst_);
  ids_.assign(max_handle + 1, std::string());
  widths_.assign(max_handle + 1, 0);
  const fstHier *hier = fstReaderIterateHier(fst_);
  while (hier) {
    if (hier->htyp == FST_HT_SCOPE)
      scope_.push_back(hier->u.scope.name);
    else if (hier->htyp == FST_HT_UPSCOPE) {
      if (!scope_.empty())
        scope_.pop_back();
    }
    else if (hier->htyp == FST_HT_VAR)
      makeVar(hier);
    // Attributes do not change the variables.
    hier = fstReaderIterateHier(fst_);
  }
  reader_->endDefinitions();
}

static VcdVarType
fstVarType(unsigned char fst_type)
{
  switch (fst_type) {
  case FST_VT_VCD_WIRE:
    return VcdVarType::wire;
  case FST_VT_VCD_REG:
  case FST_VT_SV_LOGIC:
  case FST_VT_SV_BIT:
    return VcdVarType::reg;
  case FST_VT_VCD_PARAMETER:
    return VcdVarType::parameter;
  case FST_VT_VCD_INTEGER:
    return VcdVarType::integer;
  case FST_VT_VCD_REAL:
    return VcdVarType::real;
  case FST_VT_VCD_SUPPLY0:
    return VcdVarType::supply0;
  case FST_VT_VCD_SUPPLY1:
    return VcdVarType::supply1;
  case FST_VT_VCD_TIME:
    return VcdVarType::time;
  case FST_VT_VCD_TRI:
    return VcdVarType::tri;
  case FST_VT_VCD_TRIAND:
    return VcdVarType::triand;
  case FST_VT_VCD_TRIOR:
    return VcdVarType::trior;
  case FST_VT_VCD_TRIREG:
    return VcdVarType::trireg;
  case FST_VT_VCD_TRI0:
    return VcdVarType::tri0;
  case FST_VT_VCD_TRI1:
    return VcdVarType::tri1;
  case FST_VT_VCD_WAND:
    return VcdVarType::wand;
  case FST_VT_VCD_WOR:
    return VcdVarType::wor;
  default:
    // Strings, enums, events and other types without bit values.
    return VcdVarType::unknown;
  }
}

// Match the names VcdParse passes to the reader. Writers put a space
// between the name and the bus range ("bus [7:0]") like iverilog VCD
// files, which VcdParse joins except after an escaped name.
static std::string
fstVarName(const char *name)
{
  std::string var_name = name;
  if (!var_name.empty() && var_name[0] != '\\') {
    size_t range_pos = var_name.rfind(" [");
    if (range_pos != std::string::npos)
      var_name.erase(range_pos, 1);
  }
  return var_name;
}

void
FstParse::makeVar(const fstHier *hier)
{
  const auto &var = hier->u.var;
  std::string name = fstVarName(var.name);
  VcdVarType type = fstVarType(var.typ);
  fstHandle handle = var.handle;
  if (type == VcdVarType::unknown) {
    debugPrint(debug_, "read_vcd", 2, "skip var {} with FST type {}", name,
               static_cast<int>(var.typ));
  }
  else if (handle < ids_.size()) {
    // Aliases share the handle, so they share the id like VCD aliases.
    if (ids_[handle].empty()) {
      ids_[handle] = std::to_string(handle);
      // Real values are not bit strings, so they are not read.
      if (type != VcdVarType::real)
        widths_[handle] = var.length;
    }
    reader_->makeVar(scope_, name, type, var.length, ids_[handle]);
  }
}

static void
fstValueChange(void *parse,
               uint64_t time,
               fstHandle handle,
               const unsigned char *value)
{
  static_cast<FstParse *>(parse)->appendValue(time, handle, value);
}

void
FstParse::readValues()
{
  size_t read_count = 0;
  for (fstHandle handle = 1; handle < ids_.size(); handle++) {
    if (widths_[handle] > 0 && reader_->varIdUsed(ids_[handle])) {
      fstReaderSetFacProcessMask(fst_, handle);
      read_count++;
    }
  }
  debugPrint(debug_, "read_vcd", 1, "read values of {} of {} FST handles",
             read_count, ids_.size() - 1);
  fstReaderIterBlocks(fst_, fstValueChange, this, nullptr);
}

// Map the 4 and 9 state values to the VCD values 0 1 X Z U.
static char
fstValueChar(unsigned char value)
{
  switch (value) {
  case '0':
  case 'l':
  case 'L':
    return '0';
  case '1':
  case 'h':
  case 'H':
    return '1';
  case 'z':
  case 'Z':
    return 'Z';
  case 'u':
  case 'U':
    return 'U';
  default:
    return 'X';
  }
}

void
FstParse::appendValue(VcdTime time,
                      uint32_t handle,
                      const unsigned char *value)
{
  if (time > prev_time_)
    reader_->varMinDeltaTime(time - prev_time_);
  prev_time_ = time;
  const std::string &id = ids_[handle];
  uint32_t width = widths_[handle];
  if (width == 1)
    reader_->varAppendValue(id, time, fstValueChar(value[0]));
  else {
    // FST values start with the most significant bit.
    bus_value_.resize(width);
    for (uint32_t bit = 0; bit < width; bit++)
      bus_value_[bit] = fstValueChar(value[width - 1 - bit]);
    reader_->varAppendBusValue(id, time, bus_value_);
  }
}

} // namespace sta
