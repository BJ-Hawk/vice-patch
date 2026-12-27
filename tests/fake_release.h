// A release served from memory: httpGet answers from g_web instead of the network. Include after the updater's source.
#pragma once
#include <map>
#include <string>
#include <vector>

static std::map<std::wstring, std::string> g_web;
static int g_requests;

namespace vp::update {
bool httpGet(const std::wstring& url, size_t maxBytes, std::vector<uint8_t>& out, std::atomic<size_t>* progress) {
    g_requests++;
    out.clear();
    auto found = g_web.find(url);
    if (found == g_web.end() || found->second.size() > maxBytes) return false;
    out.assign(found->second.begin(), found->second.end());
    if (progress) *progress = out.size();
    return true;
}
}
