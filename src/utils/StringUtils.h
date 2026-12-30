#ifndef STRING_UTILS_H
#define STRING_UTILS_H

#include <string>
#include <vector>

enum class DynamicRouteType {
    None,
    SensorDetail,
    SensorHistory,
    InvalidSensorId
};

struct DynamicRouteMatch {
    DynamicRouteType type = DynamicRouteType::None;
    int sensorId = -1;
};

namespace StringUtils {

    /**
     * @brief Supprime les espaces en debut et fin de chaine.
     */
    std::string trim(const std::string& input);

    /**
     * @brief Convertit strictement une chaine en entier base 10.
     * Retourne false si la chaine est vide ou contient des caracteres non numeriques (ex: "abc", "12x").
     */
    bool parseStrictInt(const std::string& input, int& outValue);

    /**
     * @brief Decoupe une liste d'identifiants separes par `separator` (ex: "0,1").
     * Retourne false si la liste est vide ou contient un identifiant mal forme.
     */
    bool parseIdList(const std::string& input, std::vector<int>& outIds, char separator = ',');

    /**
     * @brief Analyse les routes REST parametrees :
     * - /api/sensors/{id}
     * - /api/sensors/{id}/history
     */
    DynamicRouteMatch matchSensorRoute(const std::string& uriPath);

} // namespace StringUtils

#endif // STRING_UTILS_H
