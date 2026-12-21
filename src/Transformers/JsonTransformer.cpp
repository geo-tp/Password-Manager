#include "JsonTransformer.h"
#include <ArduinoJson.h>
#include <cstring>
#include <utility>

std::string JsonTransformer::emptyJsonStructure() {
    return mergeEntriesAndCategoriesToJson({}, {});
}

std::string JsonTransformer::toJson(const std::vector<Entry>& entries) {
    JsonDocument doc;

    JsonArray entriesArray = doc.to<JsonArray>();
    for (const auto& entry : entries) {
        JsonObject entryObj = entriesArray.add<JsonObject>();
        entryObj["id"] = entry.getId();
        entryObj["serviceName"] = entry.getServiceName();
        entryObj["username"] = entry.getUsername();
        entryObj["password"] = entry.getPassword();
        entryObj["categoryIndex"] = entry.getCategoryIndex();
        entryObj["notes"] = entry.getNotes();
        entryObj["createdAt"] = static_cast<long>(entry.getCreatedAt());
        entryObj["updatedAt"] = static_cast<long>(entry.getUpdatedAt());
        entryObj["expiresAt"] = static_cast<long>(entry.getExpiresAt());
    }

    std::string jsonContent;
    serializeJson(doc, jsonContent);
    return jsonContent;
}

namespace {
// Count exactly what the parser consumed. A second document or a truncated
// record must never become a successful, partially populated vault.
struct VaultReader {
    const std::string& text;
    size_t pos;
    int read() {
        return pos < text.size() ? static_cast<unsigned char>(text[pos++]) : -1;
    }
    size_t readBytes(char* out, size_t length) {
        const size_t remaining = text.size() - pos;
        const size_t n = remaining < length ? remaining : length;
        std::memcpy(out, text.data() + pos, n);
        pos += n;
        return n;
    }
};

bool validText(JsonVariantConst value) {
    if (!value.is<const char*>()) return false;
    const auto str = value.as<JsonString>();
    return str.size() == std::strlen(str.c_str());
}

std::string readText(JsonVariantConst value) {
    return value.isNull() ? std::string() : value.as<std::string>();
}
}

bool JsonTransformer::parseVault(const std::string& json, std::vector<Entry>& entries,
                                std::vector<Category>& categories) {
    JsonDocument doc;
    VaultReader reader{json, 0};
    if (deserializeJson(doc, reader, DeserializationOption::NestingLimit(3)) ||
        doc.overflowed() || json.find_first_not_of(" \t\r\n", reader.pos) != std::string::npos ||
        !doc["entries"].is<JsonArray>() || !doc["categories"].is<JsonArray>()) return false;

    auto rows = doc["entries"].as<JsonArrayConst>();
    auto groups = doc["categories"].as<JsonArrayConst>();
    // Check both collections before publishing either one. Older saves may
    // omit optional notes and metadata. Missing strings stay empty.
    for (JsonObjectConst row : rows) {
        if (!validText(row["serviceName"]) || !validText(row["username"]) ||
            !validText(row["password"])) return false;
        for (const char* key : {"id","notes","notes2","notes3","link"})
            if (!row[key].isNull() && !validText(row[key])) return false;
        if (!row["categoryIndex"].isNull() && !row["categoryIndex"].is<size_t>()) return false;
        for (const char* key : {"createdAt","updatedAt","expiresAt"})
            if (!row[key].isNull() && !row[key].is<long>()) return false;
    }
    for (JsonObjectConst group : groups) {
        if (!group["index"].is<size_t>() || !validText(group["name"])) return false;
        for (const char* key : {"colorCode","iconPath"})
            if (!group[key].isNull() && !validText(group[key])) return false;
    }

    std::vector<Entry> parsed;
    std::vector<Category> parsedGroups;
    parsed.reserve(rows.size());
    parsedGroups.reserve(groups.size());
    for (JsonObjectConst row : rows) {
        Entry entry(readText(row["id"]), readText(row["serviceName"]), readText(row["username"]),
                    readText(row["password"]), row["categoryIndex"].as<size_t>());
        entry.setNotes(readText(row["notes"]));
        entry.setNotes2(readText(row["notes2"]));
        entry.setNotes3(readText(row["notes3"]));
        entry.setLink(readText(row["link"]));
        entry.setCreatedAt(row["createdAt"].as<long>());
        entry.setExpiresAt(row["expiresAt"].as<long>());
        // setExpiresAt also marks the entry as modified. Restore the original time last.
        entry.setUpdatedAt(row["updatedAt"].as<long>());
        parsed.push_back(std::move(entry));
    }
    for (JsonObjectConst group : groups) {
        parsedGroups.emplace_back(group["index"].as<size_t>(), readText(group["name"]),
                                  readText(group["colorCode"]), readText(group["iconPath"]));
    }
    entries.swap(parsed);
    categories.swap(parsedGroups);
    return true;
}

std::vector<Entry> JsonTransformer::fromJsonToEntries(const std::string& jsonContent) {
    std::vector<Entry> entries;
    std::vector<Category> categories;
    parseVault(jsonContent, entries, categories);
    return entries;
}

std::string JsonTransformer::toJson(const std::vector<Category>& categories) {
    JsonDocument doc;

    JsonArray categoriesArray = doc.to<JsonArray>();
    for (const auto& category : categories) {
        JsonObject categoryObj = categoriesArray.add<JsonObject>();
        categoryObj["index"] = category.getIndex();
        categoryObj["name"] = category.getName();
        categoryObj["colorCode"] = category.getColorCode();
        categoryObj["iconPath"] = category.getIconPath();
    }

    std::string jsonContent;
    serializeJson(doc, jsonContent);
    return jsonContent;
}

std::vector<Category> JsonTransformer::fromJsonToCategories(const std::string& jsonContent) {
    std::vector<Entry> entries;
    std::vector<Category> categories;
    parseVault(jsonContent, entries, categories);
    return categories;
}

std::string JsonTransformer::mergeEntriesAndCategoriesToJson(const std::vector<Entry>& entries, const std::vector<Category>& categories) {
    JsonDocument doc;
    JsonObject root = doc.to<JsonObject>();

    JsonArray categoriesArray = root["categories"].to<JsonArray>();
    for (const auto& category : categories) {
        JsonObject categoryObj = categoriesArray.add<JsonObject>();
        categoryObj["index"] = category.getIndex();
        categoryObj["name"] = category.getName();
        categoryObj["colorCode"] = category.getColorCode();
        categoryObj["iconPath"] = category.getIconPath();
    }

    JsonArray entriesArray = root["entries"].to<JsonArray>();
    for (const auto& entry : entries) {
        JsonObject entryObj = entriesArray.add<JsonObject>();
        entryObj["id"] = entry.getId();
        entryObj["serviceName"] = entry.getServiceName();
        entryObj["username"] = entry.getUsername();
        entryObj["password"] = entry.getPassword();
        entryObj["categoryIndex"] = entry.getCategoryIndex();
        entryObj["notes"] = entry.getNotes();
        entryObj["notes2"] = entry.getNotes2();
        entryObj["notes3"] = entry.getNotes3();
        entryObj["link"] = entry.getLink();
        entryObj["createdAt"] = static_cast<long>(entry.getCreatedAt());
        entryObj["updatedAt"] = static_cast<long>(entry.getUpdatedAt());
        entryObj["expiresAt"] = static_cast<long>(entry.getExpiresAt());
    }

    if (doc.overflowed()) return {};
    std::string jsonContent;
    const size_t required = measureJson(doc);
    if (serializeJson(doc, jsonContent) != required || jsonContent.size() != required) return {};
    return jsonContent;
}
