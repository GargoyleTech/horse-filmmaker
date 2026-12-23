#pragma once

struct SfmSteamClientContext {
    void* user;
    void* friends;
    void* utils;
    void* matchmaking;
    void* userStats;
    void* apps;
    void* matchmakingServers;
    void* networking;
    void* remoteStorage;
    void* screenshots;
    void* http;
    void* unifiedMessages;
};

struct SfmSteamServerContext {
    void* gameServer;
    void* utils;
    void* networking;
    void* gameServerStats;
    void* http;
};

bool SfmConnectSteamClient(SfmSteamClientContext& context, void* client, int user, int pipe);
bool SfmConnectSteamServer(SfmSteamServerContext& context, void* client, int user, int pipe);
