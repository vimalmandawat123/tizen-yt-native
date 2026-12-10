#pragma once
#include <nlohmann/json.hpp>
#include <string>

namespace tvcore::yt {

class JsSolver;

nlohmann::json parse_feed_shelves(const nlohmann::json& raw_response);
nlohmann::json parse_player_response(const nlohmann::json& raw_response, JsSolver* solver = nullptr);

} // namespace tvcore::yt
