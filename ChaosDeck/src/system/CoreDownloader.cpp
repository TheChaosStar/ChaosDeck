#include "CoreDownloader.h"
#include <curl/curl.h>
#include <zip.h>
#include <filesystem>
#include <fstream>
#include <regex>
#include <cstdlib>
#include <iostream>
#include <algorithm>
#include <cctype>
#include <sstream>

namespace fs = std::filesystem;

namespace {
    size_t WriteStringCallback(void* contents, size_t size, size_t nmemb, std::string* userp) {
        userp->append(static_cast<char*>(contents), size * nmemb);
        return size * nmemb;
    }

    size_t WriteFileCallback(void* ptr, size_t size, size_t nmemb, FILE* stream) {
        return fwrite(ptr, size, nmemb, stream);
    }
}

std::string CoreDownloader::resolveCoresDir() const
{
    const char* home = std::getenv("HOME");
    if (home) {
        return (fs::path(home) / ".config/retroarch/cores").string();
    }
    return ".config/retroarch/cores";
}

CoreDownloader::CoreDownloader(const std::string& arch)
{
    m_coresDir = resolveCoresDir();
    m_baseUrl = "https://buildbot.libretro.com/nightly/linux/" + arch + "/latest/";
    fs::create_directories(m_coresDir);
}

bool CoreDownloader::fetchAvailableCores()
{
    CURL* curl = curl_easy_init();
    if (!curl) return false;

    std::string indexUrl = m_baseUrl + ".index-extended";
    std::string textBuffer;

    curl_easy_setopt(curl, CURLOPT_URL, indexUrl.c_str());
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "RetroArch/1.19.1");
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteStringCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &textBuffer);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 20L);

    CURLcode res = curl_easy_perform(curl);
    long httpCode = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK || httpCode != 200) {
        std::cerr << "[CoreManager] Erreur HTTP " << httpCode << " / cURL " << res << "\n";
        return false;
    }

    m_cores.clear();
    std::istringstream stream(textBuffer);
    std::string line;

    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();

        size_t lastSpace = line.find_last_of(' ');
        if (lastSpace == std::string::npos) continue;

        std::string zipFile = line.substr(lastSpace + 1);

        const std::string suffix = "_libretro.so.zip";
        if (zipFile.size() > suffix.size() &&
            zipFile.compare(zipFile.size() - suffix.size(), suffix.size(), suffix) == 0)
        {
            std::string soFile = zipFile.substr(0, zipFile.size() - 4);
            std::string cleanName = soFile.substr(0, soFile.size() - 3);

            CoreItem item;
            item.name = cleanName;
            item.filename = zipFile;
            item.soFilename = soFile;
            item.downloadUrl = m_baseUrl + zipFile;
            item.isInstalled = fs::exists(fs::path(m_coresDir) / soFile);

            m_cores.push_back(item);
        }
    }

    std::sort(m_cores.begin(), m_cores.end(), [](const CoreItem& a, const CoreItem& b) {
        std::string la = a.name, lb = b.name;
        std::transform(la.begin(), la.end(), la.begin(), [](unsigned char c) { return std::tolower(c); });
        std::transform(lb.begin(), lb.end(), lb.begin(), [](unsigned char c) { return std::tolower(c); });
        return la < lb;
    });

    std::cout << "[CoreManager] " << m_cores.size() << " cores charges depuis .index-extended\n";
    return !m_cores.empty();
}

void CoreDownloader::refreshLocalStatus()
{
    for (auto& core : m_cores) {
        core.isInstalled = fs::exists(fs::path(m_coresDir) / core.soFilename);
    }
}

bool CoreDownloader::installCore(int index)
{
    if (index < 0 || index >= static_cast<int>(m_cores.size())) return false;
    
    CoreItem& core = m_cores[index];
    std::string tempZip = "/tmp/" + core.filename;

    CURL* curl = curl_easy_init();
    if (!curl) return false;

    FILE* fp = fopen(tempZip.c_str(), "wb");
    if (!fp) {
        curl_easy_cleanup(curl);
        return false;
    }

    curl_easy_setopt(curl, CURLOPT_URL, core.downloadUrl.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteFileCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

    CURLcode res = curl_easy_perform(curl);
    fclose(fp);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        fs::remove(tempZip);
        return false;
    }

    int err = 0;
    zip_t* archive = zip_open(tempZip.c_str(), 0, &err);
    if (!archive) {
        fs::remove(tempZip);
        return false;
    }

    bool extracted = false;
    zip_int64_t numEntries = zip_get_num_entries(archive, 0);
    for (zip_int64_t i = 0; i < numEntries; ++i) {
        const char* entryName = zip_get_name(archive, i, 0);
        if (entryName && std::string(entryName).find(".so") != std::string::npos) {
            zip_file_t* zf = zip_fopen_index(archive, i, 0);
            if (zf) {
                fs::path outPath = fs::path(m_coresDir) / entryName;
                std::ofstream outFile(outPath, std::ios::binary);
                char buf[8192];
                zip_int64_t bytesRead;
                while ((bytesRead = zip_fread(zf, buf, sizeof(buf))) > 0) {
                    outFile.write(buf, bytesRead);
                }
                outFile.close();
                zip_fclose(zf);
                extracted = true;
                break;
            }
        }
    }
    
    zip_close(archive);
    fs::remove(tempZip);

    if (extracted) {
        core.isInstalled = true;
    }

    return extracted;
}
