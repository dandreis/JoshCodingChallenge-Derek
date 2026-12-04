// hub_client.h - fetches light state from the lights hub over HTTP.
#pragma once

#include <string>

#include "light.h"

// Fetches every light: GET /lights, then GET /lights/{id} for each one.
//
// All or nothing: returns true and fills `lights` only if the whole snapshot
// was read. On any network error, timeout, unexpected status or bad JSON it
// returns false, leaves `lights` untouched and describes the problem in
// `error`. A 404 for one light is not an error: it was deleted between the
// two requests, so it is left out of the snapshot.
bool fetchSnapshot(const std::string& host, int port, LightMap& lights, std::string& error);
