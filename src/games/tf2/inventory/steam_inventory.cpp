#include "transport.h"
#include "diagnostics.h"
#include <chrono>
#include <cstdio>
#include <vector>
#include <windows.h>
#include <steam_api.h>

namespace SfmTf
{
uint64_t CurrentOwner(uint32_t appId)
{
    auto *user = SteamUser();
    auto *utils = SteamUtils();
    if (!appId || !user || !utils || !SteamHTTP() || !user->BLoggedOn() ||
        utils->GetAppID() != appId || utils->GetConnectedUniverse() != k_EUniversePublic)
        return 0;
    const CSteamID id = user->GetSteamID();
    return id.IsValid() && id.BIndividualAccount() ? id.ConvertToUint64() : 0;
}

namespace
{
using Clock = std::chrono::steady_clock;

class InventoryRequest
{
public:
    Status status = Status::Closed;
    uint64_t owner = 0;
    uint32_t app = 0;
    Completion complete = nullptr;
    Clock::time_point deadline{};
    HAuthTicket ticket = k_HAuthTicketInvalid;
    HTTPRequestHandle request = INVALID_HTTPREQUEST_HANDLE;
    CCallbackManual<InventoryRequest, GetTicketForWebApiResponse_t> ticketCallback;
    CCallResult<InventoryRequest, HTTPRequestCompleted_t> responseCallback;

    void finish(Status next)
    {
        responseCallback.Cancel();
        ticketCallback.Unregister();
        if (request != INVALID_HTTPREQUEST_HANDLE && SteamHTTP())
            SteamHTTP()->ReleaseHTTPRequest(request);
        if (ticket != k_HAuthTicketInvalid && SteamUser())
            SteamUser()->CancelAuthTicket(ticket);
        request = INVALID_HTTPREQUEST_HANDLE;
        ticket = k_HAuthTicketInvalid;
        complete = nullptr;
        status = next;
    }

    void onTicket(GetTicketForWebApiResponse_t *event)
    {
        if (!event || event->m_hAuthTicket != ticket || request != INVALID_HTTPREQUEST_HANDLE) return;
        TraceInventory("Steam result", event->m_eResult);
        if (event->m_eResult != k_EResultOK || event->m_cubTicket <= 0 ||
            event->m_cubTicket > GetTicketForWebApiResponse_t::k_nCubTicketMaxLength ||
            CurrentOwner(app) != owner)
            return finish(Status::Denied);

        auto *http = SteamHTTP();
        request = http->CreateHTTPRequest(k_EHTTPMethodGET,
            "https://www.teamfortress.com/webapi/ISDK/GetInventory/v0001");
        if (!request) return finish(Status::Failed);
        char application[16];
        sprintf_s(application, "%u", app);
        constexpr char hex[] = "0123456789abcdef";
        char encoded[GetTicketForWebApiResponse_t::k_nCubTicketMaxLength * 2 + 1]{};
        for (int index = 0; index < event->m_cubTicket; ++index)
        {
            const auto byte = event->m_rgubTicket[index];
            encoded[2 * index] = hex[byte >> 4];
            encoded[2 * index + 1] = hex[byte & 15];
        }
        const bool configured = http->SetHTTPRequestGetOrPostParameter(request, "appid", application) &&
            http->SetHTTPRequestGetOrPostParameter(request, "ticket", encoded);
        SecureZeroMemory(encoded, sizeof(encoded));
        SteamAPICall_t call = k_uAPICallInvalid;
        if (!configured || !http->SetHTTPRequestNetworkActivityTimeout(request, 60) ||
            !http->SendHTTPRequest(request, &call) || call == k_uAPICallInvalid)
            return finish(Status::Failed);
        responseCallback.Set(call, this, &InventoryRequest::onResponse);
        deadline = Clock::now() + std::chrono::seconds(90);
    }

    void onResponse(HTTPRequestCompleted_t *event, bool failed)
    {
        TraceInventory("HTTP status", event ? event->m_eStatusCode : 0);
        if (failed || !event || event->m_hRequest != request || !event->m_bRequestSuccessful)
            return finish(Status::Failed);
        if (event->m_eStatusCode == 401 || event->m_eStatusCode == 403 || CurrentOwner(app) != owner)
            return finish(Status::Denied);
        uint32 size = 0;
        auto *http = SteamHTTP();
        if (event->m_eStatusCode != k_EHTTPStatusCode200OK ||
            !http->GetHTTPResponseBodySize(request, &size) || !size || size > 16 * 1024 * 1024)
            return finish(Status::Failed);
        std::vector<uint8> body(size + 1);
        if (!http->GetHTTPResponseBodyData(request, body.data(), size))
            return finish(Status::Failed);
        finish(complete(reinterpret_cast<const char *>(body.data()), static_cast<int>(size), owner));
    }
};

InventoryRequest pending;
}

bool Request(uint32_t appId, uint64_t owner, Completion complete)
{
    if (!owner || !complete || CurrentOwner(appId) != owner) return false;
    Cancel();
    pending.app = appId;
    pending.owner = owner;
    pending.complete = complete;
    pending.status = Status::Requesting;
    pending.deadline = Clock::now() + std::chrono::seconds(30);
    pending.ticketCallback.Register(&pending, &InventoryRequest::onTicket);
    pending.ticket = SteamUser()->GetAuthTicketForWebApi("tf2sdk");
    if (pending.ticket != k_HAuthTicketInvalid) return true;
    pending.finish(Status::Failed);
    return false;
}

Status Poll()
{
    if (pending.status == Status::Requesting && Clock::now() > pending.deadline)
        pending.finish(Status::Failed);
    return pending.status;
}

void Cancel()
{
    pending.finish(Status::Closed);
}
}
