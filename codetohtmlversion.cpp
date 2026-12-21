//---------------------------------------------------------------------------
/*
CodeToHtml, converts C++ code to HTML
Copyright (C) 2010-2015 Richel Bilderbeek

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.See the
GNU General Public License for more details.
You should have received a copy of the GNU General Public License
along with this program.If not, see <http://www.gnu.org/licenses/>.
*/
//---------------------------------------------------------------------------
//From http://www.richelbilderbeek.nl/ToolCodeToHtml.htm
//---------------------------------------------------------------------------
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Weffc++"
#pragma GCC diagnostic ignored "-Wunused-local-typedefs"
#include "codetohtmlversion.h"

#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>



#include <boost/lexical_cast.hpp>
#include <boost/version.hpp>

#include <QFile>

#ifdef BILDERBIKKEL_WT_INCLUDED
#include <Wt/WConfig.h>
#endif

#include "fileio.h"
#include "codetohtml.h"
#pragma GCC diagnostic pop

std::vector<std::string> ribi::c2h::Version::RunCommand(const std::string& command) noexcept
{
  const std::string filename { fileio::FileIo().GetTempFileName() };
  const std::string cmd { command + " > " + filename + " 2>&1" };
  const int error = std::system(cmd.c_str());
  std::vector<std::string> v;
  if (!error && fileio::FileIo().IsRegularFile(filename)) v = fileio::FileIo().FileToVector(filename);
  if (fileio::FileIo().IsRegularFile(filename)) fileio::FileIo().DeleteFile(filename);
  return v;
}

std::string ribi::c2h::Version::GetKeyValue(
  const std::vector<std::string>& lines,
  const std::string& key
) noexcept
{
  for(const std::string& s: lines)
  {
    if (s.size() > key.size() && s.substr(0, key.size()) == key)
    {
      const std::size_t i = s.find_last_of("=");
      return s.substr(i + 1);
    }
  }
  return "unknown";
}

std::string ribi::c2h::Version::GetQtCreatorVersion(const std::vector<std::string>& lines) noexcept
{
  for (const std::string& s: lines)
  {
    if (s.substr(0,11) == "Qt Creator ") return s.substr(11,5);
  }
  return "unknown";
}

std::string ribi::c2h::Version::GetFirstWord(const std::vector<std::string>& lines) noexcept
{
  if (lines.empty() || lines[0].empty()) return "unknown";
  return lines[0].substr(0, lines[0].find(' '));
}

std::string ribi::c2h::Version::GetWineVersion(const std::vector<std::string>& lines) noexcept
{
  //For example, 'wine-6.0.3'
  const std::string s = GetFirstWord(lines);
  if (s.size() <= 5 || s.substr(0, 5) != "wine-") return "unknown";
  return s.substr(5);
}

std::string ribi::c2h::Version::GetBoostVersion() noexcept
{
  std::string s = BOOST_LIB_VERSION;
  std::replace(s.begin(),s.end(),'_','.');
  return s;
}

std::string ribi::c2h::Version::GetGccVersion() noexcept
{
  return
      boost::lexical_cast<std::string>(__GNUC__)
    + "."
    + boost::lexical_cast<std::string>(__GNUC_MINOR__)
    + "."
    + boost::lexical_cast<std::string>(__GNUC_PATCHLEVEL__);
}

std::string ribi::c2h::Version::GetLubuntuVersion() noexcept
{
  return GetUbuntuVersion();
}

std::string ribi::c2h::Version::GetLubuntuVersionCodename() noexcept
{
  return GetUbuntuVersionCodename();
}

std::string ribi::c2h::Version::GetQtVersion() noexcept
{
  return QT_VERSION_STR;
}

std::string ribi::c2h::Version::GetQtCreatorVersion() noexcept
{
  return GetQtCreatorVersion(RunCommand("qtcreator -version"));
}

std::string ribi::c2h::Version::GetStlVersion() noexcept
{
  return __VERSION__;
}

std::string ribi::c2h::Version::GetUbuntuVersion() noexcept
{
  return GetKeyValue(RunCommand("cat /etc/*-release"), "DISTRIB_RELEASE");
}

std::string ribi::c2h::Version::GetUbuntuVersionCodename() noexcept
{
  return GetKeyValue(RunCommand("cat /etc/*-release"), "DISTRIB_CODENAME");
}

std::string ribi::c2h::Version::GetVirtualBoxVersion() noexcept
{
  return GetFirstWord(RunCommand("vboxmanage --version"));
}

std::string ribi::c2h::Version::GetWineVersion() noexcept
{
  return GetWineVersion(RunCommand("wine --version"));
}

std::string ribi::c2h::Version::GetWtVersion() noexcept
{
  #ifdef BILDERBIKKEL_WT_INCLUDED
  return WT_VERSION_STR;
  #else
  return "?.?.?";
  #endif
}
