/*
 *  Copyright (C) 2005-2020 Team Kodi
 *  https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSE.md for more information.
 */

#include "Media.h"

#include "../IptvSimple.h"
#include "utilities/Logger.h"

#include <algorithm>
#include <cctype>

#include <kodi/tools/StringUtils.h>

using namespace iptvsimple;
using namespace iptvsimple::data;
using namespace iptvsimple::utilities;
using namespace kodi::tools;

Media::Media(std::shared_ptr<iptvsimple::InstanceSettings>& settings) : m_settings(settings)
{
}

void Media::GetMedia(std::vector<kodi::addon::PVRRecording>& kodiRecordings)
{
  for (auto& mediaEntry : m_media)
  {
    Logger::Log(LEVEL_DEBUG, "%s - Transfer mediaEntry '%s', MediaEntry Id '%s'", __func__, mediaEntry.GetTitle().c_str(), mediaEntry.GetMediaEntryId().c_str());
    kodi::addon::PVRRecording kodiRecording;

    mediaEntry.UpdateTo(kodiRecording, IsInVirtualMediaEntryFolder(mediaEntry), m_haveMediaTypes);

    kodiRecordings.emplace_back(kodiRecording);
  }
}

int Media::GetNumMedia() const
{
  return m_media.size();
}

void Media::Clear()
{
  m_media.clear();
  m_mediaIdMap.clear();
  m_tvgIdIndex.clear();
  m_tvgNameIndex.clear();
  m_m3uNameIndex.clear();
  m_haveMediaTypes = false;
}

std::string Media::ToLower(const std::string& str)
{
  std::string result = str;
  std::transform(result.begin(), result.end(), result.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  return result;
}

void Media::IndexMediaEntry(size_t idx)
{
  const auto& entry = m_media[idx];

  std::string lowerTvgId = ToLower(entry.GetTvgId());
  if (!lowerTvgId.empty())
    m_tvgIdIndex.emplace(lowerTvgId, idx);

  std::string lowerTvgName = ToLower(entry.GetTvgName());
  if (!lowerTvgName.empty())
    m_tvgNameIndex.emplace(lowerTvgName, idx);

  std::string lowerM3uName = ToLower(entry.GetM3UName());
  if (!lowerM3uName.empty())
    m_m3uNameIndex.emplace(lowerM3uName, idx);
}

namespace
{

int GenerateMediaEntryId(const char* providerName, const char* streamUrl)
{
  std::string concat(providerName);
  concat.append(streamUrl);

  const char* calcString = concat.c_str();
  int iId = 0;
  int c;
  while ((c = *calcString++))
    iId = ((iId << 5) + iId) + c; /* iId * 33 + c */

  return abs(iId);
}

} // unamed namespace

bool Media::AddMediaEntry(MediaEntry& mediaEntry, std::vector<int>& groupIdList, ChannelGroups& channelGroups, bool channelHadGroups)
{
  // ponytail: cap media entries so Kodi doesn't choke rendering 128k recordings
  static const size_t MAX_MEDIA_ENTRIES = 5000;
  if (m_media.size() >= MAX_MEDIA_ENTRIES)
    return false;

  // If we have no groups set for this media check it that's ok before adding it.
  // Note that TV is a proxy for Media. There is no concept of radio for media
  if (m_settings->AllowTVChannelGroupsOnly() && groupIdList.empty())
    return false;

  std::string mediaEntryId = std::to_string(GenerateMediaEntryId(mediaEntry.GetProviderName().c_str(),
                                                                 mediaEntry.GetStreamURL().c_str()));
  mediaEntryId.append("-" + mediaEntry.GetDirectory() + mediaEntry.GetTitle());
  mediaEntry.SetMediaEntryId(mediaEntryId);

  // Media Ids must be unique
  if (m_mediaIdMap.find(mediaEntryId) != m_mediaIdMap.end())
    return false;

  bool belongsToGroup = false;
  for (int myGroupId : groupIdList)
  {
    if (channelGroups.GetChannelGroup(myGroupId) != nullptr)
      belongsToGroup = true;
  }


  // We only care if a media entry belongs to a group if it had groups to begin with
  // Note that a channel can have had groups but no have no groups valid currently.
  if (!belongsToGroup && channelHadGroups)
    return false;

  m_media.emplace_back(mediaEntry);
  IndexMediaEntry(m_media.size() - 1);
  m_mediaIdMap.insert({mediaEntryId, mediaEntry});

  return true;
}

MediaEntry Media::GetMediaEntry(const std::string& mediaEntryId) const
{
  MediaEntry entry{m_settings};

  auto mediaEntryPair = m_mediaIdMap.find(mediaEntryId);
  if (mediaEntryPair != m_mediaIdMap.end())
  {
    entry = mediaEntryPair->second;
  }

  return entry;
}

bool Media::IsInVirtualMediaEntryFolder(const MediaEntry& mediaEntryToCheck) const
{
  const std::string& mediaEntryFolderToCheck = mediaEntryToCheck.GetFolderTitle();

  int iMatches = 0;
  for (const auto& mediaEntry : m_media)
  {
    if (mediaEntryFolderToCheck == mediaEntry.GetFolderTitle())
    {
      iMatches++;
      Logger::Log(LEVEL_DEBUG, "%s Found MediaEntry title '%s' in media vector!", __func__, mediaEntryFolderToCheck.c_str());
      if (iMatches > 1)
      {
        Logger::Log(LEVEL_DEBUG, "%s Found MediaEntry title twice '%s' in media vector!", __func__, mediaEntryFolderToCheck.c_str());
        return true;
      }
    }
  }

  return false;
}

const MediaEntry Media::GetMediaEntry(const kodi::addon::PVRRecording& recording)
{
  Logger::Log(LEVEL_INFO, "%s", __func__);

  return GetMediaEntry(recording.GetRecordingId());
}

const std::string Media::GetMediaEntryURL(const kodi::addon::PVRRecording& recording)
{
  Logger::Log(LEVEL_INFO, "%s", __func__);

  auto mediaEntry = GetMediaEntry(recording.GetRecordingId());

  if (!mediaEntry.GetMediaEntryId().empty())
    return mediaEntry.GetStreamURL();

  return "";
}

const MediaEntry* Media::FindMediaEntry(const std::string& id, const std::string& displayName) const
{
  std::string lowerId = ToLower(id);
  auto it = m_tvgIdIndex.find(lowerId);
  if (it != m_tvgIdIndex.end())
    return &m_media[it->second];

  if (displayName.empty())
    return nullptr;

  std::string lowerName = ToLower(displayName);
  std::string lowerNameUnderscores = lowerName;
  std::replace(lowerNameUnderscores.begin(), lowerNameUnderscores.end(), ' ', '_');

  auto it2 = m_tvgNameIndex.find(lowerNameUnderscores);
  if (it2 != m_tvgNameIndex.end())
    return &m_media[it2->second];
  it2 = m_tvgNameIndex.find(lowerName);
  if (it2 != m_tvgNameIndex.end())
    return &m_media[it2->second];

  auto it3 = m_m3uNameIndex.find(lowerName);
  if (it3 != m_m3uNameIndex.end())
    return &m_media[it3->second];

  return nullptr;
}
