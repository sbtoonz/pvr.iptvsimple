/*
 *  Copyright (C) 2005-2021 Team Kodi (https://kodi.tv)
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSE.md for more information.
 */

#pragma once

#include "InstanceSettings.h"
#include "data/Channel.h"

#include <algorithm>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <kodi/addon-instance/pvr/Channels.h>

namespace iptvsimple
{
  class ChannelGroups;

  namespace data
  {
    class ChannelGroup;
  }

  class Channels
  {
  public:
    Channels(std::shared_ptr<iptvsimple::InstanceSettings>& settings);

    bool Init();

    int GetChannelsAmount() const;
    PVR_ERROR GetChannels(kodi::addon::PVRChannelsResultSet& results, bool radio) const;
    bool GetChannel(const kodi::addon::PVRChannel& channel, iptvsimple::data::Channel& myChannel) const;
    bool GetChannel(int uniqueId, iptvsimple::data::Channel& myChannel) const;

    bool AddChannel(iptvsimple::data::Channel& channel, std::vector<int>& groupIdList, iptvsimple::ChannelGroups& channelGroups, bool channelHadGroups);
    iptvsimple::data::Channel* GetChannel(int uniqueId);
    const iptvsimple::data::Channel* GetChannel(int uniqueId) const;
    const iptvsimple::data::Channel* FindChannel(const std::string& id, const std::string& displayName) const;
    const std::vector<data::Channel>& GetChannelsList() const { return m_channels; }
    void Clear();

    int GetCurrentChannelNumber() const { return m_currentChannelNumber; }
    void ChannelsLoadFailed() { m_channelsLoadFailed = true; };

  private:
    static std::string ToLower(const std::string& str);
    int GenerateChannelId(const char* channelName, const char* streamUrl);
    void IndexChannel(size_t idx);

    int m_currentChannelNumber;
    bool m_channelsLoadFailed = false;

    std::vector<iptvsimple::data::Channel> m_channels;

    std::unordered_map<std::string, size_t> m_tvgIdIndex;
    std::unordered_map<std::string, size_t> m_tvgNameIndex;
    std::unordered_map<std::string, size_t> m_channelNameIndex;
    std::unordered_map<int, size_t> m_uniqueIdIndex;

    std::shared_ptr<iptvsimple::InstanceSettings> m_settings;
  };
} //namespace iptvsimple
