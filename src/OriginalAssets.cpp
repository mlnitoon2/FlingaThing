#include "game/OriginalAssets.h"
#include "sys/res/Resources.h"

namespace game {
    std::vector<int> spriteCell(const std::string& xml, const std::string& name) {
        auto root = sys::res::parseXML(xml);
        for (const auto& node : root.children)
            if ((node.name == "sprite" || node.name == "SubTexture") && node.attr("name") == name)
                return {std::stoi(node.attr("x")), std::stoi(node.attr("y")),
                        std::stoi(node.attr("width")), std::stoi(node.attr("height"))};
        return {};
    }
} // namespace game
