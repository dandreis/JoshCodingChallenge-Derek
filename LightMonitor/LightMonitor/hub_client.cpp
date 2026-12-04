// hub_client.cpp - see hub_client.h. The only file that includes httplib.
#include "hub_client.h"

#include "third_party/httplib.h"

namespace {

const int kTimeoutSeconds = 2;

enum class GetResult { Ok, NotFound, Failed };

// GETs `path`. On Ok, `body` holds the response body; on Failed, `error` says why.
GetResult get(httplib::Client& client, const std::string& path, std::string& body, std::string& error) {
    const httplib::Result response = client.Get(path);
    if (!response) {
        error = "GET " + path + " failed: " + httplib::to_string(response.error());
        return GetResult::Failed;
    }
    if (response->status == httplib::StatusCode::NotFound_404) {
        error = "GET " + path + " returned HTTP 404";
        return GetResult::NotFound;
    }
    if (response->status != httplib::StatusCode::OK_200) {
        error = "GET " + path + " returned HTTP " + std::to_string(response->status);
        return GetResult::Failed;
    }
    body = response->body;
    return GetResult::Ok;
}

}  // namespace

bool fetchSnapshot(const std::string& host, int port, LightMap& lights, std::string& error) {
    httplib::Client client(host, port);
    client.set_connection_timeout(kTimeoutSeconds, 0);
    client.set_read_timeout(kTimeoutSeconds, 0);
    client.set_write_timeout(kTimeoutSeconds, 0);

    try {
        std::string body;
        if (get(client, "/lights", body, error) != GetResult::Ok) {
            return false;
        }

        LightMap snapshot;
        for (const std::string& id : parseLightIds(nlohmann::json::parse(body))) {
            const GetResult result = get(client, "/lights/" + id, body, error);
            if (result == GetResult::NotFound) {
                continue;  // deleted since the list was read
            }
            if (result == GetResult::Failed) {
                return false;
            }
            const Light light = parseLight(nlohmann::json::parse(body));
            snapshot[light.id] = light;
        }

        lights.swap(snapshot);
        return true;
    } catch (const nlohmann::json::exception& e) {
        error = std::string("invalid data from hub: ") + e.what();
        return false;
    }
}
