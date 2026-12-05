// Modified for AapeachEdit by Aapeach on 2026-12-05. See MODIFICATIONS.md.
#pragma once
#include <Geode/Geode.hpp>

namespace be {
inline void logNodeTree(cocos2d::CCNode* node, unsigned depth = 0) {
    auto pos = node->getPosition();
    auto size = node->getContentSize();
    geode::log::info("[ui-tree] {}{} id={} visible={} pos=({}, {}) size=({}, {}) children={}",
        std::string(depth * 2, ' '), typeid(*node).name(), node->getID(),
        node->isVisible(), pos.x, pos.y, size.width, size.height, node->getChildrenCount());
    if (depth >= 8 || !node->getChildren()) return;
    for (auto child : geode::cocos::CCArrayExt<cocos2d::CCNode*>(node->getChildren())) {
        logNodeTree(child, depth + 1);
    }
}

inline void traceUI(cocos2d::CCNode* layer, char const* hook) {
    if (!geode::Loader::get()->getLaunchFlag("aapeachedit-ui-trace")) return;
    geode::log::info("[ui-hook] {} completed", hook);
    logNodeTree(layer);
}
}
