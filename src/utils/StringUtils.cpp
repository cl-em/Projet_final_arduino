#include "StringUtils.h"

#include <cctype>
#include <cstdlib>
#include <limits>

namespace StringUtils {

    std::string trim(const std::string& input) {
        size_t first = 0;
        while (first < input.size() && std::isspace(static_cast<unsigned char>(input[first]))) {
            ++first;
        }
        size_t last = input.size();
        while (last > first && std::isspace(static_cast<unsigned char>(input[last - 1]))) {
            --last;
        }
        return input.substr(first, last - first);
    }

    bool parseStrictInt(const std::string& input, int& outValue) {
        const std::string cleaned = trim(input);
        if (cleaned.empty()) {
            return false;
        }

        size_t pos = 0;
        if (cleaned[0] == '+' || cleaned[0] == '-') {
            if (cleaned.size() == 1) {
                return false;
            }
            pos = 1;
        }

        for (size_t i = pos; i < cleaned.size(); ++i) {
            if (!std::isdigit(static_cast<unsigned char>(cleaned[i]))) {
                return false;
            }
        }

        char* endPtr = nullptr;
        const long parsed = std::strtol(cleaned.c_str(), &endPtr, 10);
        if (endPtr != cleaned.c_str() + cleaned.size()) {
            return false;
        }
        if (parsed < std::numeric_limits<int>::min() || parsed > std::numeric_limits<int>::max()) {
            return false;
        }

        outValue = static_cast<int>(parsed);
        return true;
    }

    bool parseIdList(const std::string& input, std::vector<int>& outIds, char separator) {
        outIds.clear();
        const std::string cleaned = trim(input);
        if (cleaned.empty()) {
            return false;
        }

        size_t start = 0;
        while (start <= cleaned.size()) {
            const size_t sepPos = cleaned.find(separator, start);
            const std::string token = (sepPos == std::string::npos)
                                          ? cleaned.substr(start)
                                          : cleaned.substr(start, sepPos - start);

            int id = 0;
            if (!parseStrictInt(token, id)) {
                outIds.clear();
                return false;
            }
            outIds.push_back(id);

            if (sepPos == std::string::npos) {
                break;
            }
            start = sepPos + 1;
        }

        return !outIds.empty();
    }

    DynamicRouteMatch matchSensorRoute(const std::string& uriPath) {
        DynamicRouteMatch match;
        std::string path = uriPath;

        // Normaliser un eventuel '/' final (sauf racine "/")
        if (path.size() > 1 && path.back() == '/') {
            path.pop_back();
        }

        const std::string prefix = "/api/sensors/";
        if (path.rfind(prefix, 0) != 0) {
            return match;
        }

        const std::string remainder = path.substr(prefix.size());
        if (remainder.empty()) {
            return match;
        }

        const size_t slashPos = remainder.find('/');
        if (slashPos == std::string::npos) {
            int id = -1;
            if (parseStrictInt(remainder, id) && id >= 0) {
                match.type = DynamicRouteType::SensorDetail;
                match.sensorId = id;
            } else {
                match.type = DynamicRouteType::InvalidSensorId;
            }
            return match;
        }

        const std::string idSegment = remainder.substr(0, slashPos);
        const std::string subResource = remainder.substr(slashPos + 1);
        if (subResource == "history") {
            int id = -1;
            if (parseStrictInt(idSegment, id) && id >= 0) {
                match.type = DynamicRouteType::SensorHistory;
                match.sensorId = id;
            } else {
                match.type = DynamicRouteType::InvalidSensorId;
            }
        }

        return match;
    }

} // namespace StringUtils
