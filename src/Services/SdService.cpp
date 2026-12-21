#include "SdService.h"
#include <Esp.h>

SdService::SdService() {}

bool SdService::begin() {
    sdCardSPI.begin(
        globalState.getSdCardCLKPin(),
        globalState.getSdCardMISOPin(),
        globalState.getSdCardMOSIPin(),
        globalState.getSdCardCSPin()
    );
    delay(10);

    if (!SD.begin(globalState.getSdCardCSPin(), sdCardSPI)) {
        sdCardMounted = false;
        return false;
    }

    sdCardMounted = true;
    return sdCardMounted;
}

void SdService::close() {
    SD.end();
    cachedDirectoryElements.clear();
    sdCardMounted = false;
}

bool SdService::isFile(const std::string& filePath) {
    File f = SD.open(filePath.c_str());
    if (f && !f.isDirectory()) {
        f.close();
        return true;
    }
    return false;
}

bool SdService::isDirectory(const std::string& path) {
    File f = SD.open(path.c_str());
    if (f && f.isDirectory()) {
        f.close();
        return true;
    }
    return false;
}

bool SdService::getSdState() {
    return sdCardMounted;
}

std::vector<std::string> SdService::listElements(const std::string& dirPath, size_t limit) {
    if (limit == 0) {
        limit = globalState.getFileCountLimit();
    }

    std::vector<std::string> filesList;
    std::vector<std::string> foldersList;

    if (!sdCardMounted) {
        return filesList;
    }

    File dir = SD.open(dirPath.c_str());
    if (!dir || !dir.isDirectory()) {
        return filesList;
    }

    File file = dir.openNextFile();
    size_t i = 0;
    while (file && i < limit) {
        if (file.name()[0] != '.') {  // Exclude hidden files
            if (file.isDirectory()) {
                foldersList.push_back(file.name());
            } else {
                filesList.push_back(file.name());
            }
            i++;
        }

        file = dir.openNextFile();
    }

    std::sort(foldersList.begin(), foldersList.end());
    std::sort(filesList.begin(), filesList.end());
    foldersList.insert(foldersList.end(), filesList.begin(), filesList.end());

    return foldersList;
}

std::vector<uint8_t> SdService::readBinaryFile(const std::string& filePath) {
    std::vector<uint8_t> content;
    if (!sdCardMounted) {
        return content;
    }

    File file = SD.open(filePath.c_str(), FILE_READ);
    if (!file || file.isDirectory()) return {};
    const size_t size = file.size();
    // Reject files that cannot fit even the input buffer before allocating.
    if (!size || size > ESP.getMaxAllocHeap()) {
        file.close();
        return {};
    }
    content.resize(size);
    const size_t count = size ? file.read(content.data(), size) : 0;
    file.close();
    if (count != size) return {};
    return content;
}

std::string SdService::readFile(const std::string& filePath) {
    std::string content;
    if (!sdCardMounted) {
        return content;
    }

    File file = SD.open(filePath.c_str());
    if (file) {
        while (file.available()) {
            content += static_cast<char>(file.read());
        }
        file.close();
    }
    return content;
}

bool SdService::writeFile(const std::string& filePath, const std::string& data) {
    if (!sdCardMounted) {
        return false;
    }

    File file = SD.open(filePath.c_str(), FILE_WRITE);
    if (file) {
        file.write(reinterpret_cast<const uint8_t*>(data.c_str()), data.size());
        file.close();
        return true;
    }
    return false;
}

vault_storage::Result SdService::saveVault(const std::string& path, const std::vector<uint8_t>& data, bool replace) {
    if (!sdCardMounted || !validateVaultFile(path)) return vault_storage::Result::Failed;
    if (replace && !isFile(path)) return vault_storage::Result::Failed;
    const auto result = vault_storage::save(SD, path, data, replace);
    removeCachedPath(getParentDirectory(path));
    return result;
}

bool SdService::appendToFile(const std::string& filePath, const std::string& data) {
    if (!sdCardMounted) {
        return false;
    }

    File file = SD.open(filePath.c_str(), FILE_APPEND);
    if (file) {
        file.write(reinterpret_cast<const uint8_t*>(data.c_str()), data.size());
        file.close();
        return true;
    }
    return false;
}

bool SdService::deleteFile(const std::string& filePath) {
    if (!sdCardMounted) {
        return false;
    }

    if (SD.exists(filePath.c_str())) {
        return SD.remove(filePath.c_str());
    }
    return false;
}

bool SdService::validateVaultFile(const std::string& filePath) {
    // Vérifie si l'extension correspond à un fichier de coffre
    return getFileExt(filePath) == "vault";
}

std::string SdService::getFileExt(const std::string& path) {
    size_t pos = path.find_last_of('.');
    return (pos != std::string::npos && pos < path.length() - 1) ? path.substr(pos + 1) : "";
}

std::string SdService::getParentDirectory(const std::string& path) {
    size_t pos = path.find_last_of('/');
    return (pos != std::string::npos && pos > 0) ? path.substr(0, pos) : "/";
}

std::vector<std::string> SdService::getCachedDirectoryElements(const std::string& path) {
    if (cachedDirectoryElements.find(path) != cachedDirectoryElements.end()) {
        return cachedDirectoryElements[path];
    }

    std::vector<std::string> elements = listElements(path);
    if (elements.size() > 4 && globalState.getFileCacheLimit() > 0) {
        if (cachedDirectoryElements.size() >= globalState.getFileCacheLimit()) {
            cachedDirectoryElements.erase(cachedDirectoryElements.begin());
        }
        cachedDirectoryElements[path] = elements;
    }
    return elements;
}

void SdService::setCachedDirectoryElements(const std::string& path, const std::vector<std::string>& elements) {
    cachedDirectoryElements[path] = elements;
}

void SdService::removeCachedPath(const std::string& path) {
    cachedDirectoryElements.erase(path);
}

std::string SdService::getFileName(const std::string& path) {
    size_t lastSlash = path.find_last_of('/');
    size_t lastDot = path.find_last_of('.');
    if (lastDot == std::string::npos || lastDot < lastSlash) {
        lastDot = path.length(); // Not ext, get end of path
    }
    size_t start = (lastSlash != std::string::npos) ? lastSlash + 1 : 0;
    return path.substr(start, lastDot - start);
}

bool SdService::ensureDirectory(const std::string& directory) {
    if (!sdCardMounted) {
        return false;
    }

    if (!SD.exists(directory.c_str())) {
        return SD.mkdir(directory.c_str()); // Create forlder
    }
    return true; // Folder already exists
}